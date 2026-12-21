// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// What moves the controls: two LFOs, two drawn envelopes that loop, and a follower
// that turns the input's loudness into a control.
#pragma once

#include "Dsp.h"
#include "Params.h"

#include <array>
#include <string>

namespace hh
{
// A loop drawn as points. x runs from 0 to 1 across one cycle, y from 0 to 1. Each
// point's curve bends the line to the next point: below 0 it rises late, above 0 early.
// After the last point the line returns to the first.
struct Shape
{
    static constexpr int maxPoints = 32;
    struct Point { float x = 0.0f, y = 0.0f, curve = 0.0f; };
    std::array<Point, maxPoints> points {};
    int count = 0;

    float at (float phase) const;   // 0 to 1

    // Keeps points in order, inside 0..1, and at least one of them.
    void tidy();
    // "x,y,curve x,y,curve ..." and back. fromText leaves the shape alone on bad text.
    std::string toText() const;
    bool fromText (const std::string&);

    static Shape ramp();      // up across the cycle, then straight down
    static Shape pulse();     // a short rise and a long fall: rhythmic swells
    bool operator== (const Shape&) const;
};

class Lfo
{
public:
    void reset (uint64_t seed);
    // Advances by `seconds` (free) or to `beat` when synced, and returns -1..1.
    float freeRun (LfoShape, float hz, double seconds);
    float synced (LfoShape, double beat, double cycleBeats);
    float value() const { return last; }

private:
    float evaluate (LfoShape, double newPhase, bool wrapped);
    double phase = 0.0;
    float from = 0.0f, to = 0.0f, last = 0.0f;
    Random random;
};

class LoopEnvelope
{
public:
    void reset() { phase = 0.0; last = 0.0f; }
    float freeRun (const Shape&, float hz, double seconds);
    float synced (const Shape&, double beat, double cycleBeats);
    float value() const { return last; }
    double position() const { return phase; }
    void restart() { phase = 0.0; }

private:
    double phase = 0.0;
    float last = 0.0f;
};

// Finds the start of each note or syllable: a fast level jumping well above a slow one.
// value() is a pulse that leaps to 1 on each and dies away over about a tenth of a second.
class Onset
{
public:
    void reset();
    // sensitivity 0..1. Returns true if a note started in the block.
    bool process (const float* l, const float* r, int n, float rate, float sensitivity);
    float value() const { return pulse; }
    float strength() const { return lastStrength; }   // 0..1, how hard the last one hit
    int count() const { return found; }

private:
    float fast = 0.0f, slow = 0.0f, pulse = 0.0f, lastStrength = 0.0f;
    int holdOff = 0, found = 0;
};

class Follower
{
public:
    void reset() { level = 0.0f; }
    // Returns 0..1 after a block of input. Attack and release in seconds.
    float process (const float* l, const float* r, int n, float rate, float attack, float release, float gainDb);
    float value() const { return out; }

private:
    float level = 0.0f, out = 0.0f;
};
} // namespace hh
