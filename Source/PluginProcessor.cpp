#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <charconv>
namespace
{
constexpr std::array<const char *, 8> ids{"sv_input",  "sv_clean",  "sv_enhance",  "sv_dynamics",
                                          "sv_output", "sv_bypass", "sv_dereverb", "sv_broadcast"};
constexpr auto fields = voice::Profile::names;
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
    // Append only: existing six parameter IDs, order, version hints and defaults stay intact.
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[6], 1}, "De-Reverb",
                                                      juce::NormalisableRange<float>(0, 100, .01f), 0,
                                                      juce::AudioParameterFloatAttributes().withLabel("%")));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[7], 1}, "Broadcast", false));
    return p;
}
} // namespace
StromvoiceProcessor::StromvoiceProcessor(bool runAnalysis)
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "STROMVOICE_STATE", layout()), automaticAnalysis(runAnalysis)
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
    stopWorker();
    engine.prepare(sr);
    if (automaticAnalysis)
    {
        workerRunning.store(true, std::memory_order_release);
        analysisThread = std::thread(
            [this]
            {
                while (workerRunning.load(std::memory_order_acquire))
                {
                    engine.serviceAnalysis();
                    const bool active = engine.analysis.displayEnabled.load(std::memory_order_relaxed) ||
                                        engine.analysis.requestedToken.load(std::memory_order_relaxed) != 0;
                    std::this_thread::sleep_for(std::chrono::milliseconds(active ? 1 : 10));
                }
            });
    }
    setLatencySamples(0);
}
void StromvoiceProcessor::stopWorker()
{
    workerRunning.store(false, std::memory_order_release);
    if (analysisThread.joinable())
        analysisThread.join();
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
    state.setProperty("schema", 6, nullptr);
    state.setProperty("uiW", editorWidth(), nullptr);
    juce::ValueTree calibration("CALIBRATION");
    calibration.setProperty("model", 7, nullptr);
    // Additional marker, ignored by v1.1: makeup belongs to the v1.2 DYNAMICS control law.
    calibration.setProperty("dynamics", 2, nullptr);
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
    if (!xml || !xml->hasTagName("STROMVOICE_STATE") ||
        (xml->getIntAttribute("schema", 0) < 1 || xml->getIntAttribute("schema", 0) > 6))
        return;
    const int schema = xml->getIntAttribute("schema", 0);
    const bool legacy = schema == 1;
    auto state = juce::ValueTree::fromXml(*xml);
    std::array<bool, 8> found{};
    voice::Profile profile;
    int calibrations = 0;
    for (auto child : state)
    {
        if (child.hasType("CALIBRATION"))
        {
            if (++calibrations > 1)
                return;
            const int model = int(child.getProperty("model", 0));
            if (!legacy && (schema >= 5 ? model != 4 && model != 5 && model != 6 && model != 7
                                        : model != (schema == 4 ? 3 : schema)))
                return;
            if (legacy)
            {
                constexpr std::array<double, 17> lo{55,  -3,   -2,   -1.2, -40, -80, -50, 3500, -24,
                                                    -90, -100, -100, 0,    0,   0,   180, -2.5};
                constexpr std::array<double, 17> hi{95, .8, 2,   1.2, -10, -35, -10,  8500, 24,
                                                    0,  12, -20, 60,  1,   1,   4800, 0};
                double wasValid = 0;
                for (size_t i = 0; i < 17; ++i)
                {
                    double value = 0;
                    if (!child.hasProperty(fields[i]) || !readNumber(child[fields[i]], value) ||
                        value < lo[i] || value > hi[i])
                        return;
                    if (i == voice::Profile::Valid)
                    {
                        if (value != 0 && value != 1)
                            return;
                        wasValid = value;
                    }
                }
                profile = voice::Profile{};
                profile.v[voice::Profile::Relearn] = wasValid;
            }
            else
            {
                for (size_t i = 0; i < (schema == 2  ? size_t(28)
                                        : schema < 5 ? size_t(34)
                                                     : fields.size());
                     ++i)
                    if (!child.hasProperty(fields[i]) || !readNumber(child[fields[i]], profile.v[i]))
                        return;
                if (!profile.plausible())
                    return;
                if (schema == 3 || schema == 4)
                    profile.migrateModel3();
                if (schema == 3 || schema == 4 || (schema == 5 && model == 4))
                    profile.migrateModel4();
                if (schema < 5 || model < 6)
                    profile.migrateModel5();
                if (schema < 5 || model < 7)
                    profile.migrateModel6();
                if (schema >= 3 && int(child.getProperty("dynamics", 1)) < 2)
                    profile.migrateDynamics();
                if (schema == 2)
                {
                    const double valid = profile.v[voice::Profile::Valid];
                    profile = voice::Profile{};
                    profile.v[voice::Profile::Relearn] = valid;
                }
            }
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
            if ((schema < 4 && index == 6) || (schema < 6 && index == 7) || found[index])
                return;
            found[index] = true;
            const bool db = index == 0 || index == 4;
            if (v < (db ? -24 : 0) ||
                v > (db                         ? 24
                     : index == 5 || index == 7 ? 1
                                                : 100) ||
                ((index == 5 || index == 7) && v != 0 && v != 1))
                return;
        }
    }
    if (schema < 4)
    {
        // Missing new parameter in a genuine old project must reset a currently nonzero value.
        juce::ValueTree addition("PARAM");
        addition.setProperty("id", ids[6], nullptr);
        addition.setProperty("value", 0.f, nullptr);
        state.addChild(addition, -1, nullptr);
        found[6] = true;
    }
    if (schema < 6)
    {
        juce::ValueTree addition("PARAM");
        addition.setProperty("id", ids[7], nullptr);
        addition.setProperty("value", 0.f, nullptr);
        state.addChild(addition, -1, nullptr);
        found[7] = true;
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
