#include "PluginProcessor.h"
#include "../PluginEditor/PluginEditor.h"
#include "../Presets/FactoryPresets.h"
using namespace qp;
juce::AudioProcessorValueTreeState::ParameterLayout QuadraphaseProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using ID = juce::ParameterID;
    l.add(std::make_unique<juce::AudioParameterBool>(ID{"play", 1}, "Internal Play", false));
    l.add(std::make_unique<juce::AudioParameterFloat>(ID{"tempo", 1}, "Internal Tempo", juce::NormalisableRange<float>(20, 400, 0.01f), 120.0f, juce::AudioParameterFloatAttributes().withLabel("BPM").withStringFromValueFunction([](float x, int) { return juce::String(x, 2); })));
    l.add(std::make_unique<juce::AudioParameterBool>(ID{"clockOut", 1}, "MIDI Clock Out", false));
    l.add(std::make_unique<juce::AudioParameterBool>(ID{"thru", 1}, "MIDI Thru", false));
    for (int s = 0; s < kSeqs; ++s) {
        auto g = std::make_unique<juce::AudioProcessorParameterGroup>("seq" + juce::String(s + 1), "Sequencer " + juce::String(s + 1), " | ");
        const auto def = std::make_unique<Project>()->seq[size_t(s)].params;
        for (int i = 0; i < P::Count; ++i) {
            const auto& d = kParams[size_t(i)]; const ID id{paramId(s, i), 1}; const auto name = "S" + juce::String(s + 1) + " " + d.name; const float v = def[size_t(i)];
            switch (d.type) {
                case PType::Bool: g->addChild(std::make_unique<juce::AudioParameterBool>(id, name, v > 0.5f)); break;
                case PType::Int: g->addChild(std::make_unique<juce::AudioParameterInt>(id, name, int(d.lo), int(d.hi), int(v))); break;
                case PType::Float: g->addChild(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), v, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float x, int) { return juce::String(x, 2); }))); break;
                case PType::Choice: g->addChild(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray::fromTokens(d.choices, "|", ""), int(v))); break;
            }
        }
        l.add(std::move(g));
    }
    return l;
}
#if JucePlugin_IsMidiEffect
 #define QP_BUSES BusesProperties()
#else   // hosts without a MIDI-effect slot load the VST3 as an instrument; its audio output is silent
 #define QP_BUSES BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
QuadraphaseProcessor::QuadraphaseProcessor() : AudioProcessor(QP_BUSES), params(*this, nullptr, "QUADRAPHASE", layout()), state(std::make_unique<io::State>()), engine(std::make_unique<Engine>()) {
    for (int s = 0; s < kSeqs; ++s) for (int i = 0; i < P::Count; ++i) raw[size_t(s)][size_t(i)] = params.getRawParameterValue(paramId(s, i));
    playParam = params.getRawParameterValue("play"); tempoParam = params.getRawParameterValue("tempo"); clockParam = params.getRawParameterValue("clockOut"); thruParam = params.getRawParameterValue("thru");
    engine->setPool(&pool); midiOut.ensureSize(65536);
    loadFactory(0);
    startTimerHz(30);
}
QuadraphaseProcessor::~QuadraphaseProcessor() { stopTimer(); }
void QuadraphaseProcessor::prepareToPlay(double sr, int) { engine->prepare(sr); midiOut.ensureSize(65536); silenceFlag = true; }
bool QuadraphaseProcessor::isBusesLayoutSupported(const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return l.getMainInputChannelSet().isDisabled() && (o.isDisabled() || o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()); }

void QuadraphaseProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd; audio.clear();
    const int n = audio.getNumSamples();
    midiOut.clear();
    auto emit = [this, n](int off, uint8_t a, uint8_t b, uint8_t c, int len) { const uint8_t d[3] = {a, b, c}; midiOut.addEvent(d, len, juce::jlimit(0, juce::jmax(0, n - 1), off)); };
    if (silenceFlag.exchange(false)) engine->silence(emit);
    // Load the epoch before the values: values written for a newer scene are then never paired with an older epoch.
    const auto ep = liveEpoch.load(std::memory_order_acquire);
    for (size_t s = 0; s < kSeqs; ++s) for (size_t i = 0; i < P::Count; ++i) rt[s][i] = raw[s][i]->load(std::memory_order_relaxed);
    engine->setLive(&rt, ep);

    BlockInfo b; b.numSamples = n; b.hostPosition = false; b.bpm = double(tempoParam->load());
    if (auto* ph = getPlayHead()) if (const auto pos = ph->getPosition()) {
        if (const auto t = pos->getBpm(); t && *t > 0) b.bpm = *t;
        if (const auto t = pos->getTimeSignature(); t && t->numerator > 0 && t->denominator > 0) { b.tsNum = t->numerator; b.tsDen = t->denominator; }
        b.playing = pos->getIsPlaying();
        if (const auto q = pos->getPpqPosition(); b.playing && q) { b.hostPosition = true; b.ppq = *q; }
        if (const auto lp = pos->getLoopPoints(); lp && pos->getIsLooping()) { b.looping = true; b.loopStart = lp->ppqStart; b.loopEnd = lp->ppqEnd; }
    }
    b.playing |= playParam->load() > 0.5f;
    b.clockOut = clockParam->load() > 0.5f; b.panic = panicFlag.exchange(false);
    bpmSeen = b.bpm; tsNumSeen = b.tsNum; tsDenSeen = b.tsDen;
    int k = 0; const bool thru = thruParam->load() > 0.5f;
    for (const auto m : midi) {
        if (m.numBytes == 3 && k < int(midiIn.size())) midiIn[size_t(k++)] = {juce::jlimit(0, juce::jmax(0, n - 1), m.samplePosition), m.data[0], m.data[1], m.data[2]};
        if (thru && m.numBytes <= 3) midiOut.addEvent(m.data, m.numBytes, m.samplePosition);
    }
    engine->process(b, midiIn.data(), k, emit);
    midi.clear(); midi.addEvents(midiOut, 0, -1, 0);
}
void QuadraphaseProcessor::processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    audio.clear(); engine->silence([&](int, uint8_t a, uint8_t b, uint8_t c, int len) { const uint8_t d[3] = {a, b, c}; midi.addEvent(d, len, 0); });
}
// ---------------------------------------------------------------- state hand-over
void QuadraphaseProcessor::pullParams(Project& p) const { for (size_t s = 0; s < kSeqs; ++s) for (size_t i = 0; i < P::Count; ++i) p.seq[s].params[i] = raw[s][i]->load(); }
void QuadraphaseProcessor::setParam(int s, int i, float v) { if (auto* p = params.getParameter(paramId(s, i))) { const float n = p->convertTo0to1(sanitize(i, v)); if (std::abs(n - p->getValue()) > 1e-7f) { p->beginChangeGesture(); p->setValueNotifyingHost(n); p->endChangeGesture(); } } }
void QuadraphaseProcessor::pushParams(const Project& pj) {
    for (int s = 0; s < kSeqs; ++s) for (int i = 0; i < P::Count; ++i) if (auto* p = params.getParameter(paramId(s, i))) { const float n = p->convertTo0to1(pj.seq[size_t(s)].params[size_t(i)]); if (std::abs(n - p->getValue()) > 1e-7f) p->setValueNotifyingHost(n); }
}
ParamArray QuadraphaseProcessor::liveParams(int s) const { ParamArray a; for (size_t i = 0; i < P::Count; ++i) a[i] = raw[size_t(s)][i]->load(); return a; }
void QuadraphaseProcessor::publish() { pullParams(state->project); pool.publish(SnapshotPool::Live, state->project, epoch); ++revision; }
void QuadraphaseProcessor::edit(const std::function<void(Project&)>& f) { const juce::ScopedLock l(lock); f(state->project); publish(); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
void QuadraphaseProcessor::adopt() {
    pool.cancel(SnapshotPool::Scene); incoming.reset(); pendingScene = -1;
    epoch = ++nextEpoch;
    pool.publish(SnapshotPool::Live, state->project, epoch);    // the engine reads the stored values until the host parameters have caught up
    pushParams(state->project); liveEpoch.store(epoch, std::memory_order_release); ++revision;
}
void QuadraphaseProcessor::timerCallback() {
    if (incoming && status().epoch.load(std::memory_order_acquire) == nextEpoch) {
        const juce::ScopedLock l(lock);
        state->project = *incoming; incoming.reset(); epoch = nextEpoch; currentScene = pendingScene; pendingScene = -1;
        pushParams(state->project); liveEpoch.store(epoch, std::memory_order_release); ++revision;
    }
}
void QuadraphaseProcessor::getStateInformation(juce::MemoryBlock& mb) {
    const juce::ScopedLock l(lock); pullParams(state->project); const auto b = io::save(*state);
    juce::MemoryOutputStream o(mb, false); o.writeInt(int(b.size())); o.write(b.data(), b.size());
    o.writeFloat(tempoParam->load()); o.writeBool(clockParam->load() > 0.5f); o.writeBool(thruParam->load() > 0.5f); o.writeInt(currentScene);
}
void QuadraphaseProcessor::setStateInformation(const void* d, int size) {
    juce::MemoryInputStream in(d, size_t(juce::jmax(0, size)), false); const int n = in.readInt(); if (n <= 0 || n > in.getNumBytesRemaining()) return;
    io::Bytes b(size_t(n), uint8_t(0)); in.read(b.data(), n);
    const juce::ScopedLock l(lock); if (!io::load(b, *state)) return;
    adopt();
    if (in.getNumBytesRemaining() >= 10) { auto set = [&](const char* id, float v) { if (auto* p = params.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }; set("tempo", in.readFloat()); set("clockOut", in.readBool() ? 1.f : 0.f); set("thru", in.readBool() ? 1.f : 0.f); currentScene = juce::jlimit(-1, kScenes - 1, in.readInt()); }
}
void QuadraphaseProcessor::lockPattern(int s, int pat, bool on) {
    ParamArray stored{}; edit([&](Project& p) { auto& t = p.seq[size_t(s)].patterns[size_t(pat)]; if (on) t.params = liveParams(s); stored = t.params; t.locked = on; });
    if (!on) for (int i = 0; i < P::Count; ++i) if (kParams[size_t(i)].flags & L) setParam(s, i, stored[size_t(i)]);   // hand the pattern's settings back to the controls
}
// ---------------------------------------------------------------- scenes
void QuadraphaseProcessor::storeScene(int i, const juce::String& name) { const juce::ScopedLock l(lock); pullParams(state->project); state->scenes[size_t(i)] = std::make_unique<Project>(state->project); state->sceneNames[size_t(i)] = (name.isEmpty() ? "Scene " + juce::String(i + 1) : name.substring(0, 40)).toStdString(); currentScene = i; ++revision; updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
void QuadraphaseProcessor::renameScene(int i, const juce::String& n) { const juce::ScopedLock l(lock); if (hasScene(i)) state->sceneNames[size_t(i)] = n.substring(0, 40).toStdString(); ++revision; }
void QuadraphaseProcessor::clearScene(int i) { const juce::ScopedLock l(lock); state->scenes[size_t(i)].reset(); state->sceneNames[size_t(i)].clear(); if (currentScene == i) currentScene = -1; ++revision; }
void QuadraphaseProcessor::copyScene(int a, int b) { const juce::ScopedLock l(lock); if (!hasScene(a)) return; state->scenes[size_t(b)] = std::make_unique<Project>(*state->scenes[size_t(a)]); state->sceneNames[size_t(b)] = state->sceneNames[size_t(a)] + " copy"; ++revision; }
void QuadraphaseProcessor::recallScene(int i) {
    const juce::ScopedLock l(lock); if (!hasScene(i)) return;
    incoming = std::make_unique<Project>(*state->scenes[size_t(i)]); pendingScene = i;
    pool.publish(SnapshotPool::Scene, *incoming, ++nextEpoch, SceneSwitch(state->sceneMode), state->sceneBars, i); ++revision;
}
// ---------------------------------------------------------------- freeze, presets, export
midiexport::Job QuadraphaseProcessor::exportJob() const {
    midiexport::Job j; j.base.project = &state->project; j.base.bpm = hostBpm(); j.base.tsNum = tsNumSeen; j.base.tsDen = tsDenSeen; j.base.evolve = engine->evolveCount();
    for (size_t s = 0; s < kSeqs; ++s) { j.base.held[s] = {status().seq[s].heldLo.load(), status().seq[s].heldHi.load()}; j.base.start[s] = status().seq[s].pos.load(); }
    return j;
}
bool QuadraphaseProcessor::freeze(int s, FreezeStage st, int bars) {
    const juce::ScopedLock l(lock); pullParams(state->project);
    offline::FreezeRequest f; f.r = exportJob().base; f.seq = s; f.stage = st; f.bars = bars; f.pos = f.r.start[size_t(s)];
    if (st != FreezeStage::Pattern) state->project.seq[size_t(s)].params[P::Pattern] = float(status().seq[size_t(s)].pattern.load() + 1);
    auto c = std::make_unique<Clip>(); if (!offline::freeze(f, *c)) return false;
    edit([&](Project& p) { p.seq[size_t(s)].clip = *c; }); return true;
}
void QuadraphaseProcessor::unfreeze(int s) { edit([s](Project& p) { p.seq[size_t(s)].clip.stage = FreezeStage::None; p.seq[size_t(s)].clip.count = 0; }); }
juce::File QuadraphaseProcessor::presetFolder() {
   #if JUCE_MAC
    auto f = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Presets/Quadraphase");
   #else
    auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Quadraphase").getChildFile("Presets");
   #endif
    f.createDirectory(); return f;
}
juce::StringArray QuadraphaseProcessor::userPresets() const { juce::StringArray a; for (const auto& f : presetFolder().findChildFiles(juce::File::findFiles, false, "*.qpreset")) a.add(f.getFileNameWithoutExtension()); a.sortNatural(); return a; }
void QuadraphaseProcessor::loadFactory(int i) { const juce::ScopedLock l(lock); auto s = std::make_unique<io::State>(); s->project = *factory::make(i); s->presetName = factory::name(i); state = std::move(s); currentScene = -1; adopt(); }
bool QuadraphaseProcessor::loadPreset(const juce::File& f) { juce::MemoryBlock m; if (f.getSize() > 64 * 1024 * 1024 || !f.loadFileAsData(m)) return false; const io::Bytes b(static_cast<const uint8_t*>(m.getData()), static_cast<const uint8_t*>(m.getData()) + m.getSize()); const juce::ScopedLock l(lock); if (!io::load(b, *state)) return false; state->presetName = f.getFileNameWithoutExtension().toStdString(); currentScene = -1; adopt(); return true; }
bool QuadraphaseProcessor::savePreset(const juce::File& f, const juce::String& name) { const juce::ScopedLock l(lock); pullParams(state->project); state->presetName = name.toStdString(); const auto b = io::save(*state); ++revision; return f.replaceWithData(b.data(), b.size()); }
bool QuadraphaseProcessor::exportMidi(const midiexport::Job& j, const juce::File& f) const { const auto m = midiexport::build(j); juce::TemporaryFile t(f); { juce::FileOutputStream o(t.getFile()); if (!o.openedOk() || !m.writeTo(o)) return false; } return t.overwriteTargetFileWithTemporary(); }
juce::AudioProcessorEditor* QuadraphaseProcessor::createEditor() { return new QuadraphaseEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new QuadraphaseProcessor(); }
