// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Tests of the real plug-in class and its window.
//   hh_plugin_tests snapshot <folder>   also renders each page of the window to PNG files
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Presets.h"

#include <cstdio>
#include <random>

namespace
{
int failures = 0;
void check (bool ok, const char* what)
{
    failures += ok ? 0 : 1;
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what);
}

void set (Processor& p, int param, float v)
{
    auto* q = p.parameter (param);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}

juce::AudioBuffer<float> music (double seconds, int channels, double rate = 48000.0)
{
    juce::AudioBuffer<float> b (channels, (int) (seconds * rate));
    std::mt19937 r (3);
    std::normal_distribution<float> d (0.0f, 0.01f);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / rate;
        // A low, plucked string every half second, with a little noise.
        const double since = std::fmod (t, 0.5);
        float v = 0.0f;
        for (int k = 1; k < 12; ++k)
            v += (float) (0.3 * std::exp (-since * 3.0 * k) * std::sin (6.283185307 * 73.4 * k * t) / k);
        v += d (r);
        for (int c = 0; c < channels; ++c)
            b.setSample (c, i, v);
    }
    return b;
}

void run (juce::AudioProcessor& p, juce::AudioBuffer<float>& audio, int block = 512)
{
    juce::MidiBuffer midi;
    for (int s = 0; s < audio.getNumSamples(); s += block)
    {
        juce::AudioBuffer<float> part (audio.getArrayOfWritePointers(), audio.getNumChannels(), s, juce::jmin (block, audio.getNumSamples() - s));
        p.processBlock (part, midi);
    }
}

bool finite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

template <typename T>
void findAll (juce::Component& root, std::vector<T*>& found)
{
    for (auto* c : root.getChildren())
    {
        if (auto* t = dynamic_cast<T*> (c))
            found.push_back (t);
        findAll (*c, found);
    }
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    {
        Processor p;
        check (p.getParameters().size() == hh::P::count + 1, "every engine setting is a parameter, plus Bypass");
        bool same = true;
        for (int i = 0; i < hh::P::count; ++i)
            same &= p.parameter (i)->getParameterID() == hh::info (i).id;
        check (same, "parameters line up with the engine's table");
        check (p.getNumPrograms() == (int) hh::factoryPresets().size() && p.getProgramName (1) == hh::factoryPresets()[1].name, "factory presets are the host's programs");
        check (p.presetName() == "Init" && juce::roundToInt (p.value (hh::mod1Src)) == (int) hh::Source::macro1, "it opens on Init, with the pad wired up");

        auto* pitch = p.parameter (hh::pitch);
        check (pitch->getText (pitch->convertTo0to1 (7.0f), 20) == "7.0 st", "values read in their own units");
        auto* size = p.parameter (hh::grainSize);
        check (std::abs (size->convertFrom0to1 (0.5f) - 100.0f) < 0.5f, "times sweep evenly in ratio: halfway on Grain Size is 100 ms");
    }

    {
        Processor p;
        p.setPlayConfigDetails (2, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        auto in = music (3.0, 2), out = in;
        run (p, out);
        double difference = 0.0;
        for (int i = 0; i < out.getNumSamples(); ++i)
            difference += std::abs (out.getSample (0, i) - in.getSample (0, i));
        check (finite (out) && difference > 10.0 && out.getMagnitude (0, out.getNumSamples()) < 2.0f, "it changes the sound, and stays in bounds");
        check (p.display().frames.load() > 0, "the window gets something to show");

        set (p, hh::freeze, 1.0f);
        auto quiet = juce::AudioBuffer<float> (2, 48000);
        quiet.clear();
        run (p, quiet);
        check (quiet.getRMSLevel (0, 0, 48000) > 1.0e-3f, "frozen, it keeps playing after you stop");
        set (p, hh::freeze, 0.0f);

        set (p, hh::fx1Type, (float) hh::Effect::reverb);
        set (p, hh::fx2Type, (float) hh::Effect::crusher);
        set (p, hh::feedback, 90.0f);
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            p.setCurrentProgram (i);
            auto x = music (0.5, 2);
            run (p, x, 128);
            if (! finite (x))
                check (false, hh::factoryPresets()[(size_t) i].name);
        }
        check (true, "every preset plays through the plug-in");

        auto* bypass = p.getBypassParameter();
        bypass->setValueNotifyingHost (1.0f);
        auto b = music (0.5, 2), before = b;
        run (p, b);
        float worst = 0.0f;
        for (int i = 2048; i < b.getNumSamples(); ++i)
            worst = juce::jmax (worst, std::abs (b.getSample (1, i) - before.getSample (1, i)));
        check (worst < 1.0e-6f, "Bypass passes the input straight through once it has faded");
        bypass->setValueNotifyingHost (0.0f);
    }

    {
        Processor p;
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono());
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        check (p.setBusesLayout (mono), "it runs on mono tracks");
        p.prepareToPlay (44100.0, 256);
        auto in = music (1.0, 1, 44100.0);
        run (p, in, 256);
        check (finite (in) && in.getRMSLevel (0, 0, in.getNumSamples()) > 1.0e-3f, "and sounds there");
    }

    {
        Processor a;
        a.setCurrentProgram (5);
        set (a, hh::pitch, -5.0f);
        set (a, hh::scale, 12.0f);
        hh::Shape s;
        s.fromText ("0,0.1,0.3 0.4,0.9,0 0.8,0.2,-0.5");
        a.setEnvelopeShape (1, s);
        a.lockMix = true;
        juce::MemoryBlock saved;
        a.getStateInformation (saved);
        Processor b;
        b.setStateInformation (saved.getData(), (int) saved.getSize());
        bool same = true;
        for (int i = 0; i < hh::P::count; ++i)
            if (std::abs (a.value (i) - b.value (i)) >= 1.0e-5f * (hh::info (i).max - hh::info (i).min))
            {
                same = false;
                std::printf ("     %s: %g saved, %g back\n", hh::info (i).id, (double) a.value (i), (double) b.value (i));
            }
        check (same, "a saved project comes back with every setting");
        check (b.envelopeShape (1) == a.envelopeShape (1), "and its drawn envelopes");

        // As a host validator does: leave switches part-way, then load a project.
        for (auto* q : b.getParameters())
            q->setValue (0.37f);
        b.setStateInformation (saved.getData(), (int) saved.getSize());
        bool exact = true;
        for (auto* q : a.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
                exact &= std::abs (r->getValue() - b.getParameters()[q->getParameterIndex()]->getValue()) < 1.0e-4f;
        check (exact, "loading a project sets every parameter exactly, switches included");
        check (b.presetName() == a.presetName() && b.lockMix.load(), "and the preset name and Lock mix");

        set (b, hh::mix, 12.0f);
        b.setCurrentProgram (2);
        check (std::abs (b.value (hh::mix) - 12.0f) < 0.01f, "with Lock mix on, changing preset keeps the Mix");
        b.lockMix = false;
        b.setCurrentProgram (2);
        check (std::abs (b.value (hh::mix) - 12.0f) > 1.0f, "and with it off, the preset's Mix comes in");

        const auto text = a.currentSettings();
        Processor c;
        check (c.loadSettings (text, "Mine") && c.presetName() == "Mine", "a preset file reads back");
        same = c.envelopeShape (1) == a.envelopeShape (1);
        for (int i = 0; i < hh::P::count; ++i)
            same &= std::abs (a.value (i) - c.value (i)) < 1.0e-3f;
        check (same, "with everything in it");
        check (! c.loadSettings ("nothing useful", "x"), "a file that isn't a preset is refused");
    }

    {
        Processor p;
        p.setPlayConfigDetails (2, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        auto& panel = dynamic_cast<Editor*> (editor.get())->content();
        std::vector<Tile*> tiles;
        std::vector<Pick*> picks;
        findAll (panel, tiles);
        findAll (panel, picks);
        bool everyParam = true;
        for (int i = 0; i < hh::P::count; ++i)
        {
            bool found = false;
            for (auto* t : tiles)
                found |= t->param() == i;
            for (auto* k : picks)
                found |= k->param() == i;
            // The macros are the pad; Swell is the Swell now button.
            const bool elsewhere = i == hh::macro1 || i == hh::macro2 || i == hh::swell;
            if (! elsewhere)
                everyParam &= found;
            if (! found && ! elsewhere)
                std::printf ("     no control for %s\n", hh::info (i).id);
        }
        check (everyParam, "every setting has a control in the window (the macros are the pad, Swell a button)");

        const bool snapshots = argc >= 3 && juce::String (argv[1]) == "snapshot";
        if (snapshots)
        {
            p.setCurrentProgram (4);   // something with plenty of grains to look at
            p.setValue (hh::macro1, 62.0f);
            p.setValue (hh::macro2, 35.0f);
        }
        auto in = music (2.0, 2);
        run (p, in);
        for (int page = 0; page < Panel::pages; ++page)
        {
            panel.showPage (page);
            if (snapshots && page == 5)
            {
                // A lively House to look at.
                p.setValue (hh::crowd, 60.0f);
                p.setValue (hh::keepMurmur, 1.0f);
                p.setValue (hh::swell, 1.0f);
                auto busy = music (1.0, 2);
                run (p, busy);
            }
            if (snapshots)
            {
                const juce::File folder (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
                folder.createDirectory();
                // A few timer ticks' worth of refreshing, with sound playing.
                for (int k = 0; k < 3; ++k)
                {
                    auto more = music (0.1, 2);
                    run (p, more);
                    panel.tick();
                }
                const auto image = panel.createComponentSnapshot (panel.getLocalBounds(), true, 1.0f);
                juce::FileOutputStream stream (folder.getChildFile ("page-" + juce::String (page + 1) + ".png"));
                stream.setPosition (0);
                stream.truncate();
                juce::PNGImageFormat().writeImageToStream (image, stream);
            }
        }
        check (panel.currentPage() == Panel::pages - 1 && p.page.load() == Panel::pages - 1, "pages switch, and the window remembers which");

        // Dragging a source onto a control.
        for (int s = 0; s < hh::modSlots; ++s)
            p.unassign (s);
        Tile* pitchTile = nullptr;
        Tile* inputTile = nullptr;
        for (auto* t : tiles)
        {
            if (t->param() == hh::pitch && pitchTile == nullptr)
                pitchTile = t;
            if (t->param() == hh::input)
                inputTile = t;
        }
        const juce::DragAndDropTarget::SourceDetails lfo1 (juce::String (SourceChip::prefix) + juce::String ((int) hh::Source::lfo1), nullptr, {});
        check (pitchTile != nullptr && pitchTile->isInterestedInDragSource (lfo1), "a control that can move takes a dragged source");
        check (inputTile != nullptr && ! inputTile->isInterestedInDragSource (lfo1), "one that can't, doesn't");
        if (pitchTile != nullptr)
        {
            pitchTile->itemDropped (lfo1);
            pitchTile->itemDropped (lfo1);   // twice: still one route
        }
        const auto routes = p.slotsFor (hh::pitch);
        check (routes.size() == 1 && juce::roundToInt (p.value (hh::mod1Src + 3 * routes[0])) == (int) hh::Source::lfo1
                   && std::abs (p.value (hh::mod1Amt + 3 * routes[0]) - 25.0f) < 0.01f,
               "dropping LFO 1 on Pitch routes it there at 25%, once");
        int filled = 1;
        for (int s = (int) hh::Source::macro1; s < (int) hh::Source::count && filled < hh::modSlots; ++s)
            if (s != (int) hh::Source::lfo1 && p.assign ((hh::Source) s, hh::density) >= 0)
                ++filled;
        check (filled == hh::modSlots && p.assign (hh::Source::crowd, hh::feedback) == -1, "when all eight slots are used, a drop is refused");
        p.unassign (routes[0]);
        check (p.slotsFor (hh::pitch).empty(), "and a route can be taken off again");
        p.padThrow = false;
        juce::MemoryBlock saved;
        p.getStateInformation (saved);
        Processor q;
        q.setStateInformation (saved.getData(), (int) saved.getSize());
        check (! q.padThrow.load() && q.page.load() == Panel::pages - 1, "the pad's throw switch and the Chamber page are remembered");
        editor->setSize (Panel::width * 3 / 2, Panel::height * 3 / 2);
        check (std::abs (p.windowScale.load() - 1.5f) < 0.01f, "the window grows and remembers its size");
    }

    std::printf ("\n%s: %d failed\n", failures == 0 ? "PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
