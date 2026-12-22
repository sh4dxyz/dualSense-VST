#pragma once
#include <juce_core/juce_core.h>
#include <cstdint>
#include <vector>
#include <utility>

namespace ds
{
inline constexpr int kNumScales = 9;
inline const char* const scaleNames[kNumScales] = { "Major", "Minor", "Dorian", "Phrygian", "Lydian",
                                                    "Mixolydian", "Harm. Minor", "Mel. Minor", "Locrian" };
inline constexpr int scaleIntervals[kNumScales][7] = {
    { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 },
    { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 11 }, { 0, 1, 3, 5, 6, 8, 10 } };
inline const char* const noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

// semitones above tonic of scale degree `deg` (0-based, may exceed 6 -> next octave)
inline int degreeSemis (int scale, int deg)
{
    return scaleIntervals[scale][deg % 7] + 12 * (deg / 7);
}

// Chord colours. First group = "Colour" bank (diatonic, scale-aware). Second = "Jazz" bank (absolute qualities).
enum Quality
{
    Diatonic = 0, Sus4, Ninth, Seventh, Aug, Dim, Sixth, Add9, Sus2,
    Maj, Min, Maj7, Dom7, Min7, Min7b5, Dim7, Maj9, Min9
};

// zone 0 = centre, 1..8 = N, NE, E, SE, S, SW, W, NW (clockwise from north)
inline Quality qualityForZone (int zone, bool jazzBank)
{
    static const Quality a[9] = { Diatonic, Seventh, Ninth, Sus4, Sus2, Add9, Sixth, Dim, Aug };
    static const Quality b[9] = { Maj, Dom7, Maj7, Min, Min9, Maj9, Dim7, Min7b5, Min7 };
    return (jazzBank ? b : a)[juce::jlimit (0, 8, zone)];
}

inline const char* zoneLabel (int zone, bool jazzBank)
{
    static const char* a[9] = { "triad", "7th", "9th", "sus4", "sus2", "add9", "6th", "dim", "aug" };
    static const char* b[9] = { "maj", "dom7", "maj7", "min", "min9", "maj9", "dim7", "m7b5", "min7" };
    return (jazzBank ? b : a)[juce::jlimit (0, 8, zone)];
}

struct Chord
{
    int notes[8] {};
    int count = 0;
    int rootPc = 0;
    uint16_t relMask = 0; // pitch classes relative to root
};

// keyRoot = MIDI note of the tonic. degree 0..7 (7 = tonic one octave up).
inline Chord buildChord (int scale, int degree, Quality q, int keyRoot)
{
    auto dia = [&] (int k) { return degreeSemis (scale, degree + k) - degreeSemis (scale, degree); };
    int iv[8];
    int n = 0;
    auto add = [&] (int v) { if (n < 8) iv[n++] = v; };

    switch (q)
    {
        case Diatonic: add (0); add (dia (2)); add (dia (4)); break;
        case Seventh:  add (0); add (dia (2)); add (dia (4)); add (dia (6)); break;
        case Ninth:    add (0); add (dia (2)); add (dia (4)); add (dia (6)); add (dia (8)); break;
        case Sus4:     add (0); add (5); add (7); break;
        case Sus2:     add (0); add (2); add (7); break;
        case Aug:      add (0); add (4); add (8); break;
        case Dim:      add (0); add (3); add (6); break;
        case Sixth:    add (0); add (dia (2)); add (7); add (9); break;
        case Add9:     add (0); add (dia (2)); add (dia (4)); add (14); break;
        case Maj:      add (0); add (4); add (7); break;
        case Min:      add (0); add (3); add (7); break;
        case Maj7:     add (0); add (4); add (7); add (11); break;
        case Dom7:     add (0); add (4); add (7); add (10); break;
        case Min7:     add (0); add (3); add (7); add (10); break;
        case Min7b5:   add (0); add (3); add (6); add (10); break;
        case Dim7:     add (0); add (3); add (6); add (9); break;
        case Maj9:     add (0); add (4); add (7); add (11); add (14); break;
        case Min9:     add (0); add (3); add (7); add (10); add (14); break;
    }

    int rootSemis = degreeSemis (scale, degree);
    if (degree < 7 && rootSemis >= 7)
        rootSemis -= 12; // keep chords in a compact register (smooth voice-leading)

    Chord c;
    int root = keyRoot + rootSemis;
    c.rootPc = ((root % 12) + 12) % 12;
    for (int i = 0; i < n; ++i)
    {
        c.notes[c.count++] = root + iv[i];
        c.relMask |= (uint16_t) (1u << (((iv[i] % 12) + 12) % 12));
    }
    return c;
}

inline uint16_t maskOf (std::initializer_list<int> l)
{
    uint16_t m = 0;
    for (int v : l) m |= (uint16_t) (1u << (v % 12));
    return m;
}

inline juce::String chordSuffix (uint16_t rel)
{
    static const std::vector<std::pair<uint16_t, const char*>> table = {
        { maskOf ({ 0, 4, 7 }), "" },           { maskOf ({ 0, 3, 7 }), "m" },
        { maskOf ({ 0, 3, 6 }), "dim" },        { maskOf ({ 0, 4, 8 }), "aug" },
        { maskOf ({ 0, 2, 7 }), "sus2" },       { maskOf ({ 0, 5, 7 }), "sus4" },
        { maskOf ({ 0, 4, 7, 11 }), "maj7" },   { maskOf ({ 0, 4, 7, 10 }), "7" },
        { maskOf ({ 0, 3, 7, 10 }), "m7" },     { maskOf ({ 0, 3, 6, 10 }), "m7b5" },
        { maskOf ({ 0, 3, 6, 9 }), "dim7" },    { maskOf ({ 0, 3, 7, 11 }), "mMaj7" },
        { maskOf ({ 0, 4, 8, 11 }), "maj7#5" }, { maskOf ({ 0, 4, 8, 10 }), "7#5" },
        { maskOf ({ 0, 4, 7, 9 }), "6" },       { maskOf ({ 0, 3, 7, 9 }), "m6" },
        { maskOf ({ 0, 2, 4, 7 }), "add9" },    { maskOf ({ 0, 2, 3, 7 }), "m(add9)" },
        { maskOf ({ 0, 2, 4, 7, 10 }), "9" },   { maskOf ({ 0, 2, 4, 7, 11 }), "maj9" },
        { maskOf ({ 0, 2, 3, 7, 10 }), "m9" },  { maskOf ({ 0, 2, 3, 7, 11 }), "mMaj9" },
        { maskOf ({ 0, 2, 3, 6, 10 }), "m9b5" },{ maskOf ({ 0, 2, 4, 6, 7 }), "add9#11" },
        { maskOf ({ 0, 1, 3, 7 }), "m(addb9)" } };
    for (auto& e : table)
        if (e.first == rel) return e.second;
    return "*";
}

inline juce::String chordName (int rootPc, uint16_t rel)
{
    return juce::String (noteNames[((rootPc % 12) + 12) % 12]) + chordSuffix (rel);
}
} // namespace ds
