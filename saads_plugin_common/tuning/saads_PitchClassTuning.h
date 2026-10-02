/*
  ==============================================================================

    Twelve pitch classes, each moved by its own offset in cents.

    The family's grid from the ney onwards: C = 0, every class carries an
    offset of -50..+50 cents from its equal-tempered note. +-50 covers the
    octave exactly once, so any pitch is some piano note plus or minus at
    most a quarter tone and a note never has to choose which key it is.

    A synth applies the offsets to each MIDI note by its pitch class, in
    every octave (Offsets::tunedNote). An autotune (MaqamTune) also needs to
    know which classes are IN a scale; `lay` gives both.

    The maqam table is MaqamTune's (engine/src/Maqam.h), moved here so the
    plugins share one copy: same order, same values, append-only, because a
    saved session may store an index into it.

    Header-only, plain C++17, no JUCE: offline tools and engines that never
    see JUCE include it directly.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>

namespace saads
{
namespace tuning
{
    constexpr int   kClasses  = 12;
    constexpr float kMaxCents = 50.0f;

    /** C = 0 ... B = 11, for any MIDI note including negative ones. */
    inline int pitchClass (int midiNote)    { return ((midiNote % 12) + 12) % 12; }

    inline const char* className (int pc)
    {
        static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return names[pitchClass (pc)];
    }

    inline bool isBlackKey (int pc)
    {
        const int c = pitchClass (pc);
        return c == 1 || c == 3 || c == 6 || c == 8 || c == 10;
    }

    inline float clampCents (float c)
    {
        return std::isfinite (c) ? std::clamp (c, -kMaxCents, kMaxCents) : 0.0f;
    }

    //==========================================================================
    /** An offset in cents for each pitch class. */
    struct Offsets
    {
        float cents[kClasses] = {};

        void reset()                              { std::fill (cents, cents + kClasses, 0.0f); }

        bool isEqualTempered() const
        {
            return std::all_of (cents, cents + kClasses, [] (float c) { return c == 0.0f; });
        }

        float centsFor (int midiNote) const       { return cents[pitchClass (midiNote)]; }

        /** The note as a fractional MIDI note number: 64 with E at -50 is 63.5. */
        float tunedNote (int midiNote) const      { return (float) midiNote + 0.01f * centsFor (midiNote); }

        bool operator== (const Offsets& o) const  { return std::equal (cents, cents + kClasses, o.cents); }
        bool operator!= (const Offsets& o) const  { return ! (*this == o); }
    };

    //==========================================================================
    /** A scale as a pattern above its key: rel[i] is the offset in cents of the
        semitone i above the key, or kOff if that semitone is not in the scale. */
    constexpr float kOff = 1000.0f;

    struct ScaleTemplate
    {
        const char* name;       // "Rast"
        const char* arabic;     // UTF-8, "" if none
        int         tonic;      // the key it is usually played on, C = 0 - a hint, never forced
        const char* tonicName;  // "C", or "E half-flat" when the tonic itself is off the piano
        float       rel[kClasses];
    };

    namespace detail { constexpr float X = kOff; }

    /** The maqams. Order is MaqamTune's Maqam choice (after "Custom"), so it
        is append-only.

        Sikah and huzam START on a half-flat note, which no key on a piano is.
        They are written from E with the tonic itself at -50, so key = E gives
        the traditional E-half-flat sikah and a key only has to name one of
        twelve notes. */
    inline const ScaleTemplate* maqams()
    {
        using detail::X;
        static const ScaleTemplate table[] = {
            //                                       0    1    2    3    4    5    6    7    8    9   10   11
            { "Rast",      "\xd8\xb1\xd8\xa7\xd8\xb3\xd8\xaa",                                   0, "C",
                                                {    0,   X,   0,   X, -50,   0,   X,   0,   X,   0,   X, -50 } },
            { "Bayati",    "\xd8\xa8\xd9\x8a\xd8\xa7\xd8\xaa\xd9\x8a",                           2, "D",
                                                {    0,   X, -50,   0,   X,   0,   X,   0,   0,   X,   0,   X } },
            { "Hijaz",     "\xd8\xad\xd8\xac\xd8\xa7\xd8\xb2",                                   2, "D",
                                                {    0,   0,   X,   X,   0,   0,   X,   0,   0,   X,   0,   X } },
            { "Saba",      "\xd8\xb5\xd8\xa8\xd8\xa7",                                           2, "D",
                                                {    0,   X, -50,   0,   0,   X,   X,   0,   0,   X,   0,   X } },
            // Nahawand keeps both sevenths: the leading note going up and the flat seventh coming down.
            { "Nahawand",  "\xd9\x86\xd9\x87\xd8\xa7\xd9\x88\xd9\x86\xd8\xaf",                   0, "C",
                                                {    0,   X,   0,   0,   X,   0,   X,   0,   0,   X,   0,   0 } },
            { "Kurd",      "\xd9\x83\xd8\xb1\xd8\xaf",                                           2, "D",
                                                {    0,   0,   X,   0,   X,   0,   X,   0,   0,   X,   0,   X } },
            { "Ajam",      "\xd8\xb9\xd8\xac\xd9\x85",                                          10, "B-flat",
                                                {    0,   X,   0,   X,   0,   0,   X,   0,   X,   0,   X,   0 } },
            { "Sikah",     "\xd8\xb3\xd9\x8a\xd9\x83\xd8\xa7\xd9\x87",                           4, "E half-flat",
                                                {  -50,   0,   X,   0,   X,   0,   X, -50,   0,   X,   0,   X } },
            { "Huzam",     "\xd9\x87\xd8\xb2\xd8\xa7\xd9\x85",                                   4, "E half-flat",
                                                {  -50,   0,   X,   0,   0,   X,   X,   0,   0,   X,   0,   X } },
            { "Nikriz",    "\xd9\x86\xd9\x83\xd8\xb1\xd9\x8a\xd8\xb2",                           0, "C",
                                                {    0,   X,   0,   0,   X,   X,   0,   0,   X,   0,   0,   X } },
            { "Chromatic", "\xd9\x83\xd8\xb1\xd9\x88\xd9\x85\xd8\xa7\xd8\xaa\xd9\x8a\xd9\x83",   0, "C",
                                                {    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },
        };
        return table;
    }

    constexpr int kNumMaqams = 11;

    /** Whole-keyboard quarter-tone layouts for an instrument (not scales: every
        class is "in"). Written from C, so their key is always 0. */
    inline const ScaleTemplate* quarterToneSets()
    {
        static const ScaleTemplate table[] = {
            //                                          C    C#     D    D#     E     F    F#     G    G#     A    A#     B
            // The black keys become the quarter tones between the white ones: C, C+50, D, D+50, E ...
            { "Quarter tones on the black keys", "", 0, "C",
                                                   {    0, -50,    0, -50,    0,    0, -50,    0, -50,    0, -50,    0 } },
            // Arab keyboard practice: E and B half-flat (rast's set on C).
            { "Half-flat E and B",               "", 0, "C",
                                                   {    0,   0,    0,   0,  -50,    0,   0,    0,   0,    0,   0,  -50 } },
            // ...and A as well, for bayati and saba on G, and rast on F.
            { "Half-flat E, A and B",            "", 0, "C",
                                                   {    0,   0,    0,   0,  -50,    0,   0,    0,   0,  -50,   0,  -50 } },
            // The whole keyboard a quarter tone up: with a second, untuned instance, 24 equal steps.
            { "Everything a quarter tone up",    "", 0, "C",
                                                   {   50,  50,   50,  50,   50,   50,  50,   50,  50,   50,  50,   50 } },
        };
        return table;
    }

    constexpr int kNumQuarterToneSets = 4;

    //==========================================================================
    /** A template laid on the twelve classes from `key` (C = 0). */
    struct LaidScale
    {
        bool  on[kClasses]    = {};
        float cents[kClasses] = {};
    };

    inline LaidScale lay (const ScaleTemplate& t, int key)
    {
        LaidScale s;
        key = pitchClass (key);
        for (int i = 0; i < kClasses; ++i)
        {
            const int pc = (key + i) % kClasses;
            s.on[pc]    = t.rel[i] != kOff;
            s.cents[pc] = s.on[pc] ? clampCents (t.rel[i]) : 0.0f;
        }
        return s;
    }

    /** The offsets an instrument plays a template with: classes outside the
        scale stay where the piano has them. */
    inline Offsets offsetsFor (const ScaleTemplate& t, int key)
    {
        const auto s = lay (t, key);
        Offsets o;
        std::copy (s.cents, s.cents + kClasses, o.cents);
        return o;
    }

    /** True if laying the template moves any note off the piano: the
        maqams worth offering as a tuning, as opposed to a set of keys. */
    inline bool bendsAnything (const ScaleTemplate& t)
    {
        for (float r : t.rel)
            if (r != kOff && r != 0.0f)
                return true;
        return false;
    }
}
}
