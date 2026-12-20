# Hear Hear by Hiccup Audio

A granular effect for Logic Pro. It cuts what you play into short grains and plays them back pitched to a scale, reversed, smeared, scattered and fed back into themselves, with two effects after them and a pad, LFOs and drawn envelopes to move it all. An Audio Unit, with a VST3 for other hosts.

Hear Hear is inspired by Output's Portal. It is its own code, with its own presets; nothing of Portal's is in it.

![The Play page](docs/screenshot.png)

## Use it

1. Put it on a guitar or vocal track, or on a send.
2. Pick a preset from the menu at the top right. They come in four groups: Guitar, Vocal, Texture and Rhythm.
3. Drag around the pad on the **Play** page. Each preset gives the pad's two directions something to do, and the lines under the pad say what.

Drag a number to change it, double-click to type, Option-click for the default. A hollow square on a control shows where modulation has it right now.

## The pages

| Page | What is on it |
| --- | --- |
| **Play** | The pad (Macro 1 left to right, Macro 2 bottom to top), the grains as they play, and the controls you reach for most. |
| **Grains** | Everything about the grains. **Size** and **Density** (or **Sync** to the song's grid), **Position** and **Spray** for how far back they read, **Pitch** and **Pitch spread** snapped to a **Scale**, **Reverse**, **Shape** of each grain's fade, **Stereo spread**, **Voices**, **Jitter**, **Feedback** (the grain delay), **Freeze**, and low and high cut on the grains only. |
| **Effects** | Two slots in a row, after the grains: Filter, Drive, Delay, Reverb, Chorus, Phaser or Crusher, each with three controls and a mix. Then the master section on everything: compressor, low and high cut, input, output and mix. |
| **Motion** | Two envelopes you draw, which loop in time with the song or at a rate. Two LFOs with seven shapes. A follower that turns how loud you play into movement. |
| **Routing** | Eight slots, each a source (the macros, LFOs, envelopes or follower), a target and an amount, which can be negative. |

![The Motion page](docs/motion.png)

Drawing an envelope: click to add a point, drag a point to move it, double-click a point to remove it, drag a line up or down to bend it, double-click a line to straighten it. Right-click for ready-made shapes.

**Lock mix** keeps the Mix where it is while you try presets. **Save as a file** and **Open a file** at the bottom of the preset menu keep your own, in Music > Hear Hear Presets.

## Install

Every push to `main` builds an installer and puts it on the **Releases** page. Download the `.pkg` there and open it.

It isn't signed with a paid Apple Developer ID, so macOS stops it the first time. Open **System Settings > Privacy & Security**, scroll down and click **Open Anyway**. Then restart Logic. The plug-in is under **Audio Units > Hiccup Audio**.

## Good to know

- It adds no delay of its own, so it is fine to play live through.
- With **Sync** on, grains, LFOs and envelopes follow Logic's tempo and bar position while the song plays, and keep the tempo while it is stopped.
- **Freeze** stops listening and keeps playing the last few seconds. Turn it off to hear the input again.
- High **Feedback** builds up. The grains are kept in bounds, but a long, loud wash can still need the Output turned down.

## For developers

    cmake -S . -B build && cmake --build build
    ctest --test-dir build

`source/engine` is plain C++ with no framework. `Params` is the table of every setting, which the plug-in builds its parameters from; `Granulator` is the grain engine; `Effects` holds the effect slots and the master section; `Modulators` the LFOs, drawn envelopes and follower; `Engine` chains them and applies the routing; `Presets` holds the factory presets as text. `hear-hear-render in.wav out.wav --preset "Fifths Choir"` runs it on a file, and `hear-hear-render --list` lists the presets and parameter ids. `hh_plugin_tests snapshot <folder>` renders each page of the window to a PNG.

The FFT, the WAV reader, the typeface and the installer script come from [hiccup-core](https://github.com/davidjohnsonmp/hiccup-core), pinned to one commit in `CMakeLists.txt`.

The code is under the GNU AGPL v3, as the free JUCE licence requires. The typeface is based on Josefin Sans, under the SIL Open Font License.
