// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The pieces the window is made of, in the Hiccup Audio look: black on white, square
// boxes, wide-set capitals and nothing else.
#pragma once

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace ui
{
extern const juce::Colour white, box, rule, black, grey, faint;
juce::Font font (float size, bool bold = false);
juce::Font spaced (float size, bool bold, float tracking);
void text (juce::Graphics&, const juce::String&, juce::Rectangle<float>, const juce::Font&, juce::Justification);
} // namespace ui

// The typeface, shared by every open window.
struct Faces
{
    Faces();
    juce::Typeface::Ptr regular, bold;
};

class Look final : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void fillTextEditorBackground (juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&,
                            const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
};

// One number you drag. Double-click to type, Option-click for the default, scroll or
// use the arrow keys for small steps. A hollow square shows where modulation has it now.
class Tile final : public juce::Slider, public juce::DragAndDropTarget
{
public:
    Tile (Processor&, int param, juce::String title = {});
    ~Tile() override;

    std::function<juce::String()> titleFunction;   // when the name changes, as for effect controls
    std::function<juce::String (float)> textFunction;
    std::function<bool()> activeFunction;   // greyed out when this says false, e.g. a rate while synced

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    bool keyPressed (const juce::KeyPress&) override;
    void refresh (bool audioRunning);   // from the window's timer: follows modulation
    int param() const noexcept { return index; }

    // A source dragged from the strip at the bottom of the window lands here.
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;

private:
    void startTyping();
    void finishTyping (bool keep);
    void showRoutes();
    juce::Rectangle<float> numberArea() const;
    juce::String currentTitle() const;
    juce::String currentText() const;

    Processor& processor;
    int index;
    juce::String title;
    float defaultValue = 0.0f, shownModulation = -1.0f;
    bool ignoreGesture = false, wasActive = true, dropping = false;
    int amountSlot = -1;          // Command-drag sets how far this source moves the control
    float amountStart = 0.0f;
    int routesShown = -1;
    std::unique_ptr<juce::TextEditor> entry;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// A choice, or an on/off switch. Click for the list, or to switch.
class Pick final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Pick (Processor&, int param, juce::String title = {}, bool compact = false, bool withTitle = true);
    std::function<void()> onChange;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    int param() const noexcept { return index; }
    void choose (int);
    int current() const;
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> extraPaint;   // e.g. a source's level

private:
    void showMenu();
    Processor& processor;
    int index;
    juce::String title;
    bool compact, isToggle;
    juce::ParameterAttachment attachment;
};

// The performance pad: left to right is Macro 1, bottom to top Macro 2.
class XyPad final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit XyPad (Processor&);
    // Let go mid-flick and the dot keeps going, bounces off the edges and settles.
    void drift (float seconds);   // from the window's timer, on any page
    bool drifting() const noexcept { return throwing; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void refresh();
    static juce::String targetsOf (const Processor&, hh::Source);

private:
    juce::Rectangle<float> padArea() const;
    void moveTo (juce::Point<float>);
    void stopDrift();
    Processor& processor;
    float x = -1.0f, y = -1.0f;
    bool dragging = false, throwing = false;
    juce::Point<float> velocity, lastAt;   // in pad units (0..1) a second
    double lastTime = 0.0;
};

// Something that moves controls, as a chip you drag onto the control you want it to move.
class SourceChip final : public juce::Component, public juce::SettableTooltipClient
{
public:
    SourceChip (const Processor&, hh::Source);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void refresh();
    static juce::String label (hh::Source);
    static constexpr const char* prefix = "hh-source:";

private:
    const Processor& processor;
    hh::Source source;
    float shown = -1.0f;
};

// A page tab that opens its page when a source is dragged over it, so you can carry a
// source to a control on another page.
class PageTab final : public juce::TextButton, public juce::DragAndDropTarget
{
public:
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith (SourceChip::prefix); }
    void itemDragEnter (const SourceDetails&) override { if (onClick) onClick(); }
    void itemDropped (const SourceDetails&) override {}
};

// The House from above, from the Bar to the Speaker's chair: who is talking (small
// squares) and who is calling out (large ones), on the benches either side of the floor.
class CrowdView final : public juce::Component
{
public:
    explicit CrowdView (const Processor&);
    void paint (juce::Graphics&) override;
    void refresh();

private:
    const Processor& processor;
    struct Dot { float x, y, size; bool calling; };
    std::vector<Dot> dots;
    int lastFrame = -1, idle = 0, talking = 0, calling = 0;
};

// The grains as they play: how far back each reads (left is longer ago) and at what
// pitch (up is higher). Squares grow and shrink with each grain's fade; hollow ones play
// backwards.
class GrainCloud final : public juce::Component
{
public:
    explicit GrainCloud (const Processor&);
    void paint (juce::Graphics&) override;
    void refresh();

private:
    const Processor& processor;
    struct Dot { float x, y, size; bool hollow; };
    std::vector<Dot> dots;
    int lastFrame = -1, idle = 0, playing = 0;
};

// A drawn envelope. Click to add a point, drag to move it, double-click to remove it,
// drag a line up or down to bend it. Right-click for ready-made shapes.
class EnvelopeEditor final : public juce::Component
{
public:
    EnvelopeEditor (Processor&, int which);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void refresh();

private:
    juce::Rectangle<float> plot() const;
    juce::Point<float> toScreen (float x, float y) const;
    int pointAt (juce::Point<float>) const;
    int segmentAt (float x) const;
    void commit();
    void showMenu();

    Processor& processor;
    int which;
    hh::Shape shape;
    int dragPoint = -1, bendSegment = -1;
    float bendStart = 0.0f, bendFromY = 0.0f;
    float playhead = -1.0f;
};
