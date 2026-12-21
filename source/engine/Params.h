// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Every setting the engine has, in one table. The plug-in builds its parameters from
// this table and the render tool reads presets through it, so the two can't drift apart.
//
// The order of parameters, choices and modulation destinations is part of the saved
// state: only ever add to the end of a list.
#pragma once

#include <string>

namespace hh
{
enum class Curve
{
    linear,   // even steps
    log,      // even steps in ratio (times, frequencies, rates)
    integer,  // whole numbers
    toggle,   // off or on
    choice    // one of a list
};

struct ParamInfo
{
    const char* id;
    const char* name;
    const char* unit;
    float min, max, def;
    Curve curve;
    const char* const* choices;
    int numChoices;
    bool modulatable;
};

enum P : int
{
    // Grains
    grainSize, density, sync, division, position, spray, pitch, pitchSpread, scale, reverse,
    shape, stereo, voices, jitter, feedback, freeze, grainLowCut, grainHighCut,
    // Effect slots
    fx1Type, fx1A, fx1B, fx1C, fx1Mix,
    fx2Type, fx2A, fx2B, fx2C, fx2Mix,
    // Master
    compress, lowCut, highCut, input, output, mix,
    // Performance
    macro1, macro2,
    // Modulators
    lfo1Shape, lfo1Rate, lfo1Sync, lfo1Division,
    lfo2Shape, lfo2Rate, lfo2Sync, lfo2Division,
    env1Rate, env1Sync, env1Division,
    env2Rate, env2Sync, env2Division,
    followAttack, followRelease, followGain,
    // Modulation slots: source, destination, amount
    mod1Src, mod1Dst, mod1Amt, mod2Src, mod2Dst, mod2Amt, mod3Src, mod3Dst, mod3Amt,
    mod4Src, mod4Dst, mod4Amt, mod5Src, mod5Dst, mod5Amt, mod6Src, mod6Dst, mod6Amt,
    mod7Src, mod7Dst, mod7Amt, mod8Src, mod8Dst, mod8Amt,
    // Added in 1.1: playing-reactive grains, and the Commons chamber crowd.
    glide, burst, transientSens, env1Retrigger, env2Retrigger,
    crowd, members, murmur, rumble, calls, callType, swellRate, react, keepMurmur, swell, crowdRoom,
    // Added after 1.1 go here.
    count
};

inline constexpr int modSlots = 8;
inline constexpr int fxSlots = 2;
inline constexpr int envelopes = 2;   // the drawn ones

enum class Source : int { none, macro1, macro2, lfo1, lfo2, env1, env2, follower, transient, crowd, count };
enum class Effect : int { off, filter, drive, delay, reverb, chorus, phaser, crusher, chamber, count };
enum class Call : int { mixed, hearHear, shame, aha, ooh, answer, yeah, count };
enum class LfoShape : int { sine, triangle, rampUp, rampDown, square, steps, drift, count };

const ParamInfo& info (int p);
int find (const std::string& id);   // -1 if there is no such parameter

// Real value to 0..1 and back, following the curve. Choices and toggles snap.
float toNormal (int p, float value);
float fromNormal (int p, float normal);
float snap (int p, float value);    // clamps and rounds where the curve needs it

// What a modulation slot's destination index means: index 0 is "none".
int modDestinations();              // including "none"
int modDestinationParam (int index);   // -1 for none
int modDestinationIndex (int param);   // 0 if the parameter can't be modulated

// Tempo divisions, in beats (quarter notes).
double gridBeats (int divisionIndex);   // for the grain grid
double lfoBeats (int divisionIndex);    // for LFOs and drawn envelopes

std::string valueText (int p, float value);
} // namespace hh
