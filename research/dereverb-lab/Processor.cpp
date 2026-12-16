#include "Processor.h"
#include "Editor.h"
namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lab_amount", 1}, "De-Reverb",
                                                      juce::NormalisableRange<float>(0, 100, .01f), 0,
                                                      juce::AudioParameterFloatAttributes().withLabel("%")));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"lab_removed", 1}, "Removed signal",
                                                     false));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"lab_bypass", 1}, "Bypass", false));
    return p;
}
} // namespace
LabProcessor::LabProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "STROMVOICE_DEREVERB_LAB_R1", layout())
{
    amountRaw = parameters.getRawParameterValue("lab_amount");
    removedRaw = parameters.getRawParameterValue("lab_removed");
    bypassRaw = parameters.getRawParameterValue("lab_bypass");
    setLatencySamples(0);
}
bool LabProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    const auto c = l.getMainOutputChannelSet();
    return (c == juce::AudioChannelSet::mono() || c == juce::AudioChannelSet::stereo()) &&
           c == l.getMainInputChannelSet();
}
void LabProcessor::prepareToPlay(double sr, int)
{
    if (!std::isfinite(sr) || sr < 8000 || sr > 384000)
        sr = 48000;
    stage.prepare(sr, std::clamp(getTotalNumInputChannels(), 1, 2), dereverb::Method::ProtectedSustain);
    const double requested = amountRaw->load();
    amount.prepare(sr, 30, std::isfinite(requested) ? std::clamp(requested, 0., 100.) : 0);
    removed.prepare(sr, 5, removedRaw->load() > .5f ? 1 : 0);
    bypass.prepare(sr, 5, bypassRaw->load() > .5f ? 0 : 1);
    reduction.store(0);
    lastGain.store(1);
    setLatencySamples(0);
}
void LabProcessor::getStateInformation(juce::MemoryBlock &b)
{
    auto state = parameters.copyState();
    state.setProperty("schema", 1, nullptr);
    state.setProperty("uiW", width.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, b);
}
void LabProcessor::setStateInformation(const void *data, int bytes)
{
    if (!data || bytes <= 0 || bytes > 65536)
        return;
    auto xml = getXmlFromBinary(data, bytes);
    if (!xml || !xml->hasTagName("STROMVOICE_DEREVERB_LAB_R1") || xml->getIntAttribute("schema") != 1)
        return;
    auto state = juce::ValueTree::fromXml(*xml);
    std::array<bool, 3> found{};
    const std::array<juce::String, 3> ids{"lab_amount", "lab_removed", "lab_bypass"};
    for (auto child : state)
    {
        const auto id = child["id"].toString();
        auto it = std::find(ids.begin(), ids.end(), id);
        if (it == ids.end())
            return;
        const auto k = size_t(it - ids.begin());
        const double value = double(child["value"]);
        if (found[k] || !std::isfinite(value) || value < 0 || value > (k == 0 ? 100 : 1) ||
            (k != 0 && value != 0 && value != 1))
            return;
        found[k] = true;
    }
    if (!std::all_of(found.begin(), found.end(), [](bool x) { return x; }))
        return;
    parameters.replaceState(state);
    width.store(std::clamp(int(state.getProperty("uiW", 660)), 495, 1320));
}
juce::AudioProcessorEditor *LabProcessor::createEditor()
{
    return new LabEditor(*this);
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new LabProcessor();
}
