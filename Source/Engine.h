#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

namespace ds
{
inline constexpr int kNumWaves = 6;
inline const char* const waveNames[kNumWaves] = { "Sine", "Triangle", "Saw", "Square", "Pulse 25%", "Organ" };
// Detune "de base" (cents) added automatically for each waveform so it sounds wide out of the box.
inline constexpr float kWaveDefaultDetune[kNumWaves] = { 0.0f, 4.0f, 9.0f, 6.0f, 7.0f, 3.0f };

enum VoiceTag { TagChord = 0, TagLead = 1, TagMidi = 2, TagArp = 3 };

struct EngineParams
{
    int wave = 2, leadWave = 1, unison = 3;
    float detune = 0.0f;       // extra cents on top of the waveform default
    float cutoff = 8000.0f, resonance = 0.8f;
    float attack = 0.02f, release = 0.4f;
    float sub = 0.0f, glide = 0.06f;
};

class Engine
{
public:
    static constexpr int kVoices = 24;
    static constexpr int kMaxUni = 5;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, 512, 2 };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        filter.reset();
        allNotesOff();
        for (auto& v : voices) v.active = false;
    }

    void setParams (const EngineParams& p) { params = p; }

    void noteOn (int note, float gain, VoiceTag tag)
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
            for (auto& c : voices) if (c.stage == 2 && c.env < best) { best = c.env; v = &c; }
            if (v == nullptr) { uint32_t oldest = 0xffffffffu; for (auto& c : voices) if (c.age < oldest) { oldest = c.age; v = &c; } }
        }
        v->active = true; v->gate = true; v->stage = 0; v->env = 0; v->tag = tag; v->note = note; v->gain = gain;
        v->freq = v->targetFreq = midiToHz (note);
        v->age = ++ageCounter;
        for (int i = 0; i < kMaxUni; ++i) v->ph[i] = (double) ((i * 37 + note * 13) % 100) / 100.0;
        v->subPh = 0.0;
    }

    void noteOff (int note, VoiceTag tag)
    {
        for (auto& v : voices) if (v.active && v.gate && v.tag == tag && v.note == note) { v.gate = false; v.stage = 2; }
    }
    void releaseTag (VoiceTag tag)
    {
        for (auto& v : voices) if (v.active && v.gate && v.tag == tag) { v.gate = false; v.stage = 2; }
    }
    void allNotesOff() { for (auto& v : voices) if (v.active) { v.gate = false; v.stage = 2; } }

    // renders n samples (n small, e.g. 32). expr0/expr1 = gain ramp applied to chord+arp voices.
    void render (float* L, float* R, int n, float expr0, float expr1, float vibCents, float cutoffHz)
    {
        const float norm = 0.22f;
        const float attInc = 1.0f / (float) juce::jmax (8.0, (double) params.attack * sr);
        const float relCoef = std::exp (-4.6f / (float) juce::jmax (16.0, (double) params.release * sr));
        const float glideCoef = params.glide <= 0.0005f ? 1.0f : 1.0f - std::exp (-(float) n / (float) (params.glide * sr));

        for (auto& v : voices)
        {
            if (! v.active) continue;
            if (v.gate && v.tag == TagLead) v.freq += (v.targetFreq - v.freq) * glideCoef;

            const int wave = (v.tag == TagLead) ? params.leadWave : params.wave;
            const int nUni = (v.tag == TagLead) ? 2 : params.unison;
            const float det = kWaveDefaultDetune[wave] + params.detune;
            double inc[kMaxUni]; float gl[kMaxUni], gr[kMaxUni];
            for (int i = 0; i < nUni; ++i)
            {
                const float pos = nUni == 1 ? 0.0f : ((float) i / (float) (nUni - 1)) * 2.0f - 1.0f;
                const float cents = pos * det + vibCents;
                inc[i] = (v.freq * std::pow (2.0, (double) cents / 1200.0)) / sr;
                const float pan = pos * 0.7f;
                gl[i] = std::sqrt (0.5f * (1.0f - pan)); gr[i] = std::sqrt (0.5f * (1.0f + pan));
            }
            const float uniNorm = 1.0f / std::sqrt ((float) nUni);
            const bool useExpr = (v.tag == TagChord || v.tag == TagArp);
            const double subInc = inc[0] * 0.5;

            for (int s = 0; s < n; ++s)
            {
                float sl = 0, sr_ = 0;
                for (int i = 0; i < nUni; ++i)
                {
                    const float o = osc (wave, v.ph[i], inc[i]);
                    sl += o * gl[i]; sr_ += o * gr[i];
                    v.ph[i] += inc[i]; if (v.ph[i] >= 1.0) v.ph[i] -= 1.0;
                }
                sl *= uniNorm; sr_ *= uniNorm;
                if (params.sub > 0.001f && v.tag != TagLead)
                {
                    const float sb = std::sin ((float) (v.subPh * juce::MathConstants<double>::twoPi)) * params.sub;
                    sl += sb; sr_ += sb;
                    v.subPh += subInc; if (v.subPh >= 1.0) v.subPh -= 1.0;
                }
                if (v.stage == 0) { v.env += attInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } }
                else if (v.stage == 2) { v.env *= relCoef; if (v.env < 1.0e-4f) { v.active = false; break; } }

                float g = v.env * v.gain * norm;
                if (useExpr) g *= expr0 + (expr1 - expr0) * ((float) s / (float) n);
                L[s] += sl * g; R[s] += sr_ * g;
            }
        }

        filter.setCutoffFrequency (juce::jlimit (40.0f, 18000.0f, cutoffHz));
        filter.setResonance (juce::jlimit (0.5f, 9.0f, params.resonance));
        for (int s = 0; s < n; ++s)
        {
            L[s] = filter.processSample (0, L[s]);
            R[s] = filter.processSample (1, R[s]);
        }
    }

    static double midiToHz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }

private:
    struct Voice
    {
        bool active = false, gate = false;
        int tag = 0, note = 0, stage = 0; // 0 attack 1 sustain 2 release
        float gain = 1.0f, env = 0.0f;
        double freq = 440.0, targetFreq = 440.0, subPh = 0.0;
        double ph[kMaxUni] {};
        uint32_t age = 0;
    };

    static float blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }

    static float osc (int wave, double p, double dt)
    {
        constexpr double tau = juce::MathConstants<double>::twoPi;
        switch (wave)
        {
            case 0: return (float) std::sin (p * tau);
            case 1: return (float) (2.0 * std::abs (2.0 * p - 1.0) - 1.0);
            case 2: return (float) (2.0 * p - 1.0) - blep (p, dt);
            case 3: { double q = p + 0.5; if (q >= 1.0) q -= 1.0; return (p < 0.5 ? 1.0f : -1.0f) + blep (p, dt) - blep (q, dt); }
            case 4: { double q = p + 0.75; if (q >= 1.0) q -= 1.0; return (p < 0.25 ? 1.0f : -1.0f) + blep (p, dt) - blep (q, dt); }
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
    double sr = 44100.0;
    uint32_t ageCounter = 0;
};
} // namespace ds
