#pragma once
#include "../Arpeggiator/Arpeggiator.h"
#include "../Clock/Clock.h"
#include "../Core/Snapshot.h"
#include "../Generative/GenerativeEngine.h"
#include "../Modulation/ModMatrix.h"
#include "../PlaybackDirection/Direction.h"
#include "../VoiceManager/VoiceEngine.h"
#include <memory>
// The real-time engine. All four sequencers advance together through one time-ordered event
// loop, so results do not depend on the host's block size and cross-modulation is deterministic.
// process() never allocates, locks or touches the file system.
namespace qp {
struct BlockInfo {
    int numSamples = 0;
    bool playing = false, looping = false;
    double ppq = 0, bpm = 120, loopStart = 0, loopEnd = 0;   // transport; ppq is ignored for a free-running clock
    bool hostPosition = true;                                // false: no usable host position, run the internal clock
    int tsNum = 4, tsDen = 4;
    bool clockOut = false, thru = false, panic = false;
};
struct MidiIn { int offset; uint8_t b0, b1, b2; };
struct SeqStatus {
    std::atomic<int> step{-1}, pattern{0}, chainPos{0}, held{0}, voices{0};
    std::atomic<bool> running{false}; std::atomic<uint32_t> hits{0};
    std::atomic<uint64_t> heldLo{0}, heldHi{0}; std::atomic<double> pos{0};
};
struct EngineStatus { std::array<SeqStatus, kSeqs> seq; std::atomic<uint32_t> epoch{0}, dropped{0}; std::atomic<int> scene{-1}, activeNotes{0}; std::atomic<bool> scenePending{false}; };

class Engine {
public:
    Engine();
    void prepare(double sampleRate) noexcept;
    // Host-automated values. Used only once `epoch` has caught up with the current scene.
    void setLive(const std::array<ParamArray, kSeqs>* v, uint32_t epoch) noexcept { live = v; liveEpoch = epoch; }
    void setPool(SnapshotPool* p) noexcept { pool = p; }
    void setProject(const Project* p) noexcept { fixed = p; }        // for offline use and tests
    void requestChainAdvance(int seq) noexcept { chainNext[size_t(seq)].fetch_add(1); }

    template <class Emit> void process(const BlockInfo& b, const MidiIn* in, int numIn, Emit&& emit) noexcept {
        out.clear();
        const bool kill = b.panic;
        if (kill) { panicSeqs(); ledger.releaseAll(0, emit); for (uint8_t c = 0; c < 16; ++c) { emit(0, uint8_t(0xB0 | c), uint8_t(64), uint8_t(0), 3); emit(0, uint8_t(0xB0 | c), uint8_t(123), uint8_t(0), 3); emit(0, uint8_t(0xB0 | c), uint8_t(120), uint8_t(0), 3); } out.clear(); }
        run(b, in, numIn);
        out.sort();
        ledger.process(out, emit);
        status.activeNotes.store(ledger.activeNotes(), std::memory_order_relaxed);
    }
    // Ends everything at once (bypass, release).
    template <class Emit> void silence(Emit&& emit) noexcept { out.clear(); panicSeqs(); out.sort(); ledger.process(out, emit); ledger.releaseAll(0, emit); running = false; }

    // Offline rendering.
    struct Capture { Clip* clip = nullptr; bool preArp = false; double start = 0; };
    void setOffline(const std::array<double, kSeqs>& startPos, int audibleMask, uint32_t evolveCount = 0) noexcept;
    void setCapture(int seq, Capture c) noexcept { seqs[size_t(seq)].capture = c; }
    void feedArp(int seq, int key, int vel) noexcept;
    uint32_t evolveCount() const noexcept { return evolve.load(std::memory_order_relaxed); }

    EngineStatus status;
private:
    struct ChainState { int pos = 0, rep = 0; int64_t pass = 0, visits = 0; bool done = false; };
    struct Seq {
        EventQueue q; VoiceEngine voices; Arpeggiator arp; GenerativeEngine gen; PlayOrder order;
        double pos = 0, rate = 0, anchorMaster = 0, anchorPos = 0, ratio = 1;       // clock
        double nextStep = 0, prevStep = -1, nextArp = 0, nextReset = 0, resetLen = 0, lastStepLen = 0, lastArpLen = 0;
        int64_t n = 0, arpN = 0, cycle = 0; int posInCycle = 0, pattern = 0, builtLen = 0; ChainState chain;
        bool running = false; int orderDirty = 0;
        std::array<int, 8> lastOut{}; int lastOutCh = -1;
        Capture capture;
    };
    std::array<Seq, kSeqs> seqs;
    std::array<ParamArray, kSeqs> base{}, eff{};
    ModSources src{}, srcTick{}; ModMatrix mod;
    OutBlock out; NoteLedger ledger;
    const std::array<ParamArray, kSeqs>* live = nullptr; uint32_t liveEpoch = 0, epoch = 0;
    SnapshotPool* pool = nullptr; const Project* fixed = nullptr; Snapshot *cur = nullptr, *scene = nullptr;
    const Project* pr = nullptr; std::unique_ptr<Project> fallback;
    std::array<std::atomic<uint32_t>, kSeqs> chainNext{}; std::array<uint32_t, kSeqs> chainSeen{};
    double sr = 48000, master = 0, masterRate = 0, nextCtl = 0, nextClock = 0, sceneAt = -1, sceneStart = 0; bool sceneOnCycle = false; float sceneMorph = 0;
    int64_t block = 0; bool running = false, offline = false, clockOn = false; int lastBlock = 0, tsN = 4, tsD = 4;
    std::atomic<uint32_t> evolve{0}; std::array<double, kSeqs> offlineStart{}; int audible = 15;

    void run(const BlockInfo&, const MidiIn*, int) noexcept;
    void segment(const BlockInfo&, const MidiIn*, int, int off, int n) noexcept;
    void panicSeqs() noexcept;
    void refreshBase(int s) noexcept;
    void refreshRates(const BlockInfo&) noexcept;
    void locate(int s, double pos, int off) noexcept;
    void flushSeq(int s, int off) noexcept;
    void applyScene(int off) noexcept;
    void armScene() noexcept;
    void controlTick(int off, double dt) noexcept;
    void stepEvent(int s) noexcept;
    void arpEvent(int s) noexcept;
    void queueEvent(int s, int off) noexcept;
    void route(int s, double t, double len, const GenNote&, int vel, float cents) noexcept;
    void emitNote(int s, double t, double len, int key, int vel, float cents, float bend, int cc, int press) noexcept;
    bool playClip(int s, double t, double len) noexcept;
    const Pattern& patternAt(int s) const noexcept { return pr->seq[size_t(s)].patterns[size_t(seqs[size_t(s)].pattern)]; }
    float morphAmount(int s, double t) const noexcept;
    Step resolve(int s, int idx, double t) const noexcept;
    int patternLength(int s, int pattern, const ParamArray& p) const noexcept;
    ParamArray paramsFor(int s, int pattern) const noexcept;
    void build(int s) noexcept;
    void advanceCycle(int s) noexcept;
    bool chainStep(int s, ChainState&, bool manual) const noexcept;
    bool passes(Condition c, int64_t cycle, int inPhrase, int phrase, bool fill, float prob, uint64_t seed) const noexcept;
    uint64_t seedOf(int s) const noexcept;
    double stepLen(int s) const noexcept { const auto& p = eff[size_t(s)]; return clock::divisionPpq(int(p[P::Div]), int(p[P::Tup])); }
    double barLen(int s) const noexcept { const auto& p = eff[size_t(s)]; return clock::barPpq(int(p[P::TsNum]), int(p[P::TsDen])); }
    double x(const Seq& q, double t) const noexcept { return q.rate > 0 ? std::max(0.0, (t - q.pos) / q.rate) : 1e18; }
    bool chainOn(int s) const noexcept { return ChainMode(int(eff[size_t(s)][P::Chain])) != ChainMode::Off; }
};
}
