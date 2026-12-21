// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Controls.h"

#include <memory>
#include <vector>

class Panel final : public juce::Component, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit Panel (Processor&);
    ~Panel() override;

    static constexpr int width = 1000, height = 690;
    static constexpr int pages = 6;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showPage (int);
    int currentPage() const noexcept { return page; }
    void tick() { timerCallback(); }   // what the timer does, for tests

private:
    void timerCallback() override;
    void layoutTiles (std::vector<juce::Component*>, int x, int y, int columns, int w, int h, int gapX, int gapY);
    Tile& tile (int param, juce::String title = {});
    Pick& pick (int param, juce::String title = {}, bool compact = false, bool withTitle = true);
    void showPresets();
    void step (int direction);
    void savePreset();
    void openPreset();

    Processor& processor;
    juce::SharedResourcePointer<Faces> faces;
    Look look;
    std::vector<std::unique_ptr<Tile>> tiles;
    std::vector<std::unique_ptr<Pick>> picks;
    std::array<std::vector<juce::Component*>, pages> onPage;

    std::array<PageTab, pages> tabs;
    juce::TextButton presetName, previous { "<" }, next { ">" }, lockMix { "Lock mix" }, bypass { "Bypass" };
    juce::TextButton throwPad { "Throw" }, swellNow { "Swell now" };
    std::vector<std::unique_ptr<SourceChip>> chips;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    XyPad pad;
    GrainCloud cloud, cloudBelow;
    EnvelopeEditor envelope1, envelope2;
    CrowdView house;
    std::unique_ptr<juce::FileChooser> chooser;
    int page = 0, lastFrame = -1, quietTicks = 100;
    juce::String padText1, padText2;
    juce::TooltipWindow tips;
};

class Editor final : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    Panel& content() noexcept { return panel; }

private:
    Processor& owner;
    Panel panel;
    juce::ComponentBoundsConstrainer limits;
};
