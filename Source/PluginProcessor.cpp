#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

using namespace juce;

namespace
{
using Btn = ds::Btn;
// degree 0..7 -> button
constexpr uint32_t kDegreeButtons[8] = { Btn::DLeft, Btn::DUp, Btn::DRight, Btn::DDown,
                                         Btn::Square, Btn::Triangle, Btn::Circle, Btn::Cross };

struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = {
        { "Warm Pad",      { {"wave",2},{"unison",3},{"cutoff",2600},{"attack",0.35f},{"release",1.4f},{"sub",0.2f},{"reverb",0.4f},{"chorus",0.3f} } },
        { "Super Saw",     { {"wave",2},{"unison",7},{"detune",8},{"spread",1},{"cutoff",9500},{"release",0.5f},{"reverb",0.22f},{"delay",0.12f} } },
        { "Glass Organ",   { {"wave",5},{"unison",2},{"cutoff",7000},{"release",0.25f},{"chorus",0.45f} } },
        { "Lo-Fi Keys",    { {"wave",6},{"unison",2},{"cutoff",2800},{"decay",1.6f},{"sustain",0.35f},{"noise",0.03f},{"chorus",0.5f},{"reverb",0.3f} } },
        { "Crystal Bells", { {"wave",7},{"unison",2},{"decay",2.2f},{"sustain",0},{"release",2.2f},{"strum",35},{"reverb",0.55f},{"delay",0.3f} } },
        { "Hollow Square", { {"wave",3},{"cutoff",3200},{"res",1.8f},{"release",0.6f},{"delay",0.2f} } },
        { "Pure Sine",     { {"wave",0},{"unison",1},{"cutoff",12000},{"release",0.9f},{"reverb",0.35f} } },
        { "Dream PWM",     { {"wave",4},{"unison",4},{"pw",0.18f},{"cutoff",4200},{"attack",0.08f},{"release",1.8f},{"lfoRate",0.6f},{"lfoCut",0.25f},{"reverb",0.5f},{"delay",0.3f} } },
        { "Dirty Synth",   { {"wave",2},{"waveB",3},{"bLevel",0.6f},{"bOct",-1},{"drive",0.45f},{"cutoff",2200},{"res",2.4f},{"fenvAmt",0.6f},{"fenvDecay",0.35f} } },
        { "Pluck Harp",    { {"wave",1},{"waveB",0},{"bLevel",0.35f},{"bOct",1},{"attack",0.002f},{"decay",0.6f},{"sustain",0},{"release",0.6f},{"strum",55},{"reverb",0.4f} } }
    };
    return list;
}
// parameters a preset owns (reset to default before applying it)
const char* const kSoundIds[] = { "wave","waveB","bLevel","bOct","bSemi","unison","detune","spread","pw","sub","noise","filterType",
    "cutoff","res","drive","fenvAmt","fenvDecay","attack","decay","sustain","release","strum","chorus","delay","delayFb","reverb",
    "revSize","lfoRate","lfoPitch","lfoCut" };

StringArray names (const char* const* arr, int n) { StringArray s; for (int i = 0; i < n; ++i) s.add (arr[i]); return s; }
} // namespace

AudioProcessorValueTreeState::ParameterLayout DualSenseProcessor::createLayout()
{
    using P = AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto choice = [&] (const String& id, const String& name, const StringArray& items, int def)
    { p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    auto num = [&] (const String& id, const String& name, float lo, float hi, float step, float def, float skew = 1.0f)
    { p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step, skew), def)); };
    auto integer = [&] (const String& id, const String& name, int lo, int hi, int def)
    { p.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };
    auto flag = [&] (const String& id, const String& name, bool def)
    { p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    const auto waves = names (ds::waveNames, ds::kNumWaves);
    choice ("key", "Key", names (ds::noteNames, 12), 0);
    choice ("scale", "Scale", names (ds::scaleNames, ds::kNumScales), 0);
    choice ("wave", "Wave A", waves, 2);
    choice ("waveB", "Wave B", waves, 3);
    choice ("leadWave", "Lead wave", waves, 1);
    num ("volume", "Volume", 0, 1, 0.001f, 0.8f);
    num ("bLevel", "B level", 0, 1, 0.001f, 0.0f);
    integer ("bOct", "B octave", -2, 2, 1);
    integer ("bSemi", "B semitones", 0, 11, 0);
    integer ("unison", "Unison", 1, 7, 3);
    num ("detune", "Detune", -10, 50, 0.1f, 0);
    num ("spread", "Stereo", 0, 1, 0.001f, 0.7f);
    num ("pw", "Pulse width", 0.05f, 0.5f, 0.001f, 0.25f);
    num ("sub", "Sub", 0, 1, 0.001f, 0);
    num ("noise", "Noise", 0, 1, 0.001f, 0);
    num ("bass", "Bass note", 0, 1, 0.001f, 0.4f);
    choice ("filterType", "Filter", { "Low pass", "Band pass", "High pass" }, 0);
    num ("cutoff", "Cutoff", 60, 18000, 1, 5000, 0.3f);
    num ("res", "Resonance", 0.5f, 8, 0.01f, 0.9f, 0.5f);
    num ("drive", "Drive", 0, 1, 0.001f, 0);
    num ("fenvAmt", "Filter env", -1, 1, 0.001f, 0);
    num ("fenvDecay", "Env decay", 0.02f, 3, 0.001f, 0.4f, 0.4f);
    num ("attack", "Attack", 0.002f, 2, 0.001f, 0.015f, 0.4f);
    num ("decay", "Decay", 0.02f, 4, 0.001f, 0.6f, 0.4f);
    num ("sustain", "Sustain", 0, 1, 0.001f, 0.9f);
    num ("release", "Release", 0.02f, 4, 0.001f, 0.45f, 0.4f);
    num ("glide", "Glide", 0, 0.5f, 0.001f, 0.06f, 0.5f);
    num ("chorus", "Chorus", 0, 1, 0.001f, 0.15f);
    num ("delay", "Delay", 0, 1, 0.001f, 0.1f);
    num ("delayFb", "Feedback", 0, 0.85f, 0.001f, 0.4f);
    choice ("delayDiv", "Delay time", { "1/4", "1/8", "1/8 dotted", "1/16", "1/4 triplet" }, 2);
    num ("reverb", "Reverb", 0, 1, 0.001f, 0.22f);
    num ("revSize", "Room size", 0, 1, 0.001f, 0.75f);

    choice ("lfoShape", "LFO shape", { "Sine", "Triangle", "Square", "Random" }, 0);
    num ("lfoRate", "LFO rate", 0.05f, 20, 0.01f, 5.2f, 0.4f);
    num ("lfoPitch", "LFO > pitch", 0, 100, 0.1f, 0, 0.5f);
    num ("lfoCut", "LFO > filter", 0, 1, 0.001f, 0);

    num ("tiltRange", "Tilt angle", 10, 90, 1, 30);
    num ("tiltDead", "Dead zone", 0, 10, 0.1f, 1.5f);
    num ("tiltSmooth", "Smoothing", 0, 1, 0.001f, 0.25f);
    num ("bendRange", "Pitch range", 0.1f, 12, 0.1f, 2.0f, 0.5f);

    const auto srcs = names (ds::sourceNames, ds::kNumSources);
    const auto dsts = names (ds::destNames, ds::kNumDests);
    const int defSrc[ds::kNumSlots] = { 1, 2, 3, 0, 0, 0, 0, 0 };
    const int defDst[ds::kNumSlots] = { ds::DPitch, ds::DCutoff, ds::DBLevel, 0, 0, 0, 0, 0 };
    const float defAmt[ds::kNumSlots] = { 1.0f, 0.5f, 0.8f, 0, 0, 0, 0, 0 };
    for (int i = 0; i < ds::kNumSlots; ++i)
    {
        const String n (i + 1);
        choice ("modS" + n, "Mod " + n + " source", srcs, defSrc[i]);
        choice ("modD" + n, "Mod " + n + " target", dsts, defDst[i]);
        num ("modA" + n, "Mod " + n + " amount", -1, 1, 0.001f, defAmt[i]);
    }

    const auto acts = names (ds::actionNames, ds::kNumActions);
    for (int i = 0; i < ds::kNumAssignable; ++i)
        choice (ds::assignableIds[i], ds::assignableNames[i], acts, ds::assignableDefaults[i]);

    choice ("baseDegree", "R2 base chord", { "I", "ii", "iii", "IV", "V", "vi", "vii" }, 0);
    integer ("inversion", "Inversion", 0, 3, 0);
    num ("strum", "Strum", 0, 120, 1, 0);
    num ("r2Curve", "R2 curve", 0.4f, 3, 0.01f, 1.4f);
    integer ("octave", "Octave", -2, 2, 0);
    integer ("leadOct", "Lead octave", 0, 3, 1);
    flag ("r2expr", "R2 volume", true);
    flag ("ledOn", "Controller LED", true);
    flag ("leadStick", "Left stick melody", true);
    flag ("colourStick", "Right stick colour", true);
    choice ("arpRate", "Arp rate", { "1/4", "1/8", "1/16", "1/8T" }, 2);
    choice ("arpPattern", "Arp pattern", { "Up", "Down", "Up/Down", "Random" }, 0);
    integer ("arpRange", "Arp range", 1, 3, 1);
    return { p.begin(), p.end() };
}

DualSenseProcessor::DualSenseProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < ds::kNumSlots; ++i)
    {
        const String n (i + 1);
        modSrc[i] = apvts.getRawParameterValue ("modS" + n);
        modDst[i] = apvts.getRawParameterValue ("modD" + n);
        modAmt[i] = apvts.getRawParameterValue ("modA" + n);
    }
}

bool DualSenseProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void DualSenseProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    reverb.setSampleRate (sampleRate);
    chorus.prepare ({ sampleRate, 8192, 2 });
    chorus.setCentreDelay (9.0f);
    chorus.setDepth (0.25f);
    chorus.setRate (0.8f);
    chorus.setFeedback (0.0f);
    delayL.assign ((size_t) (sampleRate * 3.0), 0.0f);
    delayR.assign ((size_t) (sampleRate * 3.0), 0.0f);
    delayPos = 0;
    lastChordKey = -1;
    activeDegree = -1;
    chordCount = 0;
    exprSmoothed = 0.0f;
}

void DualSenseProcessor::retriggerChord (int degree, ds::Quality quality, int octaveShift)
{
    engine.releaseTag (ds::TagChord);
    chordCount = 0;
    uiNotes = 0;
    if (degree < 0) { uiDegree = -1; return; }

    const int scale = (int) pf ("scale");
    const int keyRoot = 48 + (int) pf ("key") + 12 * ((int) pf ("octave") + octaveShift);
    auto c = ds::buildChord (scale, degree, quality, keyRoot);

    int upper[8];
    for (int i = 0; i < c.count; ++i) upper[i] = c.notes[i];
    const int inv = jmin ((int) pf ("inversion"), c.count - 1);
    for (int i = 0; i < inv; ++i) upper[i] += 12;
    std::sort (upper, upper + c.count);

    const float bass = pf ("bass");
    if (bass > 0.02f)
    {
        chordNotes[chordCount] = c.notes[0] - 12;
        chordGains[chordCount++] = bass;
    }
    for (int i = 0; i < c.count && chordCount < 10; ++i)
    {
        chordNotes[chordCount] = upper[i];
        chordGains[chordCount++] = 1.0f;
    }

    uint64_t mask = 0;
    const int strum = (int) (pf ("strum") * 0.001f * (float) sr);
    for (int i = 0; i < chordCount; ++i)
    {
        if (! arpOn.load()) engine.noteOn (chordNotes[i], chordGains[i], ds::TagChord, i * strum);
        const int b = chordNotes[i] - 36;
        if (b >= 0 && b < 64) mask |= (uint64_t) 1 << b;
    }
    uiNotes = mask;
    uiDegree = degree;
    uiRootPc = c.rootPc;
    uiRelMask = c.relMask;
    arpIndex = 0; arpDir = 1;
    ledFlash = 1.0f;
    filterEnv = 1.0f;
}

void DualSenseProcessor::arpStep()
{
    engine.releaseTag (ds::TagArp);
    if (chordCount <= 0) return;
    const int range = jlimit (1, 3, (int) pf ("arpRange"));
    const int len = chordCount * range;
    const int pattern = (int) pf ("arpPattern");
    int idx = 0;
    switch (pattern)
    {
        case 0: idx = arpIndex % len; arpIndex++; break;
        case 1: idx = (len - 1) - (arpIndex % len); arpIndex++; break;
        case 2:
        {
            idx = jlimit (0, len - 1, arpIndex);
            arpIndex += arpDir;
            if (arpIndex >= len - 1) { arpIndex = len - 1; arpDir = -1; }
            if (arpIndex <= 0) { arpIndex = 0; arpDir = 1; }
            break;
        }
        default: idx = rnd.nextInt (len); break;
    }
    const int note = chordNotes[idx % chordCount] + 12 * (idx / chordCount);
    engine.noteOn (note, chordGains[idx % chordCount], ds::TagArp);
    ledFlash = juce::jmax (ledFlash, 0.8f);
}

void DualSenseProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : buffer.getWritePointer (0);

    // ---- host tempo
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                if (*b > 20.0) bpm = *b;

    // ---- controller snapshot
    auto& st = hub->state;
    st.tiltRange = pf ("tiltRange"); st.tiltDead = pf ("tiltDead"); st.tiltSmooth = pf ("tiltSmooth");
    const uint32_t virt = st.virtualButtons.load();
    const uint32_t btn = st.buttons.load() | virt;
    const float lx = st.lx.load(), ly = st.ly.load();
    float rx = st.rx.load(), ry = st.ry.load();
    if (std::abs (st.vrx.load()) + std::abs (st.vry.load()) > 0.1f) { rx = st.vrx.load(); ry = st.vry.load(); }
    const uint32_t pressed = btn & ~prevButtons;
    const bool r2Volume = pf ("r2expr") > 0.5f;

    // ---- assignable buttons
    int octShift = 0;
    bool force7 = false, forceSus = false, driveBoost = false, bFull = false;
    const uint32_t assignBits[ds::kNumAssignable] = { ds::L1, ds::R1, ds::L3, ds::R3, ds::Create, ds::Options, ds::Touchpad };
    for (int i = 0; i < ds::kNumAssignable; ++i)
    {
        const int action = (int) pf (ds::assignableIds[i]);
        const bool held = (btn & assignBits[i]) != 0, hit = (pressed & assignBits[i]) != 0;
        switch (action)
        {
            case ds::AOctDown:    if (held) --octShift; break;
            case ds::AOctUp:      if (held) ++octShift; break;
            case ds::AForce7:     force7 |= held; break;
            case ds::AForceSus4:  forceSus |= held; break;
            case ds::ADriveBoost: driveBoost |= held; break;
            case ds::AOscBFull:   bFull |= held; break;
            case ds::AArp:        if (hit) arpOn = ! arpOn.load(); break;
            case ds::ALatch:      if (hit) latch = ! latch.load(); break;
            case ds::AJazz:       if (hit) bankJazz = ! bankJazz.load(); break;
            case ds::ARecentre:   if (hit) hub->requestRecentre(); break;
            case ds::ANextWave:
                if (hit)
                    if (auto* w = apvts.getParameter ("wave"))
                        w->setValueNotifyingHost (w->convertTo0to1 ((float) (((int) pf ("wave") + 1) % ds::kNumWaves)));
                break;
            default: break;
        }
    }
    octShift = jlimit (-2, 2, octShift);

    // ---- chord: R2 alone plays the base chord, buttons change it
    uint32_t degMask = 0;
    for (int d = 0; d < 8; ++d) if (btn & kDegreeButtons[d]) degMask |= 1u << d;
    for (int d = 0; d < 8; ++d) if (pressed & kDegreeButtons[d]) lastDegree = d;

    float trigger = jmax (st.rt.load(), st.vrt.load());
    bool mouseDegree = false;
    for (int d = 0; d < 8; ++d) mouseDegree |= (virt & kDegreeButtons[d]) != 0;
    if (mouseDegree) trigger = jmax (trigger, 1.0f);
    triggerGate = trigger > (triggerGate ? 0.025f : 0.05f);

    int wantDegree = -1;
    if (degMask != 0 && (triggerGate || ! r2Volume))
    {
        if (lastDegree < 0 || ! (degMask & (1u << lastDegree))) { lastDegree = 0; while (! (degMask & (1u << lastDegree))) ++lastDegree; }
        wantDegree = lastDegree;
    }
    else if (triggerGate) wantDegree = latch.load() && activeDegree >= 0 ? activeDegree : (int) pf ("baseDegree");
    else if (latch.load()) wantDegree = activeDegree;

    // chord colour from right stick (clockwise sector from north)
    int zone = 0;
    if (pf ("colourStick") > 0.5f && std::sqrt (rx * rx + ry * ry) > 0.5f)
    {
        float ang = std::atan2 (rx, -ry);
        if (ang < 0) ang += MathConstants<float>::twoPi;
        zone = 1 + ((int) std::floor (ang / (MathConstants<float>::twoPi / 8.0f) + 0.5f)) % 8;
    }
    auto quality = ds::qualityForZone (zone, bankJazz.load());
    if (force7) quality = ds::Seventh;
    if (forceSus) quality = ds::Sus4;

    const bool arp = arpOn.load();
    int chordKey = wantDegree + 1;
    for (int v : { (int) quality, octShift + 2, (int) pf ("key"), (int) pf ("scale"), arp ? 1 : 0, (int) pf ("octave") + 2,
                   pf ("bass") > 0.02f ? 1 : 0, (int) pf ("inversion") })
        chordKey = chordKey * 19 + v;
    if (chordKey != lastChordKey)
    {
        if (lastArp != arp) engine.releaseTag (arp ? ds::TagChord : ds::TagArp);
        lastChordKey = chordKey; lastArp = arp;
        activeDegree = wantDegree;
        retriggerChord (wantDegree, quality, octShift);
        if (wantDegree < 0) engine.releaseTag (ds::TagArp);
        uiZone = zone;
        arpCounter = 0.0; // first arp step immediately
    }

    // ---- melody from left stick
    {
        const float mag = pf ("leadStick") > 0.5f ? std::sqrt (lx * lx + ly * ly) : 0.0f;
        const bool wasHeld = leadHeld;
        if (mag > (wasHeld ? 0.35f : 0.5f))
        {
            float ang = std::atan2 (lx, -ly);
            if (ang < 0) ang += MathConstants<float>::twoPi;
            const int sector = ((int) std::floor (ang / (MathConstants<float>::twoPi / 8.0f) + 0.5f)) % 8;
            const int note = 48 + (int) pf ("key") + 12 * ((int) pf ("leadOct") + octShift) + ds::degreeSemis ((int) pf ("scale"), sector);
            if (! wasHeld || note != leadNote) { engine.noteOn (note, 0.9f, ds::TagLead); leadNote = note; }
            leadHeld = true;
            uiLeadDeg = sector;
        }
        else if (wasHeld)
        {
            engine.releaseTag (ds::TagLead);
            leadHeld = false; leadNote = -1; uiLeadDeg = -1;
        }
    }

    // ---- LFO (block rate source)
    const int lfoShape = (int) pf ("lfoShape");
    auto lfoValue = [&]
    {
        const float x = (float) lfoPhase;
        switch (lfoShape)
        {
            case 1: return 1.0f - 4.0f * std::abs (x - 0.5f);
            case 2: return x < 0.5f ? 1.0f : -1.0f;
            case 3: return lfoHold;
            default: return std::sin (x * MathConstants<float>::twoPi);
        }
    };

    // ---- modulation matrix
    float mod[ds::kNumDests] {};
    for (int i = 0; i < ds::kNumSlots; ++i)
    {
        const int src = (int) modSrc[i]->load();
        const int dst = (int) modDst[i]->load();
        if (src == 0 || dst == 0) continue;
        const float value = src == ds::kNumSources - 1 ? lfoValue() : ds::sourceValue (st, src);
        mod[dst] += value * modAmt[i]->load();
    }

    ds::EngineParams ep;
    ep.waveA = (int) pf ("wave"); ep.waveB = (int) pf ("waveB"); ep.leadWave = (int) pf ("leadWave");
    ep.unison = (int) pf ("unison");
    ep.bSemis = 12 * (int) pf ("bOct") + (int) pf ("bSemi");
    ep.filterType = (int) pf ("filterType");
    ep.detune = pf ("detune") + mod[ds::DDetune] * 30.0f;
    ep.spread = pf ("spread");
    ep.pw = jlimit (0.05f, 0.5f, pf ("pw") + mod[ds::DPulseWidth] * 0.4f);
    ep.bLevel = bFull ? 1.0f : jlimit (0.0f, 1.0f, pf ("bLevel") + mod[ds::DBLevel]);
    ep.sub = pf ("sub");
    ep.noise = jlimit (0.0f, 1.0f, pf ("noise") + mod[ds::DNoise]);
    ep.attack = pf ("attack"); ep.decay = pf ("decay"); ep.sustain = pf ("sustain"); ep.release = pf ("release");
    ep.glide = pf ("glide");
    ep.resonance = pf ("res") + mod[ds::DReso] * 5.0f;
    ep.drive = jlimit (0.0f, 1.0f, pf ("drive") + mod[ds::DDrive] + (driveBoost ? 0.5f : 0.0f));
    engine.setParams (ep);

    // ---- expression: follows R2; when R2 is released the envelope release does the fade
    float exprTarget = 1.0f;
    if (r2Volume)
    {
        if (triggerGate) exprTarget = std::pow (jlimit (0.0f, 1.0f, trigger), pf ("r2Curve"));
        else exprTarget = exprSmoothed;
    }

    const float cutBase = pf ("cutoff");
    const float volume = pf ("volume") * jlimit (0.0f, 2.0f, 1.0f + mod[ds::DVolume]);
    const float pitchTarget = mod[ds::DPitch] * pf ("bendRange") * 100.0f; // cents
    const float vibDepth = pf ("lfoPitch") + jmax (0.0f, mod[ds::DVibrato]) * 60.0f;
    const float lfoCut = pf ("lfoCut");
    const float lfoRate = jlimit (0.02f, 40.0f, pf ("lfoRate") * std::pow (2.0f, mod[ds::DLfoRate] * 2.0f));
    const float fenvAmt = pf ("fenvAmt"), fenvDecay = pf ("fenvDecay");

    // ---- render in 32-sample control chunks, MIDI sample-accurate
    int pos = 0;
    auto it = midi.begin();
    constexpr int chunk = 32;
    const double arpBeats[4] = { 1.0, 0.5, 0.25, 1.0 / 3.0 };
    const double stepSamples = 60.0 / bpm * arpBeats[(int) pf ("arpRate")] * sr;

    while (pos < numSamples)
    {
        const int n = jmin (chunk, numSamples - pos);
        while (it != midi.end() && (*it).samplePosition < pos + n)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity(), ds::TagMidi);
            else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber(), ds::TagMidi);
            else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
            ++it;
        }

        if (arp)
        {
            arpCounter -= n;
            if (arpCounter <= 0.0) { arpStep(); arpCounter += stepSamples; }
        }

        const float e0 = exprSmoothed;
        exprSmoothed += (exprTarget - exprSmoothed) * (1.0f - std::exp (-(float) n / (float) (0.008 * sr)));
        lfoPhase += (double) n * lfoRate / sr;
        if (lfoPhase >= 1.0) { lfoPhase -= std::floor (lfoPhase); lfoHold = rnd.nextFloat() * 2.0f - 1.0f; }
        const float lfo = lfoValue();
        pitchSm += (pitchTarget - pitchSm) * (1.0f - std::exp (-(float) n / (float) (0.02 * sr)));
        filterEnv *= std::exp (-(float) n * 4.0f / (float) (fenvDecay * sr));
        const float octaves = mod[ds::DCutoff] * 3.0f + lfo * lfoCut * 2.0f + filterEnv * fenvAmt * 4.0f;

        engine.render (L + pos, R + pos, n, e0, exprSmoothed, pitchSm + lfo * vibDepth, cutBase * std::pow (2.0f, octaves));
        pos += n;
    }
    uiExpr = activeDegree >= 0 ? exprSmoothed : 0.0f;

    // ---- chorus
    const float chMix = jlimit (0.0f, 1.0f, pf ("chorus") + mod[ds::DChorus]);
    chorus.setMix (chMix * 0.6f);
    {
        dsp::AudioBlock<float> block (buffer);
        for (size_t done = 0; done < (size_t) numSamples;)
        {
            const size_t len = jmin ((size_t) 8192, (size_t) numSamples - done);
            auto part = block.getSubBlock (done, len);
            chorus.process (dsp::ProcessContextReplacing<float> (part));
            done += len;
        }
    }

    // ---- ping-pong delay + reverb
    const float dMix = jlimit (0.0f, 1.0f, pf ("delay") + mod[ds::DDelay]);
    {
        const double divBeats[5] = { 1.0, 0.5, 0.75, 0.25, 2.0 / 3.0 };
        const int len = (int) delayL.size();
        const int dTime = jlimit (64, len - 1, (int) (60.0 / bpm * divBeats[(int) pf ("delayDiv")] * sr));
        const float fb = pf ("delayFb");
        for (int i = 0; i < numSamples; ++i)
        {
            const int rp = (delayPos - dTime + len) % len;
            const float dl = delayL[(size_t) rp], dr = delayR[(size_t) rp];
            delayL[(size_t) delayPos] = L[i] + dr * fb;
            delayR[(size_t) delayPos] = R[i] + dl * fb;
            L[i] += dl * dMix * 0.8f; R[i] += dr * dMix * 0.8f;
            delayPos = (delayPos + 1) % len;
        }
    }
    const float rMix = jlimit (0.0f, 1.0f, pf ("reverb") + mod[ds::DReverb]);
    {
        Reverb::Parameters rp;
        rp.roomSize = pf ("revSize"); rp.damping = 0.45f; rp.wetLevel = rMix * 0.45f; rp.dryLevel = 0.5f - rMix * 0.12f; rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, numSamples);
    }
    const float pan = jlimit (-1.0f, 1.0f, mod[ds::DPan]);
    const float gl = volume * 1.4f * jmin (1.0f, 1.0f - pan), gr = volume * 1.4f * jmin (1.0f, 1.0f + pan);
    for (int i = 0; i < numSamples; ++i)
    {
        L[i] = std::tanh (L[i] * gl);
        R[i] = std::tanh (R[i] * gr);
    }

    // ---- controller LED: colour follows the timbre, brightness pulses on the beat / chord changes
    {
        beatPhase += (double) numSamples / (60.0 / bpm * sr);
        beatPhase -= std::floor (beatPhase);
        ledFlash *= std::exp (-(float) numSamples / (float) (0.18 * sr));
        const float cut = jlimit (60.0f, 18000.0f, cutBase * std::pow (2.0f, mod[ds::DCutoff] * 3.0f));
        const float cutN = std::log (cut / 60.0f) / std::log (300.0f);
        float hue = jmap (cutN, 0.70f, 0.02f) + (float) ep.waveA * 0.035f + (activeDegree >= 0 ? (float) activeDegree * 0.02f : 0.0f)
                  + pitchSm / 4800.0f;
        hue -= std::floor (hue);
        const float pulse = std::exp (-(float) beatPhase * 3.5f);
        const bool playing = (activeDegree >= 0) || leadHeld;
        float bri = playing ? 0.22f + 0.50f * pulse + 0.35f * ledFlash : 0.08f + 0.12f * pulse;
        bri = jlimit (0.0f, 1.0f, bri * (0.45f + 0.55f * jmax (exprSmoothed, playing ? 0.35f : 0.0f)));
        const auto c = Colour::fromHSV (hue, 0.92f, bri, 1.0f);
        st.ledEnabled = pf ("ledOn") > 0.5f;
        st.ledRgb = ((uint32_t) c.getRed() << 16) | ((uint32_t) c.getGreen() << 8) | (uint32_t) c.getBlue();
    }

    prevButtons = btn;
}

int DualSenseProcessor::getNumPrograms() { return (int) presets().size(); }
const String DualSenseProcessor::getProgramName (int i) { return (i >= 0 && i < getNumPrograms()) ? presets()[(size_t) i].name : ""; }
void DualSenseProcessor::setCurrentProgram (int i) { if (i >= 0 && i < getNumPrograms() && i != currentProgram) applyPreset (i); }

void DualSenseProcessor::applyPreset (int i)
{
    currentProgram = i;
    for (auto* id : kSoundIds)
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

void DualSenseProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("bankJazz", bankJazz.load(), nullptr);
    state.setProperty ("arpOn", arpOn.load(), nullptr);
    state.setProperty ("latch", latch.load(), nullptr);
    state.setProperty ("pad", hub->getPreferred(), nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void DualSenseProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = ValueTree::fromXml (*xml);
            bankJazz = (bool) vt.getProperty ("bankJazz", false);
            arpOn = (bool) vt.getProperty ("arpOn", false);
            latch = (bool) vt.getProperty ("latch", false);
            currentProgram = (int) vt.getProperty ("program", 0);
            const String pad = vt.getProperty ("pad", "").toString();
            if (pad != hub->getPreferred()) hub->selectDevice (pad);
            apvts.replaceState (vt);
            lastChordKey = -1;
        }
}

AudioProcessorEditor* DualSenseProcessor::createEditor() { return new DualSenseEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DualSenseProcessor(); }
