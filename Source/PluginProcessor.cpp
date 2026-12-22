#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
using Btn = ds::Btn;
// degree 0..7 -> button
constexpr uint32_t kDegreeButtons[8] = { Btn::DLeft, Btn::DUp, Btn::DRight, Btn::DDown,
                                         Btn::Square, Btn::Triangle, Btn::Circle, Btn::Cross };

struct Preset { const char* name; int wave; int uni; float det, cutoff, res, att, rel, sub, bass, rev, del; };
const Preset kPresets[] = {
    { "Warm Pad",       2, 3, 0.0f,  2600.0f, 0.9f, 0.35f, 1.4f, 0.20f, 0.45f, 0.40f, 0.18f },
    { "Bright Stack",   2, 5, 4.0f,  9000.0f, 1.2f, 0.01f, 0.5f, 0.00f, 0.35f, 0.22f, 0.12f },
    { "Glass Organ",    5, 2, 0.0f,  7000.0f, 0.8f, 0.01f, 0.25f, 0.10f, 0.40f, 0.25f, 0.00f },
    { "Mellow Keys",    1, 3, 0.0f,  3800.0f, 0.8f, 0.005f, 0.7f, 0.10f, 0.40f, 0.30f, 0.15f },
    { "Hollow Square",  3, 3, 0.0f,  3200.0f, 1.8f, 0.02f, 0.6f, 0.00f, 0.30f, 0.28f, 0.20f },
    { "Pure Sine",      0, 1, 0.0f, 12000.0f, 0.7f, 0.01f, 0.9f, 0.00f, 0.50f, 0.35f, 0.10f },
    { "Dream Pulse",    4, 4, 6.0f,  4200.0f, 1.4f, 0.08f, 1.8f, 0.15f, 0.40f, 0.50f, 0.30f }
};
constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

StringArray names (const char* const* arr, int n) { StringArray s; for (int i = 0; i < n; ++i) s.add (arr[i]); return s; }
} // namespace

AudioProcessorValueTreeState::ParameterLayout DualSenseProcessor::createLayout()
{
    using P = AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto id = [] (const char* s) { return ParameterID { s, 1 }; };

    p.push_back (std::make_unique<AudioParameterChoice> (id ("key"), "Key", names (ds::noteNames, 12), 0));
    p.push_back (std::make_unique<AudioParameterChoice> (id ("scale"), "Scale", names (ds::scaleNames, ds::kNumScales), 0));
    p.push_back (std::make_unique<AudioParameterChoice> (id ("wave"), "Chord wave", names (ds::waveNames, ds::kNumWaves), 2));
    p.push_back (std::make_unique<AudioParameterChoice> (id ("leadWave"), "Lead wave", names (ds::waveNames, ds::kNumWaves), 1));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("volume"), "Volume", NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("detune"), "Detune", NormalisableRange<float> (0.0f, 50.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("ct")));
    p.push_back (std::make_unique<AudioParameterInt> (id ("unison"), "Unison", 1, 5, 3));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("cutoff"), "Cutoff", NormalisableRange<float> (60.0f, 18000.0f, 1.0f, 0.3f), 6000.0f, AudioParameterFloatAttributes().withLabel ("Hz")));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("res"), "Resonance", NormalisableRange<float> (0.5f, 8.0f, 0.01f, 0.5f), 0.9f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("attack"), "Attack", NormalisableRange<float> (0.002f, 2.0f, 0.001f, 0.4f), 0.02f, AudioParameterFloatAttributes().withLabel ("s")));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("release"), "Release", NormalisableRange<float> (0.02f, 4.0f, 0.001f, 0.4f), 0.5f, AudioParameterFloatAttributes().withLabel ("s")));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("sub"), "Sub", NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("bass"), "Bass", NormalisableRange<float> (0.0f, 1.0f), 0.4f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("reverb"), "Reverb", NormalisableRange<float> (0.0f, 1.0f), 0.25f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("delay"), "Delay", NormalisableRange<float> (0.0f, 1.0f), 0.12f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("glide"), "Glide", NormalisableRange<float> (0.0f, 0.5f, 0.001f, 0.5f), 0.06f, AudioParameterFloatAttributes().withLabel ("s")));
    p.push_back (std::make_unique<AudioParameterInt> (id ("octave"), "Octave", -2, 2, 0));
    p.push_back (std::make_unique<AudioParameterInt> (id ("leadOct"), "Lead octave", 0, 3, 1));
    p.push_back (std::make_unique<AudioParameterBool> (id ("r2expr"), "R2 volume", true));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("tiltCut"), "Tilt > Filter", NormalisableRange<float> (0.0f, 1.0f), 0.6f));
    p.push_back (std::make_unique<AudioParameterFloat> (id ("tiltVib"), "Tilt > Vibrato", NormalisableRange<float> (0.0f, 1.0f), 0.3f));
    p.push_back (std::make_unique<AudioParameterChoice> (id ("tiltMode"), "Tilt mode", StringArray { "Filter + Vibrato", "Pitch Slide", "Off" }, 0));
    p.push_back (std::make_unique<AudioParameterInt> (id ("bendRange"), "Slide range", 1, 12, 2, AudioParameterIntAttributes().withLabel ("st")));
    p.push_back (std::make_unique<AudioParameterBool> (id ("ledOn"), "Controller LED", true));
    p.push_back (std::make_unique<AudioParameterChoice> (id ("arpRate"), "Arp rate", StringArray { "1/4", "1/8", "1/16", "1/8T" }, 2));
    p.push_back (std::make_unique<AudioParameterChoice> (id ("arpPattern"), "Arp pattern", StringArray { "Up", "Down", "Up/Down", "Random" }, 0));
    p.push_back (std::make_unique<AudioParameterInt> (id ("arpRange"), "Arp range", 1, 3, 1));
    return { p.begin(), p.end() };
}

DualSenseProcessor::DualSenseProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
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
    delayL.assign ((size_t) (sampleRate * 3.0), 0.0f);
    delayR.assign ((size_t) (sampleRate * 3.0), 0.0f);
    delayPos = 0;
    lastChordKey = -1;
    activeDegree = -1;
    chordCount = 0;
    exprSmoothed = 0.0f;
}

void DualSenseProcessor::retriggerChord (int degree, int zone, int octaveShift)
{
    engine.releaseTag (ds::TagChord);
    chordCount = 0;
    uiNotes = 0;
    if (degree < 0) { uiDegree = -1; return; }

    const int scale = (int) pf ("scale");
    const int keyRoot = 48 + (int) pf ("key") + 12 * ((int) pf ("octave") + octaveShift);
    const auto q = ds::qualityForZone (zone, bankJazz.load());
    const auto c = ds::buildChord (scale, degree, q, keyRoot);

    const float bass = pf ("bass");
    if (bass > 0.02f)
    {
        chordNotes[chordCount] = c.notes[0] - 12;
        chordGains[chordCount++] = bass;
    }
    for (int i = 0; i < c.count && chordCount < 10; ++i)
    {
        chordNotes[chordCount] = c.notes[i];
        chordGains[chordCount++] = 1.0f;
    }

    uint64_t mask = 0;
    for (int i = 0; i < chordCount; ++i)
    {
        if (! arpOn.load()) engine.noteOn (chordNotes[i], chordGains[i], ds::TagChord);
        const int b = chordNotes[i] - 36;
        if (b >= 0 && b < 64) mask |= (uint64_t) 1 << b;
    }
    uiNotes = mask;
    uiDegree = degree;
    uiRootPc = c.rootPc;
    uiRelMask = c.relMask;
    arpIndex = 0; arpDir = 1;
    ledFlash = 1.0f;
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

    // ---- engine parameters
    ds::EngineParams ep;
    ep.wave = (int) pf ("wave"); ep.leadWave = (int) pf ("leadWave"); ep.unison = (int) pf ("unison");
    ep.detune = pf ("detune"); ep.cutoff = pf ("cutoff"); ep.resonance = pf ("res");
    ep.attack = pf ("attack"); ep.release = pf ("release"); ep.sub = pf ("sub") * 0.7f; ep.glide = pf ("glide");
    engine.setParams (ep);

    // ---- controller snapshot
    auto& st = hub->state;
    const uint32_t btn = st.buttons.load() | st.virtualButtons.load();
    const float lt = st.lt.load(), rt = st.rt.load();
    float lx = st.lx.load(), ly = st.ly.load(), rx = st.rx.load(), ry = st.ry.load();
    if (std::abs (st.vrx.load()) + std::abs (st.vry.load()) > 0.1f) { rx = st.vrx.load(); ry = st.vry.load(); }
    const float tiltRoll = st.tiltRoll.load(), tiltPitch = st.tiltPitch.load();
    const uint32_t pressed = btn & ~prevButtons;

    if (pressed & ds::Options)  bankJazz = ! bankJazz.load();
    if (pressed & ds::Touchpad) arpOn = ! arpOn.load();
    if (pressed & ds::L3)       latch = ! latch.load();
    if (pressed & ds::Create)   hub->requestRecentre();

    // chord degree: most recent pressed degree button wins
    uint32_t degMask = 0;
    for (int d = 0; d < 8; ++d) if (btn & kDegreeButtons[d]) degMask |= 1u << d;
    for (int d = 0; d < 8; ++d) if (pressed & kDegreeButtons[d]) lastDegree = d;
    int wantDegree = -1;
    if (degMask != 0)
    {
        if (lastDegree < 0 || ! (degMask & (1u << lastDegree))) { lastDegree = 0; while (! (degMask & (1u << lastDegree))) ++lastDegree; }
        wantDegree = lastDegree;
    }
    else if (latch.load()) wantDegree = activeDegree;

    // chord colour from right stick (clockwise sector from north)
    int zone = 0;
    if (std::sqrt (rx * rx + ry * ry) > 0.5f)
    {
        float ang = std::atan2 (rx, -ry);
        if (ang < 0) ang += MathConstants<float>::twoPi;
        zone = 1 + ((int) std::floor (ang / (MathConstants<float>::twoPi / 8.0f) + 0.5f)) % 8;
    }
    int octShift = 0;
    if ((btn & ds::L1) && ! (btn & ds::R1)) octShift = -1;
    if ((btn & ds::R1) && ! (btn & ds::L1)) octShift = 1;

    const bool arp = arpOn.load();
    const int chordKey = (wantDegree + 1) | (zone << 4) | ((bankJazz.load() ? 1 : 0) << 8) | ((octShift + 2) << 9)
                       | (((int) pf ("key")) << 12) | (((int) pf ("scale")) << 16) | ((arp ? 1 : 0) << 20)
                       | (((int) pf ("octave") + 2) << 21) | ((pf ("bass") > 0.02f ? 1 : 0) << 24);
    if (chordKey != lastChordKey)
    {
        if (lastArp != arp) engine.releaseTag (arp ? ds::TagChord : ds::TagArp);
        lastChordKey = chordKey; lastArp = arp;
        activeDegree = wantDegree; activeZone = zone; activeOct = octShift;
        retriggerChord (wantDegree, zone, octShift);
        uiZone = zone;
        arpCounter = 0.0; // first arp step immediately
    }

    // lead voice from left stick
    {
        const float mag = std::sqrt (lx * lx + ly * ly);
        const bool wasHeld = leadHeld;
        if (mag > (wasHeld ? 0.35f : 0.5f))
        {
            float ang = std::atan2 (lx, -ly);
            if (ang < 0) ang += MathConstants<float>::twoPi;
            const int sector = ((int) std::floor (ang / (MathConstants<float>::twoPi / 8.0f) + 0.5f)) % 8;
            const int note = 48 + (int) pf ("key") + 12 * (int) pf ("leadOct") + ds::degreeSemis ((int) pf ("scale"), sector);
            if (! wasHeld || note != leadNote)
            {
                engine.noteOn (note, 0.9f, ds::TagLead);
                leadNote = note;
            }
            leadHeld = true;
            uiLeadDeg = sector;
        }
        else if (wasHeld)
        {
            engine.releaseTag (ds::TagLead);
            leadHeld = false; leadNote = -1; uiLeadDeg = -1;
        }
    }

    // expression (R2) and tilt
    const bool r2 = pf ("r2expr") > 0.5f;
    const float exprTarget = r2 ? std::pow (jlimit (0.0f, 1.0f, rt), 1.6f) : 1.0f;
    const float exprStart = exprSmoothed;
    const float cutBase = pf ("cutoff");
    const float tiltCut = pf ("tiltCut"), tiltVib = pf ("tiltVib");
    const bool tiltActive = st.connected.load();
    const int tiltMode = (int) pf ("tiltMode"); // 0 filter+vibrato, 1 pitch slide (roll) + filter (pitch), 2 off
    const float cutAxis = tiltMode == 1 ? tiltPitch : tiltRoll;
    const float cutMod = (tiltActive && tiltMode != 2) ? std::pow (2.0f, cutAxis * tiltCut * 3.0f) : 1.0f;
    const float vibDepth = (tiltActive && tiltMode == 0) ? jmax (0.0f, tiltPitch) * tiltVib * 45.0f : 0.0f; // cents
    float bendTarget = 0.0f;
    if (tiltActive && tiltMode == 1)
    {
        const float a = std::abs (tiltRoll);
        const float dz = a < 0.08f ? 0.0f : (a - 0.08f) / 0.92f;
        bendTarget = (tiltRoll < 0 ? -dz : dz) * (float) (int) pf ("bendRange") * 100.0f; // cents
    }
    const float lVolume = pf ("volume");

    // ---- render in 32-sample control chunks, MIDI sample-accurate
    int pos = 0;
    auto it = midi.begin();
    constexpr int chunk = 32;
    const int arpDivIdx = (int) pf ("arpRate");
    const double arpBeats[4] = { 1.0, 0.5, 0.25, 1.0 / 3.0 };
    const double stepSamples = 60.0 / bpm * arpBeats[arpDivIdx] * sr;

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
        exprSmoothed += (exprTarget - exprSmoothed) * (1.0f - std::exp (-(float) n / (float) (0.006 * sr)));
        vibPhase += (float) n * 5.6f / (float) sr; vibPhase -= std::floor (vibPhase);
        const float vib = std::sin (vibPhase * MathConstants<float>::twoPi) * vibDepth;

        bendSm += (bendTarget - bendSm) * (1.0f - std::exp (-(float) n / (float) (0.025 * sr)));
        engine.render (L + pos, R + pos, n, e0, exprSmoothed, vib + bendSm, cutBase * cutMod);
        pos += n;
    }
    (void) exprStart;
    uiExpr = exprSmoothed;

    // ---- delay (dotted 8th) + reverb
    const float dMix = pf ("delay");
    if (dMix > 0.001f)
    {
        const int len = (int) delayL.size();
        const int dTime = jlimit (64, len - 1, (int) (60.0 / bpm * 0.75 * sr));
        for (int i = 0; i < numSamples; ++i)
        {
            const int rp = (delayPos - dTime + len) % len;
            const float dl = delayL[(size_t) rp], dr = delayR[(size_t) rp];
            delayL[(size_t) delayPos] = L[i] + dr * 0.42f; // ping-pong
            delayR[(size_t) delayPos] = R[i] + dl * 0.42f;
            L[i] += dl * dMix * 0.8f; R[i] += dr * dMix * 0.8f;
            delayPos = (delayPos + 1) % len;
        }
    }
    const float rMix = pf ("reverb");
    if (rMix > 0.001f)
    {
        Reverb::Parameters rp;
        rp.roomSize = 0.78f; rp.damping = 0.45f; rp.wetLevel = rMix * 0.45f; rp.dryLevel = 1.0f - rMix * 0.25f; rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, numSamples);
    }
    for (int i = 0; i < numSamples; ++i)
    {
        L[i] = std::tanh (L[i] * lVolume * 1.4f);
        R[i] = std::tanh (R[i] * lVolume * 1.4f);
    }

    // ---- controller LED: colour follows the timbre, brightness pulses on the beat / chord changes
    {
        beatPhase += (double) numSamples / (60.0 / bpm * sr);
        beatPhase -= std::floor (beatPhase);
        ledFlash *= std::exp (-(float) numSamples / (float) (0.18 * sr));
        const float cutN = jlimit (0.0f, 1.0f, std::log (cutBase / 60.0f) / std::log (18000.0f / 60.0f));
        float hue = jmap (cutN, 0.70f, 0.02f) + (float) ep.wave * 0.035f + (activeDegree >= 0 ? (float) activeDegree * 0.02f : 0.0f);
        hue -= std::floor (hue);
        const float pulse = std::exp (-(float) beatPhase * 3.5f);
        const bool playing = (activeDegree >= 0) || leadHeld;
        float bri = playing ? 0.22f + 0.50f * pulse + 0.35f * ledFlash : 0.08f + 0.12f * pulse;
        bri = jlimit (0.0f, 1.0f, bri * (0.45f + 0.55f * jmax (exprSmoothed, playing ? 0.35f : 0.0f)));
        const auto c = Colour::fromHSV (hue, 0.92f, bri, 1.0f);
        hub->state.ledEnabled = pf ("ledOn") > 0.5f;
        hub->state.ledRgb = ((uint32_t) c.getRed() << 16) | ((uint32_t) c.getGreen() << 8) | (uint32_t) c.getBlue();
    }

    prevButtons = btn;
}

int DualSenseProcessor::getNumPrograms() { return kNumPresets; }
const String DualSenseProcessor::getProgramName (int i) { return (i >= 0 && i < kNumPresets) ? kPresets[i].name : ""; }
void DualSenseProcessor::setCurrentProgram (int i) { if (i >= 0 && i < kNumPresets) { currentProgram = i; applyPreset (i); } }

void DualSenseProcessor::applyPreset (int i)
{
    const auto& p = kPresets[i];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("wave", (float) p.wave); set ("unison", (float) p.uni); set ("detune", p.det);
    set ("cutoff", p.cutoff); set ("res", p.res); set ("attack", p.att); set ("release", p.rel);
    set ("sub", p.sub); set ("bass", p.bass); set ("reverb", p.rev); set ("delay", p.del);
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
