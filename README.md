# Hear Hear by Hiccup Audio

A granular effect for Logic Pro. It cuts what you play into short grains and plays them back pitched to a scale, reversed, smeared, scattered and fed back into themselves, with two effects after them and a pad, LFOs and drawn envelopes to move it all. It reacts to how you play, and it can put you in the House of Commons on a busy day: the chamber's room, the murmur of members and their calls of "Hear, hear!". An Audio Unit, with a VST3 for other hosts.

Hear Hear is inspired by Output's Portal. It is its own code, with its own presets; nothing of Portal's is in it.

![The Play page](docs/screenshot.png)

## Use it

1. Put it on a guitar or vocal track, or on a send.
2. Pick a preset from the menu at the top right. They come in five groups: Guitar, Vocal, Texture, Rhythm and Chamber.
3. Drag around the pad on the **Play** page. Each preset gives the pad's two directions something to do, and the lines under the pad say what.

Drag a number to change it, double-click to type, Option-click for the default. A hollow square on a control shows where modulation has it right now, and a small black square in its corner for each source moving it.

**Drag to assign.** Along the bottom of every page are the sources: Macro 1 and 2, LFO 1 and 2, Envelope 1 and 2, the Follower, Transient and Crowd. Drag one onto any control to have it move that control, at 25% to start. Hold it over a page's tab to go to that page. Command-drag the control to set how far the newest source moves it, or right-click it to pick an amount or take a source off. The Routing page shows all eight routes.

## The pages

| Page | What is on it |
| --- | --- |
| **Play** | The pad (Macro 1 left to right, Macro 2 bottom to top), the grains as they play, and the controls you reach for most. With **Throw** on, flick the pad and let go: the dot drifts on, bounces off the edges and settles. |
| **Grains** | Everything about the grains. **Size** and **Density** (or **Sync** to the song's grid), **Position** and **Spray** for how far back they read, **Pitch** and **Pitch spread** snapped to a **Scale**, **Reverse**, **Shape** of each grain's fade, **Stereo spread**, **Voices**, **Jitter**, **Feedback** (the grain delay), **Freeze**, low and high cut on the grains only, **Glide** (each grain slides up or down by up to an octave as it plays) and **Burst** (extra grains at once on every note you pick or word you sing). |
| **Effects** | Two slots in a row, after the grains: Filter, Drive, Delay, Reverb, Chorus, Phaser, Crusher or Chamber, each with three controls and a mix. Then the master section on everything: compressor, low and high cut, input, output and mix. |
| **Motion** | Two envelopes you draw, which loop in time with the song or at a rate, and with **Retrigger** start again on every note. Two LFOs with seven shapes. A follower that turns how loud you play into movement, and the **Transient** detector's **Sensitivity**. |
| **Routing** | Eight slots, each a source (the macros, LFOs, envelopes, follower, Transient or Crowd), a target and an amount, which can be negative. |
| **Chamber** | The House of Commons, synthesised. See below. |

![The Motion page](docs/motion.png)

Drawing an envelope: click to add a point, drag a point to move it, double-click a point to remove it, drag a line up or down to bend it, double-click a line to straighten it. Right-click for ready-made shapes.

## Playing into it

Hear Hear listens to how you play as well as what:

- **Transient** is a source that jumps on the start of every note or syllable and dies away in about a tenth of a second. Route it anywhere, or use it through **Burst** and **Retrigger**.
- **Burst** throws extra grains at once on each note, so hard picking sprays and soft playing doesn't.
- **Retrigger** on an envelope starts it from the beginning on each note. Synced, it then runs at the song's length for that division from the note on, rather than following the bar.
- **Follower** still turns loudness into movement, and now also stirs the House.

## The Chamber

The **Chamber** page adds a crowd: the House of Commons on a lively day. It comes in after **Mix**, before the master section, so **Mix** and **Lock mix** leave it alone, and at **Crowd** 0% there is none.

![The Chamber page](docs/chamber.png)

- **Murmur:** members talking among themselves. More join, and talk louder, as you play harder.
- **Rumble:** benches, feet and order papers.
- **Calls:** the House swelling. **Call** picks what they call out: "Hear, hear!", "Shame!", "Aha!", a long mocking "Ooooh", "Answer the question!" or "Yeaaah". **Mixed** picks one each time, and now and then the other side answers back.
- **What sets off a swell:** hard accents (how readily is **React**), now and then on its own (**Swell rate**, a minute), and the **Swell now** button. Its parameter, **Swell**, is automatable: each time it switches on, the House calls out, so you can put calls exactly where you want them in a song.
- **Members** fills the benches, **Distance** moves you from close by to far back in the room, and **Keep murmuring** keeps the House talking when you stop. With it off, the crowd falls quiet a few seconds after you stop playing, and silence stays silent.
- The **Crowd** source follows each swell, so the grains can move with the House.

The **Chamber** effect, in either effect slot, is the room on its own: **Decay** (from half to two and a half times its natural length), **Seat** (from a front bench across the floor to the gallery above the Bar) and **Occupancy** (from empty to packed, which takes the highs and shortens the tail).

### What is real and what is an approximation

Nothing in the Chamber is recorded: no sound from Parliament or its broadcasts is in this plug-in. Everything is made as it plays.

- **The room** is a model of a long, high hall with plain oak panelling, tiers of green leather benches facing each other across a floor, and galleries, as Parliament describes the chamber. Its size (about 21 by 14 metres and 12 high) and its decay (about 1.25 s empty, 0.8 s full) are estimates tuned by ear, not measurements of the real room.
- **The voices** are synthesised from vowel sounds with the formants of Southern British English. Members murmur in made-up syllables, not words, and the calls are built sound by sound. They are meant to read as a crowd in a room, not as any real member.
- How lively the House gets, how often it swells and who joins in are choices made for music, not a record of how real sittings sound.

**Lock mix** keeps the Mix where it is while you try presets. **Save as a file** and **Open a file** at the bottom of the preset menu keep your own, in Music > Hear Hear Presets.

## Install

Every push to `main` builds an installer and puts it on the **Releases** page. Download the `.pkg` there and open it.

It isn't signed with a paid Apple Developer ID, so macOS stops it the first time. Open **System Settings > Privacy & Security**, scroll down and click **Open Anyway**. Then restart Logic. The plug-in is under **Audio Units > Hiccup Audio**.

## Good to know

- It adds no delay of its own, so it is fine to play live through.
- With **Sync** on, grains, LFOs and envelopes follow Logic's tempo and bar position while the song plays, and keep the tempo while it is stopped.
- **Freeze** stops listening and keeps playing the last few seconds. Turn it off to hear the input again.
- With **Keep murmuring** on, the Chamber makes sound with nothing coming in: it behaves like an instrument as well as an effect.
- High **Feedback** builds up. The grains are kept in bounds, but a long, loud wash can still need the Output turned down.

## For developers

    cmake -S . -B build && cmake --build build
    ctest --test-dir build

`source/engine` is plain C++ with no framework. `Params` is the table of every setting, which the plug-in builds its parameters from; `Granulator` is the grain engine; `Effects` holds the effect slots and the master section; `Modulators` the LFOs, drawn envelopes and follower; `Chamber` the Commons room model and the synthesised crowd; `Engine` chains them and applies the routing; `Presets` holds the factory presets as text. `hear-hear-render in.wav out.wav --preset "Fifths Choir"` runs it on a file, and `hear-hear-render --list` lists the presets and parameter ids. `hh_plugin_tests snapshot <folder>` renders each page of the window to a PNG.

The FFT, the WAV reader, the typeface and the installer script come from [hiccup-core](https://github.com/davidjohnsonmp/hiccup-core), pinned to one commit in `CMakeLists.txt`.

The code is under the GNU AGPL v3, as the free JUCE licence requires. The typeface is based on Josefin Sans, under the SIL Open Font License.
