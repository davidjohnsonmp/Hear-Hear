// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Modulators.h"

#include <cstdio>
#include <sstream>

namespace hh
{
namespace
{
float bend (float t, float curve)
{
    curve = std::clamp (curve, -1.0f, 1.0f);
    if (std::abs (curve) < 1.0e-3f)
        return t;
    const float k = -6.0f * curve;   // above 0 rises early
    return (std::exp (k * t) - 1.0f) / (std::exp (k) - 1.0f);
}
} // namespace

// Shape ---------------------------------------------------------------------

float Shape::at (float phase) const
{
    if (count <= 0)
        return 0.0f;
    if (count == 1)
        return points[0].y;
    phase -= std::floor (phase);
    // The segment that holds `phase`, counting the one that wraps round from the last
    // point to the first.
    int i = count - 1;
    for (int k = 0; k < count; ++k)
        if (points[(size_t) k].x > phase)
        {
            i = k - 1;
            break;
        }
    const Point* a;
    const Point* b;
    float x0, x1;
    if (i < 0)
    {
        a = &points[(size_t) count - 1];
        b = &points[0];
        x0 = a->x - 1.0f;
        x1 = b->x;
    }
    else
    {
        a = &points[(size_t) i];
        b = &points[(size_t) (i + 1 < count ? i + 1 : 0)];
        x0 = a->x;
        x1 = i + 1 < count ? b->x : b->x + 1.0f;
    }
    const float span = x1 - x0;
    const float t = span > 1.0e-6f ? std::clamp ((phase - x0) / span, 0.0f, 1.0f) : 1.0f;
    return a->y + (b->y - a->y) * bend (t, a->curve);
}

void Shape::tidy()
{
    count = std::clamp (count, 0, maxPoints);
    for (int i = 0; i < count; ++i)
    {
        auto& p = points[(size_t) i];
        p.x = std::isfinite (p.x) ? std::clamp (p.x, 0.0f, 1.0f) : 0.0f;
        p.y = std::isfinite (p.y) ? std::clamp (p.y, 0.0f, 1.0f) : 0.0f;
        p.curve = std::isfinite (p.curve) ? std::clamp (p.curve, -1.0f, 1.0f) : 0.0f;
    }
    std::stable_sort (points.begin(), points.begin() + count, [] (const Point& a, const Point& b) { return a.x < b.x; });
    if (count == 0)
    {
        points[0] = { 0.0f, 0.0f, 0.0f };
        count = 1;
    }
}

std::string Shape::toText() const
{
    std::string s;
    char t[64];
    for (int i = 0; i < count; ++i)
    {
        std::snprintf (t, sizeof (t), "%s%.4g,%.4g,%.4g", i == 0 ? "" : " ", points[(size_t) i].x, points[(size_t) i].y, points[(size_t) i].curve);
        s += t;
    }
    return s;
}

bool Shape::fromText (const std::string& text)
{
    Shape next;
    std::istringstream in (text);
    std::string item;
    while (in >> item)
    {
        if (next.count >= maxPoints)
            return false;
        Point p;
        if (std::sscanf (item.c_str(), "%f,%f,%f", &p.x, &p.y, &p.curve) < 2)
            return false;
        next.points[(size_t) next.count++] = p;
    }
    if (next.count == 0)
        return false;
    next.tidy();
    *this = next;
    return true;
}

Shape Shape::ramp()
{
    Shape s;
    s.points[0] = { 0.0f, 0.0f, 0.0f };
    s.points[1] = { 0.98f, 1.0f, 0.0f };
    s.count = 2;
    return s;
}

Shape Shape::pulse()
{
    Shape s;
    s.points[0] = { 0.0f, 0.0f, 0.5f };
    s.points[1] = { 0.08f, 1.0f, -0.6f };
    s.points[2] = { 0.7f, 0.1f, 0.0f };
    s.count = 3;
    return s;
}

bool Shape::operator== (const Shape& o) const
{
    if (count != o.count)
        return false;
    for (int i = 0; i < count; ++i)
    {
        const auto &a = points[(size_t) i], &b = o.points[(size_t) i];
        if (a.x != b.x || a.y != b.y || a.curve != b.curve)
            return false;
    }
    return true;
}

// Lfo -----------------------------------------------------------------------

void Lfo::reset (uint64_t seed)
{
    random.reseed (seed);
    phase = 0.0;
    from = random.bipolar();
    to = random.bipolar();
    last = 0.0f;
}

float Lfo::evaluate (LfoShape shape, double next, bool wrapped)
{
    if (wrapped)
    {
        from = to;
        to = random.bipolar();
    }
    phase = next;
    const float p = (float) phase;
    switch (shape)
    {
        case LfoShape::sine: last = std::sin (2.0f * pif * p); break;
        case LfoShape::triangle: last = p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f); break;
        case LfoShape::rampUp: last = 2.0f * p - 1.0f; break;
        case LfoShape::rampDown: last = 1.0f - 2.0f * p; break;
        case LfoShape::square: last = p < 0.5f ? 1.0f : -1.0f; break;
        case LfoShape::steps: last = to; break;
        case LfoShape::drift: last = from + (to - from) * (0.5f - 0.5f * std::cos (pif * p)); break;
        case LfoShape::count: last = 0.0f; break;
    }
    return last;
}

float Lfo::freeRun (LfoShape shape, float hz, double seconds)
{
    double next = phase + (double) std::max (0.0f, hz) * seconds;
    const bool wrapped = next >= 1.0;
    next -= std::floor (next);
    return evaluate (shape, next, wrapped);
}

float Lfo::synced (LfoShape shape, double beat, double cycleBeats)
{
    const double cycles = beat / std::max (1.0e-6, cycleBeats);
    double next = cycles - std::floor (cycles);
    const bool wrapped = next < phase;
    return evaluate (shape, next, wrapped);
}

// LoopEnvelope ----------------------------------------------------------------

float LoopEnvelope::freeRun (const Shape& s, float hz, double seconds)
{
    phase += (double) std::max (0.0f, hz) * seconds;
    phase -= std::floor (phase);
    return last = s.at ((float) phase);
}

float LoopEnvelope::synced (const Shape& s, double beat, double cycleBeats)
{
    const double cycles = beat / std::max (1.0e-6, cycleBeats);
    phase = cycles - std::floor (cycles);
    return last = s.at ((float) phase);
}

// Onset -----------------------------------------------------------------------

void Onset::reset()
{
    fast = slow = pulse = lastStrength = 0.0f;
    holdOff = found = 0;
}

bool Onset::process (const float* l, const float* r, int n, float rate, float sensitivity)
{
    const float fastUp = 1.0f - std::exp (-1.0f / (0.0005f * rate)), fastDown = 1.0f - std::exp (-1.0f / (0.015f * rate));
    const float slowGlide = 1.0f - std::exp (-1.0f / (0.08f * rate));
    const float decay = std::exp (-1.0f / (0.12f * rate));
    // Sensitive: a jump of 1.4 times is enough. Not: it takes 5.4 times.
    const float ratio = 1.4f + 4.0f * (1.0f - std::clamp (sensitivity, 0.0f, 1.0f));
    const int wait = (int) (0.06f * rate);
    bool hit = false;
    for (int i = 0; i < n; ++i)
    {
        const float x = std::max (std::abs (l[i]), std::abs (r != nullptr ? r[i] : l[i]));
        fast += (x > fast ? fastUp : fastDown) * (x - fast);
        slow += slowGlide * (fast - slow);
        pulse *= decay;
        if (holdOff > 0)
            --holdOff;
        else if (fast > 0.004f && fast > ratio * slow)
        {
            hit = true;
            ++found;
            holdOff = wait;
            pulse = 1.0f;
            // How hard: the jump, and how loud it got.
            lastStrength = std::clamp (0.5f * gainToDb (fast / std::max (1.0e-6f, slow)) / 18.0f + 0.5f * (gainToDb (fast) + 40.0f) / 40.0f, 0.0f, 1.0f);
        }
    }
    if (fast < 1.0e-9f)
        fast = 0.0f;
    if (slow < 1.0e-9f)
        slow = 0.0f;
    if (pulse < 1.0e-6f)
        pulse = 0.0f;
    return hit;
}

// Follower --------------------------------------------------------------------

float Follower::process (const float* l, const float* r, int n, float rate, float attack, float release, float gainDb)
{
    const float up = 1.0f - std::exp (-1.0f / (std::max (1.0e-4f, attack) * rate));
    const float down = 1.0f - std::exp (-1.0f / (std::max (1.0e-4f, release) * rate));
    for (int i = 0; i < n; ++i)
    {
        const float x = std::max (std::abs (l[i]), std::abs (r != nullptr ? r[i] : l[i]));
        level += (x > level ? up : down) * (x - level);
    }
    if (level < 1.0e-12f)
        level = 0.0f;
    // -54 dB and below is 0; -6 dB is 1 with no gain. Gain shifts that down.
    out = std::clamp ((gainToDb (level) + 54.0f + gainDb) / 48.0f, 0.0f, 1.0f);
    return out;
}
} // namespace hh
