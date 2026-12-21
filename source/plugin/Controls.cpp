// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Controls.h"

#include "BinaryData.h"

namespace ui
{
const juce::Colour white { 0xffffffff };
const juce::Colour box { 0xfff4f4f4 };
const juce::Colour rule { 0xffcfcfcf };
const juce::Colour black { 0xff000000 };
const juce::Colour grey { 0xff606060 };
const juce::Colour faint { 0xff8a8a8a };

juce::Font font (float size, bool bold)
{
    const juce::SharedResourcePointer<Faces> faces;
    return juce::Font (juce::FontOptions (bold ? faces->bold : faces->regular).withHeight (size));
}
juce::Font spaced (float size, bool bold, float tracking) { return font (size, bold).withExtraKerningFactor (tracking); }

// The face sits high in its line, so capitals and figures need a nudge to look centred.
float nudge (float size) { return size * 0.09f; }

void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> area, const juce::Font& f, juce::Justification j)
{
    g.setFont (f);
    g.drawText (t, area.translated (0.0f, nudge (f.getHeight())), j, true);
}
} // namespace ui

using namespace ui;

Faces::Faces()
    : regular (juce::Typeface::createSystemTypefaceFor (HhData::FaceRegular_ttf, HhData::FaceRegular_ttfSize)),
      bold (juce::Typeface::createSystemTypefaceFor (HhData::FaceBold_ttf, HhData::FaceBold_ttfSize))
{
}

// Look ----------------------------------------------------------------------

Look::Look()
{
    setColour (juce::TextEditor::textColourId, black);
    setColour (juce::TextEditor::highlightColourId, rule);
    setColour (juce::TextEditor::highlightedTextColourId, black);
    setColour (juce::CaretComponent::caretColourId, black);
    setColour (juce::PopupMenu::backgroundColourId, white);
    setColour (juce::PopupMenu::textColourId, black);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, black);
    setColour (juce::PopupMenu::highlightedTextColourId, white);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto area = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    g.setColour (on ? black : (b.isEnabled() && (over || down) ? (down ? rule : box) : white));
    g.fillRect (area);
    g.setColour (b.isEnabled() || on ? black : rule);
    g.drawRect (area, 1.0f);
    if (b.hasKeyboardFocus (false))
    {
        g.setColour (on ? white : black);
        g.drawRect (area.reduced (4.0f), 1.0f);
    }
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? white : (b.isEnabled() ? black : faint));
    const float size = juce::jmin (13.5f, (float) b.getHeight() * 0.42f);
    text (g, b.getButtonText().toUpperCase(), b.getLocalBounds().toFloat().reduced (4.0f, 0.0f), spaced (size, true, 0.05f), juce::Justification::centred);
}

void Look::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (white);
    g.fillRect (0, 0, w, h);
    g.setColour (black);
    g.drawRect (0, 0, w, h);
}

juce::Rectangle<int> Look::getTooltipBounds (const juce::String& t, juce::Point<int> at, juce::Rectangle<int> parent)
{
    juce::GlyphArrangement glyphs;
    glyphs.addJustifiedText (font (16.0f), t, 0.0f, 0.0f, 260.0f, juce::Justification::left);
    const auto size = glyphs.getBoundingBox (0, -1, true).getSmallestIntegerContainer();
    return juce::Rectangle<int> (at.x + 12, at.y + 18, size.getWidth() + 22, size.getHeight() + 16).constrainedWithin (parent);
}

void Look::drawTooltip (juce::Graphics& g, const juce::String& t, int, int)
{
    g.fillAll (black);
    g.setColour (white);
    juce::GlyphArrangement glyphs;
    const auto f = font (16.0f);
    glyphs.addJustifiedText (f, t, 10.0f, 8.0f + f.getAscent(), 260.0f, juce::Justification::left);
    glyphs.draw (g);
}

void Look::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (white);
    g.setColour (black);
    g.drawRect (0, 0, w, h);
}

void Look::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool separator, bool active, bool highlighted, bool ticked,
                              bool hasSubMenu, const juce::String& t, const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (separator)
    {
        g.setColour (rule);
        g.fillRect (area.reduced (10, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    const auto r = area.toFloat();
    if (highlighted && active)
    {
        g.setColour (black);
        g.fillRect (r);
    }
    g.setColour (highlighted && active ? white : (active ? black : faint));
    if (ticked)
        g.fillRect (juce::Rectangle<float> (12.0f, r.getCentreY() - 4.0f, 8.0f, 8.0f));
    text (g, t, r.withTrimmedLeft (30.0f).withTrimmedRight (24.0f), font (16.0f, ticked), juce::Justification::centredLeft);
    if (hasSubMenu)
        text (g, ">", r.withTrimmedRight (10.0f), font (16.0f, true), juce::Justification::centredRight);
}

juce::Font Look::getPopupMenuFont() { return font (16.0f); }

void Look::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& t)
{
    g.setColour (grey);
    text (g, t.toUpperCase(), area.toFloat().withTrimmedLeft (12.0f), spaced (12.5f, true, 0.12f), juce::Justification::centredLeft);
}

// Tile ----------------------------------------------------------------------

Tile::Tile (Processor& p, int param, juce::String t) : processor (p), index (param), title (t.isEmpty() ? juce::String (hh::info (param).name) : t)
{
    setSliderStyle (LinearHorizontal);
    setTextBoxStyle (NoTextBox, false, 0, 0);
    setSliderSnapsToMousePosition (false);
    setWantsKeyboardFocus (true);
    setTitle (title);
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.parameters(), hh::info (param).id, *this);
    defaultValue = hh::info (param).def;
    setMouseDragSensitivity (300);
}

Tile::~Tile()
{
    entry.reset();
    attachment.reset();
}

juce::String Tile::currentTitle() const { return titleFunction ? titleFunction() : title; }
juce::String Tile::currentText() const
{
    const float v = (float) getValue();
    return textFunction ? textFunction (v) : juce::String (hh::valueText (index, v));
}

juce::Rectangle<float> Tile::numberArea() const
{
    const float h = (float) getHeight();
    if (h < 70.0f)
        return { 12.0f, 0.0f, (float) getWidth() - 24.0f, h - 10.0f };
    return { 12.0f, h * 0.30f, (float) getWidth() - 24.0f, h * 0.40f };
}

void Tile::refresh (bool audioRunning)
{
    // Modulation only means something while sound is going through.
    const float m = processor.display().modulated[(size_t) index].load (std::memory_order_relaxed);
    const bool moved = audioRunning && std::abs (m - (float) getValue()) > 1.0e-4f * (float) (getMaximum() - getMinimum());
    const float shown = moved ? (float) valueToProportionOfLength (juce::jlimit ((float) getMinimum(), (float) getMaximum(), m)) : -1.0f;
    const bool active = ! activeFunction || activeFunction();
    const int routes = (int) processor.slotsFor (index).size();
    if (std::abs (shown - shownModulation) > 0.002f || active != wasActive || routes != routesShown)
    {
        routesShown = routes;
        shownModulation = shown;
        wasActive = active;
        repaint();
    }
}

void Tile::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), left = 12.0f, inner = w - 24.0f;
    const bool row = h < 70.0f;
    g.setColour (box);
    g.fillRect (getLocalBounds());
    if (hasKeyboardFocus (true) && entry == nullptr)
    {
        g.setColour (black);
        g.drawRect (getLocalBounds(), 1);
    }

    juce::String t = currentTitle();
    if (amountSlot >= 0)
    {
        const float amount = processor.value (hh::mod1Amt + 3 * amountSlot);
        t = SourceChip::label ((hh::Source) juce::roundToInt (processor.value (hh::mod1Src + 3 * amountSlot))) + " " + (amount > 0 ? "+" : "")
            + juce::String (juce::roundToInt (amount)) + "%";
    }
    if (routesShown > 0)
    {
        // One small square for each source that moves this control.
        g.setColour (black);
        for (int k = 0; k < routesShown; ++k)
            g.fillRect (w - 12.0f - 8.0f * (float) (k + 1) + 2.0f, 6.0f, 5.0f, 5.0f);
    }
    if (dropping)
    {
        g.setColour (black);
        g.drawRect (getLocalBounds(), 3);
    }
    if (row)
    {
        g.setColour (black);
        text (g, t, { left, 0.0f, inner * 0.55f, h - 8.0f }, font (15.0f, true), juce::Justification::centredLeft);
        if (entry == nullptr)
            text (g, currentText(), { left, 0.0f, inner, h - 8.0f }, font (19.0f), juce::Justification::centredRight);
    }
    else
    {
        g.setColour (black);
        text (g, t, { left, 8.0f, inner, 18.0f }, font (14.5f, true), juce::Justification::centredLeft);
        if (entry == nullptr)
        {
            const float size = juce::jmin (27.0f, h * 0.31f, w * 0.19f);
            g.setColour (! activeFunction || activeFunction() ? black : faint);
            text (g, currentText(), numberArea(), font (size), juce::Justification::centredLeft);
        }
    }

    const float y = h - (row ? 7.0f : 13.0f), thumb = row ? 8.0f : 10.0f;
    const float proportion = (float) valueToProportionOfLength (getValue());
    const bool centred = getMinimum() < 0.0 && getMaximum() > 0.0;
    const float at = left + (inner - thumb) * proportion;
    g.setColour (rule);
    g.fillRect (left, y - 1.0f, inner, 2.0f);
    g.setColour (black);
    if (centred)
    {
        const float zero = left + (inner - thumb) * (float) valueToProportionOfLength (0.0) + thumb * 0.5f;
        g.fillRect (juce::jmin (zero, at + thumb * 0.5f), y - 1.0f, std::abs (at + thumb * 0.5f - zero), 2.0f);
    }
    else
        g.fillRect (left, y - 1.0f, at - left, 2.0f);
    const float grow = isMouseOverOrDragging() ? 1.5f : 0.0f;
    g.fillRect (juce::Rectangle<float> (at, y - thumb * 0.5f, thumb, thumb).expanded (grow));
    if (shownModulation >= 0.0f)
    {
        const float mx = left + (inner - thumb) * shownModulation;
        g.drawRect (juce::Rectangle<float> (mx, y - thumb * 0.5f, thumb, thumb).expanded (1.0f), 1.5f);
    }
}

void Tile::resized()
{
    Slider::resized();
    if (entry != nullptr)
        entry->setBounds (numberArea().toNearestInt().withWidth (juce::jmin (getWidth() - 24, 110)));
}

void Tile::mouseDown (const juce::MouseEvent& e)
{
    finishTyping (true);
    if (e.mods.isPopupMenu())
    {
        ignoreGesture = true;
        showRoutes();
        return;
    }
    if (e.mods.isCommandDown())
    {
        const auto slots = processor.slotsFor (index);
        if (! slots.empty())
        {
            // Command-drag: how far the newest source moves this control.
            amountSlot = slots.back();
            amountStart = processor.value (hh::mod1Amt + 3 * amountSlot);
            processor.parameter (hh::mod1Amt + 3 * amountSlot)->beginChangeGesture();
            ignoreGesture = true;
            repaint();
            return;
        }
    }
    ignoreGesture = e.mods.isAltDown();
    if (ignoreGesture)
        setValue (defaultValue, juce::sendNotificationSync);
    else
        Slider::mouseDown (e);
}

void Tile::mouseDrag (const juce::MouseEvent& e)
{
    if (amountSlot >= 0)
    {
        const float moved = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
        auto* q = processor.parameter (hh::mod1Amt + 3 * amountSlot);
        q->setValueNotifyingHost (q->convertTo0to1 (juce::jlimit (-100.0f, 100.0f, amountStart + moved * 0.5f)));
        repaint();
        return;
    }
    if (! ignoreGesture)
        Slider::mouseDrag (e);
}

void Tile::mouseUp (const juce::MouseEvent& e)
{
    if (amountSlot >= 0)
    {
        processor.parameter (hh::mod1Amt + 3 * amountSlot)->endChangeGesture();
        amountSlot = -1;
        ignoreGesture = false;
        repaint();
        return;
    }
    if (! ignoreGesture)
        Slider::mouseUp (e);
    ignoreGesture = false;
}

bool Tile::isInterestedInDragSource (const SourceDetails& d)
{
    return d.description.toString().startsWith (SourceChip::prefix) && hh::modDestinationIndex (index) > 0;
}

void Tile::itemDragEnter (const SourceDetails&)
{
    dropping = true;
    repaint();
}

void Tile::itemDragExit (const SourceDetails&)
{
    dropping = false;
    repaint();
}

void Tile::itemDropped (const SourceDetails& d)
{
    dropping = false;
    const int source = d.description.toString().fromFirstOccurrenceOf (SourceChip::prefix, false, false).getIntValue();
    processor.assign ((hh::Source) source, index);
    routesShown = -1;
    repaint();
}

void Tile::showRoutes()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    const auto slots = processor.slotsFor (index);
    if (hh::modDestinationIndex (index) <= 0)
        menu.addItem (1, "Modulation can't move this control", false);
    else if (slots.empty())
        menu.addItem (1, "Drag a source here from the bottom of the window", false);
    const float amounts[] = { -100.0f, -50.0f, -25.0f, -10.0f, 10.0f, 25.0f, 50.0f, 100.0f };
    for (int slot : slots)
    {
        juce::PopupMenu sub;
        const float now = processor.value (hh::mod1Amt + 3 * slot);
        for (size_t k = 0; k < std::size (amounts); ++k)
            sub.addItem (100 * (slot + 1) + (int) k, (amounts[k] > 0 ? "+" : "") + juce::String (juce::roundToInt (amounts[k])) + "%", true,
                         juce::approximatelyEqual (now, amounts[k]));
        sub.addSeparator();
        sub.addItem (100 * (slot + 1) + 99, "Remove");
        const auto src = (hh::Source) juce::roundToInt (processor.value (hh::mod1Src + 3 * slot));
        menu.addSubMenu (SourceChip::label (src) + "   " + (now > 0 ? "+" : "") + juce::String (juce::roundToInt (now)) + "%", sub);
    }
    juce::Component::SafePointer<Tile> self (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withStandardItemHeight (26),
                        [self, amounts] (int chosen)
                        {
                            if (self == nullptr || chosen < 100)
                                return;
                            const int slot = chosen / 100 - 1, item = chosen % 100;
                            if (item == 99)
                                self->processor.unassign (slot);
                            else if (item < (int) std::size (amounts))
                                self->processor.setValue (hh::mod1Amt + 3 * slot, amounts[item]);
                            self->routesShown = -1;
                            self->repaint();
                        });
}

void Tile::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! e.mods.isAltDown())
        startTyping();
}

bool Tile::keyPressed (const juce::KeyPress& key)
{
    const double range = getMaximum() - getMinimum();
    const double step = hh::info (index).curve == hh::Curve::integer ? 1.0 : range * (key.getModifiers().isShiftDown() ? 0.002 : 0.01);
    if (key.isKeyCode (juce::KeyPress::upKey) || key.isKeyCode (juce::KeyPress::rightKey))
        setValue (getValue() + step, juce::sendNotificationSync);
    else if (key.isKeyCode (juce::KeyPress::downKey) || key.isKeyCode (juce::KeyPress::leftKey))
        setValue (getValue() - step, juce::sendNotificationSync);
    else if (key == juce::KeyPress::returnKey)
        startTyping();
    else
        return false;
    return true;
}

void Tile::startTyping()
{
    if (entry != nullptr)
        return;
    entry = std::make_unique<juce::TextEditor>();
    entry->setFont (font (22.0f));
    entry->setJustification (juce::Justification::centredLeft);
    entry->setIndents (6, 0);
    entry->setInputRestrictions (8, "-0123456789.,");
    entry->setText (juce::String (getValue(), std::abs (getValue()) >= 100.0 ? 0 : 1), false);
    entry->setSelectAllWhenFocused (true);
    entry->onReturnKey = [this] { finishTyping (true); };
    entry->onEscapeKey = [this] { finishTyping (false); };
    entry->onFocusLost = [this] { finishTyping (true); };
    addAndMakeVisible (*entry);
    resized();
    entry->grabKeyboardFocus();
    entry->selectAll();
    repaint();
}

void Tile::finishTyping (bool keep)
{
    if (entry == nullptr)
        return;
    const auto t = entry->getText().replaceCharacter (',', '.').trim();
    entry->onFocusLost = nullptr;
    removeChildComponent (entry.get());
    // The editor may be what called this, so let it finish before it goes.
    juce::MessageManager::callAsync ([old = std::shared_ptr<juce::TextEditor> (entry.release())] {});
    if (keep && t.containsAnyOf ("0123456789"))
    {
        // Frequencies typed as "2k" don't get here; a plain number in the control's own
        // unit does. Seconds for times over a second are shown, but typed in ms.
        setValue (t.getDoubleValue(), juce::sendNotificationSync);
    }
    repaint();
}

// Pick ----------------------------------------------------------------------

Pick::Pick (Processor& p, int param, juce::String t, bool c, bool withTitle)
    : processor (p), index (param), title (! withTitle ? juce::String() : t.isEmpty() ? juce::String (hh::info (param).name) : t), compact (c),
      isToggle (hh::info (param).curve == hh::Curve::toggle),
      attachment (*p.parameter (param), [this] (float) { repaint(); if (onChange) onChange(); }, nullptr)
{
    setWantsKeyboardFocus (true);
    setTitle (t.isEmpty() ? juce::String (hh::info (param).name) : t);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

int Pick::current() const { return juce::roundToInt (processor.value (index)); }

void Pick::choose (int c)
{
    const auto& i = hh::info (index);
    attachment.setValueAsCompleteGesture ((float) juce::jlimit ((int) i.min, (int) i.max, c));
}

void Pick::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const float h = area.getHeight();
    const bool on = isToggle && current() == 1;
    const bool over = isMouseOver();
    g.setColour (on ? black : (over ? juce::Colour (0xffeaeaea) : box));
    g.fillRect (area);
    if (hasKeyboardFocus (false))
    {
        g.setColour (on ? white : black);
        g.drawRect (area, 1.0f);
    }
    const auto& i = hh::info (index);
    const juce::String value = isToggle ? (on ? "On" : "Off") : juce::String (i.choices[juce::jlimit (0, i.numChoices - 1, current())]);
    g.setColour (on ? white : black);
    if (compact || h < 70.0f)
    {
        if (title.isNotEmpty())
        {
            text (g, title, area.withTrimmedLeft (12.0f).withTrimmedRight (12.0f), font (15.0f, true), juce::Justification::centredLeft);
            text (g, value + (isToggle ? "" : "  v"), area.withTrimmedRight (12.0f), font (17.0f), juce::Justification::centredRight);
        }
        else
            text (g, value + (isToggle ? "" : "  v"), area.reduced (12.0f, 0.0f), font (17.0f), juce::Justification::centredLeft);
    }
    else
    {
        text (g, title, { 12.0f, 8.0f, area.getWidth() - 24.0f, 18.0f }, font (14.5f, true), juce::Justification::centredLeft);
        text (g, value, { 12.0f, h * 0.30f, area.getWidth() - 24.0f, h * 0.40f }, font (juce::jmin (24.0f, h * 0.28f, area.getWidth() * 0.19f)), juce::Justification::centredLeft);
        g.setColour (on ? white : grey);
        text (g, isToggle ? "click to switch" : "click to choose", { 12.0f, h - 24.0f, area.getWidth() - 24.0f, 16.0f }, font (13.0f),
              juce::Justification::centredLeft);
    }
    if (extraPaint)
        extraPaint (g, area);
}

void Pick::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isAltDown())
    {
        choose ((int) hh::info (index).def);
        return;
    }
    if (isToggle)
        choose (current() == 1 ? 0 : 1);
    else
        showMenu();
}

bool Pick::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
    {
        if (isToggle)
            choose (current() == 1 ? 0 : 1);
        else
            showMenu();
        return true;
    }
    if (key.isKeyCode (juce::KeyPress::upKey) || key.isKeyCode (juce::KeyPress::downKey))
    {
        choose (current() + (key.isKeyCode (juce::KeyPress::upKey) ? -1 : 1));
        return true;
    }
    return false;
}

void Pick::showMenu()
{
    const auto& i = hh::info (index);
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    for (int c = 0; c < i.numChoices; ++c)
        menu.addItem (c + 1, i.choices[c], true, c == current());
    juce::Component::SafePointer<Pick> self (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withStandardItemHeight (26),
                        [self] (int chosen)
                        {
                            if (self != nullptr && chosen > 0)
                                self->choose (chosen - 1);
                        });
}

// XyPad ---------------------------------------------------------------------

XyPad::XyPad (Processor& p) : processor (p)
{
    setTitle ("XY pad");
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

juce::String XyPad::targetsOf (const Processor& p, hh::Source source)
{
    juce::StringArray names;
    for (int s = 0; s < hh::modSlots; ++s)
        if (juce::roundToInt (p.value (hh::mod1Src + 3 * s)) == (int) source && ! juce::exactlyEqual (p.value (hh::mod1Amt + 3 * s), 0.0f))
        {
            const int target = hh::modDestinationParam (juce::roundToInt (p.value (hh::mod1Dst + 3 * s)));
            if (target >= 0)
                names.addIfNotAlreadyThere (hh::info (target).name);
        }
    return names.isEmpty() ? juce::String ("nothing yet") : names.joinIntoString (", ");
}

juce::Rectangle<float> XyPad::padArea() const { return getLocalBounds().toFloat().reduced (1.0f); }

void XyPad::refresh()
{
    const float nx = processor.value (hh::macro1) * 0.01f, ny = processor.value (hh::macro2) * 0.01f;
    if (! juce::exactlyEqual (nx, x) || ! juce::exactlyEqual (ny, y))
    {
        x = nx;
        y = ny;
        repaint();
    }
}

void XyPad::paint (juce::Graphics& g)
{
    const auto area = padArea();
    g.setColour (box);
    g.fillRect (getLocalBounds());
    g.setColour (rule);
    for (int k = 1; k < 4; ++k)
    {
        const float f = (float) k / 4.0f;
        g.fillRect (area.getX() + area.getWidth() * f, area.getY(), 1.0f, area.getHeight());
        g.fillRect (area.getX(), area.getY() + area.getHeight() * f, area.getWidth(), 1.0f);
    }
    const float px = area.getX() + area.getWidth() * juce::jlimit (0.0f, 1.0f, x);
    const float py = area.getBottom() - area.getHeight() * juce::jlimit (0.0f, 1.0f, y);
    g.setColour (black);
    g.fillRect (px - 0.5f, area.getY(), 1.0f, area.getHeight());
    g.fillRect (area.getX(), py - 0.5f, area.getWidth(), 1.0f);
    const float size = dragging ? 22.0f : 18.0f;
    g.fillRect (juce::Rectangle<float> (size, size).withCentre ({ px, py }));
    g.setColour (grey);
    text (g, "Macro 1", { area.getX() + 12.0f, area.getBottom() - 30.0f, 200.0f, 20.0f }, font (14.0f, true), juce::Justification::centredLeft);
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, area.getX() + 22.0f, area.getY() + 100.0f));
    text (g, "Macro 2", { area.getX() + 22.0f, area.getY() + 90.0f, 200.0f, 20.0f }, font (14.0f, true), juce::Justification::centredLeft);
}

void XyPad::moveTo (juce::Point<float> at)
{
    const auto area = padArea();
    const juce::Point<float> p { juce::jlimit (0.0f, 1.0f, (at.x - area.getX()) / area.getWidth()),
                                 juce::jlimit (0.0f, 1.0f, (area.getBottom() - at.y) / area.getHeight()) };
    // Follow how fast the dot is moving, for a throw when it is let go.
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = (float) (now - lastTime);
    if (lastTime > 0.0 && dt > 0.001f && dt < 0.25f)
        velocity = velocity * 0.5f + ((p - lastAt) / dt) * 0.5f;
    else
        velocity = {};
    lastAt = p;
    lastTime = now;
    processor.parameter (hh::macro1)->setValueNotifyingHost (p.x);
    processor.parameter (hh::macro2)->setValueNotifyingHost (p.y);
    refresh();
}

void XyPad::stopDrift()
{
    if (! throwing)
        return;
    throwing = false;
    processor.parameter (hh::macro1)->endChangeGesture();
    processor.parameter (hh::macro2)->endChangeGesture();
}

void XyPad::drift (float seconds)
{
    if (! throwing)
        return;
    juce::Point<float> p { processor.value (hh::macro1) * 0.01f, processor.value (hh::macro2) * 0.01f };
    p += velocity * seconds;
    // Bounce off the edges, losing a little each time.
    if (p.x < 0.0f || p.x > 1.0f)
    {
        velocity.x = -velocity.x * 0.8f;
        p.x = juce::jlimit (0.0f, 1.0f, p.x);
    }
    if (p.y < 0.0f || p.y > 1.0f)
    {
        velocity.y = -velocity.y * 0.8f;
        p.y = juce::jlimit (0.0f, 1.0f, p.y);
    }
    velocity *= std::pow (0.16f, seconds);   // slows to a stop over a couple of seconds
    processor.parameter (hh::macro1)->setValueNotifyingHost (p.x);
    processor.parameter (hh::macro2)->setValueNotifyingHost (p.y);
    if (velocity.getDistanceFromOrigin() < 0.02f)
        stopDrift();
    if (isShowing())
        refresh();
}

void XyPad::mouseDown (const juce::MouseEvent& e)
{
    const bool wasThrowing = throwing;
    throwing = false;   // catch it; the gestures it began carry on into this drag
    dragging = true;
    lastTime = 0.0;
    velocity = {};
    if (! wasThrowing)
    {
        processor.parameter (hh::macro1)->beginChangeGesture();
        processor.parameter (hh::macro2)->beginChangeGesture();
    }
    moveTo (e.position);
}

void XyPad::mouseDrag (const juce::MouseEvent& e) { moveTo (e.position); }

void XyPad::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    const double since = juce::Time::getMillisecondCounterHiRes() * 0.001 - lastTime;
    if (processor.padThrow.load() && since < 0.08 && velocity.getDistanceFromOrigin() > 0.25f)
    {
        velocity = velocity * 0.8f;
        throwing = true;   // the gestures stay open until it settles
    }
    else
    {
        processor.parameter (hh::macro1)->endChangeGesture();
        processor.parameter (hh::macro2)->endChangeGesture();
    }
    repaint();
}

void XyPad::mouseDoubleClick (const juce::MouseEvent&)
{
    stopDrift();
    processor.setValue (hh::macro1, 0.0f);
    processor.setValue (hh::macro2, 0.0f);
    refresh();
}

// SourceChip ------------------------------------------------------------------

SourceChip::SourceChip (const Processor& p, hh::Source s) : processor (p), source (s)
{
    setTitle (label (s));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip ("Drag onto a control to have " + label (s) + " move it. Right-click a control to change how far, or Command-drag it.");
}

juce::String SourceChip::label (hh::Source s)
{
    switch (s)
    {
        case hh::Source::macro1: return "Macro 1";
        case hh::Source::macro2: return "Macro 2";
        case hh::Source::lfo1: return "LFO 1";
        case hh::Source::lfo2: return "LFO 2";
        case hh::Source::env1: return "Env 1";
        case hh::Source::env2: return "Env 2";
        case hh::Source::follower: return "Follower";
        case hh::Source::transient: return "Transient";
        case hh::Source::crowd: return "Crowd";
        case hh::Source::none:
        case hh::Source::count: break;
    }
    return "None";
}

void SourceChip::refresh()
{
    float v = processor.display().source[(size_t) source].load (std::memory_order_relaxed);
    if (source == hh::Source::lfo1 || source == hh::Source::lfo2)
        v = 0.5f + 0.5f * v;
    v = juce::jlimit (0.0f, 1.0f, v);
    if (std::abs (v - shown) > 0.01f)
    {
        shown = v;
        repaint();
    }
}

void SourceChip::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (isMouseOverOrDragging() ? juce::Colour (0xffeaeaea) : box);
    g.fillRect (area);
    g.setColour (black);
    text (g, label (source), area.withTrimmedBottom (3.0f), font (14.0f, true), juce::Justification::centred);
    g.fillRect (area.getX(), area.getBottom() - 3.0f, area.getWidth() * juce::jmax (0.0f, shown), 3.0f);
}

void SourceChip::mouseDrag (const juce::MouseEvent&)
{
    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
        if (! container->isDragAndDropActive())
            container->startDragging (juce::String (prefix) + juce::String ((int) source), this);
}

// CrowdView -------------------------------------------------------------------

CrowdView::CrowdView (const Processor& p) : processor (p)
{
    setInterceptsMouseClicks (false, false);
    setTitle ("The House");
}

namespace
{
juce::Rectangle<float> floorOf (juce::Rectangle<float> bounds) { return bounds.reduced (60.0f, 0.0f).withTrimmedTop (40.0f).withTrimmedBottom (14.0f); }
} // namespace

void CrowdView::refresh()
{
    const auto& d = processor.display();
    const int frame = d.frames.load (std::memory_order_acquire);
    if (frame == lastFrame)
    {
        if (++idle == 15)
        {
            dots.clear();
            talking = calling = 0;
            repaint();
        }
        return;
    }
    lastFrame = frame;
    idle = 0;
    const auto area = floorOf (getLocalBounds().toFloat());
    const float rowHeight = area.getHeight() * 0.075f, middle = area.getCentreY();
    dots.clear();
    talking = calling = 0;
    const int count = d.memberCount.load (std::memory_order_acquire);
    for (int m = 0; m < count; ++m)
    {
        const auto& member = d.member[(size_t) m];
        const float level = member.level.load (std::memory_order_relaxed);
        const bool isCalling = member.calling.load (std::memory_order_relaxed);
        (isCalling ? calling : talking) += 1;
        const int side = member.side.load (std::memory_order_relaxed), row = member.row.load (std::memory_order_relaxed);
        // Seen from the Bar, the left-hand benches are at the top.
        const float y = middle + (float) side * (area.getHeight() * 0.18f + rowHeight * (float) row + rowHeight * 0.5f);
        const float x = area.getX() + area.getWidth() * member.x.load (std::memory_order_relaxed);
        dots.push_back ({ x, y, (isCalling ? 8.0f : 4.0f) + 8.0f * juce::jlimit (0.0f, 1.0f, level), isCalling });
    }
    repaint();
}

void CrowdView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (box);
    g.fillRect (bounds);
    g.setColour (black);
    text (g, "The House", { 18.0f, 10.0f, 200.0f, 22.0f }, font (17.0f, true), juce::Justification::centredLeft);
    g.setColour (grey);
    text (g, juce::String (talking) + " talking, " + juce::String (calling) + " calling out", { bounds.getWidth() - 318.0f, 10.0f, 300.0f, 22.0f },
          font (15.0f), juce::Justification::centredRight);

    const auto area = floorOf (bounds);
    const float rowHeight = area.getHeight() * 0.075f, middle = area.getCentreY();
    // Five rows of benches either side of the floor, and the Table in the middle.
    g.setColour (rule);
    for (int side : { -1, 1 })
        for (int row = 0; row < 5; ++row)
        {
            const float y = middle + (float) side * (area.getHeight() * 0.18f + rowHeight * (float) row + rowHeight * 0.5f);
            g.fillRect (area.getX(), y - 0.5f, area.getWidth(), 1.0f);
        }
    g.drawRect (juce::Rectangle<float> (area.getWidth() * 0.16f, area.getHeight() * 0.14f).withCentre ({ area.getX() + area.getWidth() * 0.62f, middle }), 1.0f);
    g.fillRect (juce::Rectangle<float> (14.0f, 14.0f).withCentre ({ area.getRight() + 26.0f, middle }));
    g.setColour (grey);
    text (g, "Bar", { 12.0f, middle - 10.0f, 44.0f, 20.0f }, font (13.5f), juce::Justification::centred);
    text (g, "Chair", { area.getRight() + 4.0f, middle + 10.0f, 46.0f, 20.0f }, font (13.5f), juce::Justification::centred);
    text (g, "Table", { area.getX() + area.getWidth() * 0.62f - 40.0f, middle - 10.0f, 80.0f, 20.0f }, font (13.5f), juce::Justification::centred);

    for (const auto& d : dots)
    {
        const auto r = juce::Rectangle<float> (d.size, d.size).withCentre ({ d.x, d.y });
        g.setColour (d.calling ? black : grey);
        g.fillRect (r);
    }
}

// GrainCloud ----------------------------------------------------------------

GrainCloud::GrainCloud (const Processor& p) : processor (p)
{
    setInterceptsMouseClicks (false, false);
    setTitle ("Grains");
}

void GrainCloud::refresh()
{
    const auto& d = processor.display();
    const int frame = d.frames.load (std::memory_order_acquire);
    if (frame == lastFrame)
    {
        if (++idle == 15)
        {
            dots.clear();
            playing = 0;
            repaint();
        }
        return;
    }
    lastFrame = frame;
    idle = 0;
    const auto area = getLocalBounds().toFloat().reduced (18.0f, 0.0f).withTrimmedTop (40.0f).withTrimmedBottom (30.0f);
    const int count = d.grainCount.load (std::memory_order_acquire);
    dots.clear();
    constexpr float span = 3.0f;   // seconds shown
    for (int g = 0; g < count; ++g)
    {
        const auto& grain = d.grain[(size_t) g];
        const float ago = grain.secondsAgo.load (std::memory_order_relaxed);
        const float progress = grain.progress.load (std::memory_order_relaxed);
        const float pitch = juce::jlimit (-24.0f, 24.0f, grain.pitch.load (std::memory_order_relaxed));
        const float fade = std::sin (juce::MathConstants<float>::pi * juce::jlimit (0.0f, 1.0f, progress));
        const float xs = area.getRight() - area.getWidth() * juce::jlimit (0.0f, 1.0f, ago / span);
        const float ys = area.getCentreY() - area.getHeight() * 0.5f * pitch / 24.0f + 4.0f * grain.pan.load (std::memory_order_relaxed);
        dots.push_back ({ xs, ys, 4.0f + 12.0f * fade, grain.backwards.load (std::memory_order_relaxed) });
    }
    playing = count;
    repaint();
}

void GrainCloud::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (box);
    g.fillRect (bounds);
    const auto area = bounds.reduced (18.0f, 0.0f).withTrimmedTop (40.0f).withTrimmedBottom (30.0f);
    g.setColour (black);
    text (g, "Grains", { 18.0f, 10.0f, 200.0f, 22.0f }, font (17.0f, true), juce::Justification::centredLeft);
    g.setColour (grey);
    const bool frozen = processor.value (hh::freeze) > 0.5f;
    text (g, (frozen ? "Frozen.  " : "") + juce::String (playing) + (playing == 1 ? " playing" : " playing"),
          { bounds.getWidth() - 318.0f, 10.0f, 300.0f, 22.0f }, font (15.0f), juce::Justification::centredRight);
    g.setColour (rule);
    g.fillRect (area.getX(), area.getCentreY(), area.getWidth(), 1.0f);
    for (const auto& [seconds, label] : { std::pair<float, const char*> { 3.0f, "3 s ago" }, { 2.0f, "2 s" }, { 1.0f, "1 s" }, { 0.0f, "now" } })
    {
        const float xs = area.getRight() - area.getWidth() * seconds / 3.0f;
        g.setColour (rule);
        g.fillRect (xs, area.getY(), 1.0f, area.getHeight());
        g.setColour (grey);
        const auto where = seconds >= 3.0f ? juce::Rectangle<float> (xs, area.getBottom() + 6.0f, 80.0f, 16.0f)
                         : seconds <= 0.0f ? juce::Rectangle<float> (xs - 80.0f, area.getBottom() + 6.0f, 80.0f, 16.0f)
                                           : juce::Rectangle<float> (xs - 40.0f, area.getBottom() + 6.0f, 80.0f, 16.0f);
        text (g, label, where, font (13.5f),
              seconds >= 3.0f ? juce::Justification::centredLeft : (seconds <= 0.0f ? juce::Justification::centredRight : juce::Justification::centred));
    }
    g.setColour (grey);
    text (g, "+24", { area.getX() + 4.0f, area.getY() - 2.0f, 60.0f, 16.0f }, font (13.0f), juce::Justification::centredLeft);
    text (g, "-24", { area.getX() + 4.0f, area.getBottom() - 16.0f, 60.0f, 16.0f }, font (13.0f), juce::Justification::centredLeft);
    g.setColour (black);
    for (const auto& d : dots)
    {
        const auto r = juce::Rectangle<float> (d.size, d.size).withCentre ({ d.x, d.y });
        if (d.hollow)
            g.drawRect (r, 1.5f);
        else
            g.fillRect (r);
    }
}

// EnvelopeEditor --------------------------------------------------------------

EnvelopeEditor::EnvelopeEditor (Processor& p, int w) : processor (p), which (w)
{
    shape = processor.envelopeShape (which);
    setTitle ("Envelope " + juce::String (which + 1));
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

juce::Rectangle<float> EnvelopeEditor::plot() const { return getLocalBounds().toFloat().withTrimmedTop (34.0f).reduced (14.0f, 10.0f); }

juce::Point<float> EnvelopeEditor::toScreen (float px, float py) const
{
    const auto a = plot();
    return { a.getX() + a.getWidth() * px, a.getBottom() - a.getHeight() * py };
}

int EnvelopeEditor::pointAt (juce::Point<float> at) const
{
    for (int i = 0; i < shape.count; ++i)
        if (toScreen (shape.points[(size_t) i].x, shape.points[(size_t) i].y).getDistanceFrom (at) < 9.0f)
            return i;
    return -1;
}

int EnvelopeEditor::segmentAt (float px) const
{
    int s = shape.count - 1;   // the one that wraps round from the last point
    for (int i = 0; i < shape.count; ++i)
        if (shape.points[(size_t) i].x <= px)
            s = i;
    return px < shape.points[0].x ? shape.count - 1 : s;
}

void EnvelopeEditor::refresh()
{
    if (dragPoint < 0 && bendSegment < 0)
    {
        const auto now = processor.envelopeShape (which);
        if (! (now == shape))
        {
            shape = now;
            repaint();
        }
    }
    const float position = processor.display().envelopePosition[(size_t) which].load (std::memory_order_relaxed);
    if (std::abs (position - playhead) > 0.001f)
    {
        playhead = position;
        repaint();
    }
}

void EnvelopeEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (box);
    g.fillRect (bounds);
    g.setColour (black);
    text (g, "Envelope " + juce::String (which + 1), { 14.0f, 8.0f, 200.0f, 20.0f }, font (15.5f, true), juce::Justification::centredLeft);
    g.setColour (grey);
    text (g, "click to add, double-click to remove, drag to bend",
          { 120.0f, 8.0f, bounds.getWidth() - 134.0f, 20.0f }, font (13.5f), juce::Justification::centredRight);

    const auto a = plot();
    g.setColour (rule);
    for (int k = 1; k < 4; ++k)
        g.fillRect (a.getX() + a.getWidth() * (float) k / 4.0f, a.getY(), 1.0f, a.getHeight());
    g.fillRect (a.getX(), a.getBottom(), a.getWidth(), 1.0f);

    juce::Path line;
    const int steps = juce::jmax (64, (int) a.getWidth());
    for (int s = 0; s <= steps; ++s)
    {
        const float px = (float) s / (float) steps;
        const auto p = toScreen (px, shape.at (juce::jmin (px, 0.99999f)));
        if (s == 0)
            line.startNewSubPath (p);
        else
            line.lineTo (p);
    }
    g.setColour (black);
    g.strokePath (line, juce::PathStrokeType (2.0f));
    for (int i = 0; i < shape.count; ++i)
    {
        const auto p = toScreen (shape.points[(size_t) i].x, shape.points[(size_t) i].y);
        g.fillRect (juce::Rectangle<float> (i == dragPoint ? 12.0f : 9.0f, i == dragPoint ? 12.0f : 9.0f).withCentre (p));
    }
    if (playhead >= 0.0f)
    {
        const auto p = toScreen (playhead, shape.at (playhead));
        g.setColour (grey);
        g.fillRect (p.x - 0.5f, a.getY(), 1.0f, a.getHeight());
        g.setColour (black);
        g.drawRect (juce::Rectangle<float> (12.0f, 12.0f).withCentre (p), 1.5f);
    }
}

void EnvelopeEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showMenu();
        return;
    }
    const auto a = plot();
    dragPoint = pointAt (e.position);
    if (dragPoint < 0)
    {
        const float px = juce::jlimit (0.0f, 1.0f, (e.position.x - a.getX()) / a.getWidth());
        const float py = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
        // Near the line, a drag bends it; elsewhere a click adds a point.
        const auto onLine = toScreen (px, shape.at (px));
        if (std::abs (onLine.y - e.position.y) < 10.0f && shape.count > 1 && ! e.mods.isCommandDown())
        {
            bendSegment = segmentAt (px);
            bendStart = shape.points[(size_t) bendSegment].curve;
            bendFromY = e.position.y;
        }
        else if (shape.count < hh::Shape::maxPoints)
        {
            shape.points[(size_t) shape.count++] = { px, py, 0.0f };
            shape.tidy();
            for (int i = 0; i < shape.count; ++i)
                if (juce::exactlyEqual (shape.points[(size_t) i].x, px) && juce::exactlyEqual (shape.points[(size_t) i].y, py))
                    dragPoint = i;
            commit();
        }
    }
    repaint();
}

void EnvelopeEditor::mouseDrag (const juce::MouseEvent& e)
{
    const auto a = plot();
    if (dragPoint >= 0)
    {
        auto& p = shape.points[(size_t) dragPoint];
        const float lo = dragPoint > 0 ? shape.points[(size_t) dragPoint - 1].x : 0.0f;
        const float hi = dragPoint + 1 < shape.count ? shape.points[(size_t) dragPoint + 1].x : 1.0f;
        p.x = juce::jlimit (lo, hi, (e.position.x - a.getX()) / a.getWidth());
        p.y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
        commit();
    }
    else if (bendSegment >= 0)
    {
        // Up bends the line to rise early, down to rise late; flipped for a falling line.
        const auto& from = shape.points[(size_t) bendSegment];
        const auto& to = shape.points[(size_t) ((bendSegment + 1) % shape.count)];
        const float direction = to.y >= from.y ? 1.0f : -1.0f;
        shape.points[(size_t) bendSegment].curve = juce::jlimit (-1.0f, 1.0f, bendStart + direction * (bendFromY - e.position.y) / 80.0f);
        commit();
    }
    repaint();
}

void EnvelopeEditor::mouseUp (const juce::MouseEvent&)
{
    dragPoint = bendSegment = -1;
    repaint();
}

void EnvelopeEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = pointAt (e.position);
    if (i >= 0 && shape.count > 2)
    {
        for (int k = i; k + 1 < shape.count; ++k)
            shape.points[(size_t) k] = shape.points[(size_t) k + 1];
        --shape.count;
        commit();
    }
    else if (i < 0)
    {
        // Double-click on a bent line straightens it.
        const float px = juce::jlimit (0.0f, 1.0f, (e.position.x - plot().getX()) / plot().getWidth());
        shape.points[(size_t) segmentAt (px)].curve = 0.0f;
        commit();
    }
    dragPoint = bendSegment = -1;
    repaint();
}

void EnvelopeEditor::commit() { processor.setEnvelopeShape (which, shape); }

void EnvelopeEditor::showMenu()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    const char* names[] = { "Rise and fall", "Swell", "Ramp up", "Ramp down", "Square", "Four steps", "Eight steps", "Flat" };
    for (int i = 0; i < 8; ++i)
        menu.addItem (i + 1, names[i]);
    juce::Component::SafePointer<EnvelopeEditor> self (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withStandardItemHeight (26), [self] (int chosen)
    {
        if (self == nullptr || chosen <= 0)
            return;
        hh::Shape s;
        const char* text[] = { "0,0,0 0.5,1,0", "0,0,0.5 0.08,1,-0.6 0.7,0.1,0", "0,0,0 0.98,1,0", "0,1,0 0.98,0,0", "0,1,0 0.49,1,0 0.5,0,0 0.99,0,0",
                               "0,0,0 0.24,0,0 0.25,0.33,0 0.49,0.33,0 0.5,0.66,0 0.74,0.66,0 0.75,1,0 0.99,1,0",
                               "0,0,0 0.124,0,0 0.125,0.5,0 0.249,0.5,0 0.25,0.25,0 0.374,0.25,0 0.375,1,0 0.499,1,0 0.5,0.75,0 0.624,0.75,0 0.625,0.125,0 0.749,0.125,0 0.75,0.625,0 0.874,0.625,0 0.875,0.375,0 0.999,0.375,0",
                               "0,0.5,0" };
        if (s.fromText (text[chosen - 1]))
        {
            self->shape = s;
            self->commit();
            self->repaint();
        }
    });
}
