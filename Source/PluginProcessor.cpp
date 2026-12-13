#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <charconv>
namespace
{
constexpr std::array<const char *, 6> ids{"sv_input",    "sv_clean",  "sv_enhance",
                                          "sv_dynamics", "sv_output", "sv_bypass"};
constexpr std::array<const char *, voice::Profile::Count> fields{
    "hp",      "body",       "presence",  "air",         "comp",       "noise",
    "deess",   "deessHz",    "reference", "speech",      "peak",       "noiseMeasured",
    "dynamic", "confidence", "valid",     "resonanceHz", "resonanceDb"};
bool readNumber(const juce::var &value, double &result)
{
    const auto text = value.toString().trim();
    const char *start = text.toRawUTF8();
    const auto parsed = std::from_chars(start, start + text.getNumBytesAsUTF8(), result);
    return parsed.ec == std::errc{} && parsed.ptr == start + text.getNumBytesAsUTF8() &&
           std::isfinite(result);
}
juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    const std::array<const char *, 5> names{"Input Gain", "Clean", "Enhance", "Dynamics", "Output Gain"};
    const std::array<float, 5> defaults{0, 25, 50, 40, 0};
    for (size_t i = 0; i < 5; ++i)
    {
        const bool db = i == 0 || i == 4;
        auto a = juce::AudioParameterFloatAttributes()
                     .withLabel(db ? "dB" : "%")
                     .withStringFromValueFunction([](float v, int) { return juce::String(v, 1); })
                     .withValueFromStringFunction([](const juce::String &s) { return s.getFloatValue(); });
        p.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ids[i], 1}, names[i],
            juce::NormalisableRange<float>(db ? -24.f : 0.f, db ? 24.f : 100.f, .01f), defaults[i], a));
    }
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[5], 1}, "Bypass", false));
    return p;
}
} // namespace
StromvoiceProcessor::StromvoiceProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "STROMVOICE_STATE", layout())
{
    for (size_t i = 0; i < ids.size(); ++i)
        raw[i] = parameters.getRawParameterValue(ids[i]);
    setLatencySamples(0);
    startTimerHz(10);
}
void StromvoiceProcessor::timerCallback()
{
    const auto revision = engine.published.sequence.load(std::memory_order_acquire);
    if ((revision & 1) == 0 && revision != notifiedProfile)
    {
        notifiedProfile = revision;
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
    }
}
void StromvoiceProcessor::prepareToPlay(double sr, int)
{
    engine.prepare(sr);
    setLatencySamples(0);
}
bool StromvoiceProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) &&
           out == l.getMainInputChannelSet();
}
void StromvoiceProcessor::processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &)
{
    process(b);
}
void StromvoiceProcessor::processBlock(juce::AudioBuffer<double> &b, juce::MidiBuffer &)
{
    process(b);
}
void StromvoiceProcessor::processBlockBypassed(juce::AudioBuffer<float> &b, juce::MidiBuffer &)
{
    process(b, true);
}
void StromvoiceProcessor::processBlockBypassed(juce::AudioBuffer<double> &b, juce::MidiBuffer &)
{
    process(b, true);
}
juce::AudioProcessorEditor *StromvoiceProcessor::createEditor()
{
    return new StromvoiceEditor(*this);
}
voice::Profile StromvoiceProcessor::currentProfile() const
{
    std::lock_guard<std::mutex> guard(stateWriter);
    return profileSnapshot();
}
voice::Profile StromvoiceProcessor::profileSnapshot() const
{
    voice::Profile p;
    uint64_t revision = 0;
    if (engine.restored.load(p, &revision) &&
        revision != engine.consumedRestore.load(std::memory_order_acquire))
    {
        lastSnapshot = p;
        return p;
    }
    // published is updated on audio. A bounded retry avoids a torn calibration snapshot.
    for (int retry = 0; retry < 16; ++retry)
        if (engine.published.load(p))
        {
            lastSnapshot = p;
            return p;
        }
    return lastSnapshot;
}
void StromvoiceProcessor::getStateInformation(juce::MemoryBlock &b)
{
    std::lock_guard<std::mutex> guard(stateWriter);
    const auto p = profileSnapshot();
    auto state = parameters.copyState();
    while (state.getChildWithName("CALIBRATION").isValid())
        state.removeChild(state.getChildWithName("CALIBRATION"), nullptr);
    state.setProperty("schema", 1, nullptr);
    state.setProperty("uiW", editorWidth(), nullptr);
    juce::ValueTree calibration("CALIBRATION");
    for (size_t i = 0; i < fields.size(); ++i)
        calibration.setProperty(fields[i], juce::String(p.v[i], 17), nullptr);
    state.addChild(calibration, -1, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, b);
}
void StromvoiceProcessor::setStateInformation(const void *data, int bytes)
{
    if (!data || bytes <= 0 || bytes > 1048576)
        return;
    const auto xml = getXmlFromBinary(data, bytes);
    if (!xml || !xml->hasTagName("STROMVOICE_STATE") || xml->getIntAttribute("schema", 0) != 1)
        return;
    auto state = juce::ValueTree::fromXml(*xml);
    std::array<bool, 6> found{};
    voice::Profile profile;
    int calibrations = 0;
    for (auto child : state)
    {
        if (child.hasType("CALIBRATION"))
        {
            if (++calibrations > 1)
                return;
            for (size_t i = 0; i < fields.size(); ++i)
            {
                if (!child.hasProperty(fields[i]))
                    return;
                if (!readNumber(child[fields[i]], profile.v[i]))
                    return;
            }
            if (!profile.plausible())
                return;
        }
        else
        {
            const auto id = child["id"].toString();
            double v = 0;
            if (!readNumber(child["value"], v))
                return;
            auto it = std::find_if(ids.begin(), ids.end(),
                                   [&](const char *key) { return id == juce::String(key); });
            if (it == ids.end())
                return;
            const size_t index = size_t(it - ids.begin());
            if (found[index])
                return;
            found[index] = true;
            const bool db = index == 0 || index == 4;
            if (v < (db ? -24 : 0) ||
                v > (db           ? 24
                     : index == 5 ? 1
                                  : 100) ||
                (index == 5 && v != 0 && v != 1))
                return;
        }
    }
    if (calibrations != 1 || !std::all_of(found.begin(), found.end(), [](bool v) { return v; }))
        return;
    const int width = int(state.getProperty("uiW", live::EditorGeometry::width));
    std::lock_guard<std::mutex> guard(stateWriter);
    parameters.replaceState(state);
    engine.restored.store(profile);
    uiWidth.store(live::EditorGeometry::limit(width));
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new StromvoiceProcessor();
}
