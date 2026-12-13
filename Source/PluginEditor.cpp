#include "PluginEditor.h"
#include <BinaryData.h>
#include <complex>
namespace
{
const juce::Rectangle<float> displayBox{24, 144, 612, 230}, plot{66, 198, 520, 126};
float xFor(double hz)
{
    return plot.getX() + float(std::log(hz / 80) / std::log(12000.0 / 80)) * plot.getWidth();
}
float spectrumY(double dB)
{
    return plot.getBottom() - float(std::clamp((dB + 90) / 72, 0.0, 1.0)) * plot.getHeight();
}
float eqY(double dB)
{
    return plot.getCentreY() - float(std::clamp(dB, -6.0, 6.0)) * plot.getHeight() / 12;
}
juce::String peakText(float level)
{
    return voice::db(level) <= -90 ? juce::String::fromUTF8("≤−90 dBFS")
                                   : juce::String(voice::db(level), 1) + " dBFS";
}
juce::String learnText(voice::LearnStatus s)
{
    using S = voice::LearnStatus;
    switch (s)
    {
    case S::Ready:
        return "READY";
    case S::Learning:
        return "LEARNING";
    case S::Calibrated:
        return "CALIBRATED";
    case S::Clipped:
        return "INPUT CLIPPED";
    case S::NoPauses:
        return "NEED SPEECH PAUSES";
    case S::Unsuitable:
        return "UNSUITABLE SIGNAL";
    case S::Insufficient:
        return "INSUFFICIENT SIGNAL";
    case S::InputChanged:
        return "INPUT GAIN CHANGED";
    case S::Cancelled:
        return "CANCELLED";
    default:
        return "INSUFFICIENT SIGNAL";
    }
}
} // namespace
StromvoiceEditor::StromvoiceEditor(StromvoiceProcessor &p) : AudioProcessorEditor(p), processor(p)
{
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    logo =
        juce::ImageCache::getFromMemory(BinaryData::stromschlaglogo_png, BinaryData::stromschlaglogo_pngSize);
    const std::array<const char *, 3> names{"CLEAN", "ENHANCE", "DYNAMICS"};
    const std::array<const char *, 3> tooltips{
        "Sanfte Hintergrundabsenkung in Pausen. Maximal 12 dB bei 100 %. 0 % deaktiviert den Expander. Keine "
        "KI-Rauschunterdrückung.",
        "Konservative Sprach-EQ-Korrektur und dynamischer De-Esser. 0 % deaktiviert beides. Der schützende "
        "Low Cut bleibt aktiv.",
        "Musikalische Sprachkompression mit begrenzter Pegelkompensation. 0 % deaktiviert Kompression und "
        "Makeup. Kein Limiter."};
    const std::array<const char *, 3> ids{"sv_clean", "sv_enhance", "sv_dynamics"};
    const std::array<double, 3> defaults{25, 50, 40};
    for (size_t i = 0; i < 3; ++i)
    {
        auto &s = macro[i];
        content.addAndMakeVisible(s);
        s.setName(names[i]);
        s.setTooltip(juce::String::fromUTF8(tooltips[i]));
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f,
                              true);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 132, 34);
        s.setTextValueSuffix(" %");
        s.setDoubleClickReturnValue(true, defaults[i]);
        attachments[i] =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, ids[i], s);
    }
    auto setupGain = [this](juce::Slider &s, const char *name, const char *id, size_t index)
    {
        content.addAndMakeVisible(s);
        s.setName(name);
        s.setTooltip(juce::String::fromUTF8("Direkt editierbare Verstärkung: −24 bis +24 dB. Ziehen oder "
                                            "Wert anklicken. Doppelklick: 0 dB."));
        s.setSliderStyle(juce::Slider::IncDecButtons);
        s.setIncDecButtonsMode(juce::Slider::incDecButtonsDraggable_AutoDirection);
        s.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 106, 32);
        s.setTextValueSuffix(" dB");
        s.setDoubleClickReturnValue(true, 0);
        attachments[index] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, id, s);
    };
    setupGain(input, "Input Gain", "sv_input", 3);
    setupGain(output, "Output Gain", "sv_output", 4);
    for (auto *b : {&learn, &cancel, &reset, &bypass})
        content.addAndMakeVisible(b);
    learn.setTooltip(
        juce::String::fromUTF8("25 Sekunden natürlich sprechen, mit kurzen Sprechpausen. Bisherige gültige "
                               "Kalibrierung bleibt bei Fehlern erhalten. Keine Aufnahme wird gespeichert."));
    cancel.setTooltip(juce::String::fromUTF8(
        "Laufende Analyse abbrechen; bisherige gültige Kalibrierung bleibt erhalten."));
    reset.setTooltip(juce::String::fromUTF8(
        "Nur Kalibrierung auf Werkseinstellungen zurücksetzen. Reglerwerte bleiben erhalten."));
    bypass.setTooltip(
        juce::String::fromUTF8("Vollständiger Signal-Bypass einschließlich Input/Output Gain und Low Cut. "
                               "Sanfter Übergang, keine automatische Lautheitsanpassung."));
    learn.onClick = [this] { processor.requestLearn(1); };
    cancel.onClick = [this] { processor.requestLearn(2); };
    reset.onClick = [this] { processor.requestLearn(3); };
    bypass.setClickingTogglesState(true);
    bypass.setColour(juce::TextButton::buttonOnColourId, live::selected);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        p.parameters, "sv_bypass", bypass);
    setResizable(true, true);
    setResizeLimits(
        live::EditorGeometry::minWidth, live::EditorGeometry::heightFor(live::EditorGeometry::minWidth),
        live::EditorGeometry::maxWidth, live::EditorGeometry::heightFor(live::EditorGeometry::maxWidth));
    getConstrainer()->setFixedAspectRatio(live::EditorGeometry::aspect);
    const int w = fittedWidth(p.editorWidth());
    setSize(w, live::EditorGeometry::heightFor(w));
    sizeReady = true;
    p.rememberEditorWidth(w);
    voice::MeterFrame stale;
    while (p.engine.monitor.pop(stale))
    {
    }
    p.engine.monitor.enabled.store(true);
    for (auto &v : spectrum)
        v = -90;
    startTimerHz(30);
}
StromvoiceEditor::~StromvoiceEditor()
{
    stopTimer();
    processor.engine.monitor.enabled.store(false);
    setLookAndFeel(nullptr);
}
int StromvoiceEditor::fittedWidth(int width) const
{
    if (const auto *screen = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds()))
        return live::EditorGeometry::fitToScreen(width, screen->userArea.getWidth(),
                                                 screen->userArea.getHeight());
    return live::EditorGeometry::limit(width);
}
void StromvoiceEditor::resized()
{
    scale = std::min(float(getWidth()) / 660, float(getHeight()) / 790);
    content.setBounds(0, 0, 660, 790);
    content.setTransform(juce::AffineTransform::scale(scale).translated(
        (float(getWidth()) - 660 * scale) / 2, (float(getHeight()) - 790 * scale) / 2));
    for (int i = 0; i < 3; ++i)
        macro[size_t(i)].setBounds(24 + i * 208, 429, 196, 146);
    input.setBounds(104, 589, 154, 32);
    output.setBounds(420, 589, 154, 32);
    learn.setBounds(38, 685, 170, 36);
    cancel.setBounds(220, 685, 100, 36);
    reset.setBounds(332, 685, 100, 36);
    bypass.setBounds(460, 685, 162, 36);
    if (sizeReady)
        processor.rememberEditorWidth(getWidth());
    repaint();
}
void StromvoiceEditor::timerCallback()
{
    if (getPeer() != nullptr)
        if (const auto *screen =
                juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds()))
            if (screen->userArea != lastUserArea)
            {
                lastUserArea = screen->userArea;
                const int w = fittedWidth(getWidth());
                if (w < getWidth())
                    setSize(w, live::EditorGeometry::heightFor(w));
            }
    if (processor.editorWidth() != getWidth())
    {
        const int w = fittedWidth(processor.editorWidth());
        setSize(w, live::EditorGeometry::heightFor(w));
        processor.rememberEditorWidth(w);
    }
    voice::MeterFrame next;
    bool received = false;
    voice::MeterFrame newest;
    float inPeak = 0, outPeak = 0, e = 0, c = 0, d = 0;
    while (processor.engine.monitor.pop(next))
    {
        received = true;
        newest = next;
        inPeak = std::max(inPeak, next.input);
        outPeak = std::max(outPeak, next.output);
        e = std::max(e, next.expander);
        c = std::max(c, next.compressor);
        d = std::max(d, next.deesser);
        for (size_t i = 0; i < spectrum.size(); ++i)
            spectrum[i] =
                .6 * spectrum[i] +
                .4 * std::clamp(10 * std::log10(std::max(1e-18, double(next.energy[i]))), -90.0, 6.0);
    }
    if (received)
    {
        frame = newest;
        frame.input = inPeak;
        frame.output = outPeak;
        frame.expander = e;
        frame.compressor = c;
        frame.deesser = d;
    }
    else
    {
        frame.input *= .75f;
        frame.output *= .75f;
        frame.expander = frame.compressor = frame.deesser = 0;
        for (auto &v : spectrum)
            v = std::max(-90.0, v - 1);
    }
    if (frame.output >= 1)
        clipFrames = 90;
    else if (clipFrames > 0)
        --clipFrames;
    const bool learning = processor.engine.status.load() == voice::LearnStatus::Learning;
    cancel.setEnabled(learning);
    learn.setEnabled(!learning);
    content.repaint();
}
void StromvoiceEditor::drawSpectrum(juce::Graphics &g)
{
    live::panel(g, displayBox);
    g.saveState();
    g.reduceClipRegion(plot.toNearestInt());
    g.setColour(live::line.withAlpha(.42f));
    for (double hz : {100., 300., 1000., 3000., 10000.})
        g.drawVerticalLine(int(xFor(hz)), plot.getY(), plot.getBottom());
    for (int db : {-6, 0, 6})
        g.drawHorizontalLine(int(eqY(db)), plot.getX(), plot.getRight());
    juce::Path area;
    area.startNewSubPath(xFor(voice::frequencies[0]), plot.getBottom());
    for (size_t i = 0; i < spectrum.size(); ++i)
        area.lineTo(xFor(voice::frequencies[i]), spectrumY(spectrum[i]));
    area.lineTo(xFor(voice::frequencies.back()), plot.getBottom());
    area.closeSubPath();
    g.setColour(live::input.withAlpha(.24f));
    g.fillPath(area);
    juce::Path trace;
    for (size_t i = 0; i < spectrum.size(); ++i)
    {
        const auto x = xFor(voice::frequencies[i]), y = spectrumY(spectrum[i]);
        if (i == 0)
            trace.startNewSubPath(x, y);
        else
            trace.lineTo(x, y);
    }
    g.setColour(live::input);
    g.strokePath(trace, juce::PathStrokeType(1.6f));
    juce::Path eq;
    for (int i = 0; i <= 300; ++i)
    {
        const double hz = 80 * std::pow(12000.0 / 80, double(i) / 300);
        std::complex<double> response{1, 0};
        const auto z = std::polar(1.0, -2 * voice::pi * hz / frame.sampleRate);
        for (const auto &f : frame.eq)
            response *= (f.b0 + f.b1 * z + f.b2 * z * z) / (1.0 + f.a1 * z + f.a2 * z * z);
        response = 1.0 + double(frame.bypassMix) * (response - 1.0);
        const float x = xFor(hz), y = eqY(voice::db(std::abs(response)));
        if (i == 0)
            eq.startNewSubPath(x, y);
        else
            eq.lineTo(x, y);
    }
    g.setColour(live::gold);
    g.strokePath(eq, juce::PathStrokeType(2));
    g.restoreState();
}
std::vector<live::Caption> StromvoiceEditor::captions() const
{
    using namespace live;
    constexpr int left = juce::Justification::centredLeft, centre = juce::Justification::centred,
                  right = juce::Justification::centredRight;
    std::vector<Caption> result{
        {"STROMVOICE", {163, 35, 295, 64}, 38, text, left, true},
        {"ZERO LATENCY NARRATOR CHANNEL", {126, 101, 510, 24}, 14, gold},
        {"ZERO LATENCY", {491, 34, 136, 23}, 14, status, left, true},
        {"0 SAMPLES / 0.00 ms", {477, 60, 151, 23}, 13, secondary},
        {"VOICE OPTIMIZATION", {42, 155, 240, 25}, 14, secondary, left, true},
        {"INPUT", {329, 157, 60, 23}, 13, live::input},
        {"EQ + LOW CUT", {422, 157, 192, 23}, 13, gold, right},
        {"+6", {28, 190, 32, 22}, 13, gold, right},
        {"0", {28, 250, 32, 22}, 13, gold, right},
        {"−6", {28, 310, 32, 22}, 13, gold, right},
        {"−18", {590, 190, 42, 22}, 13, live::input},
        {"−54", {590, 250, 42, 22}, 13, live::input},
        {"−90", {590, 310, 42, 18}, 13, live::input},
        {"100", {60, 331, 52, 18}, 13, secondary},
        {"1k", {302, 331, 48, 18}, 13, secondary, centre},
        {"10k Hz", {525, 331, 66, 18}, 13, secondary, right},
        {"EQ · dB", {42, 351, 150, 22}, 12.5f, gold},
        {"INPUT BAND ENERGY · dBFS", {316, 351, 296, 22}, 12.5f, live::input, right},
        {"CLEAN", {24, 389, 196, 22}, 15, text, centre, true},
        {"ENHANCE", {232, 389, 196, 22}, 15, text, centre, true},
        {"DYNAMICS", {440, 389, 196, 22}, 15, text, centre, true},
        {"PAUSES", {24, 414, 196, 18}, 13, secondary, centre},
        {"TONE + DE-ESS", {232, 414, 196, 18}, 13, secondary, centre},
        {"SPEECH CONTROL", {440, 414, 196, 18}, 13, secondary, centre},
        {"INPUT", {28, 590, 72, 30}, 14, secondary, left, true},
        {"OUTPUT", {336, 590, 80, 30}, 14, secondary, left, true},
        {clipFrames > 0 ? "CLIP" : "PEAK",
         {584, 590, 48, 30},
         13,
         clipFrames > 0 ? juce::Colour(0xffeb8b78) : secondary,
         right,
         true},
        {peakText(frame.input), {28, 637, 126, 25}, 13, live::input},
        {"EXP " + juce::String(frame.expander, 1) + " dB", {166, 637, 104, 25}, 13, activity, centre},
        {"COMP " + juce::String(frame.compressor, 1) + " dB", {278, 637, 104, 25}, 13, activity, centre},
        {"DE-ESS " + juce::String(frame.deesser, 1) + " dB", {390, 637, 108, 25}, 13, activity, centre},
        {peakText(frame.output), {510, 637, 122, 25}, 13, live::signal, right},
        {learnText(processor.engine.status.load()) +
             (processor.engine.status.load() == voice::LearnStatus::Learning
                  ? " " + juce::String(int(std::round(processor.engine.progress.load() * 100))) + " %"
                  : ""),
         {38, 728, 260, 22},
         13,
         processor.engine.status.load() == voice::LearnStatus::Calibrated ? status : secondary,
         left,
         true},
        {"25 s · SPEAK WITH PAUSES", {326, 728, 296, 22}, 13, secondary, right},
        {"LIVE SERIES", {24, 765, 140, 22}, 12.5f, gold, left, true},
        {"0.1 DEV", {232, 765, 190, 22}, 12.5f, secondary, centre},
        {"VST3", {523, 765, 100, 22}, 13, secondary, right}};
    return result;
}
void StromvoiceEditor::paintContent(juce::Graphics &g)
{
    g.fillAll(live::chassis);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222830), 0, 0, live::chassis, 0, 132, false));
    g.fillRect(0, 0, 660, 132);
    g.setColour(live::line);
    g.drawHorizontalLine(131, 24, 636);
    g.drawImageWithin(logo, 24, 25, 85, 85, juce::RectanglePlacement::centred);
    // Lucide mic: rect(9,2,6,12), path M5 10v2a7 7 0 0 0 14 0v-2 M12 19v3 M8 22h8.
    const float x = 126, y = 50, s = 30.f / 24;
    g.setColour(live::gold);
    g.drawRoundedRectangle(x + 9 * s, y + 2 * s, 6 * s, 12 * s, 3 * s, 1.8f * s);
    juce::Path mic;
    mic.startNewSubPath(x + 5 * s, y + 10 * s);
    mic.lineTo(x + 5 * s, y + 12 * s);
    mic.cubicTo(x + 5 * s, y + 21.33f * s, x + 19 * s, y + 21.33f * s, x + 19 * s, y + 12 * s);
    mic.lineTo(x + 19 * s, y + 10 * s);
    mic.startNewSubPath(x + 12 * s, y + 19 * s);
    mic.lineTo(x + 12 * s, y + 22 * s);
    mic.startNewSubPath(x + 8 * s, y + 22 * s);
    mic.lineTo(x + 16 * s, y + 22 * s);
    g.strokePath(mic,
                 juce::PathStrokeType(1.8f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    live::panel(g, {466, 25, 170, 64});
    g.setColour(live::status);
    g.fillEllipse(477, 43, 6, 6);
    drawSpectrum(g);
    for (int side = 0; side < 2; ++side)
    {
        const float value = side == 0 ? frame.input : frame.output;
        const float norm = float(std::clamp((voice::db(value) + 60) / 60, 0.0, 1.0));
        g.setColour(live::control);
        g.fillRoundedRectangle(float(28 + side * 308), 626, 236, 4, 2);
        g.setColour(side == 0 ? live::input : live::signal);
        g.fillRoundedRectangle(float(28 + side * 308), 626, 236 * norm, 4, 2);
    }
    live::panel(g, {24, 676, 612, 78});
    g.setColour(live::control);
    g.fillRect(38, 752, 584, 2);
    g.setColour(live::status);
    g.fillRect(38, 752, int(584 * processor.engine.progress.load()), 2);
    g.setColour(live::line);
    g.drawHorizontalLine(581, 24, 636);
    g.drawHorizontalLine(761, 24, 636);
    for (const auto &c : captions())
        live::label(g, c.text, c.bounds, c.size, c.colour, c.align, c.bold);
}
juce::StringArray StromvoiceEditor::layoutProblems() const
{
    juce::StringArray problems;
    const auto labels = captions();
    for (size_t i = 0; i < labels.size(); ++i)
    {
        const auto &c = labels[i];
        if (!content.getLocalBounds().contains(c.bounds))
            problems.add("Outside canvas: " + c.text);
        if (juce::GlyphArrangement::getStringWidth(live::font(c.size, c.bold), c.text) >
            float(c.bounds.getWidth()) + 1)
            problems.add("Text truncated: " + c.text);
        if (c.size > float(c.bounds.getHeight()))
            problems.add("Text height: " + c.text);
        for (size_t j = i + 1; j < labels.size(); ++j)
            if (c.bounds.intersects(labels[j].bounds))
                problems.add("Overlapping labels: " + c.text + " / " + labels[j].text);
    }
    std::array<const juce::Component *, 9> controls{&macro[0], &macro[1], &macro[2], &input, &output,
                                                    &learn,    &cancel,   &reset,    &bypass};
    for (size_t i = 0; i < controls.size(); ++i)
    {
        if (!content.getLocalBounds().contains(controls[i]->getBounds()))
            problems.add("Control outside canvas");
        for (size_t j = i + 1; j < controls.size(); ++j)
            if (controls[i]->getBounds().intersects(controls[j]->getBounds()))
                problems.add("Overlapping controls");
        // Rotary label bounds stop before the painted knob circle; their 4px inset is intentional.
        for (const auto &c : labels)
            if (controls[i]->getBounds().intersects(c.bounds) && c.bounds.getBottom() > 433)
                problems.add("Label/control overlap: " + c.text);
    }
    return problems;
}
