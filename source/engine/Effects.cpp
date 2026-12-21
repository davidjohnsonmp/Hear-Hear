// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Effects.h"

#include <cstdio>

namespace hh
{
namespace
{
// The meaning of A, B and C for each effect, so the window and the engine agree.
float filterHz (float a) { return 20.0f * std::pow (1000.0f, a); }
float filterQ (float b) { return 0.55f + 11.5f * b * b; }
int filterMode (float c) { return std::min (4, (int) (c * 5.0f)); }
const char* const filterModes[] = { "Low-pass 24", "Low-pass 12", "Band-pass", "High-pass 12", "High-pass 24" };

float driveDb (float a) { return 40.0f * a; }
float driveToneHz (float b) { return 800.0f * std::pow (25.0f, b); }
int driveMode (float c) { return std::min (2, (int) (c * 3.0f)); }
const char* const driveModes[] = { "Soft", "Hard", "Fold" };

float delayMs (float a) { return 10.0f * std::pow (150.0f, a); }

float reverbSeconds (float a) { return 0.3f * std::pow (60.0f, a); }
float reverbToneHz (float b) { return 1500.0f * std::pow (13.3f, b); }
float reverbSizeOf (float c) { return 0.4f + 1.2f * c; }

float chorusHz (float a) { return 0.05f * std::pow (400.0f, a); }
float phaserHz (float a) { return 0.02f * std::pow (500.0f, a); }

float crushBits (float a) { return 16.0f - 14.0f * a; }
float crushFactor (float b) { return 1.0f + 63.0f * b * b; }
float crushToneHz (float c) { return 500.0f * std::pow (40.0f, c); }

std::string hz (float v)
{
    char t[32];
    if (v >= 1000.0f)
        std::snprintf (t, sizeof (t), "%.1f kHz", v / 1000.0f);
    else if (v < 1.0f)
        std::snprintf (t, sizeof (t), "%.2f Hz", v);
    else
        std::snprintf (t, sizeof (t), "%.0f Hz", v);
    return t;
}
std::string fmt (const char* f, double v)
{
    char t[32];
    std::snprintf (t, sizeof (t), f, v);
    return t;
}
} // namespace

const char* controlName (Effect e, int k)
{
    static const char* const names[(int) Effect::count][3] = {
        { "", "", "" },
        { "Cutoff", "Resonance", "Mode" },
        { "Drive", "Tone", "Mode" },
        { "Time", "Feedback", "Ping-pong" },
        { "Decay", "Tone", "Size" },
        { "Rate", "Depth", "Feedback" },
        { "Rate", "Depth", "Feedback" },
        { "Bits", "Downsample", "Tone" },
        { "Decay", "Seat", "Occupancy" },
    };
    return names[std::clamp ((int) e, 0, (int) Effect::count - 1)][std::clamp (k, 0, 2)];
}

std::string controlText (Effect e, int k, float v)
{
    v = std::clamp (v, 0.0f, 1.0f);
    switch (e)
    {
        case Effect::filter: return k == 0 ? hz (filterHz (v)) : k == 1 ? fmt ("%.0f%%", v * 100.0) : filterModes[filterMode (v)];
        case Effect::drive: return k == 0 ? fmt ("%.1f dB", driveDb (v)) : k == 1 ? hz (driveToneHz (v)) : driveModes[driveMode (v)];
        case Effect::delay: return k == 0 ? (delayMs (v) >= 1000.0f ? fmt ("%.2f s", delayMs (v) / 1000.0) : fmt ("%.0f ms", delayMs (v))) : fmt ("%.0f%%", v * 100.0);
        case Effect::reverb: return k == 0 ? fmt ("%.1f s", reverbSeconds (v)) : k == 1 ? hz (reverbToneHz (v)) : fmt ("%.0f%%", reverbSizeOf (v) * 100.0);
        case Effect::chorus: return k == 0 ? hz (chorusHz (v)) : fmt ("%.0f%%", v * 100.0);
        case Effect::phaser: return k == 0 ? hz (phaserHz (v)) : fmt ("%.0f%%", v * 100.0);
        case Effect::crusher: return k == 0 ? fmt ("%.1f bits", crushBits (v)) : k == 1 ? fmt ("1/%.0f", crushFactor (v)) : hz (crushToneHz (v));
        case Effect::chamber:
            if (k == 0)
                return fmt ("%.1fx", 0.5 * std::pow (5.0, (double) v));
            if (k == 1)
                return v < 0.34f ? "Front bench" : v < 0.67f ? "Back benches" : "Gallery";
            return fmt ("%.0f%% full", v * 100.0);
        case Effect::off:
        case Effect::count: break;
    }
    return "";
}

// DelayLine -----------------------------------------------------------------

void DelayLine::prepare (int maxSamples)
{
    const int n = nextPowerOfTwo (std::max (8, maxSamples + 8));
    data.assign ((size_t) n, 0.0f);
    mask = n - 1;
    pos = 0;
}

void DelayLine::clear()
{
    std::fill (data.begin(), data.end(), 0.0f);
    pos = 0;
}

// EffectSlot ----------------------------------------------------------------

namespace
{
const float lineMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.0f, 59.9f, 67.6f, 73.3f };
const float diffuseMs[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
} // namespace

void EffectSlot::prepare (double sampleRate)
{
    rate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    fr = (float) rate;
    echoL.prepare ((int) (rate * 1.6));
    echoR.prepare ((int) (rate * 1.6));
    for (int i = 0; i < 4; ++i)
    {
        diffuseLength[(size_t) i] = std::max (1, (int) (diffuseMs[i] * 0.001f * fr));
        diffuseL[(size_t) i].prepare (diffuseLength[(size_t) i] + 4);
        diffuseR[(size_t) i].prepare (diffuseLength[(size_t) i] + 4);
    }
    for (int i = 0; i < lines; ++i)
        line[(size_t) i].prepare ((int) (lineMs[i] * 0.001f * reverbSizeOf (1.0f) * fr) + 4);
    room.prepare (rate);
    chorusL.prepare ((int) (rate * 0.05));
    chorusR.prepare ((int) (rate * 0.05));
    dryL.assign (4096, 0.0f);
    dryR.assign (4096, 0.0f);
    reset();
}

void EffectSlot::reset()
{
    for (auto* f : { &svfL[0], &svfL[1], &svfR[0], &svfR[1], &toneL, &toneR })
        f->reset();
    echoL.clear();
    echoR.clear();
    echoTime.reset (-1.0f);
    echoDampL.reset();
    echoDampR.reset();
    for (auto& d : diffuseL)
        d.clear();
    for (auto& d : diffuseR)
        d.clear();
    for (auto& d : line)
        d.clear();
    for (auto& d : lineDamp)
        d.reset();
    reverbSize = -1.0f;
    room.reset();
    chorusL.clear();
    chorusR.clear();
    chorusPhase = 0.0;
    chorusFbL = chorusFbR = 0.0f;
    stageL.fill (0.0f);
    stageR.fill (0.0f);
    phaserPhase = 0.0;
    phaserFbL = phaserFbR = 0.0f;
    holdPhase = 1.0;
    heldL = heldR = 0.0f;
    lastMix = -1.0f;
}

float EffectSlot::tail() const
{
    switch (current)
    {
        case Effect::reverb: return reverbSeconds (lastA) * 1.2f;
        case Effect::chamber: return ChamberRoom::seconds (lastA, lastC) * 1.2f;
        case Effect::delay:
        {
            const float fb = std::max (0.01f, lastB * 0.95f);
            return delayMs (lastA) * 0.001f * (1.0f + std::log (0.001f) / std::log (fb));
        }
        case Effect::chorus:
        case Effect::phaser: return 0.1f;
        default: return 0.0f;
    }
}

void EffectSlot::process (float* l, float* r, int n, Effect type, float a, float b, float c, float mix)
{
    if (type != current)
    {
        reset();
        current = type;
    }
    a = std::clamp (a, 0.0f, 1.0f);
    b = std::clamp (b, 0.0f, 1.0f);
    c = std::clamp (c, 0.0f, 1.0f);
    mix = std::clamp (mix, 0.0f, 1.0f);
    lastA = a;
    lastB = b;
    lastC = c;
    if (type == Effect::off || n <= 0)
    {
        lastMix = mix;
        return;
    }
    if ((int) dryL.size() < n)
    {
        dryL.resize ((size_t) n);   // only if a caller sends bigger blocks than the engine does
        dryR.resize ((size_t) n);
    }
    std::copy (l, l + n, dryL.begin());
    std::copy (r, r + n, dryR.begin());

    switch (type)
    {
        case Effect::filter: filter (l, r, n, a, b, c); break;
        case Effect::drive: drive (l, r, n, a, b, c); break;
        case Effect::delay: delay (l, r, n, a, b, c); break;
        case Effect::reverb: reverb (l, r, n, a, b, c); break;
        case Effect::chorus: chorus (l, r, n, a, b, c); break;
        case Effect::phaser: phaser (l, r, n, a, b, c); break;
        case Effect::crusher: crusher (l, r, n, a, b, c); break;
        case Effect::chamber: room.process (l, r, n, a, b, c); break;
        case Effect::off:
        case Effect::count: break;
    }

    const float from = lastMix < 0.0f ? mix : lastMix;
    const float step = (mix - from) / (float) n;
    float m = from;
    for (int i = 0; i < n; ++i)
    {
        m += step;
        l[i] = dryL[(size_t) i] + m * (l[i] - dryL[(size_t) i]);
        r[i] = dryR[(size_t) i] + m * (r[i] - dryR[(size_t) i]);
    }
    lastMix = mix;
}

void EffectSlot::filter (float* l, float* r, int n, float a, float b, float c)
{
    const float f = filterHz (a), q = filterQ (b);
    const int mode = filterMode (c);
    const bool steep = mode == 0 || mode == 4;
    for (int s = 0; s < 2; ++s)
    {
        // A steep filter is two gentler ones; keep the peak where the resonance puts it.
        svfL[s].set (f, steep ? (s == 0 ? q : 0.7071f) : q, fr);
        svfR[s].set (f, steep ? (s == 0 ? q : 0.7071f) : q, fr);
    }
    const auto pick = [mode] (Svf::Out o) { return mode <= 1 ? o.low : mode == 2 ? o.band : o.high; };
    for (int i = 0; i < n; ++i)
    {
        float x = pick (svfL[0].tick (l[i])), y = pick (svfR[0].tick (r[i]));
        if (steep)
        {
            x = pick (svfL[1].tick (x));
            y = pick (svfR[1].tick (y));
        }
        l[i] = x;
        r[i] = y;
    }
}

void EffectSlot::drive (float* l, float* r, int n, float a, float b, float c)
{
    const float g = dbToGain (driveDb (a));
    const int mode = driveMode (c);
    const auto shaper = [mode] (float x)
    {
        if (mode == 0)
            return softClip (x);
        if (mode == 1)
            return std::clamp (x, -1.0f, 1.0f);
        return std::sin (x * 0.5f * pif);   // folds back past full scale
    };
    // A sound at -12 dB comes out at the same level whatever the drive.
    const float makeUp = 0.25f / std::max (1.0e-4f, std::abs (shaper (g * 0.25f)));
    toneL.set (driveToneHz (b), 0.7071f, fr);
    toneR.set (driveToneHz (b), 0.7071f, fr);
    for (int i = 0; i < n; ++i)
    {
        l[i] = toneL.tick (makeUp * shaper (g * l[i])).low;
        r[i] = toneR.tick (makeUp * shaper (g * r[i])).low;
    }
}

void EffectSlot::delay (float* l, float* r, int n, float a, float b, float c)
{
    const float target = std::min (delayMs (a) * 0.001f * fr, 1.55f * fr);
    if (echoTime.value() < 0.0f)
        echoTime.reset (target);
    echoTime.setTime (0.08f, fr);
    echoDampL.set (7000.0f, fr);
    echoDampR.set (7000.0f, fr);
    const float fb = 0.95f * b;
    for (int i = 0; i < n; ++i)
    {
        const double t = (double) echoTime.tick (target);
        const float dl = echoL.read (t), dr = echoR.read (t);
        // Ping-pong: the left echo comes back on the right and the other way round. With
        // full ping-pong only the middle of the input goes in, on the left, so it bounces.
        const float mid = 0.5f * (l[i] + r[i]);
        const float inL = (1.0f - c) * l[i] + c * mid, inR = (1.0f - c) * r[i];
        echoL.push (inL + fb * softClip (echoDampL.tick ((1.0f - c) * dl + c * dr)));
        echoR.push (inR + fb * softClip (echoDampR.tick ((1.0f - c) * dr + c * dl)));
        l[i] = dl;
        r[i] = dr;
    }
}

void EffectSlot::reverb (float* l, float* r, int n, float a, float b, float c)
{
    const float size = reverbSizeOf (c);
    if (std::abs (size - reverbSize) > 0.01f)
    {
        reverbSize = size;
        for (int i = 0; i < lines; ++i)
            lineLength[(size_t) i] = std::max (8, (int) (lineMs[i] * 0.001f * size * fr));
    }
    const float seconds = reverbSeconds (a);
    std::array<float, lines> g {};
    for (int i = 0; i < lines; ++i)
    {
        g[(size_t) i] = std::pow (10.0f, -3.0f * (float) lineLength[(size_t) i] / (seconds * fr));
        lineDamp[(size_t) i].set (reverbToneHz (b), fr);
    }
    constexpr float diffuseGain = 0.6f;
    for (int i = 0; i < n; ++i)
    {
        float x = l[i], y = r[i];
        for (size_t d = 0; d < 4; ++d)
        {
            const float dx = diffuseL[d].readInt (diffuseLength[d]), dy = diffuseR[d].readInt (diffuseLength[d] + 3);
            const float vx = x + diffuseGain * dx, vy = y + diffuseGain * dy;
            diffuseL[d].push (vx);
            diffuseR[d].push (vy);
            x = dx - diffuseGain * vx;
            y = dy - diffuseGain * vy;
        }

        std::array<float, lines> v {};
        for (size_t k = 0; k < (size_t) lines; ++k)
            v[k] = lineDamp[k].tick (line[k].readInt (lineLength[k]));
        float outL = v[0] - v[2] + v[4] - v[6], outR = v[1] - v[3] + v[5] - v[7];
        // Hadamard mix: every line feeds every other, with equal energy.
        for (size_t h = 1; h < (size_t) lines; h <<= 1)
            for (size_t k = 0; k < (size_t) lines; k += h << 1)
                for (size_t j = k; j < k + h; ++j)
                {
                    const float p = v[j], q = v[j + h];
                    v[j] = p + q;
                    v[j + h] = p - q;
                }
        const float norm = 0.35355339f;   // 1 / sqrt(8)
        for (size_t k = 0; k < (size_t) lines; ++k)
            line[k].push ((k & 1 ? y : x) * 0.5f + g[k] * norm * v[k]);
        l[i] = 0.5f * outL;
        r[i] = 0.5f * outR;
    }
}

void EffectSlot::chorus (float* l, float* r, int n, float a, float b, float c)
{
    const double step = (double) chorusHz (a) / rate;
    const float base = 0.007f * fr, depth = 0.008f * fr * b;
    const float fb = 0.85f * c;
    for (int i = 0; i < n; ++i)
    {
        chorusPhase += step;
        chorusPhase -= std::floor (chorusPhase);
        const float sl = (float) std::sin (2.0 * pi * chorusPhase), sr = (float) std::cos (2.0 * pi * chorusPhase);
        const float dl = chorusL.read (base + depth * 0.5f * (1.0f + sl));
        const float dr = chorusR.read (base + depth * 0.5f * (1.0f + sr));
        chorusL.push (l[i] + fb * softClip (dl));
        chorusR.push (r[i] + fb * softClip (dr));
        l[i] = dl;
        r[i] = dr;
    }
}

void EffectSlot::phaser (float* l, float* r, int n, float a, float b, float c)
{
    const double step = (double) phaserHz (a) / rate;
    const float fb = 0.9f * c;
    const auto coefficient = [this] (float f)
    {
        const float t = std::tan (pif * std::clamp (f, 20.0f, 0.45f * fr) / fr);
        return (t - 1.0f) / (t + 1.0f);
    };
    const auto chain = [] (std::array<float, 8>& state, float k, float x)
    {
        for (auto& s : state)
        {
            const float y = k * x + s;
            s = x - k * y;
            x = y;
        }
        return x;
    };
    for (int i = 0; i < n; ++i)
    {
        phaserPhase += step;
        phaserPhase -= std::floor (phaserPhase);
        const float sl = (float) std::sin (2.0 * pi * phaserPhase), sr = (float) std::cos (2.0 * pi * phaserPhase);
        const float kl = coefficient (1000.0f * std::pow (8.0f, b * sl)), kr = coefficient (1000.0f * std::pow (8.0f, b * sr));
        phaserFbL = chain (stageL, kl, l[i] + fb * phaserFbL);
        phaserFbR = chain (stageR, kr, r[i] + fb * phaserFbR);
        phaserFbL = std::abs (phaserFbL) < 1.0e-20f ? 0.0f : softClip (phaserFbL);
        phaserFbR = std::abs (phaserFbR) < 1.0e-20f ? 0.0f : softClip (phaserFbR);
        l[i] = phaserFbL;
        r[i] = phaserFbR;
    }
}

void EffectSlot::crusher (float* l, float* r, int n, float a, float b, float c)
{
    const float levels = std::pow (2.0f, crushBits (a) - 1.0f);
    const double step = 1.0 / (double) crushFactor (b);
    toneL.set (crushToneHz (c), 0.7071f, fr);
    toneR.set (crushToneHz (c), 0.7071f, fr);
    for (int i = 0; i < n; ++i)
    {
        holdPhase += step;
        if (holdPhase >= 1.0)
        {
            holdPhase -= 1.0;
            heldL = std::round (l[i] * levels) / levels;
            heldR = std::round (r[i] * levels) / levels;
        }
        l[i] = toneL.tick (heldL).low;
        r[i] = toneR.tick (heldR).low;
    }
}

// Master --------------------------------------------------------------------

void Master::prepare (double sampleRate)
{
    rate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    attack = 1.0f - std::exp (-1.0f / (0.005f * (float) rate));
    release = 1.0f - std::exp (-1.0f / (0.15f * (float) rate));
    reset();
}

void Master::reset()
{
    envelope = 0.0f;
    gain = 1.0f;
    reductionDb = 0.0f;
    for (auto* f : { &lowL, &lowR, &highL, &highR })
        f->reset();
    lowAt = highAt = -1.0f;
}

void Master::process (float* l, float* r, int n, float compress, float lowCut, float highCut)
{
    const float fr = (float) rate;
    const bool lowOn = lowCut > 20.5f, highOn = highCut < 19900.0f;
    if (lowOn && std::abs (lowCut - lowAt) > 0.01f)
    {
        lowL.set (lowCut, 0.7071f, fr);
        lowR.set (lowCut, 0.7071f, fr);
        lowAt = lowCut;
    }
    if (highOn && std::abs (highCut - highAt) > 0.01f)
    {
        highL.set (highCut, 0.7071f, fr);
        highR.set (highCut, 0.7071f, fr);
        highAt = highCut;
    }

    compress = std::clamp (compress, 0.0f, 1.0f);
    const float threshold = -4.0f - 26.0f * compress, ratio = 1.0f + 5.0f * compress, knee = 6.0f;
    const float makeUp = -threshold * (1.0f - 1.0f / ratio) * 0.4f;
    float most = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float x = l[i], y = r[i];
        if (lowOn)
        {
            x = lowL.tick (x).high;
            y = lowR.tick (y).high;
        }
        if (highOn)
        {
            x = highL.tick (x).low;
            y = highR.tick (y).low;
        }
        if (compress > 0.0f)
        {
            const float peak = std::max (std::abs (x), std::abs (y));
            envelope += (peak > envelope ? attack : release) * (peak - envelope);
            const float over = gainToDb (envelope) - threshold;
            float cut = 0.0f;
            if (over > knee * 0.5f)
                cut = over * (1.0f - 1.0f / ratio);
            else if (over > -knee * 0.5f)
                cut = (1.0f - 1.0f / ratio) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
            most = std::max (most, cut);
            const float target = dbToGain (makeUp - cut);
            gain = target;
            x *= gain;
            y *= gain;
        }
        l[i] = x;
        r[i] = y;
    }
    reductionDb = compress > 0.0f ? most : 0.0f;
}
} // namespace hh
