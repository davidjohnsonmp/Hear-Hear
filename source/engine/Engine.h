// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The whole effect: input, grains, two effect slots, dry/wet mix, master section and
// the modulation that moves it all. Plain C++ with no framework, so the plug-in, the
// tests and the render tool all run the same code.
#pragma once

#include "Chamber.h"
#include "Effects.h"
#include "Granulator.h"
#include "Modulators.h"
#include "Params.h"

#include <array>
#include <string>
#include <vector>

namespace hh
{
class Engine
{
public:
    static constexpr int chunk = 32;   // controls and modulation update this often

    Engine();
    void prepare (double sampleRate, int maxBlock = 4096);
    void reset();                       // silence, as after loading; settings stay
    void seed (uint64_t s) { randomSeed = s; }

    // Real values, as the table describes them. Out-of-range values are clamped.
    void set (int param, float value);
    float get (int param) const { return values[(size_t) param]; }
    void setDefaults();
    void setShape (int which, const Shape&);
    const Shape& envelopeShape (int which) const { return shapes[(size_t) std::clamp (which, 0, envelopes - 1)]; }

    // beat: the host position in quarter notes, used when it is playing.
    void setTransport (double beat, double bpm, bool playing);

    // In place. right may be null for mono.
    void process (float* left, float* right, int n);

    // For the window: what the controls are after modulation, and what moves them.
    float modulated (int param) const { return current[(size_t) param]; }
    float source (Source s) const { return sources[(size_t) s]; }
    double envelopePosition (int which) const { return envelope[(size_t) std::clamp (which, 0, envelopes - 1)].position(); }
    int activeGrains() const { return grains.activeGrains(); }
    int grainsStarted() const { return grains.grainsStarted(); }
    int grainView (Granulator::View* out, int most) const { return grains.view (out, most); }
    float compression() const { return master.reduction(); }
    int crowdView (Crowd::View* out, int most) const { return house.view (out, most); }
    int transients() const { return onset.count(); }
    int swells() const { return house.swellsStarted(); }
    double tailSeconds() const;

    // Every setting and both drawn envelopes as text, one per line: "id value".
    std::string toText() const;
    // Starts from the defaults, then applies what it understands. Returns false if it
    // understood nothing.
    bool fromText (const std::string&);

private:
    void modulate();
    GrainSettings grainSettings() const;

    double rate = 48000.0;
    std::array<float, P::count> values {}, current {};
    std::array<Shape, envelopes> shapes;
    std::array<float, (size_t) Source::count> sources {};

    Granulator grains;
    std::array<EffectSlot, fxSlots> slots;
    Master master;
    std::array<Lfo, 2> lfo;
    std::array<LoopEnvelope, envelopes> envelope;
    Follower follower;
    Onset onset;
    Crowd house;
    float crowdBefore = 0.0f;

    double beat = 0.0, bpm = 120.0;
    bool hostPlaying = false;
    uint64_t randomSeed = 1;
    float mixNow = -1.0f, inputNow = -1.0f, outputNow = -1.0f;
    std::vector<float> inL, inR, dryL, dryR, wetL, wetR;
};
} // namespace hh
