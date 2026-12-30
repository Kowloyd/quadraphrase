#pragma once
#include "../Core/Serializer.h"
#include "../Export/MidiExport.h"
#include "../SequencerEngine/Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
// Owns the editable state (message thread), the host parameters and the engine (audio thread).
// The two sides only meet through SnapshotPool, atomics and the lock-free status block.
class QuadraphaseProcessor final : public juce::AudioProcessor, private juce::Timer {
public:
    QuadraphaseProcessor();
    ~QuadraphaseProcessor() override;
    static juce::String paramId(int seq, int p) { return "s" + juce::String(seq + 1) + "_" + qp::kParams[size_t(p)].id; }

    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Quadraphase"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return JucePlugin_IsMidiEffect; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- editing API (message thread) ----
    const qp::Project& project() const { return state->project; }
    void edit(const std::function<void(qp::Project&)>&);      // change patterns, chains, matrix ... and publish
    qp::ParamArray liveParams(int seq) const;
    void setParam(int seq, int p, float value);
    float getParam(int seq, int p) const { return raw[size_t(seq)][size_t(p)]->load(); }
    void lockPattern(int seq, int pattern, bool lock);
    void panic() { panicFlag = true; }
    void nextChainEntry(int seq) { engine->requestChainAdvance(seq); }
    // Scenes
    bool hasScene(int i) const { return state->scenes[size_t(i)] != nullptr; }
    juce::String sceneName(int i) const { return state->sceneNames[size_t(i)]; }
    void storeScene(int i, const juce::String& name);
    void renameScene(int i, const juce::String& name);
    void clearScene(int i);
    void recallScene(int i);
    void copyScene(int from, int to);
    const qp::Project* sceneProject(int i) const { return i >= 0 && i < qp::kScenes ? state->scenes[size_t(i)].get() : nullptr; }
    int& sceneMode() { return state->sceneMode; }
    int& sceneBars() { return state->sceneBars; }
    int pendingScene = -1, currentScene = -1;
    // Freeze
    bool freeze(int seq, qp::FreezeStage, int bars);
    void unfreeze(int seq);
    // Presets and files
    static juce::File presetFolder();
    juce::StringArray userPresets() const;
    void loadFactory(int i);
    bool loadPreset(const juce::File&);
    bool savePreset(const juce::File&, const juce::String& name);
    juce::String presetName() const { return state->presetName; }
    qp::midiexport::Job exportJob() const;
    bool exportMidi(const qp::midiexport::Job&, const juce::File&) const;

    const qp::EngineStatus& status() const { return engine->status; }
    double hostBpm() const { return bpmSeen.load(); }
    std::atomic<uint32_t> revision{0};        // bumped whenever the editable state changes
    juce::AudioProcessorValueTreeState params;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    void publish();
    void pullParams(qp::Project&) const;
    void pushParams(const qp::Project&);
    void adopt();                              // a new state was loaded: hand it to the engine now
    std::unique_ptr<qp::io::State> state;
    std::unique_ptr<qp::Project> incoming;     // the scene waiting to take over
    std::unique_ptr<qp::Engine> engine; qp::SnapshotPool pool;
    std::array<std::array<std::atomic<float>*, qp::P::Count>, qp::kSeqs> raw{};
    std::atomic<float>*playParam{}, *tempoParam{}, *clockParam{}, *thruParam{};
    uint32_t epoch = 0, nextEpoch = 0; std::atomic<uint32_t> liveEpoch{0};
    juce::CriticalSection lock;                // guards `state` between host and message threads; never taken in processBlock
    std::array<qp::ParamArray, qp::kSeqs> rt{}; std::array<qp::MidiIn, 2048> midiIn{}; juce::MidiBuffer midiOut;
    std::atomic<bool> panicFlag{false}, silenceFlag{false}; std::atomic<double> bpmSeen{120}; std::atomic<int> tsNumSeen{4}, tsDenSeen{4};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuadraphaseProcessor)
};
