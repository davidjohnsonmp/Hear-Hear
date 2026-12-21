// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Granulator.h"

#include <cstring>

namespace hh
{
namespace
{
struct Scale
{
    int count;
    int notes[12];
};

// Notes within the octave, in semitones above the input. Index = the Scale parameter.
const Scale scales[] = {
    { 0, {} },                                   // Free
    { 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    { 7, { 0, 2, 4, 5, 7, 9, 11 } },             // Major
    { 7, { 0, 2, 3, 5, 7, 8, 10 } },             // Minor
    { 7, { 0, 2, 3, 5, 7, 9, 10 } },             // Dorian
    { 7, { 0, 1, 3, 5, 7, 8, 10 } },             // Phrygian
    { 7, { 0, 2, 4, 6, 7, 9, 11 } },             // Lydian
    { 7, { 0, 2, 4, 5, 7, 9, 10 } },             // Mixolydian
    { 7, { 0, 2, 3, 5, 7, 8, 11 } },             // Harmonic minor
    { 5, { 0, 2, 4, 7, 9 } },                    // Major pentatonic
    { 5, { 0, 3, 5, 7, 10 } },                   // Minor pentatonic
    { 6, { 0, 2, 4, 6, 8, 10 } },                // Whole tone
    { 2, { 0, 7 } },                             // Fifths
    { 1, { 0 } },                                // Octaves
    { 3, { 0, 4, 7 } },                          // Major chord
    { 3, { 0, 3, 7 } },                          // Minor chord
    { 3, { 0, 5, 7 } },                          // Sus chord
};
constexpr int scaleCount = (int) (sizeof (scales) / sizeof (scales[0]));
} // namespace

float quantise (float semitones, int index)
{
    if (index <= 0 || index >= scaleCount || ! std::isfinite (semitones))
        return std::isfinite (semitones) ? semitones : 0.0f;
    const Scale& s = scales[index];
    const float octave = std::floor (semitones / 12.0f);
    float best = 0.0f, bestDistance = 1.0e9f;
    for (int o = -1; o <= 1; ++o)
        for (int k = 0; k < s.count; ++k)
        {
            const float note = (octave + (float) o) * 12.0f + (float) s.notes[k];
            const float distance = std::abs (note - semitones);
            // On a tie, prefer the note nearer the input pitch, so 0 stays 0.
            if (distance < bestDistance - 1.0e-4f || (std::abs (distance - bestDistance) <= 1.0e-4f && std::abs (note) < std::abs (best)))
            {
                best = note;
                bestDistance = distance;
            }
        }
    return best;
}

void Granulator::prepare (double sampleRate)
{
    rate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    size = nextPowerOfTwo ((int) (rate * memorySeconds));
    mask = size - 1;
    memoryL.assign ((size_t) size, 0.0f);
    memoryR.assign ((size_t) size, 0.0f);
    reset();
}

void Granulator::reset (uint64_t seed)
{
    std::fill (memoryL.begin(), memoryL.end(), 0.0f);
    std::fill (memoryR.begin(), memoryR.end(), 0.0f);
    write = 0;
    for (auto& v : voice)
        v = {};
    random.reseed (seed);
    untilNext = 0.0;
    lastGridIndex = -1;
    pendingStart = -1.0;
    started = 0;
    level = 1.0f;
    for (auto* f : { &lowL, &lowR, &highL, &highR })
        f->reset();
    filterLow = filterHigh = -1.0f;
    dcL.reset();
    dcR.reset();
    toneL.set (9000.0f, (float) rate);
    toneR.set (9000.0f, (float) rate);
    toneL.reset();
    toneR.reset();
    lastL = lastR = 0.0f;
}

void Granulator::setTransport (double b, double tempo)
{
    if (tempo > 1.0 && tempo < 1000.0)
        bpm = tempo;
    if (b >= 0.0 && std::isfinite (b))
        beat = b;
}

int Granulator::activeGrains() const
{
    int n = 0;
    for (const auto& v : voice)
        n += v.active ? 1 : 0;
    return n;
}

void Granulator::burst (int count, const GrainSettings& s)
{
    for (int k = 0; k < count; ++k)
        startGrain (s);
}

int Granulator::view (View* out, int most) const
{
    int n = 0;
    for (const auto& v : voice)
    {
        if (! v.active || n >= most)
            continue;
        double ago = (double) write - v.readL;
        ago -= std::floor (ago / (double) size) * (double) size;
        const float progress = (float) v.age / (float) v.length;
        out[n++] = { (float) (ago / rate), progress, v.pan, v.semitones + v.glide * progress, v.step < 0.0 };
    }
    return n;
}

float Granulator::window (const Voice& v) const
{
    const float x = ((float) v.age + 0.5f) / (float) v.length;
    const float edge = 0.5f * v.taper;
    float t = 1.0f;
    if (x < edge)
        t = x / edge;
    else if (x > 1.0f - edge)
        t = (1.0f - x) / edge;
    else
        return 1.0f;
    return 0.5f - 0.5f * std::cos (pif * t);
}

void Granulator::startGrain (const GrainSettings& s)
{
    ++started;
    Voice* free = nullptr;
    int playing = 0;
    for (auto& v : voice)
    {
        if (v.active)
            ++playing;
        else if (free == nullptr)
            free = &v;
    }
    if (free == nullptr || playing >= std::clamp (s.voices, 1, maxVoices))
        return;   // as many grains as allowed are already playing: this one is skipped

    Voice& v = *free;
    const float semitones = quantise (s.pitch + s.pitchSpread * random.bipolar(), s.scale);
    const double ratio = std::pow (2.0, (double) std::clamp (semitones, -36.0f, 36.0f) / 12.0);
    const bool backwards = random.unit() < s.reverse;
    v.length = std::max (16, (int) (std::clamp (s.sizeMs, 1.0f, 2000.0f) * 0.001 * rate));
    v.age = 0;
    v.taper = 1.0f - 0.96f * std::clamp (s.shape, 0.0f, 1.0f);
    v.step = backwards ? -ratio : ratio;

    // How long ago the sound the grain starts on was heard. While the memory is being
    // written, a forward grain faster than real time catches up with the newest sound,
    // and a backward grain moves further into the past; keep both inside the memory.
    const double len = (double) v.length;
    const double writing = s.freeze ? 0.0 : 1.0;
    double ago = (double) (std::max (0.0f, s.positionMs) + std::max (0.0f, s.sprayMs) * random.unit()) * 0.001 * rate;
    const double lowest = 4.0, highest = (double) size - 8.0;
    const float glide = std::clamp (s.glide, -24.0f, 24.0f);
    v.glide = glide;
    v.stepScale = 1.0;
    if (glide == 0.0f)
    {
        const double change = (writing - v.step) * len;   // how much `ago` changes over the grain
        if (change < 0.0)
            ago = std::max (ago, lowest - change);
        if (std::max (ago, ago + change) > highest)
            ago = highest - std::max (0.0, change);
        if (ago < lowest)
        {
            // The grain is longer than the memory allows at this pitch: shorten it.
            ago = lowest;
            v.length = std::max (16, (int) ((highest - lowest) / std::max (1.0e-6, std::abs (writing - v.step))));
        }
    }
    else
    {
        // The speed changes as the grain slides, so look along it for how near and how
        // far back it reads, and shorten it until both fit.
        const double startStep = v.step;
        for (;;)
        {
            const double n = (double) v.length;
            const double mul = std::pow (2.0, (double) glide / 12.0 / n);
            const auto travelled = [&] (double t) { return startStep * (std::pow (mul, t) - 1.0) / (mul - 1.0); };
            double nearest = 0.0, furthest = 0.0;
            for (int k = 1; k <= 16; ++k)
            {
                const double t = n * (double) k / 16.0;
                const double d = writing * t - travelled (t);
                nearest = std::min (nearest, d);
                furthest = std::max (furthest, d);
            }
            if (furthest - nearest <= highest - lowest || v.length <= 16)
            {
                ago = std::clamp (ago, lowest - nearest, std::max (lowest - nearest, highest - furthest));
                v.stepScale = mul;
                break;
            }
            v.length = std::max (16, v.length / 2);
        }
    }
    v.readL = (double) write - ago;

    // Balance: the far side is turned down, the near side kept, so a centred grain
    // keeps the input's own stereo picture.
    const float pan = std::clamp (s.stereo, 0.0f, 1.0f) * random.bipolar();
    v.gainL = std::min (1.0f, 1.0f - pan);
    v.gainR = std::min (1.0f, 1.0f + pan);
    v.pan = pan;
    v.semitones = semitones;
    v.active = true;
}

void Granulator::process (const float* inL, const float* inR, float* outL, float* outR, int n, const GrainSettings& s)
{
    if (inR == nullptr)
        inR = inL;
    const float r = (float) rate;

    // Overlapping grains add up. Scale by the square root of how many play at once on
    // average, so changing density or size leaves the loudness about where it was.
    const double perSecond = s.sync ? 1.0 / (std::max (1.0e-3, s.gridBeats) * 60.0 / bpm) : (double) std::max (0.01f, s.density);
    const double overlap = std::min ((double) std::clamp (s.voices, 1, maxVoices), perSecond * s.sizeMs * 0.001);
    const float targetLevel = 1.0f / std::sqrt ((float) std::max (1.0, overlap));
    const float levelStep = (targetLevel - level) / (float) std::max (1, n);

    const bool lowOn = s.lowCut > 20.5f, highOn = s.highCut < 19900.0f;
    if (lowOn && std::abs (s.lowCut - filterLow) > 0.01f)
    {
        lowL.set (s.lowCut, 0.7071f, r);
        lowR.set (s.lowCut, 0.7071f, r);
        filterLow = s.lowCut;
    }
    if (highOn && std::abs (s.highCut - filterHigh) > 0.01f)
    {
        highL.set (s.highCut, 0.7071f, r);
        highR.set (s.highCut, 0.7071f, r);
        filterHigh = s.highCut;
    }

    const double beatsPerSample = bpm / 60.0 / rate;
    const float fb = std::clamp (s.feedback, 0.0f, 0.95f);
    const float* memL = memoryL.data();
    const float* memR = memoryR.data();

    for (int i = 0; i < n; ++i)
    {
        // When to start a grain.
        if (s.sync)
        {
            const double grid = std::max (1.0e-3, s.gridBeats);
            const auto index = (long long) std::floor (beat / grid);
            if (index != lastGridIndex)
            {
                lastGridIndex = index;
                const double interval = grid * 60.0 / bpm * rate;
                pendingStart = 0.5 * (double) s.jitter * random.unit() * interval;
            }
            if (pendingStart >= 0.0 && (pendingStart -= 1.0) < 0.0)
                startGrain (s);
        }
        else
        {
            lastGridIndex = -1;
            if ((untilNext -= 1.0) <= 0.0)
            {
                startGrain (s);
                const double interval = rate / std::max (0.01, (double) s.density);
                untilNext += interval * (1.0 + 0.9 * (double) s.jitter * (double) random.bipolar());
                untilNext = std::max (untilNext, 1.0);
            }
        }
        beat += beatsPerSample;

        float l = 0.0f, rr = 0.0f;
        for (auto& v : voice)
        {
            if (! v.active)
                continue;
            const float w = window (v);
            l += w * v.gainL * hermite (memL, mask, v.readL);
            rr += w * v.gainR * hermite (memR, mask, v.readL);
            v.readL += v.step;
            v.step *= v.stepScale;
            if (v.readL >= (double) size || v.readL < 0.0)
                v.readL -= std::floor (v.readL / (double) size) * (double) size;
            if (++v.age >= v.length)
                v.active = false;
        }
        level += levelStep;
        l *= level;
        rr *= level;

        if (lowOn)
        {
            l = lowL.tick (l).high;
            rr = lowR.tick (rr).high;
        }
        if (highOn)
        {
            l = highL.tick (l).low;
            rr = highR.tick (rr).low;
        }

        if (! s.freeze)
        {
            float wl = inL[i], wr = inR[i];
            if (fb > 0.0f)
            {
                wl += fb * softClip (toneL.tick (dcL.tick (lastL)));
                wr += fb * softClip (toneR.tick (dcR.tick (lastR)));
            }
            memoryL[(size_t) write] = wl;
            memoryR[(size_t) write] = wr;
            write = (write + 1) & mask;
        }
        lastL = l;
        lastR = rr;
        outL[i] = l;
        outR[i] = rr;
    }
    level = targetLevel;
}
} // namespace hh
