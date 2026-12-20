// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Runs the engine on a file:
//   hear-hear-render in.wav out.wav [--preset "Name"] [--settings file] [--bpm 120] [--tail 4] [id=value ...]
// With --list it prints the factory presets and every parameter id.
#include "Engine.h"
#include "Presets.h"

#include <hiccup/WavFile.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

int main (int argc, char** argv)
{
    if (argc >= 2 && std::strcmp (argv[1], "--list") == 0)
    {
        for (const auto& p : hh::factoryPresets())
            std::printf ("preset  %-22s %s\n", p.name, p.group);
        for (int p = 0; p < hh::P::count; ++p)
            std::printf ("param   %-16s %s (%s)\n", hh::info (p).id, hh::info (p).name, hh::valueText (p, hh::info (p).def).c_str());
        return 0;
    }
    hiccup::wav::Audio audio;
    if (argc < 3 || ! hiccup::wav::readWav (argv[1], audio) || audio.channels < 1)
        return std::fprintf (stderr, "usage: hear-hear-render in.wav out.wav [--preset name] [--settings file] [--bpm n] [--tail s] [id=value ...]\n"), 1;

    hh::Engine e;
    e.prepare (audio.rate);
    std::string text;
    double bpm = 120.0, tail = 4.0;
    for (int i = 3; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--preset" && i + 1 < argc)
        {
            const std::string name = argv[++i];
            bool found = false;
            for (const auto& p : hh::factoryPresets())
                if (name == p.name)
                {
                    text += p.settings;
                    found = true;
                }
            if (! found)
                return std::fprintf (stderr, "no preset called %s (try --list)\n", name.c_str()), 1;
        }
        else if (a == "--settings" && i + 1 < argc)
        {
            std::ifstream f (argv[++i]);
            std::stringstream s;
            s << f.rdbuf();
            text += s.str() + "\n";
        }
        else if (a == "--bpm" && i + 1 < argc)
            bpm = std::atof (argv[++i]);
        else if (a == "--tail" && i + 1 < argc)
            tail = std::atof (argv[++i]);
        else if (a.find ('=') != std::string::npos)
            text += a.substr (0, a.find ('=')) + " " + a.substr (a.find ('=') + 1) + "\n";
        else
            return std::fprintf (stderr, "don't understand %s\n", a.c_str()), 1;
    }
    if (! text.empty() && ! e.fromText (text))
        return std::fprintf (stderr, "no settings understood\n"), 1;

    const int ch = std::min (2, audio.channels);
    const size_t len = audio.samples[0].size() + (size_t) (tail * audio.rate);
    hiccup::wav::Audio out { audio.rate, ch, {} };
    out.samples.assign ((size_t) ch, std::vector<float> (len, 0.0f));
    for (int c = 0; c < ch; ++c)
        std::copy (audio.samples[(size_t) c].begin(), audio.samples[(size_t) c].end(), out.samples[(size_t) c].begin());

    const auto t0 = std::chrono::steady_clock::now();
    double beat = 0.0;
    for (size_t i = 0; i < len; i += 512)
    {
        const int n = (int) std::min ((size_t) 512, len - i);
        e.setTransport (beat, bpm, true);
        e.process (out.samples[0].data() + i, ch > 1 ? out.samples[1].data() + i : nullptr, n);
        beat += n * bpm / 60.0 / audio.rate;
    }
    const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    hiccup::wav::writeWav (argv[2], out);
    std::printf ("%.1f s rendered, cpu %.2f%% of one core\n", (double) len / audio.rate, 100.0 * took / ((double) len / audio.rate));
    return 0;
}
