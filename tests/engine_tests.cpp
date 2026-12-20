// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Runs the engine on made-up signals and checks what comes out.
#include "Engine.h"
#include "Presets.h"

#include <hiccup/Fft.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace
{
using Signal = std::vector<float>;
constexpr double twoPi = 6.283185307179586;
int failures = 0;

void check (bool ok, const std::string& what, double value = 0.0)
{
    std::printf ("%s  %-72s %10.3f\n", ok ? "ok  " : "FAIL", what.c_str(), value);
    failures += ok ? 0 : 1;
}

Signal sine (double hz, double seconds, double rate, float amp = 0.25f)
{
    Signal s ((size_t) (seconds * rate));
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = amp * (float) std::sin (twoPi * hz * (double) i / rate);
    return s;
}

Signal noise (double seconds, double rate, float amp, uint32_t seed = 7)
{
    Signal s ((size_t) (seconds * rate));
    for (auto& v : s)
    {
        seed = seed * 1664525u + 1013904223u;
        v = amp * ((float) (seed >> 8) / 8388608.0f - 1.0f);
    }
    return s;
}

double rms (const Signal& x, size_t from = 0, size_t to = 0)
{
    to = to == 0 ? x.size() : to;
    double s = 0.0;
    for (size_t i = from; i < to; ++i)
        s += (double) x[i] * x[i];
    return std::sqrt (s / (double) std::max<size_t> (1, to - from));
}
double db (double v) { return 20.0 * std::log10 (v + 1.0e-12); }

bool finite (const Signal& x)
{
    for (float v : x)
        if (! std::isfinite (v))
            return false;
    return true;
}

double peak (const Signal& x)
{
    double p = 0.0;
    for (float v : x)
        p = std::max (p, (double) std::abs (v));
    return p;
}

// Runs a stereo signal through in blocks of `block`; returns left and right.
std::pair<Signal, Signal> run (hh::Engine& e, const Signal& l, const Signal& r, int block = 512)
{
    Signal a = l, b = r;
    for (size_t i = 0; i < a.size(); i += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, a.size() - i);
        e.process (a.data() + i, b.data() + i, n);
    }
    return { a, b };
}

// The loudest frequency in x, by FFT, between from and from + 2^order samples.
double loudestHz (const Signal& x, size_t from, int order, double rate)
{
    const int n = 1 << order;
    hiccup::SplitFft fft;
    fft.prepare (n);
    std::vector<float> re ((size_t) n), im ((size_t) n, 0.0f);
    for (int i = 0; i < n; ++i)
        re[(size_t) i] = x[from + (size_t) i] * (float) (0.5 - 0.5 * std::cos (twoPi * i / n));
    fft.forward (re.data(), im.data());
    int best = 1;
    double bestPower = 0.0;
    for (int k = 1; k < n / 2; ++k)
    {
        const double p = (double) re[(size_t) k] * re[(size_t) k] + (double) im[(size_t) k] * im[(size_t) k];
        if (p > bestPower)
        {
            bestPower = p;
            best = k;
        }
    }
    return best * rate / n;
}

hh::Engine fresh (double rate = 48000.0)
{
    hh::Engine e;
    e.prepare (rate);
    e.set (hh::mix, 100.0f);
    return e;
}

void parameterTable()
{
    std::set<std::string> ids;
    bool roundTrip = true, texts = true;
    for (int p = 0; p < hh::P::count; ++p)
    {
        const auto& i = hh::info (p);
        ids.insert (i.id);
        for (float x : { 0.0f, 0.25f, 0.5f, 0.9f, 1.0f })
        {
            const float v = hh::fromNormal (p, x);
            if (i.curve == hh::Curve::linear || i.curve == hh::Curve::log)
                roundTrip &= std::abs (hh::toNormal (p, v) - x) < 1.0e-4f;
            texts &= ! hh::valueText (p, v).empty();
        }
        roundTrip &= i.def >= i.min && i.def <= i.max;
    }
    check ((int) ids.size() == hh::P::count, "every parameter has its own id", (double) ids.size());
    check (roundTrip, "values survive the trip to 0..1 and back, defaults in range");
    check (texts, "every value has something to show");
    bool destinations = true;
    for (int d = 1; d < hh::modDestinations(); ++d)
        destinations &= hh::modDestinationParam (d) >= 0 && hh::info (hh::modDestinationParam (d)).modulatable && hh::modDestinationIndex (hh::modDestinationParam (d)) == d;
    check (destinations, "modulation targets point at controls that can move", hh::modDestinations());
    check (hh::find ("pitch") == hh::pitch && hh::find ("nonsense") == -1, "parameters are found by id");
}

void scales()
{
    check (hh::quantise (0.0f, 2) == 0.0f, "no pitch change stays put in every scale");
    check (hh::quantise (1.4f, 2) == 2.0f, "1.4 semitones in major goes to 2", hh::quantise (1.4f, 2));
    check (hh::quantise (-1.2f, 2) == -1.0f, "-1.2 in major goes to -1 (the seventh below)", hh::quantise (-1.2f, 2));
    check (hh::quantise (6.0f, 12) == 7.0f, "6 in fifths goes to 7", hh::quantise (6.0f, 12));
    check (hh::quantise (5.5f, 13) == 0.0f && hh::quantise (6.5f, 13) == 12.0f, "octaves snap to the nearer octave");
    check (hh::quantise (-13.0f, 15) == -12.0f, "-13 in a minor chord goes to the octave below", hh::quantise (-13.0f, 15));
    check (hh::quantise (0.37f, 0) == 0.37f, "free leaves the pitch alone");
}

void dryIsUntouched()
{
    hh::Engine e = fresh();
    e.set (hh::mix, 0.0f);
    const auto in = noise (1.0, 48000.0, 0.5f);
    const auto out = run (e, in, in);
    double worst = 0.0;
    for (size_t i = 0; i < in.size(); ++i)
        worst = std::max (worst, (double) std::abs (out.first[i] - in[i]));
    check (worst < 1.0e-6, "with mix at 0 the input comes out untouched", worst);
}

void silenceStaysSilent()
{
    hh::Engine e = fresh();
    for (const char* p : { "feedback", "compress" })
        e.set (hh::find (p), 60.0f);
    e.set (hh::fx1Type, (float) hh::Effect::reverb);
    e.set (hh::fx2Type, (float) hh::Effect::drive);
    const Signal zero (96000, 0.0f);
    const auto out = run (e, zero, zero);
    check (peak (out.first) == 0.0 && peak (out.second) == 0.0, "silence in, silence out", peak (out.first));
}

void loudness()
{
    const double rate = 48000.0;
    const auto in = sine (220.0, 4.0, rate);
    for (const auto& [size, dens] : { std::pair<float, float> { 120.0f, 12.0f }, { 500.0f, 60.0f }, { 30.0f, 8.0f }, { 1000.0f, 3.0f } })
    {
        hh::Engine e = fresh (rate);
        e.set (hh::grainSize, size);
        e.set (hh::density, dens);
        e.set (hh::voices, 24.0f);
        const auto out = run (e, in, in);
        const double change = db (rms (out.first, 48000, out.first.size())) - db (rms (in));
        check (change > -12.0 && change < 4.0, "grains of " + std::to_string ((int) size) + " ms at " + std::to_string ((int) dens) + "/s stay near the input level (dB)", change);
    }
}

void pitch()
{
    const double rate = 48000.0;
    const auto in = sine (220.0, 3.0, rate);
    for (const float semitones : { 0.0f, 12.0f, -12.0f, 7.0f })
    {
        hh::Engine e = fresh (rate);
        e.set (hh::pitch, semitones);
        e.set (hh::shape, 0.0f);
        e.set (hh::grainSize, 200.0f);
        e.set (hh::density, 20.0f);
        e.set (hh::stereo, 0.0f);
        e.set (hh::spray, 0.0f);
        e.set (hh::position, 300.0f);
        const auto out = run (e, in, in);
        const double expected = 220.0 * std::pow (2.0, semitones / 12.0);
        const double found = loudestHz (out.first, 48000, 15, rate);
        check (std::abs (found - expected) < 4.0, "grains at " + std::to_string ((int) semitones) + " semitones play at " + std::to_string ((int) expected) + " Hz", found);
    }
}

void reverseAndFreeze()
{
    const double rate = 48000.0;
    {
        hh::Engine e = fresh (rate);
        e.set (hh::reverse, 100.0f);
        e.set (hh::pitch, 12.0f);
        const auto in = sine (330.0, 2.0, rate);
        const auto out = run (e, in, in);
        check (finite (out.first) && rms (out.first, 24000, 96000) > 0.03, "backwards grains play, even pitched up", rms (out.first, 24000, 96000));
    }
    // Sound, then silence: frozen, the grains keep playing; not frozen, they stop.
    for (const bool frozen : { true, false })
    {
        hh::Engine e = fresh (rate);
        e.set (hh::position, 200.0f);
        auto in = sine (220.0, 1.0, rate);
        run (e, in, in);
        e.set (hh::freeze, frozen ? 1.0f : 0.0f);
        const Signal quiet ((size_t) (2.0 * rate), 0.0f);
        const auto out = run (e, quiet, quiet);
        const double level = db (rms (out.first, 48000, 96000));
        if (frozen)
            check (level > -30.0, "frozen, the grains carry on after the input stops (dB)", level);
        else
            check (level < -100.0, "not frozen, the grains die away after the input stops (dB)", level);
    }
}

void feedbackStaysBounded()
{
    const double rate = 48000.0;
    hh::Engine e = fresh (rate);
    e.set (hh::feedback, 95.0f);
    e.set (hh::density, 100.0f);
    e.set (hh::grainSize, 400.0f);
    e.set (hh::voices, 24.0f);
    e.set (hh::position, 0.0f);
    e.set (hh::spray, 0.0f);
    const auto in = noise (6.0, rate, 1.0f);
    const auto out = run (e, in, in);
    check (finite (out.first) && peak (out.first) < 6.0, "95% feedback on full-scale noise stays bounded", peak (out.first));
    const Signal quiet ((size_t) (4.0 * rate), 0.0f);
    const auto tail = run (e, quiet, quiet);
    check (finite (tail.first) && peak (tail.first) < 6.0, "and rings on without running away after the input stops", peak (tail.first));
}

void timing()
{
    const double rate = 48000.0;
    hh::Granulator g;
    g.prepare (rate);
    hh::GrainSettings s;
    s.sync = true;
    s.gridBeats = 1.0;
    s.jitter = 0.0f;
    g.setTransport (0.0, 120.0);
    Signal in = sine (220.0, 2.0, rate), outL (in.size()), outR (in.size());
    g.process (in.data(), in.data(), outL.data(), outR.data(), (int) in.size(), s);
    check (g.grainsStarted() == 4, "synced to quarter notes at 120 bpm: 4 grains in 2 s", g.grainsStarted());

    hh::Granulator f;
    f.prepare (rate);
    s.sync = false;
    s.density = 25.0f;
    s.jitter = 0.5f;
    f.process (in.data(), in.data(), outL.data(), outR.data(), (int) in.size(), s);
    check (std::abs (f.grainsStarted() - 50) <= 10, "25 grains a second with jitter: about 50 in 2 s", f.grainsStarted());

    hh::Granulator v;
    v.prepare (rate);
    s.density = 100.0f;
    s.sizeMs = 1000.0f;
    s.voices = 3;
    int most = 0;
    for (size_t i = 0; i < in.size(); i += 256)
    {
        v.process (in.data() + i, in.data() + i, outL.data() + i, outR.data() + i, 256, s);
        most = std::max (most, v.activeGrains());
    }
    check (most == 3, "never more grains at once than Voices allows", most);
}

void modulation()
{
    const double rate = 48000.0;
    hh::Engine e = fresh (rate);
    e.set (hh::mod1Src, (float) hh::Source::macro1);
    e.set (hh::mod1Dst, (float) hh::modDestinationIndex (hh::pitch));
    e.set (hh::mod1Amt, 50.0f);
    e.set (hh::macro1, 100.0f);
    Signal a (512, 0.0f), b (512, 0.0f);
    e.process (a.data(), b.data(), 512);
    check (std::abs (e.modulated (hh::pitch) - 24.0f) < 0.01f, "Macro 1 at full, 50% to Pitch: pitch goes up by half its range", e.modulated (hh::pitch));
    check (e.get (hh::pitch) == 0.0f, "and the control itself stays where it was");

    e.set (hh::mod2Src, (float) hh::Source::lfo1);
    e.set (hh::mod2Dst, (float) hh::modDestinationIndex (hh::density));
    e.set (hh::mod2Amt, 100.0f);
    e.set (hh::lfo1Rate, 5.0f);
    float low = 1.0f, high = -1.0f;
    for (int i = 0; i < 400; ++i)
    {
        e.process (a.data(), b.data(), 64);
        low = std::min (low, e.source (hh::Source::lfo1));
        high = std::max (high, e.source (hh::Source::lfo1));
    }
    check (low < -0.95f && high > 0.95f, "an LFO swings from -1 to 1", high - low);

    // A drawn envelope, synced: four points, read at known beats.
    hh::Shape s;
    s.points[0] = { 0.0f, 0.0f, 0.0f };
    s.points[1] = { 0.25f, 1.0f, 0.0f };
    s.points[2] = { 0.5f, 0.5f, 0.0f };
    s.points[3] = { 0.75f, 0.5f, 0.0f };
    s.count = 4;
    e.setShape (0, s);
    e.set (hh::env1Sync, 1.0f);
    e.set (hh::env1Division, 11.0f);   // one bar: 4 beats
    e.setTransport (1.0, 120.0, true);
    e.process (a.data(), b.data(), 1);
    check (std::abs (e.source (hh::Source::env1) - 1.0f) < 0.01f, "a drawn envelope synced to the bar is at its peak on beat 2", e.source (hh::Source::env1));
    e.setTransport (3.5, 120.0, true);
    e.process (a.data(), b.data(), 1);
    check (std::abs (e.source (hh::Source::env1) - 0.25f) < 0.01f, "and halfway back down from its last point to its first at beat 4.5", e.source (hh::Source::env1));

    hh::Engine f = fresh (rate);
    const auto loud = sine (200.0, 0.5, rate, 0.5f);
    run (f, loud, loud);
    const float up = f.source (hh::Source::follower);
    const Signal quiet ((size_t) (3.0 * rate), 0.0f);
    run (f, quiet, quiet);
    check (up > 0.9f && f.source (hh::Source::follower) < 0.01f, "the follower rises with loud input and falls in silence", up);
}

void shapes()
{
    hh::Shape s;
    check (! s.fromText ("") && ! s.fromText ("x"), "nonsense isn't taken for a shape");
    check (s.fromText ("0.5,1,0 0,0,0") && s.points[0].x == 0.0f && s.count == 2, "points are put in order");
    check (std::abs (s.at (0.25f) - 0.5f) < 1.0e-4f && std::abs (s.at (0.75f) - 0.5f) < 1.0e-4f, "straight lines halfway between points");
    s.points[0].curve = 0.8f;
    const float early = s.at (0.25f);
    s.points[0].curve = -0.8f;
    const float late = s.at (0.25f);
    check (early > 0.7f && late < 0.3f, "curves bend the line early or late", early - late);
    hh::Shape t;
    t.fromText (s.toText());
    check (t == s, "a shape survives being written as text");
}

void effects()
{
    const double rate = 48000.0;
    const auto in = noise (2.5, rate, 0.5f, 99);
    for (int type = 1; type < (int) hh::Effect::count; ++type)
        for (float setting : { 0.0f, 0.5f, 1.0f })
        {
            hh::EffectSlot slot;
            slot.prepare (rate);
            Signal l = in, r = in;
            for (size_t i = 0; i < l.size(); i += 32)
                slot.process (l.data() + i, r.data() + i, (int) std::min<size_t> (32, l.size() - i), (hh::Effect) type, setting, setting, setting, 1.0f);
            const bool ok = finite (l) && finite (r) && peak (l) < 8.0 && rms (l) > 1.0e-4;
            check (ok, std::string ("effect ") + hh::info (hh::fx1Type).choices[type] + " with every control at " + std::to_string ((int) (setting * 100)) + "% is sound and bounded", peak (l));
        }

    hh::EffectSlot slot;
    slot.prepare (rate);
    auto high = sine (5000.0, 1.0, rate), copy = high;
    for (size_t i = 0; i < high.size(); i += 32)
        slot.process (high.data() + i, copy.data() + i, 32, hh::Effect::filter, std::log (200.0f / 20.0f) / std::log (1000.0f), 0.0f, 0.0f, 1.0f);
    const double cut = db (rms (high, 4800, high.size())) - db (rms (sine (5000.0, 1.0, rate)));
    check (cut < -60.0, "a 24 dB low-pass at 200 Hz takes 5 kHz down by over 60 dB", cut);

    check (hh::controlText (hh::Effect::filter, 0, 1.0f) == "20.0 kHz" && std::string (hh::controlName (hh::Effect::reverb, 0)) == "Decay",
           "effect controls have names and values to show");
}

void presets()
{
    hh::Engine e = fresh();
    e.set (hh::pitch, 7.0f);
    e.set (hh::scale, 12.0f);
    e.set (hh::mod3Amt, -40.0f);
    hh::Shape s;
    s.fromText ("0,0.2,0.5 0.3,1,-0.2 0.6,0,0");
    e.setShape (1, s);
    const std::string text = e.toText();
    hh::Engine f;
    check (f.fromText (text), "settings read back");
    bool same = f.envelopeShape (1) == e.envelopeShape (1);
    for (int p = 0; p < hh::P::count; ++p)
        same &= f.get (p) == e.get (p);
    check (same, "every setting and shape survives being written as text");
    check (f.fromText ("scale Fifths\n") && f.get (hh::scale) == 12.0f, "a choice can be written by name");

    const auto& list = hh::factoryPresets();
    check (list.size() >= 20, "there are factory presets", (double) list.size());
    std::set<std::string> names;
    bool all = true;
    const auto in = sine (110.0, 1.0, 48000.0, 0.4f);
    for (const auto& p : list)
    {
        names.insert (p.name);
        hh::Engine g;
        g.prepare (48000.0);
        all &= g.fromText (p.settings);
        const auto out = run (g, in, in);
        all &= finite (out.first) && peak (out.first) < 4.0 && rms (out.first) > 1.0e-3;
        if (! all)
        {
            std::printf ("     preset \"%s\" failed\n", p.name);
            break;
        }
    }
    check (all, "every factory preset loads and sounds, within bounds");
    check (names.size() == list.size(), "and each has its own name");
}

void robustness()
{
    bool ok = true;
    for (const double rate : { 22050.0, 44100.0, 96000.0, 192000.0 })
    {
        hh::Engine e = fresh (rate);
        e.set (hh::pitch, 24.0f);
        e.set (hh::pitchSpread, 24.0f);
        e.set (hh::reverse, 50.0f);
        e.set (hh::grainSize, 1000.0f);
        e.set (hh::position, 2000.0f);
        e.set (hh::spray, 1000.0f);
        e.set (hh::fx1Type, (float) hh::Effect::delay);
        e.set (hh::fx2Type, (float) hh::Effect::phaser);
        const auto in = noise (1.0, rate, 0.7f);
        auto out = run (e, in, in, 333);
        ok &= finite (out.first) && peak (out.first) < 8.0;
        // Mono, and odd block sizes.
        Signal m = in;
        for (size_t i = 0, b = 1; i < m.size(); i += b, b = b % 997 + 13)
            e.process (m.data() + i, nullptr, (int) std::min (b, m.size() - i));
        ok &= finite (m);
    }
    check (ok, "extreme settings at 22 to 192 kHz, mono and odd block sizes");

    hh::Engine a = fresh(), b = fresh();
    a.set (hh::pitchSpread, 12.0f);
    b.set (hh::pitchSpread, 12.0f);
    const auto in = noise (1.0, 48000.0, 0.3f);
    const auto x = run (a, in, in), y = run (b, in, in);
    check (x.first == y.first, "the same settings give the same output every time");

    hh::Engine c = fresh();
    c.set (hh::pitch, std::nanf (""));
    c.set (hh::density, 1.0e9f);
    check (c.get (hh::pitch) == 0.0f && c.get (hh::density) == 100.0f, "impossible values are refused");
}

void speed()
{
    const double rate = 48000.0;
    hh::Engine e = fresh (rate);
    e.set (hh::density, 100.0f);
    e.set (hh::grainSize, 1000.0f);
    e.set (hh::voices, 24.0f);
    e.set (hh::pitchSpread, 12.0f);
    e.set (hh::fx1Type, (float) hh::Effect::phaser);
    e.set (hh::fx2Type, (float) hh::Effect::reverb);
    e.set (hh::compress, 50.0f);
    const auto in = noise (10.0, rate, 0.3f);
    const auto t0 = std::chrono::steady_clock::now();
    run (e, in, in, 256);
    const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    check (took < 3.0, "the heaviest settings run well faster than real time (% of one core)", 100.0 * took / 10.0);
}
} // namespace

int main()
{
    parameterTable();
    scales();
    dryIsUntouched();
    silenceStaysSilent();
    loudness();
    pitch();
    reverseAndFreeze();
    feedbackStaysBounded();
    timing();
    modulation();
    shapes();
    effects();
    presets();
    robustness();
    speed();
    std::printf ("\n%s: %d failed\n", failures == 0 ? "PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
