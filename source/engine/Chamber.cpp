// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Chamber.h"
#include "Params.h"

#include <algorithm>
#include <cmath>

namespace hh
{
namespace
{
// The room, in metres: an estimate, not a survey. Length runs from the Bar to the
// Speaker's chair, width across the floor between the benches.
constexpr float roomLength = 20.7f, roomWidth = 14.0f, roomHeight = 12.0f;
constexpr float speedOfSound = 343.0f;

// The tail's lines, in ms: spread around the room's mean free path (4V/S, about 29 ms).
const float lineMs[8] = { 17.3f, 21.9f, 26.1f, 29.7f, 33.4f, 37.9f, 42.7f, 48.1f };

struct Vec
{
    float x, y, z;
};
float norm (Vec v) { return std::sqrt (v.x * v.x + v.y * v.y + v.z * v.z); }

// Vowel formants for an adult male voice, Hz (F1, F2, F3), roughly as in Southern
// British English. Higher voices scale them up.
struct Vowel
{
    float f1, f2, f3;
};
const Vowel vowels[] = {
    { 280, 2250, 2890 },   // i  "fleece"
    { 400, 1920, 2560 },   // ɪ  "kit"
    { 550, 1770, 2490 },   // e  "dress"
    { 690, 1660, 2490 },   // æ  "trap"
    { 620, 1200, 2550 },   // ʌ  "strut"
    { 700, 1100, 2640 },   // ɑ  "palm"
    { 560, 900, 2500 },    // ɒ  "lot"
    { 450, 750, 2400 },    // ɔ  "thought"
    { 450, 1030, 2380 },   // ʊ  "foot"
    { 300, 940, 2300 },    // u  "goose"
    { 500, 1500, 2500 },   // ə  "comma"
    { 560, 1450, 2500 },   // ɜ  "nurse"
};
constexpr int vowelCount = (int) (sizeof (vowels) / sizeof (vowels[0]));
constexpr int kit = 1, schwa = 10;

inline float polyBlep (double t, double dt)
{
    if (t < dt)
    {
        const double u = t / dt;
        return (float) (u + u - u * u - 1.0);
    }
    if (t > 1.0 - dt)
    {
        const double u = (t - 1.0) / dt;
        return (float) (u * u + u + u + 1.0);
    }
    return 0.0f;
}

inline float glideCoefficient (float seconds, float samples, float rate)
{
    return 1.0f - std::exp (-samples / (std::max (1.0e-4f, seconds) * rate));
}

void hadamard8 (float* x)
{
    for (int h = 1; h < 8; h *= 2)
        for (int i = 0; i < 8; i += 2 * h)
            for (int j = i; j < i + h; ++j)
            {
                const float a = x[j], b = x[j + h];
                x[j] = a + b;
                x[j + h] = a - b;
            }
    constexpr float norm = 0.35355339f;   // 1 / sqrt (8)
    for (int i = 0; i < 8; ++i)
        x[i] *= norm;
}
} // namespace

// ChamberRoom -----------------------------------------------------------------

void ChamberRoom::prepare (double sampleRate)
{
    rate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    fr = (float) rate;
    const int earlySize = nextPowerOfTwo ((int) (0.25 * rate));
    early.assign ((size_t) earlySize, 0.0f);
    earlyMask = earlySize - 1;
    for (int k = 0; k < lines; ++k)
    {
        length[(size_t) k] = std::max (8, (int) (lineMs[k] * 0.001f * fr));
        line[(size_t) k].assign ((size_t) length[(size_t) k], 0.0f);
    }
    const int preSize = nextPowerOfTwo ((int) (0.12 * rate));
    preL.assign ((size_t) preSize, 0.0f);
    preR.assign ((size_t) preSize, 0.0f);
    preMask = preSize - 1;
    reset();
}

void ChamberRoom::reset()
{
    std::fill (early.begin(), early.end(), 0.0f);
    earlyPos = 0;
    for (int k = 0; k < lines; ++k)
    {
        std::fill (line[(size_t) k].begin(), line[(size_t) k].end(), 0.0f);
        pos[(size_t) k] = 0;
        highLoss[(size_t) k].reset();
        lowLoss[(size_t) k].reset();
    }
    std::fill (preL.begin(), preL.end(), 0.0f);
    std::fill (preR.begin(), preR.end(), 0.0f);
    prePos = 0;
    earlyToneL.reset();
    earlyToneR.reset();
    placedSeat = placedOccupancy = -1.0f;
}

float ChamberRoom::seconds (float decay, float occupancy)
{
    // About 1.25 s empty and 0.8 s packed, by ear, then scaled by Decay.
    const float base = 1.25f - 0.45f * std::clamp (occupancy, 0.0f, 1.0f);
    return base * 0.5f * std::pow (5.0f, std::clamp (decay, 0.0f, 1.0f));
}

void ChamberRoom::placeListener (float seat, float occupancy)
{
    placedSeat = seat;
    placedOccupancy = occupancy;

    // Someone speaking at the Dispatch Box, heard from a front bench across the floor
    // or, further along, from the gallery above the Bar.
    const Vec source { roomLength * 0.55f, roomWidth * 0.5f - 1.3f, 1.6f };
    const Vec front { roomLength * 0.5f, roomWidth * 0.5f + 3.2f, 1.2f };
    const Vec gallery { 1.6f, roomWidth * 0.5f, 8.0f };
    const Vec ear { front.x + seat * (gallery.x - front.x), front.y + seat * (gallery.y - front.y), front.z + seat * (gallery.z - front.z) };
    const Vec facing { source.x - ear.x, source.y - ear.y, 0.0f };
    const float facingLength = std::max (0.01f, std::sqrt (facing.x * facing.x + facing.y * facing.y));
    const float direct = norm ({ source.x - ear.x, source.y - ear.y, source.z - ear.z });

    // Oak panels and galleries on the walls; carpet, leather and people below; timber above.
    const float wall = 0.82f;
    const float floorAbsorbs = 0.35f + 0.4f * occupancy;
    const float vertical = std::sqrt (std::sqrt (1.0f - floorAbsorbs) * 0.85f);

    taps.clear();
    const float sizes[3] = { roomLength, roomWidth, roomHeight };
    const float from[3] = { source.x, source.y, source.z };
    for (int ix = -1; ix <= 1; ++ix)
        for (int px = 0; px < 2; ++px)
            for (int iy = -1; iy <= 1; ++iy)
                for (int py = 0; py < 2; ++py)
                    for (int iz = -1; iz <= 1; ++iz)
                        for (int pz = 0; pz < 2; ++pz)
                        {
                            const int order[3] = { std::abs (2 * ix - px), std::abs (2 * iy - py), std::abs (2 * iz - pz) };
                            if (order[0] + order[1] + order[2] == 0)
                                continue;   // the direct sound is the dry signal
                            const int i[3] = { ix, iy, iz }, p[3] = { px, py, pz };
                            float at[3];
                            for (int a = 0; a < 3; ++a)
                                at[a] = (float) (1 - 2 * p[a]) * from[a] + 2.0f * (float) i[a] * sizes[a];
                            const Vec d { at[0] - ear.x, at[1] - ear.y, at[2] - ear.z };
                            const float distance = norm (d);
                            const float delaySeconds = (distance - direct) / speedOfSound;
                            if (delaySeconds <= 0.0f || delaySeconds > 0.2f)
                                continue;
                            float gain = direct / distance;
                            gain *= std::pow (wall, (float) (order[0] + order[1])) * std::pow (vertical, (float) order[2]);
                            // Left or right of where the listener faces.
                            const float side = (facing.x * d.y - facing.y * d.x) / (facingLength * std::max (0.01f, distance));
                            const float pan = std::clamp (-0.9f * side, -1.0f, 1.0f);
                            taps.push_back ({ std::max (1, (int) (delaySeconds * fr)), gain * std::sqrt (0.5f * (1.0f - pan)),
                                              gain * std::sqrt (0.5f * (1.0f + pan)) });
                        }
    std::sort (taps.begin(), taps.end(), [] (const Tap& a, const Tap& b) { return a.gainL + a.gainR > b.gainL + b.gainR; });
    if (taps.size() > 40)
        taps.resize (40);
    // The reflections are louder close to the floor than up in the gallery.
    float energy = 0.0f;
    for (const auto& t : taps)
        energy += t.gainL * t.gainL + t.gainR * t.gainR;
    const float scale = (0.75f - 0.3f * seat) / std::sqrt (std::max (1.0e-6f, 0.5f * energy));
    for (auto& t : taps)
    {
        t.gainL *= scale;
        t.gainR *= scale;
    }
    predelay = std::clamp ((int) ((direct / speedOfSound + 0.012f) * fr), 1, preMask);
}

void ChamberRoom::process (float* l, float* r, int n, float decay, float seat, float occupancy)
{
    seat = std::clamp (seat, 0.0f, 1.0f);
    occupancy = std::clamp (occupancy, 0.0f, 1.0f);
    if (std::abs (seat - placedSeat) > 0.01f || std::abs (occupancy - placedOccupancy) > 0.01f)
        placeListener (seat, occupancy);

    const float rt = seconds (decay, occupancy);
    std::array<float, lines> g {};
    for (int k = 0; k < lines; ++k)
    {
        g[(size_t) k] = std::pow (10.0f, -3.0f * (float) length[(size_t) k] / (rt * fr));
        highLoss[(size_t) k].set (9500.0f - 6000.0f * occupancy, fr);
        lowLoss[(size_t) k].set (180.0f, fr);
    }
    earlyToneL.set (7000.0f - 3000.0f * occupancy, fr);
    earlyToneR.set (7000.0f - 3000.0f * occupancy, fr);
    // The tail is quieter, relative to the reflections, the closer you sit.
    const float lateGain = 0.22f + 0.18f * seat;

    for (int i = 0; i < n; ++i)
    {
        const float inL = l[i], inR = r[i];

        // Early reflections, from the middle of the input.
        early[(size_t) earlyPos] = 0.5f * (inL + inR);
        float eL = 0.0f, eR = 0.0f;
        for (const auto& t : taps)
        {
            const float x = early[(size_t) ((earlyPos - t.delay) & earlyMask)];
            eL += t.gainL * x;
            eR += t.gainR * x;
        }
        earlyPos = (earlyPos + 1) & earlyMask;

        // The tail, after the sound has crossed the room.
        preL[(size_t) prePos] = inL;
        preR[(size_t) prePos] = inR;
        const float dl = preL[(size_t) ((prePos - predelay) & preMask)];
        const float dr = preR[(size_t) ((prePos - predelay) & preMask)];
        prePos = (prePos + 1) & preMask;

        float o[lines];
        for (int k = 0; k < lines; ++k)
        {
            float x = line[(size_t) k][(size_t) pos[(size_t) k]];
            x = highLoss[(size_t) k].tick (x);
            x -= 0.05f * lowLoss[(size_t) k].tick (x);   // the panels take some low mids each time round
            o[k] = x * g[(size_t) k];
        }
        float h[lines];
        std::copy (o, o + lines, h);
        hadamard8 (h);
        for (int k = 0; k < lines; ++k)
        {
            line[(size_t) k][(size_t) pos[(size_t) k]] = h[k] + 0.35f * (k < 4 ? dl : dr);
            if (++pos[(size_t) k] >= length[(size_t) k])
                pos[(size_t) k] = 0;
        }
        const float lateL = o[0] + o[2] + o[4] + o[6] - 0.3f * (o[1] + o[5]);
        const float lateR = o[1] + o[3] + o[5] + o[7] - 0.3f * (o[2] + o[6]);

        l[i] = earlyToneL.tick (eL) + lateGain * lateL;
        r[i] = earlyToneR.tick (eR) + lateGain * lateR;
    }
}

// Crowd -----------------------------------------------------------------------

void Crowd::prepare (double sampleRate)
{
    rate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    fr = (float) rate;
    room.prepare (rate);
    mixL.assign (64, 0.0f);
    mixR.assign (64, 0.0f);
    roomL.assign (64, 0.0f);
    roomR.assign (64, 0.0f);
    reset();
}

void Crowd::reset (uint64_t seed)
{
    random.reseed (seed * 7919 + 17);
    for (auto* group : { &talker, &caller })
        for (auto& v : *group)
            v = Voice {};
    bedLowL.reset();
    bedLowR.reset();
    bedHighL.reset();
    bedHighR.reset();
    bedLowL.set (2600.0f, 0.7071f, fr);
    bedLowR.set (2600.0f, 0.7071f, fr);
    bedHighL.set (260.0f, 0.7071f, fr);
    bedHighR.set (260.0f, 0.7071f, fr);
    for (auto& w : wobble)
        w.reset (0.5f);
    wobbleTarget.fill (0.5f);
    wobbleCount = 0;
    brownL.reset();
    brownR.reset();
    brownL.set (90.0f, fr);
    brownR.set (90.0f, fr);
    rumbleLow.reset();
    thudLow.reset();
    paperHigh.reset();
    rumbleLow.set (220.0f, 0.7071f, fr);
    thudLow.set (160.0f, 1.2f, fr);
    paperHigh.set (2800.0f, 0.9f, fr);
    thud = paper = 0.0f;
    thudDecay = std::exp (-1.0f / (0.09f * fr));
    paperDecay = std::exp (-1.0f / (0.035f * fr));
    nextThud = (int) (fr * 0.7f);
    nextPaper = (int) (fr * 1.1f);
    present = 0.0f;
    energy = 0.5f;
    swellLevel = 0.0f;
    swellHold = 0;
    sinceSwell = 1 << 30;
    swells = 0;
    lastSwellButton = false;
    murmurNow = rumbleNow = callsNow = 0.0f;
    levelNow = -1.0f;
    room.reset();
}

void Crowd::seat (Voice& v, bool anywhere)
{
    // Listening from the Bar, looking towards the Speaker's chair: the benches run away
    // on both sides, nearer rows wider in the picture than the far end.
    if (anywhere)
        v.side = random.unit() < 0.5f ? -1 : 1;
    v.row = std::min (4, (int) (random.unit() * 5.0f));
    v.x = 0.06f + 0.86f * random.unit();
    const float width = (0.3f + 0.12f * (float) v.row) * (1.0f - 0.55f * v.x);
    const float pan = std::clamp ((float) v.side * width, -1.0f, 1.0f);
    v.gainL = std::sqrt (0.5f * (1.0f - pan));
    v.gainR = std::sqrt (0.5f * (1.0f + pan));
    v.distanceGain = 1.0f / (1.0f + 2.2f * v.x + 0.15f * (float) v.row);
}

void Crowd::startTalker (Voice& v)
{
    v = Voice {};
    v.active = true;
    seat (v, true);
    const bool high = random.unit() < 0.4f;
    v.f0Base = high ? 165.0f + 75.0f * random.unit() : 85.0f + 65.0f * random.unit();
    v.formantScale = (high ? 1.16f : 1.0f) * (0.96f + 0.08f * random.unit());
    v.f0 = v.f0Target = v.f0Base;
    v.phase = random.unit();
    v.stage = 0;   // a pause first, so they don't all start together
    v.samplesLeft = (int) (fr * (0.05f + 1.0f * random.unit()));
    v.syllablesLeft = 0;
    v.effort = 0.0f;
    v.now = v.target = { 500.0f * v.formantScale, 1500.0f * v.formantScale, 2500.0f * v.formantScale };
    v.tilt.set (900.0f, fr);
    v.noiseTone.set (5200.0f, 0.8f, fr);
}

void Crowd::nextSyllable (Voice& v)
{
    if (v.stage == 1 && v.syllablesLeft <= 0)
    {
        // End of a phrase: a breath.
        v.stage = 0;
        v.ampTarget = 0.0f;
        v.breathTarget = 0.0f;
        v.samplesLeft = (int) (fr * (0.25f + 1.15f * random.unit()));
        return;
    }
    if (v.stage == 0)
        v.syllablesLeft = 4 + (int) (random.unit() * 11.0f);
    v.stage = 1;
    --v.syllablesLeft;
    v.samplesLeft = (int) (fr * (0.11f + 0.17f * random.unit()));
    const auto& w = vowels[std::min (vowelCount - 1, (int) (random.unit() * (float) vowelCount))];
    v.target = { w.f1 * v.formantScale, w.f2 * v.formantScale, w.f3 * v.formantScale };
    // Each phrase starts higher and falls, with a little movement from word to word.
    const float semitones = 0.25f * (float) v.syllablesLeft - 1.0f + 2.0f * random.bipolar();
    v.f0Target = v.f0Base * std::pow (2.0f, semitones / 12.0f);
    v.ampTarget = 0.5f + 0.5f * random.unit();
    // A dip at the start of each syllable, as a consonant would make, and sometimes a hiss.
    v.amp *= 0.35f;
    v.breath = random.unit() < 0.35f ? 0.5f + 0.4f * random.unit() : 0.0f;
    v.breathTarget = 0.0f;
}

namespace
{
// Vowels as above, then nasals: 12 /m/, 13 /n/.
const Vowel nasals[] = { { 250, 1100, 2300 }, { 250, 1700, 2600 } };
Vowel formantsOf (int index)
{
    if (index >= vowelCount)
        return nasals[std::min (1, index - vowelCount)];
    return vowels[std::clamp (index, 0, vowelCount - 1)];
}
constexpr int i_ = 0, ih = 1, eh = 2, ae = 3, ah = 5, foot = 8, oo = 9, uh = 10, m_ = 12, n_ = 13;

using S = float;
struct Piece
{
    int from, to;
    S seconds, spread, start, end, voiced, breath, hiss, hissHz;
};
// Each call, sound by sound. Pitch in semitones above the caller's own voice.
const Piece hearWord[] = {
    { ih, ih, 0.06f, 0.03f, 0, 0, 0.08f, 0.85f, 0, 0 },          // h
    { ih, ih, 0.11f, 0.05f, 0, 3, 1.0f, 0.12f, 0, 0 },            // ear
    { ih, uh, 0.20f, 0.10f, 3, -1, 0.5f, 0.08f, 0, 0 },           //   -uh
    { uh, uh, 0.10f, 0.10f, -1, -1, 0, 0, 0, 0 },                 // gap
};
const Piece shameWord[] = {
    { eh, eh, 0.13f, 0.04f, 2, 2, 0, 0, 0.9f, 2800 },             // sh
    { eh, eh, 0.08f, 0.03f, 2, 5, 1.0f, 0.05f, 0, 0 },            // a-
    { eh, ih, 0.20f, 0.10f, 5, 0, 0.9f, 0.03f, 0, 0 },            //   -i
    { m_, m_, 0.13f, 0.05f, 0, -3, 0.4f, 0, 0, 0 },               // m
    { uh, uh, 0.16f, 0.12f, -3, -3, 0, 0, 0, 0 },                 // gap
};
const Piece ahaWord[] = {
    { ah, ah, 0.13f, 0.05f, -1, -2, 0.9f, 0.1f, 0, 0 },           // a
    { ah, ah, 0.07f, 0.02f, -2, -2, 0.05f, 0.8f, 0, 0 },          // h
    { ah, ah, 0.30f, 0.15f, -2, 5, 1.0f, 0.08f, 0, 0 },           // a!
    { ah, ah, 0.12f, 0.10f, 5, 5, 0, 0, 0, 0 },
};
const Piece oohWord[] = {
    { oo, oo, 0.35f, 0.20f, -2, 5, 0.7f, 0.15f, 0, 0 },           // a long, mocking rise
    { oo, foot, 0.60f, 0.40f, 5, -3, 0.8f, 0.1f, 0, 0 },          // and fall
    { foot, foot, 0.30f, 0.10f, -3, -6, 0, 0.05f, 0, 0 },
};
const Piece answerWords[] = {
    { ae, ae, 0.14f, 0.04f, 3, 4, 1.0f, 0.05f, 0, 0 },            // AN-
    { n_, n_, 0.07f, 0.02f, 4, 3, 0.4f, 0, 0, 0 },
    { uh, uh, 0.08f, 0.02f, 3, 3, 0, 0, 0.8f, 5500 },             // -s
    { uh, uh, 0.08f, 0.03f, 2, 1, 0.7f, 0.05f, 0, 0 },            //   -wer
    { uh, uh, 0.05f, 0.01f, 1, 1, 0.3f, 0, 0.25f, 4500 },         // th-
    { uh, uh, 0.06f, 0.02f, 1, 1, 0.6f, 0, 0, 0 },                //   -e
    { uh, uh, 0.03f, 0.01f, 1, 1, 0, 0, 0, 0 },                   // (closure)
    { oo, oo, 0.04f, 0.01f, 1, 1, 0, 0, 0.9f, 2000 },             // k
    { oo, eh, 0.17f, 0.05f, 5, 6, 1.0f, 0.05f, 0, 0 },            //   -WES-
    { eh, eh, 0.08f, 0.02f, 6, 6, 0, 0, 0.9f, 5500 },             //   -s
    { uh, uh, 0.10f, 0.02f, 3, 3, 0, 0, 0.9f, 3200 },             // -ch
    { uh, uh, 0.08f, 0.02f, 2, 0, 0.8f, 0, 0, 0 },                //   -o
    { n_, n_, 0.12f, 0.04f, 0, -3, 0.45f, 0, 0, 0 },              //   -n
    { uh, uh, 0.30f, 0.20f, -3, -3, 0, 0, 0, 0 },
};
const Piece yeahWord[] = {
    { i_, i_, 0.05f, 0.02f, 0, 2, 0.7f, 0, 0, 0 },                // y
    { i_, eh, 0.08f, 0.02f, 2, 5, 1.0f, 0.05f, 0, 0 },            // ea-
    { eh, uh, 0.45f, 0.35f, 5, -2, 1.0f, 0.05f, 0, 0 },           //   -aaah
    { uh, uh, 0.15f, 0.10f, -2, -2, 0, 0, 0, 0 },
};
template <size_t N>
int append (std::array<Crowd::Segment, Crowd::maxSegments>& to, int at, const Piece (&from)[N], float lift)
{
    for (const auto& p : from)
    {
        if (at >= Crowd::maxSegments)
            break;
        to[(size_t) at++] = { p.from, p.to, p.seconds, p.spread, p.start + lift, p.end + lift, p.voiced, p.breath, p.hiss, p.hissHz };
    }
    return at;
}
} // namespace

void Crowd::writeScript (Voice& v, int call)
{
    int n = 0;
    const float r = random.unit();
    switch ((Call) call)
    {
        case Call::shame:
            n = append (v.script, n, shameWord, 0.0f);
            if (r < 0.6f)
                n = append (v.script, n, shameWord, 1.0f);
            break;
        case Call::aha: n = append (v.script, n, ahaWord, 0.0f); break;
        case Call::ooh: n = append (v.script, n, oohWord, 0.0f); break;
        case Call::answer:
            n = append (v.script, n, answerWords, 0.0f);
            if (r < 0.35f)
                n = append (v.script, n, answerWords, 1.5f);   // and again, louder
            break;
        case Call::yeah:
            n = append (v.script, n, yeahWord, 0.0f);
            if (r < 0.3f)
                n = append (v.script, n, yeahWord, -1.0f);
            break;
        case Call::hearHear:
        case Call::mixed:
        case Call::count:
        default:
        {
            const int words = r < 0.3f ? 3 : 2;   // "hear, hear", and sometimes once more
            for (int w = 0; w < words; ++w)
                n = append (v.script, n, hearWord, w == words - 1 ? -1.0f : 0.0f);
            // The last one falls further and trails off.
            if (n >= 2)
            {
                v.script[(size_t) n - 2].endSemitones -= 3.0f;
                v.script[(size_t) n - 2].seconds += 0.08f;
                v.script[(size_t) n - 2].voiced = 0.0f;
            }
            break;
        }
    }
    v.scriptLength = n;
}

void Crowd::startCaller (Voice& v, int call, float strength, float delaySeconds)
{
    v = Voice {};
    v.active = true;
    seat (v, false);
    const bool high = random.unit() < 0.35f;
    // Calling out raises the voice.
    v.f0Base = (high ? 190.0f + 70.0f * random.unit() : 115.0f + 55.0f * random.unit()) * (1.0f + 0.12f * strength);
    v.formantScale = (high ? 1.16f : 1.0f) * (0.96f + 0.08f * random.unit());
    v.f0 = v.f0Target = v.f0Base;
    v.phase = random.unit();
    v.effort = 0.55f + 0.45f * strength;
    v.stage = 0;   // waiting to join in
    v.samplesLeft = std::max (1, (int) (delaySeconds * fr));
    writeScript (v, call);
    v.now = v.target = { 500.0f * v.formantScale, 1500.0f * v.formantScale, 2500.0f * v.formantScale };
    v.tilt.set (1400.0f + 2600.0f * v.effort, fr);
    v.noiseTone.set (4200.0f, 0.7f, fr);
}

void Crowd::nextSegment (Voice& v)
{
    if (v.stage >= v.scriptLength)
    {
        v.active = false;
        return;
    }
    const auto& s = v.script[(size_t) v.stage++];
    const auto a = formantsOf (s.from), b = formantsOf (s.to);
    v.now = { a.f1 * v.formantScale, a.f2 * v.formantScale, a.f3 * v.formantScale };
    v.target = { b.f1 * v.formantScale, b.f2 * v.formantScale, b.f3 * v.formantScale };
    const float seconds = s.seconds + s.spread * random.unit();
    v.samplesLeft = std::max (1, (int) (seconds * fr));
    v.segmentGlide = seconds * 0.4f;
    v.f0 = v.f0Base * std::pow (2.0f, s.startSemitones / 12.0f);
    v.f0Target = v.f0Base * std::pow (2.0f, s.endSemitones / 12.0f);
    v.ampTarget = s.voiced;
    v.breathTarget = s.breath;
    v.hissTarget = s.hiss;
    if (s.hiss > 0.0f)
        v.noiseTone.set (s.hissHz, 1.1f, fr);
}

void Crowd::startSwell (float strength, int call)
{
    strength = std::clamp (strength, 0.0f, 1.0f);
    if (call < 0)
        call = callSetting;
    const bool mixed = call <= 0 || call >= (int) Call::count;
    if (mixed)
    {
        // Mostly approval, with jeers and mockery now and then.
        const float r = random.unit();
        call = r < 0.35f ? (int) Call::hearHear : r < 0.5f ? (int) Call::yeah : r < 0.65f ? (int) Call::ooh
             : r < 0.8f ? (int) Call::shame : r < 0.9f ? (int) Call::aha : (int) Call::answer;
    }
    ++swells;
    sinceSwell = 0;
    swellHold = (int) (fr * (0.8f + 0.8f * strength));
    // A whole side joins a "hear, hear" or an "ooh"; only a few shout the question.
    float share = 1.0f, spread = 0.6f;
    switch ((Call) call)
    {
        case Call::shame: share = 0.6f; break;
        case Call::aha: share = 0.35f; spread = 0.3f; break;
        case Call::ooh: spread = 0.2f; break;
        case Call::answer: share = 0.15f; spread = 0.8f; break;
        case Call::yeah: share = 0.8f; break;
        default: break;
    }
    // Mostly from one side of the House.
    const int side = random.unit() < 0.5f ? -1 : 1;
    const int wanted = std::max (1, (int) std::round ((0.35f + 0.65f * strength) * share * (float) callers));
    int started = 0;
    const auto join = [&] (int what, float delay, int fromSide)
    {
        for (auto& v : caller)
            if (! v.active)
            {
                startCaller (v, what, strength, delay);
                v.side = random.unit() < 0.8f ? fromSide : -fromSide;
                seat (v, false);
                return true;
            }
        return false;
    };
    for (; started < wanted; ++started)
        if (! join (call, spread * random.unit() * random.unit() + 0.05f * (float) started / (float) callers, side))
            break;
    // In Mixed, the other side sometimes answers back.
    if (mixed && random.unit() < 0.5f)
    {
        const int other[] = { (int) Call::shame, (int) Call::answer, (int) Call::aha, (int) Call::yeah };
        const int heckle = other[random.next() % 4];
        const int hecklers = 1 + (int) (random.unit() * 2.0f);
        for (int k = 0; k < hecklers; ++k)
            join (heckle, 0.3f + 0.7f * random.unit(), -side);
    }
}

void Crowd::updateFilters (Voice& v, float glide)
{
    v.now.f1 += glide * (v.target.f1 - v.now.f1);
    v.now.f2 += glide * (v.target.f2 - v.now.f2);
    v.now.f3 += glide * (v.target.f3 - v.now.f3);
    v.f0 += glide * (v.f0Target - v.f0);
    // Louder voices open up: wider, higher first formant.
    const float f1 = v.now.f1 * (1.0f + 0.12f * v.effort);
    v.r1.set (f1, f1 / 90.0f, fr);
    v.r2.set (v.now.f2, v.now.f2 / 110.0f, fr);
    v.r3.set (v.now.f3, v.now.f3 / 160.0f, fr);
}

float Crowd::voiceSample (Voice& v, float noise)
{
    const double dt = (double) v.f0 / rate;
    v.phase += dt;
    if (v.phase >= 1.0)
        v.phase -= 1.0;
    const float saw = (float) (2.0 * v.phase - 1.0) - polyBlep (v.phase, dt);
    const float source = v.tilt.tick (saw);
    const float hiss = v.noiseTone.tick (noise).band;
    const float excite = source * v.amp * (2.2f + 1.5f * v.effort) + v.breath * (0.6f * noise + 0.5f * hiss);
    const auto a = v.r1.tick (excite), b = v.r2.tick (excite), c = v.r3.tick (excite);
    // Band outputs peak at Q; take that back out so each formant has its own weight.
    return a.band * (90.0f / v.now.f1) + 0.55f * b.band * (110.0f / v.now.f2) + 0.3f * c.band * (160.0f / v.now.f3)
         + 0.5f * v.hiss * hiss;
}

void Crowd::process (float* l, float* r, int n, const CrowdSettings& s)
{
    if (n <= 0)
        return;
    if ((int) mixL.size() < n)
    {
        mixL.resize ((size_t) n);
        mixR.resize ((size_t) n);
        roomL.resize ((size_t) n);
        roomR.resize ((size_t) n);
    }
    const float block = (float) n;
    const float membersShare = std::clamp ((float) s.members / 650.0f, 0.0f, 1.0f);

    // Is the House listening? It fills while you play and empties when you stop.
    const bool playing = s.drive > 0.08f;
    const float presentTarget = s.keep || playing ? 1.0f : 0.0f;
    present += (presentTarget - present) * glideCoefficient (presentTarget > present ? 0.8f : 2.0f, block, fr);
    if (present < 1.0e-4f && presentTarget == 0.0f)
        present = 0.0f;
    const float energyTarget = (1.0f - s.react) * 0.5f + s.react * s.drive;
    energy += (energyTarget - energy) * glideCoefficient (0.5f, block, fr);

    callSetting = s.call;
    // Swells: the switch, hard accents, and now and then at random.
    sinceSwell = std::min (sinceSwell + n, 1 << 30);
    if (s.swell && ! lastSwellButton)
        startSwell (0.9f);
    lastSwellButton = s.swell;
    const bool rested = (float) sinceSwell > 2.5f * fr;
    if (rested && s.accent && present > 0.3f && s.react > 0.0f)
    {
        const float threshold = 1.0f - 0.75f * s.react;
        if (s.accentStrength > threshold && s.drive > 0.3f && random.unit() < 0.6f)
            startSwell (0.5f + 0.5f * s.accentStrength);
    }
    if (rested && s.swellsPerMinute > 0.0f && present > 0.2f && random.unit() < s.swellsPerMinute / 60.0f * block / fr)
        startSwell (0.35f + 0.5f * random.unit());
    if (swellHold > 0)
    {
        swellHold -= n;
        swellLevel += (1.0f - swellLevel) * glideCoefficient (0.35f, block, fr);
    }
    else
        swellLevel -= swellLevel * glideCoefficient (1.8f, block, fr);

    // Talkers: more of them the fuller and livelier the House.
    const int wanted = present > 0.02f ? std::clamp ((int) std::round ((4.0f + 20.0f * membersShare) * (0.45f + 0.55f * energy) * std::min (1.0f, 1.5f * present)), 0, talkers) : 0;
    const float glide = glideCoefficient (0.03f, block, fr);
    for (int k = 0; k < talkers; ++k)
    {
        auto& v = talker[(size_t) k];
        if (! v.active && k < wanted)
            startTalker (v);
        if (v.active)
        {
            if (v.samplesLeft <= 0)
            {
                if (v.stage == 1 && v.syllablesLeft <= 0 && k >= wanted)
                    v.active = false;   // finished what they were saying, and nobody replaces them
                else
                    nextSyllable (v);
            }
            if (v.active)
            {
                v.breath += (v.breathTarget - v.breath) * glideCoefficient (0.04f, block, fr);
                updateFilters (v, glide);
            }
        }
    }
    for (auto& v : caller)
        if (v.active)
        {
            if (v.samplesLeft <= 0)
                nextSegment (v);
            if (v.active)
            {
                v.breath += (v.breathTarget - v.breath) * glideCoefficient (0.015f, block, fr);
                v.hiss += (v.hissTarget - v.hiss) * glideCoefficient (0.01f, block, fr);
                updateFilters (v, glideCoefficient (v.segmentGlide, block, fr));
            }
        }

    // Slow, syllable-rate movement in the far crowd.
    for (size_t k = 0; k < wobble.size(); ++k)
        wobble[k].set (5.0f, fr / block);
    if ((wobbleCount += n) > (int) (fr * 0.09f))
    {
        wobbleCount = 0;
        wobbleTarget[(size_t) (random.next() % wobbleTarget.size())] = 0.15f + 0.85f * random.unit();
    }
    float bedMove = 0.0f;
    for (size_t k = 0; k < wobble.size(); ++k)
        bedMove += wobble[k].tick (wobbleTarget[k]);
    bedMove *= 0.25f;

    const float murmurTarget = s.murmur * present * (0.35f + 0.65f * energy) * (1.0f + 0.5f * swellLevel);
    const float rumbleTarget = s.rumble * present * (0.5f + 0.5f * energy) * (1.0f + 0.8f * swellLevel);
    const float callsTarget = s.calls;
    const float levelTarget = s.level;
    if (levelNow < 0.0f)
        levelNow = levelTarget;
    const float step = 1.0f / block;
    const float murmurStep = (murmurTarget - murmurNow) * step, rumbleStep = (rumbleTarget - rumbleNow) * step;
    const float callsStep = (callsTarget - callsNow) * step, levelStep = (levelTarget - levelNow) * step;
    const float bed = 0.35f * (0.3f + 0.7f * membersShare) * (0.4f + energy);
    const float ampGlide = glideCoefficient (0.012f, 1.0f, fr);
    const float thudsPerSecond = (0.3f + 1.6f * membersShare) * (0.4f + energy) * (1.0f + 2.0f * swellLevel);

    for (int i = 0; i < n; ++i)
    {
        murmurNow += murmurStep;
        rumbleNow += rumbleStep;
        callsNow += callsStep;
        float outL = 0.0f, outR = 0.0f;

        if (murmurNow > 1.0e-5f)
        {
            for (auto& v : talker)
                if (v.active)
                {
                    v.amp += (v.ampTarget - v.amp) * ampGlide;
                    const float x = voiceSample (v, random.bipolar()) * v.distanceGain * murmurNow * 0.16f;
                    outL += x * v.gainL;
                    outR += x * v.gainR;
                    --v.samplesLeft;
                }
            const float nl = random.bipolar(), nr = random.bipolar();
            outL += bed * murmurNow * bedMove * bedLowL.tick (bedHighL.tick (nl).high).low;
            outR += bed * murmurNow * bedMove * bedLowR.tick (bedHighR.tick (nr).high).low;
        }
        else
            for (auto& v : talker)
                if (v.active)
                    v.samplesLeft -= 1;

        for (auto& v : caller)
            if (v.active)
            {
                v.amp += (v.ampTarget - v.amp) * ampGlide;
                if (v.stage > 0)
                {
                    const float x = voiceSample (v, random.bipolar()) * v.distanceGain * callsNow * 0.2f;
                    outL += x * v.gainL;
                    outR += x * v.gainR;
                }
                --v.samplesLeft;
            }

        if (rumbleNow > 1.0e-5f)
        {
            // A low bed, thuds of members sitting and standing, and papers.
            const float b1 = brownL.tick (random.bipolar()), b2 = brownR.tick (random.bipolar());
            if (--nextThud <= 0)
            {
                thud = 0.5f + 0.5f * random.unit();
                thudPan = 0.8f * random.bipolar();
                nextThud = (int) (fr * (0.1f + 2.0f * random.unit()) / std::max (0.05f, thudsPerSecond));
            }
            if (--nextPaper <= 0)
            {
                paper = 0.3f + 0.7f * random.unit();
                paperPan = 0.9f * random.bipolar();
                nextPaper = (int) (fr * (0.15f + 2.5f * random.unit()) / std::max (0.05f, thudsPerSecond));
            }
            const float t = thudLow.tick (thud * random.bipolar()).low;
            const float p = paperHigh.tick (paper * random.bipolar() * (random.unit() < 0.3f ? 1.0f : 0.2f)).band;
            thud *= thudDecay;
            paper *= paperDecay;
            const float lowBed = rumbleLow.tick (3.5f * (b1 + b2)).low;
            outL += rumbleNow * (lowBed + 1.6f * t * (1.0f - thudPan) + 0.25f * p * (1.0f - paperPan));
            outR += rumbleNow * (lowBed + 1.6f * t * (1.0f + thudPan) + 0.25f * p * (1.0f + paperPan));
        }
        mixL[(size_t) i] = outL;
        mixR[(size_t) i] = outR;
    }

    // Into the room, then out at the Crowd level.
    std::copy (mixL.begin(), mixL.begin() + n, roomL.begin());
    std::copy (mixR.begin(), mixR.begin() + n, roomR.begin());
    room.process (roomL.data(), roomR.data(), n, 0.4f, 0.35f, 0.85f);
    const float d = std::clamp (s.distance, 0.0f, 1.0f);
    const float near = 1.0f - 0.8f * d, far = 0.4f + 1.4f * d;
    for (int i = 0; i < n; ++i)
    {
        levelNow += levelStep;
        const float g = levelNow * levelNow;   // the control feels even across its range
        l[i] += g * (near * mixL[(size_t) i] + far * roomL[(size_t) i]);
        r[i] += g * (near * mixR[(size_t) i] + far * roomR[(size_t) i]);
    }
    levelNow = levelTarget;
    murmurNow = murmurTarget;
    rumbleNow = rumbleTarget;
    callsNow = callsTarget;
}

int Crowd::view (View* out, int most) const
{
    int n = 0;
    for (const auto& v : talker)
        if (v.active && v.stage == 1 && n < most)
            out[n++] = { v.x, std::min (1.0f, v.amp * murmurNow * 1.4f), v.side, v.row, false };
    for (const auto& v : caller)
        if (v.active && v.stage > 0 && n < most)
            out[n++] = { v.x, std::min (1.0f, v.amp * std::max (0.2f, callsNow)), v.side, v.row, true };
    return n;
}
} // namespace hh
