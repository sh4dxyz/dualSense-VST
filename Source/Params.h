#pragma once

namespace ds
{
inline constexpr int kNumSlots = 8;

enum Dest { DNone = 0, DPitch, DCutoff, DReso, DVolume, DBLevel, DDetune, DVibrato, DLfoRate, DDrive,
            DNoise, DReverb, DDelay, DChorus, DPulseWidth, DPan, kNumDests };
inline const char* const destNames[kNumDests] = { "-", "Pitch", "Filter cutoff", "Resonance", "Volume", "Osc B level",
    "Detune", "Vibrato", "LFO rate", "Drive", "Noise", "Reverb", "Delay", "Chorus", "Pulse width", "Pan" };

enum Action { ANone = 0, AOctDown, AOctUp, AForce7, AForceSus4, ADriveBoost, AOscBFull,
              AArp, ALatch, AJazz, ARecentre, ANextWave, kNumActions };
inline const char* const actionNames[kNumActions] = { "-", "Octave down (hold)", "Octave up (hold)", "7th chord (hold)",
    "Sus4 chord (hold)", "Drive boost (hold)", "Osc B full (hold)", "Arp on/off", "Latch on/off", "Jazz bank on/off",
    "Recentre tilt", "Next waveform" };

inline constexpr int kNumAssignable = 7;
inline const char* const assignableIds[kNumAssignable] = { "btnL1", "btnR1", "btnL3", "btnR3", "btnCreate", "btnOptions", "btnTouch" };
inline const char* const assignableNames[kNumAssignable] = { "L1", "R1", "L3 (left stick click)", "R3 (right stick click)", "Create", "Options", "Touchpad click" };
inline constexpr int assignableDefaults[kNumAssignable] = { AOctDown, AOctUp, ALatch, ANextWave, ARecentre, AJazz, AArp };
} // namespace ds
