// Hear Hear by Hiccup Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
constexpr auto bypassId = "bypass";
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < hh::P::count; ++p)
    {
        const auto& i = hh::info (p);
        const ParameterID id { i.id, 1 };
        switch (i.curve)
        {
            case hh::Curve::toggle:
                layout.add (std::make_unique<AudioParameterBool> (id, i.name, i.def > 0.5f));
                break;
            case hh::Curve::choice:
            {
                StringArray names;
                for (int c = 0; c < i.numChoices; ++c)
                    names.add (i.choices[c]);
                layout.add (std::make_unique<AudioParameterChoice> (id, i.name, names, (int) i.def));
                break;
            }
            case hh::Curve::integer:
                layout.add (std::make_unique<AudioParameterInt> (id, i.name, (int) i.min, (int) i.max, (int) i.def,
                                                                 AudioParameterIntAttributes().withLabel (i.unit)));
                break;
            case hh::Curve::linear:
            case hh::Curve::log:
            {
                NormalisableRange<float> range (
                    i.min, i.max,
                    [p] (float, float, float x) { return hh::fromNormal (p, x); },
                    [p] (float, float, float v) { return hh::toNormal (p, v); },
                    [p] (float, float, float v) { return hh::snap (p, v); });
                layout.add (std::make_unique<AudioParameterFloat> (
                    id, i.name, range, i.def,
                    AudioParameterFloatAttributes()
                        .withLabel (i.unit)
                        .withStringFromValueFunction ([p] (float v, int) { return String (hh::valueText (p, v)); })
                        .withValueFromStringFunction ([] (const String& s) { return s.retainCharacters ("-0123456789.").getFloatValue(); })));
                break;
            }
        }
    }
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { bypassId, 1 }, "Bypass", false));
    return layout;
}

Processor::Processor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "HearHear", createLayout())
{
    for (int p = 0; p < hh::P::count; ++p)
    {
        values[(size_t) p] = state.getRawParameterValue (hh::info (p).id);
        params[(size_t) p] = state.getParameter (hh::info (p).id);
        jassert (values[(size_t) p] != nullptr && params[(size_t) p] != nullptr);
    }
    bypass = state.getRawParameterValue (bypassId);
    bypassParameter = dynamic_cast<juce::AudioParameterBool*> (state.getParameter (bypassId));
    for (int k = 0; k < hh::envelopes; ++k)
        shapes[(size_t) k] = engine.envelopeShape (k);
    engine.prepare (48000.0);
    loadPreset (0);
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    return in == layouts.getMainOutputChannelSet() && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock lock (getCallbackLock());
    engine.prepare (sampleRate, samplesPerBlock);
    dryCopy.setSize (2, juce::jmax (1, samplesPerBlock), false, false, true);
    bypassFade = bypass->load() > 0.5f ? 0.0f : 1.0f;
}

void Processor::reset()
{
    const juce::ScopedLock lock (getCallbackLock());
    engine.reset();
}

void Processor::setValue (int p, float v)
{
    if (auto* q = parameter (p))
    {
        q->beginChangeGesture();
        q->setValueNotifyingHost (q->convertTo0to1 (v));
        q->endChangeGesture();
    }
}

hh::Shape Processor::envelopeShape (int which) const
{
    const juce::SpinLock::ScopedLockType lock (shapeLock);
    return shapes[(size_t) juce::jlimit (0, hh::envelopes - 1, which)];
}

void Processor::setEnvelopeShape (int which, const hh::Shape& s)
{
    if (which < 0 || which >= hh::envelopes)
        return;
    hh::Shape tidy = s;
    tidy.tidy();
    {
        const juce::SpinLock::ScopedLockType lock (shapeLock);
        shapes[(size_t) which] = tidy;
    }
    ++shapeVersion;
}

void Processor::applyShapes()
{
    const int version = shapeVersion.load();
    if (version == shapeVersionUsed)
        return;
    const juce::SpinLock::ScopedTryLockType lock (shapeLock);
    if (! lock.isLocked())
        return;   // the window is mid-edit; pick it up next block
    for (int k = 0; k < hh::envelopes; ++k)
        engine.setShape (k, shapes[(size_t) k]);
    shapeVersionUsed = version;
}

void Processor::render (juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int channels = juce::jmin (2, getMainBusNumInputChannels(), buffer.getNumChannels());
    for (int c = channels; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, total);
    if (channels == 0 || total == 0)
        return;

    double beat = -1.0, bpm = 120.0;
    bool playing = false;
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
        {
            if (const auto tempo = position->getBpm())
                bpm = *tempo;
            if (const auto ppq = position->getPpqPosition())
                beat = *ppq;
            playing = position->getIsPlaying() && beat >= 0.0;
        }
    engine.setTransport (beat, bpm, playing);

    for (int p = 0; p < hh::P::count; ++p)
        engine.set (p, values[(size_t) p]->load (std::memory_order_relaxed));
    applyShapes();

    float inPeak = 0.0f;
    for (int c = 0; c < channels; ++c)
        inPeak = juce::jmax (inPeak, buffer.getMagnitude (c, 0, total));

    const float target = forceBypass || bypass->load (std::memory_order_relaxed) > 0.5f ? 0.0f : 1.0f;
    if (target < 0.5f && bypassFade <= 0.0f)
    {
        shown.inLevel = inPeak;
        shown.outLevel = inPeak;
        return;   // fully bypassed: the input goes straight through
    }
    if (dryCopy.getNumSamples() < total)
        dryCopy.setSize (2, total, false, false, true);
    for (int c = 0; c < channels; ++c)
        dryCopy.copyFrom (c, 0, buffer, c, 0, total);

    engine.process (buffer.getWritePointer (0), channels > 1 ? buffer.getWritePointer (1) : nullptr, total);

    if (target < 0.5f || bypassFade < 1.0f)
    {
        const float step = (target - bypassFade) / (float) total;
        for (int c = 0; c < channels; ++c)
        {
            float g = bypassFade;
            auto* out = buffer.getWritePointer (c);
            const auto* dry = dryCopy.getReadPointer (c);
            for (int i = 0; i < total; ++i)
            {
                g += step;
                out[i] = dry[i] + g * (out[i] - dry[i]);
            }
        }
        bypassFade = target;
    }

    // What the window shows.
    for (int p = 0; p < hh::P::count; ++p)
        shown.modulated[(size_t) p].store (engine.modulated (p), std::memory_order_relaxed);
    for (int s = 0; s < (int) hh::Source::count; ++s)
        shown.source[(size_t) s].store (engine.source ((hh::Source) s), std::memory_order_relaxed);
    for (int k = 0; k < hh::envelopes; ++k)
        shown.envelopePosition[(size_t) k].store ((float) engine.envelopePosition (k), std::memory_order_relaxed);
    std::array<hh::Granulator::View, Display::grains> view {};
    const int count = engine.grainView (view.data(), Display::grains);
    for (int g = 0; g < count; ++g)
    {
        auto& d = shown.grain[(size_t) g];
        d.secondsAgo.store (view[(size_t) g].secondsAgo, std::memory_order_relaxed);
        d.progress.store (view[(size_t) g].progress, std::memory_order_relaxed);
        d.pan.store (view[(size_t) g].pan, std::memory_order_relaxed);
        d.pitch.store (view[(size_t) g].pitch, std::memory_order_relaxed);
        d.backwards.store (view[(size_t) g].backwards, std::memory_order_relaxed);
    }
    shown.grainCount.store (count, std::memory_order_release);
    std::array<hh::Crowd::View, Display::crowdDots> members {};
    const int seen = engine.crowdView (members.data(), Display::crowdDots);
    for (int m = 0; m < seen; ++m)
    {
        auto& d = shown.member[(size_t) m];
        d.x.store (members[(size_t) m].x, std::memory_order_relaxed);
        d.level.store (members[(size_t) m].level, std::memory_order_relaxed);
        d.side.store (members[(size_t) m].side, std::memory_order_relaxed);
        d.row.store (members[(size_t) m].row, std::memory_order_relaxed);
        d.calling.store (members[(size_t) m].calling, std::memory_order_relaxed);
    }
    shown.memberCount.store (seen, std::memory_order_release);
    shown.swells.store (engine.swells(), std::memory_order_relaxed);
    float outPeak = 0.0f;
    for (int c = 0; c < channels; ++c)
        outPeak = juce::jmax (outPeak, buffer.getMagnitude (c, 0, total));
    shown.inLevel = inPeak;
    shown.outLevel = outPeak;
    shown.compression = engine.compression();
    shown.frames.fetch_add (1, std::memory_order_release);
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { render (buffer, false); }
void Processor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { render (buffer, true); }

// Presets ---------------------------------------------------------------------

int Processor::getNumPrograms() { return (int) hh::factoryPresets().size(); }

const juce::String Processor::getProgramName (int index)
{
    const auto& list = hh::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) list.size()) ? juce::String (list[(size_t) index].name) : juce::String();
}

void Processor::setCurrentProgram (int index) { loadPreset (index); }

void Processor::loadPreset (int index)
{
    const auto& list = hh::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size()))
        return;
    if (loadSettings (list[(size_t) index].settings, list[(size_t) index].name))
        currentPreset = index;
}

bool Processor::loadSettings (const juce::String& text, const juce::String& name)
{
    hh::Engine reader;
    if (! reader.fromText (text.toStdString()))
        return false;
    for (int p = 0; p < hh::P::count; ++p)
    {
        if (p == hh::mix && lockMix.load())
            continue;
        auto* q = params[(size_t) p];
        q->setValueNotifyingHost (q->convertTo0to1 (reader.get (p)));
    }
    for (int k = 0; k < hh::envelopes; ++k)
        setEnvelopeShape (k, reader.envelopeShape (k));
    presetLabel = name;
    currentPreset = -1;
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
    return true;
}

juce::String Processor::currentSettings() const
{
    hh::Engine writer;
    for (int p = 0; p < hh::P::count; ++p)
        writer.set (p, value (p));
    for (int k = 0; k < hh::envelopes; ++k)
        writer.setShape (k, envelopeShape (k));
    return "# Hear Hear preset\n" + juce::String (writer.toText());
}

// Modulation by dragging ---------------------------------------------------------

int Processor::assign (hh::Source source, int param, float amount)
{
    const int destination = hh::modDestinationIndex (param);
    if (destination <= 0 || source == hh::Source::none || (int) source >= (int) hh::Source::count)
        return -1;
    int slot = -1;
    for (int s = 0; s < hh::modSlots && slot < 0; ++s)
        if (juce::roundToInt (value (hh::mod1Src + 3 * s)) == (int) source && juce::roundToInt (value (hh::mod1Dst + 3 * s)) == destination)
            slot = s;   // already joined: leave the amount as it is
    if (slot >= 0)
        return slot;
    for (int s = 0; s < hh::modSlots && slot < 0; ++s)
        if (juce::roundToInt (value (hh::mod1Src + 3 * s)) == 0 || juce::roundToInt (value (hh::mod1Dst + 3 * s)) == 0)
            slot = s;
    if (slot < 0)
        return -1;
    setValue (hh::mod1Src + 3 * slot, (float) source);
    setValue (hh::mod1Dst + 3 * slot, (float) destination);
    setValue (hh::mod1Amt + 3 * slot, amount);
    return slot;
}

void Processor::unassign (int slot)
{
    if (! juce::isPositiveAndBelow (slot, hh::modSlots))
        return;
    setValue (hh::mod1Src + 3 * slot, 0.0f);
    setValue (hh::mod1Dst + 3 * slot, 0.0f);
    setValue (hh::mod1Amt + 3 * slot, 0.0f);
}

std::vector<int> Processor::slotsFor (int param) const
{
    std::vector<int> found;
    const int destination = hh::modDestinationIndex (param);
    if (destination <= 0)
        return found;
    for (int s = 0; s < hh::modSlots; ++s)
        if (juce::roundToInt (value (hh::mod1Dst + 3 * s)) == destination && juce::roundToInt (value (hh::mod1Src + 3 * s)) > 0)
            found.push_back (s);
    return found;
}

// State -----------------------------------------------------------------------

void Processor::getStateInformation (juce::MemoryBlock& destination)
{
    auto tree = state.copyState();
    for (int k = 0; k < hh::envelopes; ++k)
        tree.setProperty ("envelope" + juce::String (k + 1) + "Shape", juce::String (envelopeShape (k).toText()), nullptr);
    tree.setProperty ("preset", presetLabel, nullptr);
    tree.setProperty ("presetIndex", currentPreset, nullptr);
    tree.setProperty ("lockMix", lockMix.load(), nullptr);
    tree.setProperty ("padThrow", padThrow.load(), nullptr);
    tree.setProperty ("windowScale", windowScale.load(), nullptr);
    tree.setProperty ("page", page.load(), nullptr);
    if (const auto xml = tree.createXml())
        copyXmlToBinary (*xml, destination);
}

void Processor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;
    const auto tree = juce::ValueTree::fromXml (*xml);
    state.replaceState (tree);
    // replaceState leaves a parameter alone when its saved value rounds to what it
    // holds now, so an on/off switch can be left part-way between. Set every
    // parameter to exactly what was saved.
    for (auto* q : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (q))
            if (auto* raw = state.getRawParameterValue (ranged->getParameterID()))
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (raw->load()));
    for (int k = 0; k < hh::envelopes; ++k)
    {
        hh::Shape s = engine.envelopeShape (k);
        if (s.fromText (tree.getProperty ("envelope" + juce::String (k + 1) + "Shape").toString().toStdString()))
            setEnvelopeShape (k, s);
    }
    presetLabel = tree.getProperty ("preset", "").toString();
    currentPreset = (int) tree.getProperty ("presetIndex", -1);
    lockMix = (bool) tree.getProperty ("lockMix", false);
    padThrow = (bool) tree.getProperty ("padThrow", true);
    windowScale = juce::jlimit (0.75f, 2.0f, (float) tree.getProperty ("windowScale", 1.0f));
    page = juce::jlimit (0, 5, (int) tree.getProperty ("page", 0));
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
