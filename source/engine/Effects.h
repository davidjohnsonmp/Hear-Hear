// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The two effect slots after the grains, and the master section. Each slot holds one
// effect at a time, set by three controls (A, B and C, each 0 to 1) whose meaning
// depends on the effect, and a mix.
#pragma once

#include "Chamber.h"
#include "Dsp.h"
#include "Params.h"

#include <array>
#include <string>
#include <vector>

namespace hh
{
// What A, B and C mean for an effect, and how to show their values.
const char* controlName (Effect, int control);
std::string controlText (Effect, int control, float value);

class DelayLine
{
public:
    void prepare (int maxSamples);
    void clear();
    void push (float x) { data[(size_t) pos] = x; pos = (pos + 1) & mask; }
    float read (double samplesAgo) const { return hermite (data.data(), mask, (double) pos - samplesAgo); }
    float readInt (int samplesAgo) const { return data[(size_t) ((pos - samplesAgo) & mask)]; }

private:
    std::vector<float> data { 0.0f, 0.0f, 0.0f, 0.0f };
    int mask = 3, pos = 0;
};

class EffectSlot
{
public:
    void prepare (double sampleRate);
    void reset();
    // In place on a stereo block. a, b, c and mix run from 0 to 1, and are glided over
    // the block from the values of the previous call.
    void process (float* l, float* r, int n, Effect, float a, float b, float c, float mix);
    float tail() const;   // seconds the current effect can ring on for

private:
    void filter (float* l, float* r, int n, float a, float b, float c);
    void drive (float* l, float* r, int n, float a, float b, float c);
    void delay (float* l, float* r, int n, float a, float b, float c);
    void reverb (float* l, float* r, int n, float a, float b, float c);
    void chorus (float* l, float* r, int n, float a, float b, float c);
    void phaser (float* l, float* r, int n, float a, float b, float c);
    void crusher (float* l, float* r, int n, float a, float b, float c);
    ChamberRoom room;

    double rate = 48000.0;
    float fr = 48000.0f;
    Effect current = Effect::off;
    float lastMix = -1.0f;
    float lastA = 0.5f, lastB = 0.5f, lastC = 0.5f;
    std::vector<float> dryL, dryR;

    // Filter and drive
    Svf svfL[2], svfR[2];
    Svf toneL, toneR;
    // Delay
    DelayLine echoL, echoR;
    OnePole echoTime, echoDampL, echoDampR;
    // Reverb: input diffusion, then eight lines mixed by a Hadamard matrix
    static constexpr int lines = 8;
    std::array<DelayLine, 4> diffuseL, diffuseR;
    std::array<int, 4> diffuseLength {};
    std::array<DelayLine, lines> line;
    std::array<int, lines> lineLength {};
    std::array<OnePole, lines> lineDamp;
    float reverbSize = -1.0f;
    // Chorus
    DelayLine chorusL, chorusR;
    double chorusPhase = 0.0;
    float chorusFbL = 0.0f, chorusFbR = 0.0f;
    // Phaser
    std::array<float, 8> stageL {}, stageR {};
    double phaserPhase = 0.0;
    float phaserFbL = 0.0f, phaserFbR = 0.0f;
    // Crusher
    double holdPhase = 1.0;
    float heldL = 0.0f, heldR = 0.0f;
};

// Compressor, low and high cut, for the whole output.
class Master
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* l, float* r, int n, float compress, float lowCut, float highCut);
    float reduction() const { return reductionDb; }   // dB, for the window

private:
    double rate = 48000.0;
    float envelope = 0.0f, gain = 1.0f, reductionDb = 0.0f;
    float attack = 0.0f, release = 0.0f;
    Svf lowL, lowR, highL, highR;
    float lowAt = -1.0f, highAt = -1.0f;
};
} // namespace hh
