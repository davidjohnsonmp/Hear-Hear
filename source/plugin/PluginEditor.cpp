// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "Presets.h"

using namespace ui;

namespace
{
const char* const pageNames[Panel::pages] = { "Play", "Grains", "Effects", "Motion", "Routing", "Chamber" };
constexpr int chipY = 646;   // the strip of sources along the bottom
constexpr int top = 124;   // where a page's content starts

const char* tipFor (int p)
{
    switch (p)
    {
        case hh::grainSize: return "How long each grain lasts. Short grains buzz and stutter; long ones smear into a wash.";
        case hh::density: return "How many grains start each second.";
        case hh::sync: return "Start grains in time with the song, on the division set beside it.";
        case hh::division: return "How often grains start when Sync is on.";
        case hh::position: return "How far back in time a grain starts. Longer sounds more like an echo.";
        case hh::spray: return "Adds up to this much more to Position, at random, for each grain.";
        case hh::pitch: return "Moves every grain up or down, in semitones, onto the scale chosen.";
        case hh::pitchSpread: return "Moves each grain up or down at random by up to this much, onto the scale chosen.";
        case hh::scale: return "The notes grain pitches snap to, counted from the pitch of what you play. Free doesn't snap.";
        case hh::reverse: return "How many grains play backwards. 100% reverses them all.";
        case hh::shape: return "The fade on each grain. Low is smooth and soft; high is square and choppy.";
        case hh::stereo: return "How widely grains are scattered left and right.";
        case hh::voices: return "The most grains that may play at once. Extra grains are skipped.";
        case hh::jitter: return "Loosens the timing of grains, so they don't start like clockwork.";
        case hh::feedback: return "Sends the grains back in, so they are granulated again: the grain delay.";
        case hh::freeze: return "Stops listening and keeps playing grains from the last few seconds.";
        case hh::grainLowCut: return "Takes the lows out of the grains only.";
        case hh::grainHighCut: return "Takes the highs out of the grains only.";
        case hh::compress: return "Evens out the level of everything that comes out.";
        case hh::mix: return "How much of the effect you hear. 0% is only what you played.";
        case hh::input: return "Level into the plug-in.";
        case hh::output: return "Level out of the plug-in.";
        case hh::followAttack: return "How fast the follower rises when you play louder.";
        case hh::followRelease: return "How fast the follower falls when you play softer.";
        case hh::followGain: return "Turns the follower up, so quieter playing still moves it.";
        case hh::glide: return "Slides each grain up or down by this much as it plays.";
        case hh::burst: return "Starts extra grains at once on each note you pick or word you sing.";
        case hh::transientSens: return "How easily a note's start counts as a transient. Higher catches softer notes.";
        case hh::env1Retrigger:
        case hh::env2Retrigger: return "Start the envelope again from the beginning on every transient.";
        case hh::crowd: return "How loud the House is. At 0% there is no crowd.";
        case hh::members: return "How many members are in: more voices, and a thicker murmur.";
        case hh::murmur: return "Members talking among themselves. Rises as you play harder.";
        case hh::rumble: return "Benches, feet and papers.";
        case hh::calls: return "How loud the calls are when the House swells.";
        case hh::callType: return "What the House calls out. Mixed picks one each time, and the other side may answer back.";
        case hh::swellRate: return "How often the House swells on its own, each minute.";
        case hh::react: return "How much your playing stirs the House: louder playing livens it, hard accents set off calls.";
        case hh::keepMurmur: return "Keep the House talking when you stop playing. Off, it falls quiet a few seconds after you stop.";
        case hh::swell: return "Each time this switches on, the House calls out. Automate it to put calls where you want them.";
        case hh::crowdRoom: return "Close and dry, or far back in the chamber.";
        default: return "";
    }
}
} // namespace

Tile& Panel::tile (int param, juce::String title)
{
    tiles.push_back (std::make_unique<Tile> (processor, param, title));
    auto& t = *tiles.back();
    t.setTooltip (tipFor (param));
    addChildComponent (t);
    return t;
}

Pick& Panel::pick (int param, juce::String title, bool compact, bool withTitle)
{
    picks.push_back (std::make_unique<Pick> (processor, param, title, compact, withTitle));
    auto& p = *picks.back();
    p.setTooltip (tipFor (param));
    addChildComponent (p);
    return p;
}

Panel::Panel (Processor& p)
    : processor (p), pad (p), cloud (p), cloudBelow (p), envelope1 (p, 0), envelope2 (p, 1), house (p), tips (this, 600)
{
    setLookAndFeel (&look);
    tips.setLookAndFeel (&look);

    for (int i = 0; i < pages; ++i)
    {
        auto& t = tabs[(size_t) i];
        t.setButtonText (pageNames[i]);
        t.setClickingTogglesState (false);
        t.setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i < pages - 1 ? juce::Button::ConnectedOnRight : 0));
        t.onClick = [this, i] { showPage (i); };
        addAndMakeVisible (t);
    }
    for (auto* b : { &presetName, &previous, &next, &lockMix, &bypass })
    {
        b->setWantsKeyboardFocus (true);
        addAndMakeVisible (*b);
    }
    presetName.onClick = [this] { showPresets(); };
    previous.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    previous.setConnectedEdges (juce::Button::ConnectedOnRight);
    presetName.setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    next.setConnectedEdges (juce::Button::ConnectedOnLeft);
    lockMix.setClickingTogglesState (true);
    lockMix.setToggleState (processor.lockMix.load(), juce::dontSendNotification);
    lockMix.onClick = [this] { processor.lockMix = lockMix.getToggleState(); };
    lockMix.setTooltip ("Keep the Mix where it is when you change preset.");
    bypass.setClickingTogglesState (true);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.parameters(), "bypass", bypass);
    presetName.setTooltip ("Choose a preset, or save and open your own.");

    // Play: the pad, the grains and the controls you reach for most.
    addChildComponent (pad);
    addChildComponent (cloud);
    onPage[0] = { &pad, &cloud };
    for (int param : { hh::grainSize, hh::density, hh::pitch, hh::feedback, hh::position, hh::reverse, hh::mix })
        onPage[0].push_back (&tile (param));
    onPage[0].push_back (&pick (hh::freeze, {}, true));
    pad.setTooltip ("Drag to move Macro 1 (left to right) and Macro 2 (bottom to top). Flick and let go to throw it. Double-click to go back to the corner.");
    throwPad.setClickingTogglesState (true);
    throwPad.setToggleState (processor.padThrow.load(), juce::dontSendNotification);
    throwPad.onClick = [this] { processor.padThrow = throwPad.getToggleState(); };
    throwPad.setTooltip ("On: flick the pad and let go, and the dot drifts on and settles. Off: it stays where you let go.");
    addChildComponent (throwPad);
    onPage[0].push_back (&throwPad);

    // Grains: everything about them.
    onPage[1].push_back (&tile (hh::grainSize));
    auto& dens = tile (hh::density);
    dens.activeFunction = [this] { return processor.value (hh::sync) < 0.5f; };
    onPage[1].push_back (&dens);
    onPage[1].push_back (&pick (hh::sync));
    onPage[1].push_back (&pick (hh::division));
    for (int param : { hh::jitter, hh::voices, hh::position, hh::spray, hh::pitch, hh::pitchSpread })
        onPage[1].push_back (&tile (param));
    onPage[1].push_back (&pick (hh::scale));
    onPage[1].push_back (&tile (hh::reverse));
    for (int param : { hh::shape, hh::stereo, hh::feedback })
        onPage[1].push_back (&tile (param));
    onPage[1].push_back (&pick (hh::freeze));
    onPage[1].push_back (&tile (hh::grainLowCut, "Low Cut"));
    onPage[1].push_back (&tile (hh::grainHighCut, "High Cut"));
    onPage[1].push_back (&tile (hh::glide, "Glide"));
    onPage[1].push_back (&tile (hh::burst));
    addChildComponent (cloudBelow);
    onPage[1].push_back (&cloudBelow);

    // Effects: two slots and the master section.
    for (int s = 0; s < hh::fxSlots; ++s)
    {
        const int base = hh::fx1Type + 5 * s;
        auto& type = pick (base, "Effect " + juce::String (s + 1));
        onPage[2].push_back (&type);
        for (int k = 0; k < 3; ++k)
        {
            auto& t = tile (base + 1 + k);
            t.titleFunction = [this, base, k]
            {
                const auto e = (hh::Effect) juce::roundToInt (processor.value (base));
                return e == hh::Effect::off ? juce::String ("Control ") + "ABC"[k] : juce::String (hh::controlName (e, k));
            };
            t.textFunction = [this, base, k] (float v)
            {
                const auto e = (hh::Effect) juce::roundToInt (processor.value (base));
                return e == hh::Effect::off ? juce::String (juce::roundToInt (v)) + "%" : juce::String (hh::controlText (e, k, v * 0.01f));
            };
            t.setTooltip ("What this does depends on the effect chosen.");
            onPage[2].push_back (&t);
        }
        auto& m = tile (base + 4, "Mix");
        m.setTooltip ("How much of this effect you hear.");
        onPage[2].push_back (&m);
        type.onChange = [this] { for (auto& t : tiles) t->repaint(); };
    }
    for (int param : { hh::compress, hh::lowCut, hh::highCut, hh::input, hh::output, hh::mix })
        onPage[2].push_back (&tile (param));

    // Motion: the drawn envelopes, the LFOs and the follower.
    addChildComponent (envelope1);
    addChildComponent (envelope2);
    onPage[3] = { &envelope1, &envelope2 };
    for (int k = 0; k < 2; ++k)
    {
        const int base = k == 0 ? hh::env1Rate : hh::env2Rate;
        auto& rate = tile (base, "Rate");
        rate.activeFunction = [this, base] { return processor.value (base + 1) < 0.5f; };
        rate.setTooltip ("Cycles a second, when Sync is off.");
        onPage[3].push_back (&rate);
        onPage[3].push_back (&pick (base + 1, "Sync"));
        onPage[3].push_back (&pick (base + 2, "Length"));
        onPage[3].push_back (&pick (k == 0 ? hh::env1Retrigger : hh::env2Retrigger, "Retrigger"));
    }
    for (int k = 0; k < 2; ++k)
    {
        const int base = k == 0 ? hh::lfo1Shape : hh::lfo2Shape;
        const juce::String name = "LFO " + juce::String (k + 1);
        onPage[3].push_back (&pick (base, name));
        auto& rate = tile (base + 1, "Rate");
        rate.activeFunction = [this, base] { return processor.value (base + 2) < 0.5f; };
        rate.setTooltip ("Cycles a second, when Sync is off.");
        onPage[3].push_back (&rate);
        onPage[3].push_back (&pick (base + 2, "Sync"));
        onPage[3].push_back (&pick (base + 3, "Length"));
    }
    for (int param : { hh::followAttack, hh::followRelease, hh::followGain, hh::transientSens })
        onPage[3].push_back (&tile (param, param == hh::transientSens ? juce::String ("Sensitivity") : juce::String()));

    // Routing: eight slots, each a source, a target and an amount.
    for (int s = 0; s < hh::modSlots; ++s)
    {
        const int base = hh::mod1Src + 3 * s;
        auto& source = pick (base, {}, true, false);
        source.extraPaint = [this, base] (juce::Graphics& g, juce::Rectangle<float> area)
        {
            // How the source is moving right now, as a thin bar along the bottom.
            const int src = juce::roundToInt (processor.value (base));
            if (src <= 0)
                return;
            float v = processor.display().source[(size_t) src].load (std::memory_order_relaxed);
            const bool bipolar = src == (int) hh::Source::lfo1 || src == (int) hh::Source::lfo2;
            if (bipolar)
                v = 0.5f + 0.5f * v;
            g.setColour (black);
            g.fillRect (area.getX(), area.getBottom() - 3.0f, area.getWidth() * juce::jlimit (0.0f, 1.0f, v), 3.0f);
        };
        onPage[4].push_back (&source);
        onPage[4].push_back (&pick (base + 1, {}, true, false));
        auto& amount = tile (base + 2, "Amount");
        amount.setTooltip ("How far the source moves the target, and which way. 100% can sweep the whole range.");
        onPage[4].push_back (&amount);
    }

    // Chamber: the House of Commons, approximately.
    addChildComponent (house);
    onPage[5].push_back (&house);
    for (int param : { hh::crowd, hh::members, hh::murmur, hh::rumble, hh::calls })
        onPage[5].push_back (&tile (param));
    onPage[5].push_back (&pick (hh::callType));
    for (int param : { hh::swellRate, hh::react, hh::crowdRoom })
        onPage[5].push_back (&tile (param));
    onPage[5].push_back (&pick (hh::keepMurmur));
    swellNow.setTooltip ("The House calls out now. The Swell parameter does the same from automation.");
    swellNow.onClick = [this]
    {
        processor.setValue (hh::swell, 1.0f);
        juce::Component::SafePointer<Panel> self (this);
        juce::Timer::callAfterDelay (150, [self] { if (self != nullptr) self->processor.setValue (hh::swell, 0.0f); });
    };
    addChildComponent (swellNow);
    onPage[5].push_back (&swellNow);

    // Along the bottom of every page: the sources, to drag onto any control.
    for (int s = 1; s < (int) hh::Source::count; ++s)
    {
        chips.push_back (std::make_unique<SourceChip> (processor, (hh::Source) s));
        addAndMakeVisible (*chips.back());
    }

    setSize (width, height);
    showPage (juce::jlimit (0, pages - 1, processor.page.load()));
    startTimerHz (30);
}

Panel::~Panel()
{
    tips.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void Panel::showPage (int index)
{
    page = juce::jlimit (0, pages - 1, index);
    processor.page = page;
    for (int i = 0; i < pages; ++i)
    {
        tabs[(size_t) i].setToggleState (i == page, juce::dontSendNotification);
        for (auto* c : onPage[(size_t) i])
            c->setVisible (false);
    }
    for (auto* c : onPage[(size_t) page])
        c->setVisible (true);
    repaint();
}

void Panel::timerCallback()
{
    pad.drift (1.0f / 30.0f);
    for (auto& chip : chips)
        chip->refresh();
    if (page == 5)
        house.refresh();
    const int frame = processor.display().frames.load (std::memory_order_acquire);
    quietTicks = frame == lastFrame ? quietTicks + 1 : 0;
    lastFrame = frame;
    for (auto& t : tiles)
        if (t->isVisible())
            t->refresh (quietTicks < 10);
    if (page == 0)
    {
        pad.refresh();
        cloud.refresh();
        const auto a = XyPad::targetsOf (processor, hh::Source::macro1), b = XyPad::targetsOf (processor, hh::Source::macro2);
        if (a != padText1 || b != padText2)
        {
            padText1 = a;
            padText2 = b;
            repaint (28, 520, 420, 100);
        }
    }
    if (page == 1)
        cloudBelow.refresh();
    if (page == 3)
    {
        envelope1.refresh();
        envelope2.refresh();
    }
    if (page == 4 || page == 3 || page == 5)
        for (auto& p : picks)
            if (p->isVisible() && p->extraPaint)
                p->repaint();
    const juce::String name = processor.presetName().isEmpty() ? juce::String ("Init") : processor.presetName();
    if (presetName.getButtonText() != name)
        presetName.setButtonText (name);
}

void Panel::step (int direction)
{
    const int count = processor.getNumPrograms();
    int i = processor.presetIndex();
    i = i < 0 ? (direction > 0 ? 0 : count - 1) : (i + direction + count) % count;
    processor.loadPreset (i);
}

void Panel::showPresets()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&look);
    const auto& list = hh::factoryPresets();
    for (const char* group : { "Guitar", "Vocal", "Texture", "Rhythm", "Chamber" })
    {
        menu.addSectionHeader (group);
        for (size_t i = 0; i < list.size(); ++i)
            if (juce::String (list[i].group) == group)
                menu.addItem ((int) i + 1, list[i].name, true, (int) i == processor.presetIndex());
    }
    menu.addSeparator();
    menu.addItem (1000, "Save as a file...");
    menu.addItem (1001, "Open a file...");
    juce::Component::SafePointer<Panel> self (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetName).withMinimumWidth (presetName.getWidth()).withStandardItemHeight (26),
                        [self] (int chosen)
                        {
                            if (self == nullptr || chosen <= 0)
                                return;
                            if (chosen == 1000)
                                self->savePreset();
                            else if (chosen == 1001)
                                self->openPreset();
                            else
                                self->processor.loadPreset (chosen - 1);
                        });
}

void Panel::savePreset()
{
    const auto folder = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Hear Hear Presets");
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Save preset", folder.getChildFile (processor.presetName().isEmpty() ? "My preset" : processor.presetName()).withFileExtension ("hearhear"), "*.hearhear");
    juce::Component::SafePointer<Panel> self (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [self] (const juce::FileChooser& c)
                          {
                              if (self == nullptr || c.getResult() == juce::File())
                                  return;
                              const auto file = c.getResult().withFileExtension ("hearhear");
                              if (file.replaceWithText (self->processor.currentSettings()))
                                  self->processor.loadSettings (self->processor.currentSettings(), file.getFileNameWithoutExtension());
                          });
}

void Panel::openPreset()
{
    const auto folder = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Hear Hear Presets");
    chooser = std::make_unique<juce::FileChooser> ("Open preset", folder, "*.hearhear");
    juce::Component::SafePointer<Panel> self (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [self] (const juce::FileChooser& c)
    {
        if (self != nullptr && c.getResult().existsAsFile())
            self->processor.loadSettings (c.getResult().loadFileAsString(), c.getResult().getFileNameWithoutExtension());
    });
}

void Panel::paint (juce::Graphics& g)
{
    g.fillAll (white);
    const auto wordmark = spaced (23.5f, true, 0.27f);
    g.setColour (black);
    text (g, "HEAR HEAR", { 28.0f, 20.0f, 300.0f, 34.0f }, wordmark, juce::Justification::centredLeft);
    const float used = juce::GlyphArrangement::getStringWidth (wordmark, "HEAR HEAR");
    g.setColour (grey);
    text (g, "by hiccup audio", { 28.0f + used + 12.0f, 21.5f, 200.0f, 34.0f }, font (17.0f), juce::Justification::centredLeft);

    const auto label = [&] (const juce::String& t, float x, float y)
    {
        g.setColour (grey);
        text (g, t.toUpperCase(), { x, y, 400.0f, 18.0f }, spaced (12.5f, true, 0.12f), juce::Justification::centredLeft);
    };
    if (page == 0)
    {
        g.setColour (black);
        text (g, "Left to right", { 28.0f, 528.0f, 140.0f, 20.0f }, font (15.0f, true), juce::Justification::centredLeft);
        text (g, "Bottom to top", { 28.0f, 552.0f, 140.0f, 20.0f }, font (15.0f, true), juce::Justification::centredLeft);
        g.setColour (grey);
        text (g, padText1, { 150.0f, 528.0f, 238.0f, 20.0f }, font (15.0f), juce::Justification::centredLeft);
        text (g, padText2, { 150.0f, 552.0f, 238.0f, 20.0f }, font (15.0f), juce::Justification::centredLeft);
        text (g, "Change these on Routing.", { 28.0f, 584.0f, 255.0f, 20.0f }, font (14.0f), juce::Justification::centredLeft);
    }
    else if (page == 2)
    {
        label ("Effect 1", 28.0f, (float) top - 2.0f);
        label ("Effect 2", 28.0f, (float) top + 122.0f);
        label ("Master", 28.0f, (float) top + 246.0f);
        g.setColour (grey);
        text (g, "Effect 1 runs into Effect 2, on the grains only. Master is on everything that comes out.",
              { 28.0f, (float) top + 380.0f, 944.0f, 20.0f }, font (15.0f), juce::Justification::centredLeft);
    }
    else if (page == 3)
    {
        label ("LFOs", 28.0f, 402.0f);
        label ("Follower: how loud you play", 28.0f, 510.0f);
        label ("Transient: where each note starts", 516.0f, 510.0f);
    }
    else if (page == 5)
    {
        g.setColour (grey);
        text (g, "Synthesised, not recorded: an approximation of a busy sitting. The crowd comes in after Mix, before the Master section.",
              { 28.0f, (float) top + 476.0f, 944.0f, 20.0f }, font (15.0f), juce::Justification::centredLeft);
    }
    else if (page == 4)
    {
        label ("Source", 74.0f, (float) top - 2.0f);
        label ("Target", 334.0f, (float) top - 2.0f);
        label ("Amount", 654.0f, (float) top - 2.0f);
        g.setColour (black);
        for (int s = 0; s < hh::modSlots; ++s)
            text (g, juce::String (s + 1), { 28.0f, (float) (top + 20 + s * 58), 36.0f, 46.0f }, font (20.0f, true), juce::Justification::centredLeft);
    }
    g.setColour (rule);
    g.fillRect (28.0f, (float) chipY - 12.0f, 944.0f, 1.0f);
    g.setColour (grey);
    text (g, "DRAG ONTO A CONTROL", { 28.0f, (float) chipY, 190.0f, 30.0f }, spaced (12.5f, true, 0.12f), juce::Justification::centredLeft);
}

void Panel::layoutTiles (std::vector<juce::Component*> items, int x, int y, int columns, int w, int h, int gapX, int gapY)
{
    for (size_t i = 0; i < items.size(); ++i)
        items[i]->setBounds (x + (int) (i % (size_t) columns) * (w + gapX), y + (int) (i / (size_t) columns) * (h + gapY), w, h);
}

void Panel::resized()
{
    if (onPage[4].empty())
        return;   // still being built
    previous.setBounds (width - 28 - 36 - 260 - 36, 19, 36, 36);
    presetName.setBounds (width - 28 - 36 - 260, 19, 260, 36);
    next.setBounds (width - 28 - 36, 19, 36, 36);
    for (int i = 0; i < pages; ++i)
        tabs[(size_t) i].setBounds (28 + i * 112, 72, 113, 34);
    for (size_t k = 0; k < chips.size(); ++k)
        chips[k]->setBounds (220 + (int) k * 84, chipY, 80, 30);
    bypass.setBounds (width - 28 - 92, 72, 92, 34);
    lockMix.setBounds (width - 28 - 92 - 10 - 118, 72, 118, 34);

    // Play
    auto& play = onPage[0];
    pad.setBounds (28, top, 360, 380);
    cloud.setBounds (408, top, 564, 258);
    layoutTiles ({ play.begin() + 2, play.begin() + 6 }, 408, top + 270, 4, 134, 92, 9, 12);
    layoutTiles ({ play.begin() + 6, play.begin() + 10 }, 408, top + 374, 4, 134, 92, 9, 12);
    throwPad.setBounds (290, top + 455, 98, 30);

    // Grains: seven across, three down, the grains underneath.
    auto& grains = onPage[1];
    layoutTiles ({ grains.begin(), grains.end() - 1 }, 28, top, 7, 126, 92, 10, 12);
    cloudBelow.setBounds (28, top + 3 * 104, 944, 192);

    // Effects
    auto& fx = onPage[2];
    layoutTiles ({ fx.begin(), fx.begin() + 5 }, 28, top + 20, 5, 181, 92, 10, 0);
    layoutTiles ({ fx.begin() + 5, fx.begin() + 10 }, 28, top + 144, 5, 181, 92, 10, 0);
    layoutTiles ({ fx.begin() + 10, fx.end() }, 28, top + 268, 6, 148, 92, 11, 0);

    // Motion
    auto& motion = onPage[3];
    envelope1.setBounds (28, top, 470, 126);
    envelope2.setBounds (28, top + 138, 470, 126);
    layoutTiles ({ motion.begin() + 2, motion.begin() + 6 }, 510, top + 17, 4, 112, 92, 4, 0);
    layoutTiles ({ motion.begin() + 6, motion.begin() + 10 }, 510, top + 155, 4, 112, 92, 4, 0);
    layoutTiles ({ motion.begin() + 10, motion.begin() + 18 }, 28, 422, 8, 112, 80, 7, 0);
    layoutTiles ({ motion.begin() + 18, motion.begin() + 21 }, 28, 530, 3, 148, 80, 11, 0);
    motion[21]->setBounds (516, 530, 148, 80);

    // Routing
    auto& routing = onPage[4];
    for (int s = 0; s < hh::modSlots; ++s)
    {
        const int y = top + 20 + s * 58;
        routing[(size_t) (3 * s)]->setBounds (74, y, 250, 46);
        routing[(size_t) (3 * s + 1)]->setBounds (334, y, 310, 46);
        routing[(size_t) (3 * s + 2)]->setBounds (654, y, 318, 46);
    }

    // Chamber
    auto& chamber = onPage[5];
    house.setBounds (28, top, 944, 240);
    layoutTiles ({ chamber.begin() + 1, chamber.begin() + 7 }, 28, top + 254, 6, 148, 92, 11, 0);
    layoutTiles ({ chamber.begin() + 7, chamber.begin() + 11 }, 28, top + 360, 6, 148, 92, 11, 0);
    swellNow.setBounds (28 + 4 * 159, top + 360, 148, 92);
}

// Editor --------------------------------------------------------------------

Editor::Editor (Processor& p) : AudioProcessorEditor (p), owner (p), panel (p)
{
    addAndMakeVisible (panel);
    limits.setFixedAspectRatio ((double) Panel::width / Panel::height);
    limits.setSizeLimits (Panel::width * 3 / 4, Panel::height * 3 / 4, Panel::width * 2, Panel::height * 2);
    setConstrainer (&limits);
    setResizable (true, true);
    const float scale = owner.windowScale.load();
    setSize (juce::roundToInt ((float) Panel::width * scale), juce::roundToInt ((float) Panel::height * scale));
}

void Editor::paint (juce::Graphics& g) { g.fillAll (white); }

void Editor::resized()
{
    const float scale = (float) getWidth() / (float) Panel::width;
    panel.setTransform (juce::AffineTransform::scale (scale));
    panel.setBounds (0, 0, Panel::width, Panel::height);
    owner.windowScale = scale;
}
