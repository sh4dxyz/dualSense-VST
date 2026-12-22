#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

namespace ds
{
inline constexpr int kNumWaves = 8;
inline const char* const waveNames[kNumWaves] = { "Sine", "Triangle", "Saw", "Square", "Pulse", "Organ", "FM Keys", "FM Bell" };
// Base detune (cents) added automatically for each waveform so it sounds wide out of the box.
inline constexpr float kWaveDefaultDetune[kNumWaves] = { 0.0f, 4.0f, 9.0f, 6.0f, 7.0f, 3.0f, 4.0f, 3.0f };

enum VoiceTag { TagChord = 0, TagLead = 1, TagMidi = 2, TagArp = 3 };

struct EngineParams
{
    int waveA = 2, waveB = 3, leadWave = 1, unison = 3, bSemis = 12, filterType = 0;
    float detune = 0, spread = 0.7f, pw = 0.25f, bLevel = 0, sub = 0, noise = 0;
    float attack = 0.02f, decay = 0.3f, sustain = 0.9f, release = 0.4f, glide = 0.06f;
    float resonance = 0.8f, drive = 0;
};

class Engine
{
public:
    static constexpr int kVoices = 28;
    static constexpr int kMaxUni = 7;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, 512, 2 };
        filter.prepare (spec);
        filter.reset();
        for (auto& v : voices) v.active = false;
    }

    void setParams (const EngineParams& p) { params = p; }

    void noteOn (int note, float gain, VoiceTag tag, int delaySamples = 0)
    {
        Voice* v = nullptr;
        if (tag == TagLead)
        {
            for (auto& c : voices) if (c.active && c.gate && c.tag == TagLead) { v = &c; break; }
            if (v != nullptr) { v->note = note; v->targetFreq = midiToHz (note); v->gain = gain; return; }
        }
        for (auto& c : voices) if (! c.active) { v = &c; break; }
        if (v == nullptr) // steal: quietest releasing voice, else oldest
        {
            float best = 2.0f;
            for (auto& c : voices) if (c.stage == 3 && c.env < best) { best = c.env; v = &c; }
            if (v == nullptr) { uint32_t oldest = 0xffffffffu; for (auto& c : voices) if (c.age < oldest) { oldest = c.age; v = &c; } }
        }
        v->active = true; v->gate = true; v->stage = 0; v->env = 0; v->tag = tag; v->note = note; v->gain = gain;
        v->delay = delaySamples;
        v->freq = v->targetFreq = midiToHz (note);
        v->age = ++ageCounter;
        for (int i = 0; i < kMaxUni; ++i) v->ph[i] = (double) ((i * 37 + note * 13) % 100) / 100.0;
        v->subPh = v->bPh = 0.0;
    }

    void noteOff (int note, VoiceTag tag)
    {
        for (auto& v : voices) if (v.active && v.gate && v.tag == tag && v.note == note) release (v);
    }
    void releaseTag (VoiceTag tag) { for (auto& v : voices) if (v.active && v.gate && v.tag == tag) release (v); }
    void allNotesOff()             { for (auto& v : voices) if (v.active) release (v); }

    // renders n samples (small control chunk). expr0/expr1 = gain ramp applied to chord+arp voices.
    void render (float* L, float* R, int n, float expr0, float expr1, float pitchCents, float cutoffHz)
    {
        const float norm = 0.2f;
        const float attInc = 1.0f / (float) juce::jmax (8.0, (double) params.attack * sr);
        const float decCoef = std::exp (-4.6f / (float) juce::jmax (16.0, (double) params.decay * sr));
        const float relCoef = std::exp (-4.6f / (float) juce::jmax (16.0, (double) params.release * sr));
        const float glideCoef = params.glide <= 0.0005f ? 1.0f : 1.0f - std::exp (-(float) n / (float) (params.glide * sr));
        const double bend = std::pow (2.0, (double) pitchCents / 1200.0);

        for (auto& v : voices)
        {
            if (! v.active) continue;
            if (v.gate && v.tag == TagLead) v.freq += (v.targetFreq - v.freq) * glideCoef;

            const bool lead = v.tag == TagLead;
            const int wave = lead ? params.leadWave : params.waveA;
            const int nUni = lead ? 2 : juce::jlimit (1, kMaxUni, params.unison);
            const float det = juce::jmax (0.0f, kWaveDefaultDetune[wave] + params.detune);
            double inc[kMaxUni]; float gl[kMaxUni], gr[kMaxUni];
            for (int i = 0; i < nUni; ++i)
            {
                const float pos = nUni == 1 ? 0.0f : ((float) i / (float) (nUni - 1)) * 2.0f - 1.0f;
                inc[i] = juce::jmin (0.45, v.freq * bend * std::pow (2.0, (double) (pos * det) / 1200.0) / sr);
                const float pan = pos * params.spread;
                gl[i] = std::sqrt (0.5f * (1.0f - pan)); gr[i] = std::sqrt (0.5f * (1.0f + pan));
            }
            const float uniNorm = 1.0f / std::sqrt ((float) nUni);
            const bool useExpr = (v.tag == TagChord || v.tag == TagArp);
            const double baseInc = v.freq * bend / sr;
            const double subInc = baseInc * 0.5;
            const double bInc = juce::jmin (0.45, baseInc * std::pow (2.0, params.bSemis / 12.0));

            for (int s = 0; s < n; ++s)
            {
                if (v.delay > 0) { --v.delay; continue; } // strum

                float sl = 0, sr_ = 0;
                for (int i = 0; i < nUni; ++i)
                {
                    const float o = osc (wave, v.ph[i], inc[i], params.pw);
                    sl += o * gl[i]; sr_ += o * gr[i];
                    v.ph[i] += inc[i]; if (v.ph[i] >= 1.0) v.ph[i] -= 1.0;
                }
                sl *= uniNorm; sr_ *= uniNorm;

                float mono = 0;
                if (! lead && params.bLevel > 0.001f)
                {
                    mono += osc (params.waveB, v.bPh, bInc, params.pw) * params.bLevel * 0.7f;
                    v.bPh += bInc; if (v.bPh >= 1.0) v.bPh -= 1.0;
                }
                if (! lead && params.sub > 0.001f)
                {
                    mono += std::sin ((float) (v.subPh * juce::MathConstants<double>::twoPi)) * params.sub * 0.7f;
                    v.subPh += subInc; if (v.subPh >= 1.0) v.subPh -= 1.0;
                }
                if (params.noise > 0.001f) mono += (rnd.nextFloat() * 2.0f - 1.0f) * params.noise * 0.35f;

                if (v.stage == 0) { v.env += attInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } }
                else if (v.stage == 1) { v.env = params.sustain + (v.env - params.sustain) * decCoef; }
                else if (v.stage == 3) { v.env *= relCoef; if (v.env < 1.0e-4f) { v.active = false; break; } }

                float g = v.env * v.gain * norm;
                if (useExpr) g *= expr0 + (expr1 - expr0) * ((float) s / (float) n);
                L[s] += (sl + mono) * g; R[s] += (sr_ + mono) * g;
            }
        }

        using T = juce::dsp::StateVariableTPTFilterType;
        filter.setType (params.filterType == 1 ? T::bandpass : (params.filterType == 2 ? T::highpass : T::lowpass));
        filter.setCutoffFrequency (juce::jlimit (30.0f, (float) juce::jmin (19000.0, sr * 0.45), cutoffHz));
        filter.setResonance (juce::jlimit (0.5f, 9.0f, params.resonance));
        const float pre = 1.0f + params.drive * 12.0f;
        const float post = 1.0f / (1.0f + params.drive * 2.2f);
        for (int s = 0; s < n; ++s)
        {
            float l = L[s], r = R[s];
            if (params.drive > 0.001f) { l = std::tanh (l * pre) * post; r = std::tanh (r * pre) * post; }
            L[s] = filter.processSample (0, l);
            R[s] = filter.processSample (1, r);
        }
    }

    static double midiToHz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }

private:
    struct Voice
    {
        bool active = false, gate = false;
        int tag = 0, note = 0, stage = 0, delay = 0; // stage: 0 attack 1 decay/sustain 3 release
        float gain = 1.0f, env = 0.0f;
        double freq = 440.0, targetFreq = 440.0, subPh = 0.0, bPh = 0.0;
        double ph[kMaxUni] {};
        uint32_t age = 0;
    };

    static void release (Voice& v)
    {
        v.gate = false; v.stage = 3;
        if (v.delay > 0) v.active = false; // never started (strum)
    }

    static float blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }

    static float pulse (double p, double dt, double width)
    {
        double q = p + (1.0 - width); if (q >= 1.0) q -= 1.0;
        return (p < width ? 1.0f : -1.0f) + blep (p, dt) - blep (q, dt);
    }

    static float osc (int wave, double p, double dt, float pw)
    {
        constexpr double tau = juce::MathConstants<double>::twoPi;
        switch (wave)
        {
            case 0: return (float) std::sin (p * tau);
            case 1: return (float) (2.0 * std::abs (2.0 * p - 1.0) - 1.0);
            case 2: return (float) (2.0 * p - 1.0) - blep (p, dt);
            case 3: return pulse (p, dt, 0.5);
            case 4: return pulse (p, dt, juce::jlimit (0.05, 0.5, (double) pw));
            case 6: return (float) std::sin (p * tau + 1.3 * std::sin (p * tau));
            case 7: return (float) std::sin (p * tau + 2.2 * std::sin (p * tau * 3.0)) * 0.9f;
            default:
            {
                const float a = (float) std::sin (p * tau), b = (float) std::sin (2.0 * p * tau);
                const float c = (float) std::sin (3.0 * p * tau), d = (float) std::sin (4.0 * p * tau);
                return 0.62f * (a + 0.5f * b + 0.33f * c + 0.25f * d);
            }
        }
    }

    std::array<Voice, kVoices> voices;
    EngineParams params;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Random rnd;
    double sr = 44100.0;
    uint32_t ageCounter = 0;
};
} // namespace ds
