#include "Editor.h"
#include <BinaryData.h>
LabEditor::LabEditor(LabProcessor &p)
    : AudioProcessorEditor(p), processor(p), amountAttachment(p.parameters, "lab_amount", amount),
      removedAttachment(p.parameters, "lab_removed", removed),
      bypassAttachment(p.parameters, "lab_bypass", bypass)
{
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    for (juce::Component *c : std::array<juce::Component *, 3>{&amount, &removed, &bypass})
        content.addAndMakeVisible(c);
    amount.setName("DE-REVERB");
    amount.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    amount.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 132, 34);
    amount.setTextValueSuffix(" %");
    amount.setDoubleClickReturnValue(true, 0);
    amount.setTooltip(juce::String::fromUTF8(
        "Experimentelle Hallfahnen-Bearbeitung. Bei 0 % neutral. Leise Sprachstellen besonders prüfen."));
    removed.setClickingTogglesState(true);
    bypass.setClickingTogglesState(true);
    removed.setColour(juce::TextButton::buttonOnColourId, live::selected);
    bypass.setColour(juce::TextButton::buttonOnColourId, live::selected);
    removed.setTooltip(juce::String::fromUTF8(
        "Entfernten Signalanteil abhören, ohne Lautheitsnormalisierung. Bei 0 % ist dieser Anteil stumm."));
    bypass.setTooltip(juce::String::fromUTF8("Vollständiges Originalsignal nach kurzer Überblendung."));
    logo =
        juce::ImageCache::getFromMemory(BinaryData::stromschlaglogo_png, BinaryData::stromschlaglogo_pngSize);
    if (auto svg = juce::parseXML(juce::String::fromUTF8(BinaryData::mic_svg, BinaryData::mic_svgSize)))
    {
        svg->setAttribute("stroke", "#E0AA5A");
        icon = juce::Drawable::createFromSVG(*svg);
    }
    setResizable(true, true);
    setResizeLimits(495, 315, 1320, 840);
    getConstrainer()->setFixedAspectRatio(660.0 / 420);
    const int w = std::clamp(processor.width.load(), 495, 1320);
    setSize(w, juce::roundToInt(w * 420.0 / 660));
    ready = true;
    startTimerHz(30);
}
void LabEditor::resized()
{
    content.setBounds(0, 0, 660, 420);
    content.setTransform(juce::AffineTransform::scale(getWidth() / 660.0f));
    amount.setBounds(220, 172, 220, 146);
    removed.setBounds(454, 200, 158, 36);
    bypass.setBounds(454, 252, 158, 36);
    if (ready)
        processor.width.store(getWidth());
}
std::vector<live::Caption> LabEditor::captions() const
{
    using namespace live;
    const int centre = juce::Justification::centred;
    const bool audition = processor.parameters.getRawParameterValue("lab_removed")->load() > .5f;
    const bool bypassed = processor.parameters.getRawParameterValue("lab_bypass")->load() > .5f;
    std::vector<Caption> v{
        {"STROMVOICE",
         {146, 40, 304, 38},
         30,
         text,
         juce::Justification::centredLeft,
         true,
         FontRole::productTitle},
        {"DE-REVERB LAB R1", {148, 80, 300, 20}, 14, gold},
        {"R1 · EXPERIMENTELL", {44, 150, 170, 24}, 14, gold, juce::Justification::centredLeft, true},
        {"Hallfahnen reduzieren", {44, 184, 170, 22}, 14, text},
        {"Leise Stellen prüfen", {44, 212, 170, 22}, 14, secondary},
        {"REDUKTION", {44, 258, 160, 20}, 13, secondary},
        {juce::String(processor.reduction.load(), 1) + " dB", {44, 280, 160, 26}, 19, gold},
        {"DE-REVERB", {220, 142, 220, 26}, 16, text, centre, true},
        {"0 % = Original · Doppelklick = 0 %", {44, 330, 380, 25}, 14, secondary},
        {bypassed   ? "BYPASS · ORIGINAL"
         : audition ? "ENTFERNTER ANTEIL"
                    : "BEARBEITETES SIGNAL",
         {426, 332, 200, 22},
         12,
         audition ? gold : secondary,
         centre},
        {"LIVE SERIES", {24, 391, 160, 22}, 12.5f, gold, juce::Justification::centredLeft, true},
        {"v0.1 DEV", {232, 391, 190, 22}, 12.5f, secondary, centre},
        {"VST3", {523, 391, 100, 22}, 13, secondary, juce::Justification::centredRight}};
    for (const auto &c : ZeroLatencyBadge::captions(ZeroLatencyBadge::alignedRight(636, 62)))
        v.push_back(c);
    return v;
}
void LabEditor::paintContent(juce::Graphics &g)
{
    g.fillAll(live::chassis);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222830), 0, 0, live::chassis, 0, 110, false));
    g.fillRect(0, 0, 660, 110);
    g.drawImageWithin(logo, 24, 22, 72, 72, juce::RectanglePlacement::centred);
    if (icon)
        icon->drawWithin(g, {110, 47, 30, 30}, juce::RectanglePlacement::centred, 1);
    live::ZeroLatencyBadge::paintFrame(g, live::ZeroLatencyBadge::alignedRight(636, 62));
    live::panel(g, {24, 122, 612, 250});
    g.setColour(live::line);
    g.drawHorizontalLine(110, 24, 636);
    g.drawHorizontalLine(383, 24, 636);
    for (const auto &c : captions())
        live::label(g, c);
}
juce::StringArray LabEditor::layoutProblems() const
{
    juce::StringArray errors;
    const auto labels = captions();
    for (size_t i = 0; i < labels.size(); ++i)
    {
        const auto &c = labels[i];
        if (!content.getLocalBounds().contains(c.bounds))
            errors.add("label outside");
        if (juce::GlyphArrangement::getStringWidth(live::captionFont(c), c.text) > c.bounds.getWidth() + 1)
            errors.add("text truncated: " + c.text);
        for (size_t j = i + 1; j < labels.size(); ++j)
            if (c.bounds.intersects(labels[j].bounds))
                errors.add("labels overlap: " + c.text);
        for (const auto *control : std::array<const juce::Component *, 3>{&amount, &removed, &bypass})
            if (c.bounds.intersects(control->getBounds()))
                errors.add("label/control overlap: " + c.text);
    }
    return errors;
}
