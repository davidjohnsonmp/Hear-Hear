// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Small building blocks shared by the grains, the effects and the master section.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hh
{
inline constexpr double pi = 3.14159265358979323846;
inline constexpr float pif = 3.14159265f;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }

// A smooth limiter: like tanh, cheaper, and exactly 1 at infinity.
inline float softClip (float x)
{
    x = std::clamp (x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

// Fast, repeatable random numbers, so a render is the same every time.
class Random
{
public:
    explicit Random (uint64_t seed = 0x9e3779b97f4a7c15ull) { reseed (seed); }
    void reseed (uint64_t seed) { state = seed == 0 ? 0x9e3779b97f4a7c15ull : seed; }
    uint64_t next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }
    float unit() { return (float) (next() >> 40) * (1.0f / 16777216.0f); }   // 0 to 1
    float bipolar() { return unit() * 2.0f - 1.0f; }                         // -1 to 1

private:
    uint64_t state = 1;
};

// Topology-preserving state-variable filter: stays well behaved while it is swept.
class Svf
{
public:
    void reset() { s1 = s2 = 0.0f; }
    void set (float hz, float q, float rate)
    {
        hz = std::clamp (hz, 10.0f, 0.49f * rate);
        g = std::tan (pif * hz / rate);
        k = 1.0f / std::max (q, 0.05f);
        a1 = 1.0f / (1.0f + g * (g + k));
    }
    struct Out { float low, band, high; };
    Out tick (float x)
    {
        const float v3 = x - s2;
        const float v1 = a1 * (s1 + g * v3);
        const float v2 = s2 + g * v1;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return { v2, v1, x - k * v1 - v2 };
    }

private:
    float g = 0.0f, k = 1.0f, a1 = 1.0f, s1 = 0.0f, s2 = 0.0f;
};

// One-pole low-pass, for smoothing and for tone in feedback loops.
class OnePole
{
public:
    void reset (float v = 0.0f) { z = v; }
    void set (float hz, float rate) { a = 1.0f - std::exp (-2.0f * pif * std::min (hz, 0.49f * rate) / rate); }
    void setTime (float seconds, float rate) { a = seconds <= 0.0f ? 1.0f : 1.0f - std::exp (-1.0f / (seconds * rate)); }
    float tick (float x) { return z += a * (x - z); }
    float value() const { return z; }

private:
    float a = 1.0f, z = 0.0f;
};

// Removes DC from a feedback loop.
class DcBlock
{
public:
    void reset() { x1 = y1 = 0.0f; }
    float tick (float x)
    {
        const float y = x - x1 + 0.9975f * y1;
        x1 = x;
        y1 = std::abs (y) < 1.0e-20f ? 0.0f : y;
        return y1;
    }

private:
    float x1 = 0.0f, y1 = 0.0f;
};

// Four-point Hermite read from a buffer whose length is a power of two.
inline float hermite (const float* buffer, int mask, double position)
{
    const double floorPos = std::floor (position);
    const int i = (int) (static_cast<int64_t> (floorPos) & mask);
    const float t = (float) (position - floorPos);
    const float xm1 = buffer[(i - 1) & mask], x0 = buffer[i], x1 = buffer[(i + 1) & mask], x2 = buffer[(i + 2) & mask];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

inline int nextPowerOfTwo (int n)
{
    int p = 1;
    while (p < n)
        p <<= 1;
    return p;
}
} // namespace hh
