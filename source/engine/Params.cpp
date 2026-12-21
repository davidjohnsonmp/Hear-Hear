// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Params.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace hh
{
namespace
{
const char* const offOn[] = { "Off", "On" };
const char* const gridNames[] = { "1/64T", "1/64", "1/32T", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 bar" };
const double gridValues[] = { 1.0 / 24, 1.0 / 16, 1.0 / 12, 1.0 / 8, 1.0 / 6, 1.0 / 4, 1.0 / 3, 1.0 / 2, 2.0 / 3, 1.0, 2.0, 4.0 };
const char* const lfoGridNames[] = { "1/64T", "1/64", "1/32T", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars" };
const double lfoGridValues[] = { 1.0 / 24, 1.0 / 16, 1.0 / 12, 1.0 / 8, 1.0 / 6, 1.0 / 4, 1.0 / 3, 1.0 / 2, 2.0 / 3, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0 };
const char* const scaleNames[] = { "Free", "Chromatic", "Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Harmonic minor",
                                   "Major pentatonic", "Minor pentatonic", "Whole tone", "Fifths", "Octaves", "Major chord", "Minor chord", "Sus chord" };
const char* const effectNames[] = { "Off", "Filter", "Drive", "Delay", "Reverb", "Chorus", "Phaser", "Crusher", "Chamber" };
const char* const callNames[] = { "Mixed", "Hear, hear", "Shame", "Aha", "Ooh", "Answer the question", "Yeah" };
const char* const lfoShapeNames[] = { "Sine", "Triangle", "Ramp up", "Ramp down", "Square", "Steps", "Drift" };
const char* const sourceNames[] = { "None", "Macro 1", "Macro 2", "LFO 1", "LFO 2", "Envelope 1", "Envelope 2", "Follower", "Transient", "Crowd" };

constexpr int n (const char* const* list, size_t bytes) { return (int) (bytes / sizeof (list[0])); }
#define LIST(x) x, n (x, sizeof (x))

// The destinations, in the order saved in a modulation slot. Only add to the end.
const P destinationParams[] = { grainSize, density, position, spray, pitch, pitchSpread, reverse, shape, stereo, jitter, feedback,
                                grainLowCut, grainHighCut, fx1A, fx1B, fx1C, fx1Mix, fx2A, fx2B, fx2C, fx2Mix,
                                compress, lowCut, highCut, mix, lfo1Rate, lfo2Rate, env1Rate, env2Rate,
                                // 1.1
                                glide, burst, crowd, murmur, rumble, calls, swellRate, crowdRoom };
constexpr int destinationCount = (int) (sizeof (destinationParams) / sizeof (destinationParams[0]));
const char* destinationNames[destinationCount + 1] {};

struct Table
{
    std::array<ParamInfo, P::count> rows {};
    Table();
};

ParamInfo number (const char* id, const char* name, const char* unit, float lo, float hi, float def, Curve c, bool mod = true)
{
    return { id, name, unit, lo, hi, def, c, nullptr, 0, mod };
}
ParamInfo list (const char* id, const char* name, const char* const* choices, int count, float def)
{
    return { id, name, "", 0.0f, (float) (count - 1), def, Curve::choice, choices, count, false };
}
ParamInfo toggle (const char* id, const char* name, bool def)
{
    return { id, name, "", 0.0f, 1.0f, def ? 1.0f : 0.0f, Curve::toggle, offOn, 2, false };
}

Table::Table()
{
    auto& r = rows;
    r[grainSize] = number ("size", "Grain Size", "ms", 10.0f, 1000.0f, 120.0f, Curve::log);
    r[density] = number ("density", "Density", "/s", 1.0f, 100.0f, 12.0f, Curve::log);
    r[sync] = toggle ("sync", "Grain Sync", false);
    r[division] = list ("division", "Grain Division", LIST (gridNames), 5.0f);
    r[position] = number ("position", "Position", "ms", 0.0f, 2000.0f, 60.0f, Curve::linear);
    r[spray] = number ("spray", "Spray", "ms", 0.0f, 1000.0f, 40.0f, Curve::linear);
    r[pitch] = number ("pitch", "Pitch", "st", -24.0f, 24.0f, 0.0f, Curve::linear);
    r[pitchSpread] = number ("pitchSpread", "Pitch Spread", "st", 0.0f, 24.0f, 0.0f, Curve::linear);
    r[scale] = list ("scale", "Scale", LIST (scaleNames), 1.0f);
    r[reverse] = number ("reverse", "Reverse", "%", 0.0f, 100.0f, 0.0f, Curve::linear);
    r[shape] = number ("shape", "Grain Shape", "%", 0.0f, 100.0f, 25.0f, Curve::linear);
    r[stereo] = number ("stereo", "Stereo Spread", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[voices] = number ("voices", "Voices", "", 1.0f, 24.0f, 12.0f, Curve::integer, false);
    r[jitter] = number ("jitter", "Jitter", "%", 0.0f, 100.0f, 20.0f, Curve::linear);
    r[feedback] = number ("feedback", "Feedback", "%", 0.0f, 95.0f, 0.0f, Curve::linear);
    r[freeze] = toggle ("freeze", "Freeze", false);
    r[grainLowCut] = number ("grainLowCut", "Grain Low Cut", "Hz", 20.0f, 2000.0f, 20.0f, Curve::log);
    r[grainHighCut] = number ("grainHighCut", "Grain High Cut", "Hz", 1000.0f, 20000.0f, 20000.0f, Curve::log);

    r[fx1Type] = list ("fx1Type", "Effect 1 Type", LIST (effectNames), 0.0f);
    r[fx1A] = number ("fx1A", "Effect 1 A", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx1B] = number ("fx1B", "Effect 1 B", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx1C] = number ("fx1C", "Effect 1 C", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx1Mix] = number ("fx1Mix", "Effect 1 Mix", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx2Type] = list ("fx2Type", "Effect 2 Type", LIST (effectNames), 0.0f);
    r[fx2A] = number ("fx2A", "Effect 2 A", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx2B] = number ("fx2B", "Effect 2 B", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx2C] = number ("fx2C", "Effect 2 C", "%", 0.0f, 100.0f, 50.0f, Curve::linear);
    r[fx2Mix] = number ("fx2Mix", "Effect 2 Mix", "%", 0.0f, 100.0f, 50.0f, Curve::linear);

    r[compress] = number ("compress", "Compress", "%", 0.0f, 100.0f, 0.0f, Curve::linear);
    r[lowCut] = number ("lowCut", "Low Cut", "Hz", 20.0f, 1000.0f, 20.0f, Curve::log);
    r[highCut] = number ("highCut", "High Cut", "Hz", 1000.0f, 20000.0f, 20000.0f, Curve::log);
    r[input] = number ("input", "Input", "dB", -24.0f, 12.0f, 0.0f, Curve::linear, false);
    r[output] = number ("output", "Output", "dB", -24.0f, 12.0f, 0.0f, Curve::linear, false);
    r[mix] = number ("mix", "Mix", "%", 0.0f, 100.0f, 50.0f, Curve::linear);

    r[macro1] = number ("macro1", "Macro 1", "%", 0.0f, 100.0f, 0.0f, Curve::linear, false);
    r[macro2] = number ("macro2", "Macro 2", "%", 0.0f, 100.0f, 0.0f, Curve::linear, false);

    r[lfo1Shape] = list ("lfo1Shape", "LFO 1 Shape", LIST (lfoShapeNames), 0.0f);
    r[lfo1Rate] = number ("lfo1Rate", "LFO 1 Rate", "Hz", 0.01f, 30.0f, 0.5f, Curve::log);
    r[lfo1Sync] = toggle ("lfo1Sync", "LFO 1 Sync", false);
    r[lfo1Division] = list ("lfo1Division", "LFO 1 Division", LIST (lfoGridNames), 11.0f);
    r[lfo2Shape] = list ("lfo2Shape", "LFO 2 Shape", LIST (lfoShapeNames), 1.0f);
    r[lfo2Rate] = number ("lfo2Rate", "LFO 2 Rate", "Hz", 0.01f, 30.0f, 0.2f, Curve::log);
    r[lfo2Sync] = toggle ("lfo2Sync", "LFO 2 Sync", false);
    r[lfo2Division] = list ("lfo2Division", "LFO 2 Division", LIST (lfoGridNames), 12.0f);
    r[env1Rate] = number ("env1Rate", "Envelope 1 Rate", "Hz", 0.01f, 30.0f, 0.5f, Curve::log);
    r[env1Sync] = toggle ("env1Sync", "Envelope 1 Sync", true);
    r[env1Division] = list ("env1Division", "Envelope 1 Division", LIST (lfoGridNames), 11.0f);
    r[env2Rate] = number ("env2Rate", "Envelope 2 Rate", "Hz", 0.01f, 30.0f, 0.25f, Curve::log);
    r[env2Sync] = toggle ("env2Sync", "Envelope 2 Sync", true);
    r[env2Division] = list ("env2Division", "Envelope 2 Division", LIST (lfoGridNames), 12.0f);
    r[followAttack] = number ("followAttack", "Follower Attack", "ms", 1.0f, 200.0f, 10.0f, Curve::log, false);
    r[followRelease] = number ("followRelease", "Follower Release", "ms", 10.0f, 2000.0f, 250.0f, Curve::log, false);
    r[followGain] = number ("followGain", "Follower Gain", "dB", 0.0f, 36.0f, 12.0f, Curve::linear, false);

    r[glide] = number ("glide", "Grain Glide", "st", -12.0f, 12.0f, 0.0f, Curve::linear);
    r[burst] = number ("burst", "Burst", "%", 0.0f, 100.0f, 0.0f, Curve::linear);
    r[transientSens] = number ("transientSens", "Transient Sensitivity", "%", 0.0f, 100.0f, 50.0f, Curve::linear, false);
    r[env1Retrigger] = toggle ("env1Retrigger", "Envelope 1 Retrigger", false);
    r[env2Retrigger] = toggle ("env2Retrigger", "Envelope 2 Retrigger", false);

    r[crowd] = number ("crowd", "Crowd", "%", 0.0f, 100.0f, 0.0f, Curve::linear);
    r[members] = number ("members", "Members", "", 20.0f, 650.0f, 300.0f, Curve::integer, false);
    r[murmur] = number ("murmur", "Murmur", "%", 0.0f, 100.0f, 70.0f, Curve::linear);
    r[rumble] = number ("rumble", "Rumble", "%", 0.0f, 100.0f, 40.0f, Curve::linear);
    r[calls] = number ("calls", "Calls", "%", 0.0f, 100.0f, 60.0f, Curve::linear);
    r[callType] = list ("callType", "Call", LIST (callNames), 0.0f);
    r[swellRate] = number ("swellRate", "Swell Rate", "/min", 0.0f, 20.0f, 2.0f, Curve::linear);
    r[react] = number ("react", "React", "%", 0.0f, 100.0f, 60.0f, Curve::linear, false);
    r[keepMurmur] = toggle ("keepMurmur", "Keep Murmuring", false);
    r[swell] = toggle ("swell", "Swell", false);
    r[crowdRoom] = number ("crowdRoom", "Distance", "%", 0.0f, 100.0f, 45.0f, Curve::linear);

    destinationNames[0] = "None";
    for (int i = 0; i < destinationCount; ++i)
        destinationNames[i + 1] = r[destinationParams[i]].name;

    static const char* const slotIds[modSlots][3] = {
        { "mod1Src", "mod1Dst", "mod1Amt" }, { "mod2Src", "mod2Dst", "mod2Amt" }, { "mod3Src", "mod3Dst", "mod3Amt" }, { "mod4Src", "mod4Dst", "mod4Amt" },
        { "mod5Src", "mod5Dst", "mod5Amt" }, { "mod6Src", "mod6Dst", "mod6Amt" }, { "mod7Src", "mod7Dst", "mod7Amt" }, { "mod8Src", "mod8Dst", "mod8Amt" }
    };
    static const char* const slotNames[modSlots][3] = {
        { "Mod 1 Source", "Mod 1 Target", "Mod 1 Amount" }, { "Mod 2 Source", "Mod 2 Target", "Mod 2 Amount" },
        { "Mod 3 Source", "Mod 3 Target", "Mod 3 Amount" }, { "Mod 4 Source", "Mod 4 Target", "Mod 4 Amount" },
        { "Mod 5 Source", "Mod 5 Target", "Mod 5 Amount" }, { "Mod 6 Source", "Mod 6 Target", "Mod 6 Amount" },
        { "Mod 7 Source", "Mod 7 Target", "Mod 7 Amount" }, { "Mod 8 Source", "Mod 8 Target", "Mod 8 Amount" }
    };
    for (int s = 0; s < modSlots; ++s)
    {
        const int base = mod1Src + 3 * s;
        r[(size_t) base] = list (slotIds[s][0], slotNames[s][0], LIST (sourceNames), 0.0f);
        r[(size_t) base + 1] = list (slotIds[s][1], slotNames[s][1], destinationNames, destinationCount + 1, 0.0f);
        r[(size_t) base + 2] = number (slotIds[s][2], slotNames[s][2], "%", -100.0f, 100.0f, 0.0f, Curve::linear, false);
    }
}

const Table& table()
{
    static const Table t;
    return t;
}
} // namespace

const ParamInfo& info (int p) { return table().rows[(size_t) p]; }

int find (const std::string& id)
{
    for (int p = 0; p < P::count; ++p)
        if (id == info (p).id)
            return p;
    return -1;
}

float snap (int p, float v)
{
    const auto& i = info (p);
    if (! std::isfinite (v))
        v = i.def;
    v = std::clamp (v, i.min, i.max);
    if (i.curve == Curve::integer || i.curve == Curve::choice || i.curve == Curve::toggle)
        v = std::round (v);
    return v;
}

float toNormal (int p, float v)
{
    const auto& i = info (p);
    v = snap (p, v);
    if (i.curve == Curve::log)
        return std::log (v / i.min) / std::log (i.max / i.min);
    return (v - i.min) / (i.max - i.min);
}

float fromNormal (int p, float x)
{
    const auto& i = info (p);
    x = std::clamp (std::isfinite (x) ? x : 0.0f, 0.0f, 1.0f);
    if (i.curve == Curve::log)
        return snap (p, i.min * std::pow (i.max / i.min, x));
    return snap (p, i.min + x * (i.max - i.min));
}

int modDestinations() { return destinationCount + 1; }
int modDestinationParam (int index) { return index >= 1 && index <= destinationCount ? (int) destinationParams[index - 1] : -1; }
int modDestinationIndex (int param)
{
    for (int i = 0; i < destinationCount; ++i)
        if ((int) destinationParams[i] == param)
            return i + 1;
    return 0;
}

double gridBeats (int d) { return gridValues[std::clamp (d, 0, (int) (sizeof (gridValues) / sizeof (double)) - 1)]; }
double lfoBeats (int d) { return lfoGridValues[std::clamp (d, 0, (int) (sizeof (lfoGridValues) / sizeof (double)) - 1)]; }

std::string valueText (int p, float v)
{
    const auto& i = info (p);
    v = snap (p, v);
    if (i.choices != nullptr)
        return i.choices[(int) v];
    char text[48];
    if (std::strcmp (i.unit, "Hz") == 0 && v >= 1000.0f)
        std::snprintf (text, sizeof (text), "%.1f kHz", v / 1000.0f);
    else if (std::strcmp (i.unit, "ms") == 0 && v >= 1000.0f)
        std::snprintf (text, sizeof (text), "%.2f s", v / 1000.0f);
    else if (std::strcmp (i.unit, "Hz") == 0 && v < 1.0f)
        std::snprintf (text, sizeof (text), "%.2f Hz", v);
    else if (i.curve == Curve::integer || std::fabs (v) >= 100.0f || std::strcmp (i.unit, "%") == 0)
        std::snprintf (text, sizeof (text), "%.0f%s%s", v, *i.unit != 0 && std::strcmp (i.unit, "%") != 0 ? " " : "", i.unit);
    else
        std::snprintf (text, sizeof (text), "%.1f%s%s", v, *i.unit != 0 ? " " : "", i.unit);
    return text;
}
} // namespace hh
