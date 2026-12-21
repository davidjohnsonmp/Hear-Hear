// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The House of Commons, approximately. Two parts, both made from scratch at run time:
//
//  - ChamberRoom, a room model: a long, high, oak-panelled hall with tiers of benches
//    facing each other across a floor and galleries above. Early reflections come from
//    a shoebox image-source model; the tail from a feedback delay network whose lines
//    follow the room's mean free path. Oak panels soak up the low mids, people and
//    leather benches the highs. The size and the decay are estimates tuned by ear, not
//    measurements of the real chamber.
//
//  - Crowd, a synthesised sitting: members talking among themselves (formant-filtered
//    voices babbling in made-up syllables), the rumble of benches, feet and papers, and
//    swells of "hear, hear". No recordings of Parliament or its broadcasts are used.
#pragma once

#include "Dsp.h"

#include <array>
#include <vector>

namespace hh
{
class ChamberRoom
{
public:
    void prepare (double sampleRate);
    void reset();
    // Fully wet, stereo in and out, in place. decay scales the modelled decay time
    // (0..1: half to two and a half times), seat runs from the front bench (0) to the
    // gallery (1), occupancy from empty (0) to packed (1).
    void process (float* l, float* r, int n, float decay, float seat, float occupancy);
    static float seconds (float decay, float occupancy);   // the decay time these settings give

private:
    void placeListener (float seat, float occupancy);

    struct Tap
    {
        int delay;
        float gainL, gainR;
    };
    double rate = 48000.0;
    float fr = 48000.0f;
    std::vector<float> early;   // mono history for the reflections, power of two
    int earlyMask = 0, earlyPos = 0;
    std::vector<Tap> taps;
    float placedSeat = -1.0f, placedOccupancy = -1.0f;
    OnePole earlyToneL, earlyToneR;

    static constexpr int lines = 8;
    std::array<std::vector<float>, lines> line;
    std::array<int, lines> length {}, pos {};
    std::array<OnePole, lines> highLoss, lowLoss;
    int predelay = 0;
    std::vector<float> preL, preR;
    int preMask = 0, prePos = 0;
};

struct CrowdSettings
{
    float level = 0.0f;           // 0..1, the crowd overall
    int members = 300;            // how many are in: more talkers, a thicker bed
    float murmur = 0.7f, rumble = 0.4f, calls = 0.6f;   // 0..1 each
    int call = 0;                 // what they call out, as the Call parameter: 0 mixed
    float swellsPerMinute = 2.0f; // at random
    float react = 0.6f;           // 0..1: how much your playing drives the crowd
    bool keep = false;            // keep murmuring when you stop playing
    bool swell = false;           // a swell starts each time this goes on
    float distance = 0.45f;       // 0..1: close and dry to far back in the room
    float drive = 0.0f;           // the follower, 0..1
    bool accent = false;          // a transient this block
    float accentStrength = 0.0f;  // 0..1
};

class Crowd
{
public:
    static constexpr int talkers = 24, callers = 24;

    // One sound in something called out: formants gliding from one vowel (or nasal) to
    // another, the voice's pitch moving between two points, and how much of it is voiced,
    // breathed (as /h/) or hissed (as /s/ and /sh/).
    struct Segment
    {
        int from = 10, to = 10;
        float seconds = 0.1f, spread = 0.0f;
        float startSemitones = 0.0f, endSemitones = 0.0f;
        float voiced = 0.0f, breath = 0.0f, hiss = 0.0f, hissHz = 4000.0f;
    };
    static constexpr int maxSegments = 40;


    void prepare (double sampleRate);
    void reset (uint64_t seed = 1);
    // Adds the crowd to l and r.
    void process (float* l, float* r, int n, const CrowdSettings&);
    // 0..1. call as the Call parameter; -1 for the one the settings last gave.
    void startSwell (float strength, int call = -1);
    float activity() const { return swellLevel; }   // 0..1, for the Crowd source
    float presence() const { return present; }
    int swellsStarted() const { return swells; }

    // For the window: who is making a sound, where, and how loudly. x runs along the
    // benches (0 the Bar, 1 the Speaker's chair), side is -1 or 1, row 0 (front) to 4.
    struct View
    {
        float x, level;
        int side, row;
        bool calling;
    };
    int view (View* out, int most) const;

private:
    struct Formants
    {
        float f1, f2, f3;
    };
    struct Voice
    {
        bool active = false;
        float x = 0.0f;
        int side = 1, row = 0;
        float gainL = 0.5f, gainR = 0.5f, distanceGain = 1.0f;
        float f0 = 120.0f, f0Target = 120.0f, f0Base = 120.0f, formantScale = 1.0f;
        Formants now { 500, 1500, 2500 }, target { 500, 1500, 2500 };
        double phase = 0.0;
        float amp = 0.0f, ampTarget = 0.0f, level = 0.0f;
        float breath = 0.0f, breathTarget = 0.0f;   // aspiration through the formants, as in /h/
        float hiss = 0.0f, hissTarget = 0.0f;       // frication outside them, as in /s/
        float segmentGlide = 0.5f;
        std::array<Segment, maxSegments> script {};
        int scriptLength = 0;
        int samplesLeft = 0;      // in the current syllable, word or pause
        int stage = 0;            // what the voice is doing; meaning depends on its kind
        int syllablesLeft = 0;    // in the phrase (talkers) or words left (callers)
        float effort = 0.0f;      // brighter and louder when calling out
        Svf r1, r2, r3, noiseTone;
        OnePole tilt;
        float noiseState = 0.0f;
    };

    void startTalker (Voice&);
    void nextSyllable (Voice&);
    void startCaller (Voice&, int call, float strength, float delaySeconds);
    void nextSegment (Voice&);
    void writeScript (Voice&, int call);
    void seat (Voice&, bool anywhere);
    float voiceSample (Voice&, float noise);
    void updateFilters (Voice&, float glide);

    double rate = 48000.0;
    float fr = 48000.0f;
    Random random;
    std::array<Voice, talkers> talker;
    std::array<Voice, callers> caller;

    // The far crowd: speech-shaped noise, moved by syllable-rate wobbles.
    Svf bedLowL, bedLowR, bedHighL, bedHighR;
    std::array<OnePole, 4> wobble;
    std::array<float, 4> wobbleTarget {};
    int wobbleCount = 0;

    // Rumble: low noise, thuds of members sitting and standing, papers.
    OnePole brownL, brownR;
    Svf rumbleLow, thudLow, paperHigh;
    float thud = 0.0f, thudDecay = 0.0f, paper = 0.0f, paperDecay = 0.0f, thudPan = 0.0f, paperPan = 0.0f;
    int nextThud = 0, nextPaper = 0;

    float present = 0.0f;         // fades in while you play, out when you stop
    float energy = 0.5f;          // how lively the house is
    float swellLevel = 0.0f;
    int swellHold = 0;            // samples the swell keeps building
    int sinceSwell = 1 << 30;     // samples since the last swell started
    int swells = 0;
    bool lastSwellButton = false;
    float murmurNow = 0.0f, rumbleNow = 0.0f, callsNow = 0.0f, levelNow = -1.0f;
    int callSetting = 0;

    std::vector<float> mixL, mixR;
    ChamberRoom room;
    std::vector<float> roomL, roomR;
};
} // namespace hh
