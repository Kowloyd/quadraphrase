#pragma once
#include "Types.h"
// One table defines every per-sequencer parameter. It drives the engine, the host
// parameter layout, serialisation, the modulation matrix and the GUI.
// X(enum, id, name, type, min, max, default, choices, flags)
namespace qp {
enum class PType : uint8_t { Bool, Int, Float, Choice };
enum PFlag : uint8_t { L = 1 /* stored in a pattern when its settings are locked */, M = 2 /* may be modulated */ };
#define QP_DIVS "1/1|1/2|1/4|1/8|1/16|1/32|1/64"
#define QP_TUPS "Straight|Dotted|Triplet|Quintuplet|Septuplet"
#define QP_NOTES "C|C#|D|D#|E|F|F#|G|G#|A|A#|B"
#define QP_SEQ_PARAMS(X) \
 X(Enabled,"enabled","Enabled",Bool,0,1,1,"",0) \
 X(Run,"run","Run",Bool,0,1,1,"",0) \
 X(Sync,"sync","Sync Mode",Choice,0,2,0,"DAW|Independent|Ratio",0) \
 X(Bpm,"bpm","BPM",Float,20,400,120,"",M) \
 X(RatioNum,"ratioNum","Ratio Num",Int,1,16,1,"",M) \
 X(RatioDen,"ratioDen","Ratio Den",Int,1,16,1,"",M) \
 X(TsNum,"tsNum","Meter Beats",Int,1,32,4,"",L) \
 X(TsDen,"tsDen","Meter Unit",Choice,0,5,2,"1|2|4|8|16|32",L) \
 X(Div,"div","Division",Choice,0,6,4,QP_DIVS,L|M) \
 X(Tup,"tup","Tuplet",Choice,0,4,0,QP_TUPS,L|M) \
 X(Swing,"swing","Swing",Float,0,1,0,"",L|M) \
 X(Groove,"groove","Groove",Choice,0,6,0,"Off|MPC Light|MPC Heavy|Laid Back|Pushed|Samba|Hip-Hop",L|M) \
 X(GrooveAmt,"grooveAmt","Groove Amt",Float,0,1,1,"",L|M) \
 X(ResetBars,"resetBars","Reset Bars",Int,0,64,0,"",L) \
 X(Pattern,"pattern","Pattern",Int,1,16,1,"",M) \
 X(LenOverride,"lenOvr","Length Override",Int,0,64,0,"",L|M) \
 X(Dir,"dir","Direction",Choice,0,7,0,"Forward|Reverse|Ping-Pong|Random|Brownian|Pendulum|Rotate|Random Start",L|M) \
 X(PingEnd,"pingEnd","Ping-Pong Ends",Choice,0,3,0,"Single|Repeat Both|Repeat First|Repeat Last",L) \
 X(RotAmt,"rotAmt","Rotate Steps",Int,-32,32,1,"",L|M) \
 X(SwitchQ,"switchQ","Pattern Switch",Choice,0,3,3,"Immediate|Beat|Bar|Cycle",0) \
 X(Chain,"chain","Chain Mode",Choice,0,7,0,"Off|Sequential|Manual|Random|Weighted|Conditional|Loop|One Shot",0) \
 X(Phrase,"phrase","Phrase Cycles",Int,1,16,4,"",L) \
 X(Fill,"fill","Fill",Bool,0,1,0,"",M) \
 X(Prob,"prob","Probability",Float,0,1,1,"",L|M) \
 X(Transpose,"transpose","Transpose",Int,-48,48,0,"",L|M) \
 X(Octave,"octave","Octave",Int,-4,4,0,"",L|M) \
 X(VelScale,"velScale","Velocity",Float,0,2,1,"",L|M) \
 X(DurScale,"durScale","Duration",Float,0.05f,4,1,"",L|M) \
 X(GateScale,"gateScale","Gate",Float,0.05f,2,1,"",L|M) \
 X(Accent,"accent","Accent",Float,0,1,0.3f,"",L|M) \
 X(Ratchet,"ratchet","Ratchet +",Int,0,15,0,"",L|M) \
 X(VMode,"vmode","Voice Mode",Choice,0,2,1,"Mono|Poly|Unison",L) \
 X(MMode,"mmode","Mono Mode",Choice,0,2,0,"Legato|Retrigger|Replace",L) \
 X(MaxPoly,"maxPoly","Max Voices",Int,1,16,16,"",L|M) \
 X(UniVoices,"uniVoices","Unison Voices",Int,1,16,4,"",L|M) \
 X(UniDetune,"uniDetune","Detune ct",Float,0,100,12,"",L|M) \
 X(UniOct,"uniOct","Octave Spread",Int,0,3,0,"",L|M) \
 X(UniInt,"uniInt","Interval Spread",Int,0,12,0,"",L|M) \
 X(UniVel,"uniVel","Velocity Spread",Float,0,1,0.2f,"",L|M) \
 X(Channel,"channel","MIDI Channel",Int,1,16,1,"",0) \
 X(ChMode,"chMode","Channel Mode",Choice,0,1,0,"Single|MPE Zone",0) \
 X(MpeFirst,"mpeFirst","MPE First Ch",Int,2,16,2,"",0) \
 X(MpeCount,"mpeCount","MPE Channels",Int,1,15,15,"",0) \
 X(BendRange,"bendRange","Bend Range",Int,1,96,48,"",0) \
 X(InCh,"inCh","Input Ch (0=All)",Int,0,16,0,"",0) \
 X(Program,"program","Program (-1=Off)",Int,-1,127,-1,"",M) \
 X(ModWheel,"modWheel","Mod CC1",Int,-1,127,-1,"",M) \
 X(Expression,"expression","Expr CC11",Int,-1,127,-1,"",M) \
 X(Sustain,"sustain","Sustain",Bool,0,1,0,"",M) \
 X(CcNum,"ccNum","CC Number",Int,0,119,74,"",0) \
 X(CcVal,"ccVal","CC Value",Int,-1,127,-1,"",M) \
 X(Pressure,"pressure","Aftertouch",Int,-1,127,-1,"",M) \
 X(AtType,"atType","Step Aftertouch",Choice,0,1,0,"Channel|Polyphonic",0) \
 X(Tuning,"tuning","Tuning",Choice,0,5,0,"12-TET|19-TET|24-TET|31-TET|53-TET|User",L) \
 X(TuneRoot,"tuneRoot","Reference Note",Int,0,127,60,"",L) \
 X(ArpMode,"arpMode","Arp Mode",Choice,0,2,0,"Sequencer Only|Arp Only|Hybrid",L) \
 X(ArpExt,"arpExt","External In",Bool,0,1,1,"",L) \
 X(ArpType,"arpType","Type",Choice,0,15,0,"Up|Down|Up/Down|Up/Down Repeat|Random|As Played|As Played Poly|Random Walk|Brownian Walk|Order Shuffle|Octave Cycling|Random Octave|Interval Seq|Pattern Direction|Weighted Random|Custom Order",L|M) \
 X(ArpRate,"arpRate","Rate",Choice,0,6,4,QP_DIVS,L|M) \
 X(ArpTup,"arpTup","Rate Tuplet",Choice,0,4,0,QP_TUPS,L|M) \
 X(ArpRange,"arpRange","Range",Int,1,4,1,"",L|M) \
 X(ArpGate,"arpGate","Gate",Float,0.02f,2,0.5f,"",L|M) \
 X(ArpSwing,"arpSwing","Swing",Float,0,1,0,"",L|M) \
 X(ArpHold,"arpHold","Hold",Bool,0,1,0,"",L) \
 X(ArpHoldMode,"arpHoldMode","Hold Until",Choice,0,3,0,"Next Chord|Forever|Pattern Change|Scene Change",L) \
 X(ArpLatch,"arpLatch","Latch",Bool,0,1,0,"",L) \
 X(ArpRetrig,"arpRetrig","Retrigger",Bool,0,1,1,"",L) \
 X(ArpOct,"arpOct","Octave Mode",Choice,0,3,0,"Up|Down|Up/Down|Random",L|M) \
 X(ArpProb,"arpProb","Probability",Float,0,1,1,"",L|M) \
 X(ArpRatchet,"arpRatchet","Ratchet",Int,1,16,1,"",L|M) \
 X(ArpVel,"arpVel","Velocity (0=In)",Int,0,127,0,"",L|M) \
 X(ArpDir,"arpDir","Direction",Choice,0,2,0,"Normal|Reverse|Alternate",L|M) \
 X(ArpHuman,"arpHuman","Humanize",Float,0,1,0,"",L|M) \
 X(GenOn,"genOn","Generative",Bool,0,1,0,"",L) \
 X(Seed,"seed","Seed",Int,0,9999,1,"",L|M) \
 X(Evolve,"evolve","Evolve Seed",Bool,0,1,0,"",L) \
 X(FreezeSeed,"freezeSeed","Freeze Seed",Bool,0,1,0,"",0) \
 X(GenLoop,"genLoop","Loop Steps (0=Off)",Int,0,256,0,"",L|M) \
 X(Combine,"combine","Trigger Combine",Choice,0,3,2,"AND|OR|Replace|XOR",L|M) \
 X(EucOn,"eucOn","Euclidean",Bool,0,1,0,"",L) \
 X(EucPulses,"eucPulses","Pulses",Int,0,64,5,"",L|M) \
 X(EucLen,"eucLen","Length",Int,1,64,16,"",L|M) \
 X(EucRot,"eucRot","Rotation",Int,0,63,0,"",L|M) \
 X(CaOn,"caOn","Cellular Automata",Bool,0,1,0,"",L) \
 X(CaRule,"caRule","Rule",Int,0,255,90,"",L|M) \
 X(CaWidth,"caWidth","Width",Int,4,64,16,"",L|M) \
 X(CaSeed,"caSeed","Start Density",Float,0,1,0,"",L) \
 X(StoOn,"stoOn","Stochastic",Bool,0,1,0,"",L) \
 X(StoDensity,"stoDensity","Density",Float,0,1,0.5f,"",L|M) \
 X(StoTilt,"stoTilt","Beat Tilt",Float,0,1,0.5f,"",L|M) \
 X(PsOn,"psOn","Probability Seq",Bool,0,1,0,"",L) \
 X(PsLow,"psLow","Weak Step Prob",Float,0,1,0.4f,"",L|M) \
 X(PsHigh,"psHigh","Strong Step Prob",Float,0,1,1,"",L|M) \
 X(MkOn,"mkOn","Markov Chain",Bool,0,1,0,"",L) \
 X(MkAmt,"mkAmt","Amount",Float,0,1,1,"",L|M) \
 X(MkTemp,"mkTemp","Temperature",Float,0,1,0.3f,"",L|M) \
 X(BrOn,"brOn","Brownian Motion",Bool,0,1,0,"",L) \
 X(BrAmt,"brAmt","Depth",Int,0,24,7,"",L|M) \
 X(BrRate,"brRate","Rate",Float,0,1,0.3f,"",L|M) \
 X(FrOn,"frOn","Fractal",Bool,0,1,0,"",L) \
 X(FrAmt,"frAmt","Depth",Int,0,24,7,"",L|M) \
 X(FrOct,"frOct","Layers",Int,1,6,4,"",L|M) \
 X(RwOn,"rwOn","Random Walk",Bool,0,1,0,"",L) \
 X(RwStep,"rwStep","Max Step",Int,1,7,2,"",L|M) \
 X(RwRange,"rwRange","Range",Int,1,24,7,"",L|M) \
 X(MuOn,"muOn","Mutation",Bool,0,1,0,"",L) \
 X(MuAmt,"muAmt","Amount",Float,0,1,0.2f,"",L|M) \
 X(MuRate,"muRate","Every N Cycles",Int,1,16,1,"",L|M) \
 X(Chaos,"chaos","Chaos",Float,0,1,0,"",L|M) \
 X(RDensity,"rDensity","Density",Float,0,1,1,"",L|M) \
 X(RPitch,"rPitch","Pitch",Float,0,1,0,"",L|M) \
 X(RVel,"rVel","Velocity",Float,0,1,0,"",L|M) \
 X(RDur,"rDur","Duration",Float,0,1,0,"",L|M) \
 X(RTime,"rTime","Timing",Float,0,1,0,"",L|M) \
 X(RDir,"rDir","Direction",Float,0,1,0,"",L|M) \
 X(RVoice,"rVoice","Voices",Float,0,1,0,"",L|M) \
 X(RInsert,"rInsert","Insert",Float,0,1,0,"",L|M) \
 X(RDelete,"rDelete","Delete",Float,0,1,0,"",L|M) \
 X(RReplace,"rReplace","Replace",Float,0,1,0,"",L|M) \
 X(Scale,"scale","Scale",Choice,0,17,0,"Chromatic|Major|Minor|Harmonic Minor|Melodic Minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Major Pentatonic|Minor Pentatonic|Blues|Whole Tone|Diminished|Hijaz|Hirajoshi|User",L|M) \
 X(Root,"root","Root",Choice,0,11,0,QP_NOTES,L|M) \
 X(NoteLo,"noteLo","Lowest Note",Int,0,127,0,"",L|M) \
 X(NoteHi,"noteHi","Highest Note",Int,0,127,127,"",L|M) \
 X(MaxInt,"maxInt","Max Interval (0=Off)",Int,0,24,0,"",L|M) \
 X(RhythmGrid,"rhythmGrid","Rhythm Grid",Choice,0,4,0,"Off|Every 2|Every 3|Every 4|Every 8",L|M) \
 X(VelLo,"velLo","Min Velocity",Int,1,127,1,"",L|M) \
 X(VelHi,"velHi","Max Velocity",Int,1,127,127,"",L|M) \
 X(DurLo,"durLo","Min Duration",Float,0.05f,16,0.05f,"",L|M) \
 X(DurHi,"durHi","Max Duration",Float,0.05f,64,64,"",L|M) \
 X(DurGrid,"durGrid","Duration Grid",Choice,0,4,0,"Off|1/4 Step|1/2 Step|1 Step|2 Steps",L|M) \
 X(GenPoly,"genPoly","Max Chord Size",Int,1,16,16,"",L|M) \
 X(HTime,"hTime","Timing",Float,0,1,0,"",L|M) \
 X(HVel,"hVel","Velocity",Float,0,1,0,"",L|M) \
 X(HDur,"hDur","Duration",Float,0,1,0,"",L|M) \
 X(HPitch,"hPitch","Pitch ct",Float,0,50,0,"",L|M) \
 X(HDrift,"hDrift","Timing Drift",Float,0,1,0,"",L|M) \
 X(VelDecay,"velDecay","Ratchet Vel Decay",Float,0,1,0,"",L|M) \
 X(GateDecay,"gateDecay","Ratchet Gate Decay",Float,0,1,0,"",L|M) \
 X(MorphOn,"morphOn","Morph",Bool,0,1,0,"",0) \
 X(MorphSrc,"morphSrc","Source",Int,1,16,1,"",M) \
 X(MorphTgt,"morphTgt","Target",Int,1,16,2,"",M) \
 X(MorphAmt,"morphAmt","Amount",Float,0,1,0,"",M) \
 X(MorphCurve,"morphCurve","Curve",Float,-1,1,0,"",M) \
 X(MorphMode,"morphMode","Mode",Choice,0,3,0,"Manual|Continuous|Quantized|Random",0) \
 X(MorphSpeed,"morphSpeed","Bars per Sweep",Int,1,64,4,"",M)

namespace P {
enum Id : int {
#define X(e, id, name, type, lo, hi, def, ch, fl) e,
    QP_SEQ_PARAMS(X)
#undef X
    Count
};
}
struct ParamDef { const char* id; const char* name; PType type; float lo, hi, def; const char* choices; uint8_t flags; };
extern const std::array<ParamDef, P::Count> kParams;
using ParamArray = std::array<float, P::Count>;
ParamArray defaultParams();
int findParam(const char* id);
inline float sanitize(int p, float v) noexcept {
    const auto& d = kParams[size_t(p)];
    if (!(v == v)) return d.def;
    v = clampv(v, d.lo, d.hi);
    return d.type == PType::Float ? v : std::round(v);
}
}
