// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Engine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <vector>

// What the window shows. Written by the audio thread, read by the window.
struct Display
{
    static constexpr int grains = hh::Granulator::maxVoices;
    struct Grain
    {
        std::atomic<float> secondsAgo { 0.0f }, progress { 0.0f }, pan { 0.0f }, pitch { 0.0f };
        std::atomic<bool> backwards { false };
    };
    std::array<Grain, grains> grain;
    std::atomic<int> grainCount { 0 };
    std::array<std::atomic<float>, hh::P::count> modulated {};
    std::array<std::atomic<float>, (size_t) hh::Source::count> source {};
    std::array<std::atomic<float>, hh::envelopes> envelopePosition {};
    std::atomic<float> inLevel { 0.0f }, outLevel { 0.0f }, compression { 0.0f };
    static constexpr int crowdDots = hh::Crowd::talkers + hh::Crowd::callers;
    struct Member
    {
        std::atomic<float> x { 0.0f }, level { 0.0f };
        std::atomic<int> side { 1 }, row { 0 };
        std::atomic<bool> calling { false };
    };
    std::array<Member, crowdDots> member;
    std::atomic<int> memberCount { 0 }, swells { 0 };
    std::atomic<int> frames { 0 };
};

class Processor final : public juce::AudioProcessor
{
public:
    Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Hear Hear"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    juce::AudioProcessorValueTreeState& parameters() noexcept { return state; }
    const Display& display() const noexcept { return shown; }
    juce::RangedAudioParameter* parameter (int p) const { return params[(size_t) p]; }
    float value (int p) const { return values[(size_t) p]->load (std::memory_order_relaxed); }
    void setValue (int p, float v);   // from the window, as a gesture

    // The drawn envelopes. Safe from the window at any time.
    hh::Shape envelopeShape (int which) const;
    void setEnvelopeShape (int which, const hh::Shape&);

    // Presets: the factory list, plus whatever the user saved as a file.
    void loadPreset (int index);
    bool loadSettings (const juce::String& text, const juce::String& name);
    juce::String currentSettings() const;
    juce::String presetName() const { return presetLabel; }
    int presetIndex() const { return currentPreset; }

    // Modulation by dragging a source onto a control: uses the slot already joining the
    // two, or the first free one. Returns the slot, or -1 if none is free or the control
    // can't be modulated.
    int assign (hh::Source, int param, float amount = 25.0f);
    void unassign (int slot);
    std::vector<int> slotsFor (int param) const;   // the slots that move this control

    std::atomic<bool> lockMix { false };          // keep Mix when changing preset
    std::atomic<bool> padThrow { true };          // the pad drifts on after a flick
    std::atomic<float> windowScale { 1.0f };
    std::atomic<int> page { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void render (juce::AudioBuffer<float>&, bool forceBypass);
    void applyShapes();

    juce::AudioProcessorValueTreeState state;
    std::array<std::atomic<float>*, hh::P::count> values {};
    std::array<juce::RangedAudioParameter*, hh::P::count> params {};
    std::atomic<float>* bypass = nullptr;
    juce::AudioParameterBool* bypassParameter = nullptr;

    hh::Engine engine;
    mutable juce::SpinLock shapeLock;
    std::array<hh::Shape, hh::envelopes> shapes;
    std::atomic<int> shapeVersion { 0 };
    int shapeVersionUsed = -1;

    int currentPreset = 0;
    juce::String presetLabel;
    float bypassFade = 1.0f;   // 1 = effect fully in
    juce::AudioBuffer<float> dryCopy;
    Display shown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
