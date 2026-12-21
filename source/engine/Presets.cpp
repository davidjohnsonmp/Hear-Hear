// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The factory presets. Each names only what differs from the defaults. Macro 1 is the
// XY pad's left-right and Macro 2 its up-down, so every preset gives both a job.
#include "Presets.h"

namespace hh
{
const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = {
        { "Init", "Texture",
          "mod1Src Macro 1\nmod1Dst Density\nmod1Amt 40\n"
          "mod2Src Macro 1\nmod2Dst Spray\nmod2Amt 30\n"
          "mod3Src Macro 2\nmod3Dst Feedback\nmod3Amt 60\n"
          "mod4Src Macro 2\nmod4Dst Pitch Spread\nmod4Amt 25\n" },

        // Guitar ------------------------------------------------------------
        { "Low String Shimmer", "Guitar",
          "size 300\ndensity 20\npitchSpread 12\nscale Octaves\nshape 10\nstereo 80\nfeedback 35\nmix 40\n"
          "fx1Type Reverb\nfx1A 70\nfx1B 60\nfx1C 80\nfx1Mix 50\nlowCut 60\n"
          "mod1Src Macro 1\nmod1Dst Feedback\nmod1Amt 50\nmod2Src Macro 2\nmod2Dst Effect 1 Mix\nmod2Amt 50\n" },
        { "Drop D Stutter", "Guitar",
          "sync 1\ndivision 1/16\nsize 80\nshape 90\njitter 0\nposition 0\nspray 0\nstereo 20\nmix 60\n"
          "fx1Type Drive\nfx1A 30\nfx1B 55\nfx1C 0\nfx1Mix 60\n"
          "mod1Src Macro 1\nmod1Dst Grain Size\nmod1Amt -45\nmod2Src Macro 2\nmod2Dst Reverse\nmod2Amt 80\n" },
        { "Seven String Glitch", "Guitar",
          "sync 1\ndivision 1/32\nsize 40\nshape 100\njitter 0\nreverse 30\npitchSpread 12\nscale Octaves\nposition 20\nspray 80\nmix 50\n"
          "fx1Type Crusher\nfx1A 40\nfx1B 30\nfx1C 80\nfx1Mix 50\n"
          "mod1Src Macro 1\nmod1Dst Reverse\nmod1Amt 60\nmod2Src Macro 2\nmod2Dst Effect 1 Mix\nmod2Amt 50\n" },
        { "Ambient Swells", "Guitar",
          "size 800\ndensity 8\nshape 0\nposition 400\nspray 600\nstereo 100\nfeedback 30\nmix 60\n"
          "fx1Type Chorus\nfx1A 25\nfx1B 40\nfx1C 10\nfx1Mix 40\nfx2Type Reverb\nfx2A 85\nfx2B 50\nfx2C 90\nfx2Mix 60\n"
          "mod1Src Macro 1\nmod1Dst Spray\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Feedback\nmod2Amt 50\n"
          "mod3Src Follower\nmod3Dst Mix\nmod3Amt -30\n" },
        { "Fifths Choir", "Guitar",
          "size 400\ndensity 25\nshape 5\npitchSpread 7\nscale Fifths\nstereo 90\nvoices 20\nmix 45\n"
          "fx2Type Reverb\nfx2A 65\nfx2B 45\nfx2C 70\nfx2Mix 45\n"
          "mod1Src Macro 1\nmod1Dst Pitch Spread\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Density\nmod2Amt 30\n" },
        { "Reverse Lead Tail", "Guitar",
          "size 400\ndensity 10\nreverse 100\nposition 300\nspray 100\nshape 15\nmix 35\n"
          "fx1Type Delay\nfx1A 70\nfx1B 40\nfx1C 100\nfx1Mix 35\n"
          "mod1Src Macro 1\nmod1Dst Position\nmod1Amt 30\nmod2Src Macro 2\nmod2Dst Effect 1 B\nmod2Amt 50\n" },
        { "Octave Down Doom", "Guitar",
          "size 200\ndensity 30\npitch -12\nshape 20\nstereo 30\nmix 50\n"
          "fx1Type Drive\nfx1A 45\nfx1B 35\nfx1C 0\nfx1Mix 70\nfx2Type Filter\nfx2A 60\nfx2B 20\nfx2C 10\nfx2Mix 100\n"
          "mod1Src Macro 1\nmod1Dst Effect 2 A\nmod1Amt 35\nmod2Src Macro 2\nmod2Dst Effect 1 A\nmod2Amt 40\n" },
        { "Pitch Cascade", "Guitar",
          "size 150\ndensity 15\npitch 7\nscale Major\nposition 250\nspray 20\nfeedback 70\nshape 20\nmix 40\nhighCut 9000\n"
          "mod1Src Macro 1\nmod1Dst Feedback\nmod1Amt 25\nmod2Src Macro 2\nmod2Dst Pitch\nmod2Amt 25\n" },
        { "Frozen Pad", "Guitar",
          "size 1000\ndensity 30\nshape 0\nposition 600\nspray 1000\nstereo 100\nvoices 24\nmix 70\n"
          "fx2Type Reverb\nfx2A 80\nfx2B 40\nfx2C 100\nfx2Mix 50\nlfo1Shape Drift\nlfo1Rate 0.15\n"
          "mod1Src LFO 1\nmod1Dst Position\nmod1Amt 20\nmod2Src Macro 1\nmod2Dst Pitch Spread\nmod2Amt 30\nmod3Src Macro 2\nmod3Dst Grain High Cut\nmod3Amt -50\n" },

        // Vocal -------------------------------------------------------------
        { "Vocal Halo", "Vocal",
          "size 250\ndensity 18\nshape 0\npitchSpread 12\nscale Octaves\nstereo 100\nfeedback 25\nmix 35\nlowCut 120\n"
          "fx2Type Reverb\nfx2A 70\nfx2B 55\nfx2C 75\nfx2Mix 50\n"
          "mod1Src Macro 1\nmod1Dst Mix\nmod1Amt 35\nmod2Src Macro 2\nmod2Dst Feedback\nmod2Amt 45\n" },
        { "Stacked Harmony", "Vocal",
          "size 180\ndensity 30\nshape 10\npitchSpread 7\nscale Major chord\nstereo 80\nvoices 20\nmix 40\n"
          "fx1Type Chorus\nfx1A 20\nfx1B 35\nfx1C 0\nfx1Mix 40\n"
          "mod1Src Macro 1\nmod1Dst Pitch Spread\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Stereo Spread\nmod2Amt 30\n" },
        { "Whisper Cloud", "Vocal",
          "size 60\ndensity 80\nshape 20\nposition 150\nspray 500\nstereo 100\nvoices 24\ngrainLowCut 300\ngrainHighCut 8000\nmix 50\n"
          "fx2Type Reverb\nfx2A 60\nfx2B 70\nfx2C 60\nfx2Mix 40\n"
          "mod1Src Macro 1\nmod1Dst Spray\nmod1Amt 50\nmod2Src Macro 2\nmod2Dst Grain Size\nmod2Amt 40\n" },
        { "Tiny Grain Buzz", "Vocal",
          "size 14\ndensity 100\nshape 40\nposition 10\nspray 30\nvoices 24\nmix 55\n"
          "fx1Type Filter\nfx1A 75\nfx1B 45\nfx1C 50\nfx1Mix 80\n"
          "mod1Src Macro 1\nmod1Dst Grain Size\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Effect 1 A\nmod2Amt -40\n" },
        { "Vocal Chop", "Vocal",
          "sync 1\ndivision 1/16T\nsize 90\nshape 90\njitter 0\nreverse 50\nposition 40\nspray 300\nmix 55\n"
          "fx1Type Crusher\nfx1A 25\nfx1B 15\nfx1C 85\nfx1Mix 35\n"
          "mod1Src Macro 1\nmod1Dst Spray\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Pitch Spread\nmod2Amt 30\nscale Minor pentatonic\n" },
        { "Breath Trail", "Vocal",
          "size 300\ndensity 12\nreverse 100\nposition 500\nspray 300\nfeedback 45\nmix 30\n"
          "fx1Type Delay\nfx1A 75\nfx1B 35\nfx1C 60\nfx1Mix 30\n"
          "mod1Src Follower\nmod1Dst Mix\nmod1Amt -40\nmod2Src Macro 1\nmod2Dst Feedback\nmod2Amt 40\nmod3Src Macro 2\nmod3Dst Effect 1 Mix\nmod3Amt 50\n" },

        // Texture -----------------------------------------------------------
        { "Grain Delay", "Texture",
          "size 200\ndensity 15\nposition 375\nspray 10\nshape 30\nfeedback 50\nmix 35\n"
          "mod1Src Macro 1\nmod1Dst Position\nmod1Amt 30\nmod2Src Macro 2\nmod2Dst Feedback\nmod2Amt 40\n" },
        { "Shimmer Wash", "Texture",
          "size 350\ndensity 16\npitch 12\nscale Octaves\nshape 0\nfeedback 60\nstereo 100\nmix 50\n"
          "fx2Type Reverb\nfx2A 90\nfx2B 65\nfx2C 100\nfx2Mix 60\n"
          "mod1Src Macro 1\nmod1Dst Feedback\nmod1Amt 30\nmod2Src Macro 2\nmod2Dst Effect 2 Mix\nmod2Amt 40\n" },
        { "Underwater", "Texture",
          "size 220\ndensity 20\npitch -5\nscale Fifths\npitchSpread 5\nmix 60\n"
          "fx1Type Chorus\nfx1A 30\nfx1B 90\nfx1C 40\nfx1Mix 60\nfx2Type Filter\nfx2A 55\nfx2B 50\nfx2C 10\nfx2Mix 100\n"
          "lfo1Shape Sine\nlfo1Rate 0.3\nmod1Src LFO 1\nmod1Dst Effect 2 A\nmod1Amt 15\n"
          "mod2Src Macro 1\nmod2Dst Effect 2 A\nmod2Amt 30\nmod3Src Macro 2\nmod3Dst Effect 1 B\nmod3Amt -50\n" },
        { "Phaser Rain", "Texture",
          "size 40\ndensity 60\nspray 600\nstereo 100\nvoices 24\nmix 55\n"
          "fx1Type Phaser\nfx1A 30\nfx1B 70\nfx1C 50\nfx1Mix 50\nfx2Type Reverb\nfx2A 55\nfx2B 50\nfx2C 60\nfx2Mix 35\n"
          "mod1Src Macro 1\nmod1Dst Density\nmod1Amt 30\nmod2Src Macro 2\nmod2Dst Effect 1 A\nmod2Amt 40\n" },
        { "Broken Radio", "Texture",
          "size 120\ndensity 20\nmix 60\nlowCut 250\nhighCut 6000\n"
          "fx1Type Crusher\nfx1A 55\nfx1B 40\nfx1C 60\nfx1Mix 70\nfx2Type Filter\nfx2A 70\nfx2B 60\nfx2C 50\nfx2Mix 100\n"
          "lfo1Shape Steps\nlfo1Rate 4\nmod1Src LFO 1\nmod1Dst Pitch Spread\nmod1Amt 20\n"
          "mod2Src Macro 1\nmod2Dst Effect 1 A\nmod2Amt 40\nmod3Src Macro 2\nmod3Dst Effect 2 A\nmod3Amt 25\n" },
        { "Swell Machine", "Texture",
          "size 300\ndensity 20\nshape 5\nstereo 80\nmix 60\nenv1Sync 1\nenv1Division 1 bar\nenv2Sync 1\nenv2Division 2 bars\n"
          "fx2Type Reverb\nfx2A 65\nfx2B 50\nfx2C 70\nfx2Mix 40\n"
          "mod1Src Envelope 1\nmod1Dst Mix\nmod1Amt 40\nmod2Src Envelope 2\nmod2Dst Pitch Spread\nmod2Amt 30\n"
          "mod3Src Macro 1\nmod3Dst Grain Size\nmod3Amt 40\nmod4Src Macro 2\nmod4Dst Feedback\nmod4Amt 50\nscale Octaves\n" },

        // Rhythm ------------------------------------------------------------
        { "Gated Eighths", "Rhythm",
          "sync 1\ndivision 1/8\nsize 120\nshape 100\njitter 0\nposition 0\nspray 0\nmix 70\nenv1Sync 1\nenv1Division 1/4\n"
          "fx1Type Filter\nfx1A 70\nfx1B 40\nfx1C 10\nfx1Mix 100\n"
          "mod1Src Envelope 1\nmod1Dst Effect 1 A\nmod1Amt 25\nmod2Src Macro 1\nmod2Dst Grain Size\nmod2Amt -40\nmod3Src Macro 2\nmod3Dst Effect 1 B\nmod3Amt 50\n"
          "envelope1Shape 0,1,0.6 0.5,0,0\n" },
        { "Triplet Scatter", "Rhythm",
          "sync 1\ndivision 1/8T\nsize 100\nshape 60\njitter 10\npitchSpread 12\nscale Minor pentatonic\nstereo 100\nspray 200\nmix 50\n"
          "fx1Type Delay\nfx1A 62\nfx1B 30\nfx1C 100\nfx1Mix 30\n"
          "mod1Src Macro 1\nmod1Dst Pitch Spread\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Effect 1 Mix\nmod2Amt 50\n" },
        { "Half-time Smear", "Rhythm",
          "sync 1\ndivision 1/4\nsize 700\nshape 0\njitter 0\nposition 200\nspray 50\nmix 55\nenv2Sync 1\nenv2Division 2 bars\n"
          "fx2Type Chorus\nfx2A 15\nfx2B 50\nfx2C 20\nfx2Mix 40\n"
          "mod1Src Envelope 2\nmod1Dst Position\nmod1Amt 40\nmod2Src Macro 1\nmod2Dst Grain Size\nmod2Amt -30\nmod3Src Macro 2\nmod3Dst Reverse\nmod3Amt 70\n" },
        { "Pulse Pitch Steps", "Rhythm",
          "sync 1\ndivision 1/16\nsize 110\nshape 70\njitter 0\nposition 30\nspray 0\nscale Minor\nmix 50\nlfo1Shape Steps\nlfo1Sync 1\nlfo1Division 1/8\n"
          "mod1Src LFO 1\nmod1Dst Pitch\nmod1Amt 15\nmod2Src Macro 1\nmod2Dst Pitch Spread\nmod2Amt 30\nmod3Src Macro 2\nmod3Dst Feedback\nmod3Amt 50\n" },
        { "Picked Sparks", "Rhythm",
          "size 90\ndensity 6\nshape 40\nposition 10\nspray 30\nstereo 90\nburst 60\nglide 12\nscale Free\nmix 45\ntransientSens 60\n"
          "env1Retrigger 1\nenv1Sync 1\nenv1Division 1/4\nenvelope1Shape 0,1,-0.6 1,0,0\n"
          "fx2Type Delay\nfx2A 55\nfx2B 35\nfx2C 100\nfx2Mix 30\n"
          "mod1Src Envelope 1\nmod1Dst Density\nmod1Amt 45\nmod2Src Macro 1\nmod2Dst Grain Glide\nmod2Amt -50\nmod3Src Macro 2\nmod3Dst Burst\nmod3Amt 40\n" },

        // Chamber: the House of Commons, synthesised ------------------------
        { "Government Benches", "Chamber",
          "size 350\ndensity 14\nshape 10\nstereo 70\nfeedback 20\nmix 40\n"
          "fx2Type Chamber\nfx2A 45\nfx2B 30\nfx2C 60\nfx2Mix 45\n"
          "crowd 55\ncallType Hear, hear\nreact 75\nswellRate 1\n"
          "mod1Src Macro 1\nmod1Dst Crowd\nmod1Amt 40\nmod2Src Macro 2\nmod2Dst Effect 2 Mix\nmod2Amt 45\nmod3Src Crowd\nmod3Dst Feedback\nmod3Amt 30\n" },
        { "Division Bell Swell", "Chamber",
          "size 800\ndensity 10\nshape 0\nposition 300\nspray 500\nstereo 100\nfeedback 40\nmix 55\n"
          "fx1Type Chamber\nfx1A 75\nfx1B 70\nfx1C 30\nfx1Mix 55\n"
          "crowd 60\nmembers 650\nswellRate 6\nreact 50\nkeepMurmur 1\ncrowdRoom 70\n"
          "mod1Src Crowd\nmod1Dst Mix\nmod1Amt 25\nmod2Src Macro 1\nmod2Dst Swell Rate\nmod2Amt 50\nmod3Src Macro 2\nmod3Dst Distance\nmod3Amt -50\n" },
        { "Order Paper Waves", "Chamber",
          "sync 1\ndivision 1/16\nsize 70\nshape 80\njitter 10\nspray 60\nstereo 80\nburst 50\nmix 45\n"
          "fx1Type Chamber\nfx1A 30\nfx1B 20\nfx1C 80\nfx1Mix 35\n"
          "crowd 50\nrumble 90\nmurmur 50\ncalls 40\nreact 80\n"
          "mod1Src Transient\nmod1Dst Reverse\nmod1Amt 60\nmod2Src Macro 1\nmod2Dst Rumble\nmod2Amt 40\nmod3Src Macro 2\nmod3Dst Burst\nmod3Amt 50\n" },
        { "Shame Chorus", "Chamber",
          "size 200\ndensity 18\npitchSpread 5\nscale Minor chord\nshape 20\nstereo 80\nmix 40\n"
          "fx2Type Chamber\nfx2A 50\nfx2B 40\nfx2C 70\nfx2Mix 40\n"
          "crowd 60\ncallType Shame\ncalls 75\nreact 95\nswellRate 0\n"
          "mod1Src Crowd\nmod1Dst Pitch Spread\nmod1Amt 30\nmod2Src Macro 1\nmod2Dst Calls\nmod2Amt 25\nmod3Src Macro 2\nmod3Dst Feedback\nmod3Amt 50\n" },
        { "Mocking Ooh", "Chamber",
          "size 500\ndensity 16\nshape 0\nglide 7\nscale Free\nstereo 90\nfeedback 25\nmix 45\n"
          "fx2Type Chamber\nfx2A 60\nfx2B 50\nfx2C 50\nfx2Mix 45\n"
          "crowd 55\ncallType Ooh\nswellRate 3\nreact 60\n"
          "mod1Src Crowd\nmod1Dst Grain Glide\nmod1Amt 30\nmod2Src Macro 1\nmod2Dst Grain Glide\nmod2Amt -60\nmod3Src Macro 2\nmod3Dst Crowd\nmod3Amt 40\n" },
        { "Answer The Question", "Chamber",
          "sync 1\ndivision 1/8\nsize 150\nshape 70\njitter 0\nposition 0\nspray 20\nburst 40\nglide -5\nmix 50\n"
          "fx1Type Drive\nfx1A 25\nfx1B 50\nfx1C 0\nfx1Mix 40\nfx2Type Chamber\nfx2A 40\nfx2B 30\nfx2C 70\nfx2Mix 35\n"
          "crowd 60\ncallType Answer the question\ncalls 90\nreact 100\nswellRate 2\n"
          "mod1Src Transient\nmod1Dst Pitch Spread\nmod1Amt 30\nmod2Src Macro 1\nmod2Dst Burst\nmod2Amt 50\nmod3Src Macro 2\nmod3Dst Calls\nmod3Amt 10\npitchSpread 5\n" },
        { "Late Night Sitting", "Chamber",
          "size 900\ndensity 6\nshape 0\nposition 500\nspray 800\nstereo 100\nfeedback 35\nmix 50\nhighCut 9000\n"
          "fx2Type Chamber\nfx2A 85\nfx2B 90\nfx2C 10\nfx2Mix 55\n"
          "crowd 35\nmembers 60\nkeepMurmur 1\nmurmur 50\nrumble 30\ncalls 30\nswellRate 1\ncrowdRoom 80\nreact 30\n"
          "lfo1Shape Drift\nlfo1Rate 0.1\nmod1Src LFO 1\nmod1Dst Murmur\nmod1Amt 30\nmod2Src Macro 1\nmod2Dst Crowd\nmod2Amt 40\nmod3Src Macro 2\nmod3Dst Effect 2 A\nmod3Amt -40\n" },
    };
    return list;
}
} // namespace hh
