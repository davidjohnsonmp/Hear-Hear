// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The heart of the plug-in. The input runs into a few seconds of memory; grains are
// short windows read back out of it, each with its own start, pitch, direction and
// place in the stereo field. With feedback, what the grains play goes back into the
// memory and is granulated again: the grain delay.
#pragma once

#include "Dsp.h"

#include <array>
#include <vector>

namespace hh
{
// Moves a pitch in semitones to the nearest note of a scale (index as in the Scale
// parameter). Scale 0 is free and leaves the pitch alone.
float quantise (float semitones, int scale);

struct GrainSettings
{
    float sizeMs = 120.0f;
    float density = 12.0f;        // grains a second, when not synced
    bool sync = false;
    double gridBeats = 0.25;      // when synced
    float positionMs = 60.0f;     // how far back a grain starts
    float sprayMs = 40.0f;        // and up to this much further, at random
    float pitch = 0.0f;           // semitones
    float pitchSpread = 0.0f;     // semitones either way, at random
    int scale = 1;
    float reverse = 0.0f;         // 0 to 1: how many grains play backwards
    float shape = 0.25f;          // 0 smooth (Hann) to 1 square
    float stereo = 0.5f;          // 0 to 1: random placement
    int voices = 12;
    float jitter = 0.2f;          // 0 to 1: random timing
    float feedback = 0.0f;        // 0 to 0.95
    bool freeze = false;
    float lowCut = 20.0f, highCut = 20000.0f;
    float glide = 0.0f;           // semitones each grain slides by as it plays
};

class Granulator
{
public:
    static constexpr int maxVoices = 24;
    static constexpr double memorySeconds = 8.0;

    void prepare (double sampleRate);
    void reset (uint64_t seed = 1);

    // beat is the host's position in quarter notes at the first sample, or negative to
    // keep counting from where it was. bpm is the tempo.
    void setTransport (double beat, double bpm);

    // Reads `in` (left, right; right may equal left) and writes the grains to out.
    void process (const float* inL, const float* inR, float* outL, float* outR, int n, const GrainSettings&);

    int activeGrains() const;
    // Starts `count` grains at once, as on a hard-picked note.
    void burst (int count, const GrainSettings&);

    // For the window: where each playing grain is reading, how far through it is, and
    // where it sits left to right.
    struct View
    {
        float secondsAgo, progress, pan, pitch;   // pitch in semitones
        bool backwards;
    };
    int view (View* out, int most) const;
    int grainsStarted() const { return started; }

private:
    struct Voice
    {
        bool active = false;
        double readL = 0.0;       // position in memory
        double step = 1.0;        // per sample, negative for reverse
        double stepScale = 1.0;   // what step is multiplied by each sample, for glide
        float glide = 0.0f;
        int length = 0, age = 0;
        float taper = 1.0f;       // fraction of the grain spent fading
        float gainL = 1.0f, gainR = 1.0f;
        float pan = 0.0f, semitones = 0.0f;
    };

    void startGrain (const GrainSettings&);
    float window (const Voice&) const;

    double rate = 48000.0;
    int size = 0, mask = 0, write = 0;
    std::vector<float> memoryL, memoryR;
    std::array<Voice, maxVoices> voice {};
    Random random;

    double beat = 0.0, bpm = 120.0;
    double untilNext = 0.0;       // samples, free running
    long long lastGridIndex = -1;
    double pendingStart = -1.0;   // samples until a synced grain starts, with jitter
    int started = 0;

    float level = 1.0f;           // smoothed loudness correction for overlapping grains
    Svf lowL, lowR, highL, highR;
    float filterLow = -1.0f, filterHigh = -1.0f;
    DcBlock dcL, dcR;
    OnePole toneL, toneR;
    float lastL = 0.0f, lastR = 0.0f;
};
} // namespace hh
