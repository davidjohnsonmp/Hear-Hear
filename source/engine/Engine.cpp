// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Engine.h"

#include <sstream>

namespace hh
{
Engine::Engine()
{
    setDefaults();
    prepare (48000.0);
}

void Engine::setDefaults()
{
    for (int p = 0; p < P::count; ++p)
        values[(size_t) p] = current[(size_t) p] = info (p).def;
    shapes[0] = Shape::pulse();
    shapes[1] = Shape::ramp();
}

void Engine::prepare (double sampleRate, int)
{
    rate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    grains.prepare (rate);
    for (auto& s : slots)
        s.prepare (rate);
    master.prepare (rate);
    house.prepare (rate);
    for (auto* v : { &inL, &inR, &dryL, &dryR, &wetL, &wetR })
        v->assign ((size_t) chunk, 0.0f);
    reset();
}

void Engine::reset()
{
    grains.reset (randomSeed);
    for (auto& s : slots)
        s.reset();
    master.reset();
    lfo[0].reset (randomSeed * 3 + 1);
    lfo[1].reset (randomSeed * 5 + 2);
    for (auto& e : envelope)
        e.reset();
    follower.reset();
    onset.reset();
    house.reset (randomSeed);
    crowdBefore = 0.0f;
    sources.fill (0.0f);
    mixNow = inputNow = outputNow = -1.0f;
    current = values;
}

void Engine::set (int p, float v)
{
    if (p >= 0 && p < P::count)
        values[(size_t) p] = snap (p, v);
}

void Engine::setShape (int which, const Shape& s)
{
    if (which < 0 || which >= envelopes)
        return;
    Shape tidy = s;
    tidy.tidy();
    shapes[(size_t) which] = tidy;
}

void Engine::setTransport (double hostBeat, double tempo, bool playing)
{
    if (std::isfinite (tempo) && tempo > 1.0 && tempo < 1000.0)
        bpm = tempo;
    hostPlaying = playing && std::isfinite (hostBeat);
    if (hostPlaying)
        beat = hostBeat;
}

double Engine::tailSeconds() const
{
    double t = get (grainSize) * 0.001 + (get (position) + get (spray)) * 0.001;
    if (get (feedback) > 0.0f)
        t += 10.0;
    for (const auto& s : slots)
        t += s.tail();
    if (get (crowd) > 0.0f)
        t += 5.0;
    return t;
}

void Engine::modulate()
{
    // Offsets in 0..1 terms of each control, so an amount of 100% sweeps the whole range.
    std::array<float, P::count> offset {};
    bool any = false;
    for (int s = 0; s < modSlots; ++s)
    {
        const int src = (int) values[(size_t) (mod1Src + 3 * s)];
        const int dst = modDestinationParam ((int) values[(size_t) (mod1Dst + 3 * s)]);
        const float amount = values[(size_t) (mod1Amt + 3 * s)] * 0.01f;
        if (src <= 0 || src >= (int) Source::count || dst < 0 || amount == 0.0f)
            continue;
        offset[(size_t) dst] += amount * sources[(size_t) src];
        any = true;
    }
    current = values;
    if (any)
        for (int p = 0; p < P::count; ++p)
            if (offset[(size_t) p] != 0.0f)
                current[(size_t) p] = fromNormal (p, toNormal (p, values[(size_t) p]) + offset[(size_t) p]);
}

GrainSettings Engine::grainSettings() const
{
    const auto& c = current;
    GrainSettings g;
    g.sizeMs = c[grainSize];
    g.density = c[density];
    g.sync = c[sync] > 0.5f;
    g.gridBeats = gridBeats ((int) c[division]);
    g.positionMs = c[position];
    g.sprayMs = c[spray];
    g.pitch = c[pitch];
    g.pitchSpread = c[pitchSpread];
    g.scale = (int) c[scale];
    g.reverse = c[reverse] * 0.01f;
    g.shape = c[P::shape] * 0.01f;
    g.stereo = c[stereo] * 0.01f;
    g.voices = (int) c[voices];
    g.jitter = c[jitter] * 0.01f;
    g.feedback = c[feedback] * 0.01f;
    g.freeze = c[freeze] > 0.5f;
    g.lowCut = c[grainLowCut];
    g.highCut = c[grainHighCut];
    g.glide = c[glide];
    return g;
}

void Engine::process (float* left, float* right, int n)
{
    if (left == nullptr || n <= 0)
        return;
    const bool stereoIn = right != nullptr;
    grains.setTransport (beat, bpm);
    const double secondsPerSample = 1.0 / rate;
    const double beatsPerSample = bpm / 60.0 / rate;

    for (int start = 0; start < n; start += chunk)
    {
        const int m = std::min (chunk, n - start);
        float* l = left + start;
        float* r = stereoIn ? right + start : nullptr;

        // The input first: its level and where notes start move things below.
        const float inTarget = dbToGain (values[input]);
        if (inputNow < 0.0f)
            inputNow = inTarget;
        const float inStep = (inTarget - inputNow) / (float) m;
        for (int i = 0; i < m; ++i)
        {
            inputNow += inStep;
            inL[(size_t) i] = l[i] * inputNow;
            inR[(size_t) i] = (stereoIn ? r[i] : l[i]) * inputNow;
        }
        inputNow = inTarget;
        sources[(size_t) Source::follower] = follower.process (inL.data(), inR.data(), m, (float) rate, values[followAttack] * 0.001f,
                                                               values[followRelease] * 0.001f, values[followGain]);
        const bool hit = onset.process (inL.data(), inR.data(), m, (float) rate, values[transientSens] * 0.01f);
        sources[(size_t) Source::transient] = onset.value();
        sources[(size_t) Source::crowd] = house.activity();

        // Then the other sources, from the controls as last modulated (so an LFO can move
        // its own rate without going round in circles).
        sources[(size_t) Source::none] = 0.0f;
        sources[(size_t) Source::macro1] = values[macro1] * 0.01f;
        sources[(size_t) Source::macro2] = values[macro2] * 0.01f;
        const double seconds = m * secondsPerSample;
        for (int k = 0; k < 2; ++k)
        {
            const int shapeP = k == 0 ? lfo1Shape : lfo2Shape;
            const auto s = (LfoShape) std::clamp ((int) values[(size_t) shapeP], 0, (int) LfoShape::count - 1);
            sources[(size_t) Source::lfo1 + (size_t) k] = values[(size_t) shapeP + 2] > 0.5f
                                                             ? lfo[(size_t) k].synced (s, beat, lfoBeats ((int) values[(size_t) shapeP + 3]))
                                                             : lfo[(size_t) k].freeRun (s, current[(size_t) shapeP + 1], seconds);
        }
        for (int k = 0; k < envelopes; ++k)
        {
            const int rateP = k == 0 ? env1Rate : env2Rate;
            const bool retrigger = values[(size_t) (k == 0 ? env1Retrigger : env2Retrigger)] > 0.5f;
            const bool synced = values[(size_t) rateP + 1] > 0.5f;
            auto& env = envelope[(size_t) k];
            if (retrigger && hit)
                env.restart();
            double hz = current[(size_t) rateP];
            if (synced && retrigger)
                hz = bpm / 60.0 / lfoBeats ((int) values[(size_t) rateP + 2]);   // the song's length, from each note
            sources[(size_t) Source::env1 + (size_t) k] = synced && ! retrigger
                                                             ? env.synced (shapes[(size_t) k], beat, lfoBeats ((int) values[(size_t) rateP + 2]))
                                                             : env.freeRun (shapes[(size_t) k], (float) hz, seconds);
        }
        modulate();

        // Grains, then the two effect slots, on the wet signal only. A hard note can
        // set off a burst of extra grains.
        const auto settings = grainSettings();
        if (hit && current[burst] > 0.0f)
            grains.burst ((int) std::round (current[burst] * 0.08f), settings);
        grains.process (inL.data(), inR.data(), wetL.data(), wetR.data(), m, settings);
        for (int s = 0; s < fxSlots; ++s)
        {
            const int base = fx1Type + 5 * s;
            slots[(size_t) s].process (wetL.data(), wetR.data(), m, (Effect) (int) current[(size_t) base],
                                       current[(size_t) base + 1] * 0.01f, current[(size_t) base + 2] * 0.01f,
                                       current[(size_t) base + 3] * 0.01f, current[(size_t) base + 4] * 0.01f);
        }

        // Mix, master, output.
        const float mixTarget = current[mix] * 0.01f;
        if (mixNow < 0.0f)
            mixNow = mixTarget;
        const float mixStep = (mixTarget - mixNow) / (float) m;
        for (int i = 0; i < m; ++i)
        {
            mixNow += mixStep;
            dryL[(size_t) i] = inL[(size_t) i] + mixNow * (wetL[(size_t) i] - inL[(size_t) i]);
            dryR[(size_t) i] = inR[(size_t) i] + mixNow * (wetR[(size_t) i] - inR[(size_t) i]);
        }
        mixNow = mixTarget;

        // The crowd, after the mix so that Mix and Lock mix leave it alone.
        if (current[crowd] > 0.0f || crowdBefore > 0.0f)
        {
            CrowdSettings cs;
            cs.level = current[crowd] * 0.01f;
            cs.members = (int) values[members];
            cs.murmur = current[murmur] * 0.01f;
            cs.rumble = current[rumble] * 0.01f;
            cs.calls = current[calls] * 0.01f;
            cs.call = (int) values[callType];
            cs.swellsPerMinute = current[swellRate];
            cs.react = values[react] * 0.01f;
            cs.keep = values[keepMurmur] > 0.5f;
            cs.swell = values[swell] > 0.5f;
            cs.distance = current[crowdRoom] * 0.01f;
            cs.drive = sources[(size_t) Source::follower];
            cs.accent = hit;
            cs.accentStrength = onset.strength();
            house.process (dryL.data(), dryR.data(), m, cs);
        }
        crowdBefore = current[crowd];
        master.process (dryL.data(), dryR.data(), m, current[compress] * 0.01f, current[lowCut], current[highCut]);

        const float outTarget = dbToGain (values[output]);
        if (outputNow < 0.0f)
            outputNow = outTarget;
        const float outStep = (outTarget - outputNow) / (float) m;
        for (int i = 0; i < m; ++i)
        {
            outputNow += outStep;
            float a = dryL[(size_t) i] * outputNow, b = dryR[(size_t) i] * outputNow;
            if (! std::isfinite (a) || ! std::isfinite (b))
            {
                // Never pass anything a speaker could choke on. Start afresh instead.
                a = b = 0.0f;
                reset();
            }
            if (stereoIn)
            {
                l[i] = a;
                r[i] = b;
            }
            else
                l[i] = 0.5f * (a + b);
        }
        outputNow = outTarget;
        beat += m * beatsPerSample;
    }
}

std::string Engine::toText() const
{
    std::ostringstream out;
    for (int p = 0; p < P::count; ++p)
        out << info (p).id << ' ' << values[(size_t) p] << '\n';
    for (int k = 0; k < envelopes; ++k)
        out << "envelope" << (k + 1) << "Shape " << shapes[(size_t) k].toText() << '\n';
    return out.str();
}

bool Engine::fromText (const std::string& text)
{
    setDefaults();
    std::istringstream in (text);
    std::string lineText;
    bool understood = false;
    while (std::getline (in, lineText))
    {
        const auto space = lineText.find (' ');
        if (lineText.empty() || lineText[0] == '#' || space == std::string::npos)
            continue;
        const std::string id = lineText.substr (0, space), rest = lineText.substr (space + 1);
        if (id == "envelope1Shape" || id == "envelope2Shape")
        {
            Shape s;
            if (s.fromText (rest))
            {
                setShape (id[8] - '1', s);
                understood = true;
            }
            continue;
        }
        const int p = find (id);
        if (p < 0)
            continue;
        // A choice may be saved by name as well as by number.
        const auto& row = info (p);
        bool named = false;
        for (int c = 0; c < row.numChoices; ++c)
            if (rest == row.choices[c])
            {
                set (p, (float) c);
                named = understood = true;
            }
        if (! named)
        {
            char* end = nullptr;
            const float v = std::strtof (rest.c_str(), &end);
            if (end != rest.c_str())
            {
                set (p, v);
                understood = true;
            }
        }
    }
    return understood;
}
} // namespace hh
