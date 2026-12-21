#include "PluginEditor.h"
#include <BinaryData.h>
#include <complex>
namespace
{
constexpr float headerAxis = 67.5f;
const auto latencyBadge = live::ZeroLatencyBadge::alignedRight(636, headerAxis);
const juce::Rectangle<float> displayBox{24, 144, 612, 230}, plot{66, 198, 520, 126};
float xFor(double hz, double upper = 20000)
{
    return plot.getX() + float(std::log(hz / 20) / std::log(upper / 20)) * plot.getWidth();
}
float spectrumY(double dB)
{
    return plot.getBottom() - float((dB + 108) / 96) * plot.getHeight();
}
float eqY(double dB)
{
    return plot.getBottom() - float((dB + 60) / 72) * plot.getHeight();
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
    case S::Relearn:
        return "RELEARN VOICE";
    case S::RelearnDeess:
        return "LEARN OPTIONAL";
    case S::AnalysisOverload:
        return "ANALYSIS OVERLOAD";
    case S::Ready:
        return "NOT LEARNED YET";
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
    frame.sampleRate = float(p.engine.sampleRate());
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    logo =
        juce::ImageCache::getFromMemory(BinaryData::stromschlaglogo_png, BinaryData::stromschlaglogo_pngSize);
    auto svg = juce::parseXML(juce::String::fromUTF8(BinaryData::mic_svg, BinaryData::mic_svgSize));
    if (svg)
    {
        svg->setAttribute("stroke", "#E0AA5A");
        productIcon = juce::Drawable::createFromSVG(*svg);
    }
    const std::array<const char *, 4> names{"DE-REVERB", "CLEAN", "ENHANCE", "DYNAMICS"};
    const std::array<const char *, 4> tooltips{
        "Sofortige Absenkung von Raumhall, ohne LEARN. Verkürzt ausklingende Signalanteile; "
        "kein Modell einzelner Raumreflexionen. Hohe Werte können leise Ausklänge verändern. "
        "0 % ist neutral.",

        "Sanfte Hintergrundabsenkung in Pausen, blendet nach Wortenden weich aus. Am zuverlässigsten nach "
        "LEARN. Maximal 30 dB in etablierten Pausen bei 100 %. 0 % "
        "deaktiviert den Expander. Keine "
        "KI-Rauschunterdrückung.",
        "Stimmabhängige Sprach-EQ-Korrektur und dynamischer De-Esser. 0 % deaktiviert beides. Der schützende "
        "Low Cut bleibt aktiv.",
        "Musikalische Sprachkompression mit begrenzter Pegelkompensation. 0 % deaktiviert Kompression und "
        "Makeup. Der Spitzenschutz am Ausgang bleibt aktiv."};
    const std::array<const char *, 4> ids{"sv_dereverb", "sv_clean", "sv_enhance", "sv_dynamics"};
    const std::array<double, 4> defaults{0, 25, 50, 40};
    for (size_t i = 0; i < 4; ++i)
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
    content.addAndMakeVisible(input);
    content.addAndMakeVisible(output);
    input.attach(*p.parameters.getParameter("sv_input"), "Input Gain");
    output.attach(*p.parameters.getParameter("sv_output"), "Output Gain");
    for (auto *b : {&learn, &cancel, &reset, &bypass, &broadcast})
        content.addAndMakeVisible(b);
    learn.setTooltip(juce::String::fromUTF8(
        "Empfohlen vor der ersten Aufnahme: stimmt CLEAN, ENHANCE und DYNAMICS auf deine Stimme und dein "
        "Grundrauschen ab. Ohne LEARN wirkt CLEAN nur bei sehr leisem Grundrauschen. Bis zu 25 Sekunden "
        "normal sprechen, mit Pausen. Bei ausreichenden stabilen Daten "
        "endet LEARN früher. Bisherige gültige "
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
    broadcast.setClickingTogglesState(true);
    broadcast.setName("Broadcast");
    broadcast.setTooltip(juce::String::fromUTF8(
        "Zuschaltbarer Sprecherklang: adaptive Klangformung und begrenzter Phrasenausgleich. Aus: normale "
        "Abstimmung. LEARN ist nicht zwingend erforderlich."));
    broadcast.setColour(juce::TextButton::buttonOnColourId, live::gold.withAlpha(.24f));
    broadcast.setColour(juce::TextButton::textColourOnId, live::gold);
    broadcastAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        p.parameters, "sv_broadcast", broadcast);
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
    p.engine.analysis.displayEnabled.store(true);
    for (auto &v : spectrum)
        v = -120;
    startTimerHz(30);
}
StromvoiceEditor::~StromvoiceEditor()
{
    stopTimer();
    processor.engine.monitor.enabled.store(false);
    processor.engine.analysis.displayEnabled.store(false);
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
    for (int i = 0; i < 4; ++i)
        macro[size_t(i)].setBounds(24 + i * 156, 429, 144, 146);
    input.setBounds(104, 589, 154, 32);
    output.setBounds(420, 589, 154, 32);
    learn.setBounds(38, 685, 170, 36);
    cancel.setBounds(220, 685, 100, 36);
    reset.setBounds(332, 685, 100, 36);
    bypass.setBounds(460, 685, 162, 36);
    broadcast.setBounds(464, 103, 172, 26);
    if (sizeReady)
        processor.rememberEditorWidth(getWidth());
    repaint();
}
void StromvoiceEditor::timerCallback()
{
    broadcast.setButtonText(broadcast.getToggleState() ? "BROADCAST ON" : "BROADCAST OFF");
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
    float inPeak = 0, outPeak = 0, e = 0, c = 0, d = 0, limit = 0;
    while (processor.engine.monitor.pop(next))
    {
        received = true;
        newest = next;
        inPeak = std::max(inPeak, next.input);
        outPeak = std::max(outPeak, next.output);
        e = std::max(e, next.expander);
        c = std::max(c, next.compressor);
        d = std::max(d, next.deesser);
        limit = std::max(limit, next.protect);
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
    }
    const std::array<float, 3> incoming{frame.expander, frame.compressor, frame.deesser};
    for (size_t i = 0; i < incoming.size(); ++i)
    {
        if (incoming[i] >= shownReduction[i])
        {
            shownReduction[i] = incoming[i];
            reductionHold[i] = 8;
        }
        else if (reductionHold[i] > 0)
            --reductionHold[i];
        else
            shownReduction[i] = std::max(incoming[i], shownReduction[i] - .5f);
    }
    frame.expander = shownReduction[0];
    frame.compressor = shownReduction[1];
    frame.deesser = shownReduction[2];
    voice::SpectrumFrame fft;
    if (processor.engine.analysis.spectrum.load(fft) && fft.serial != spectrumSerial)
    {
        spectrumSerial = fft.serial;
        frame.sampleRate = fft.sampleRate;
        for (size_t i = 0; i < spectrum.size(); ++i)
        {
            const double a = fft.db[i] > spectrum[i] ? .55 : .16;
            spectrum[i] += a * (fft.db[i] - spectrum[i]);
        }
    }
    if (frame.output >= 1)
        clipFrames = 90;
    else if (clipFrames > 0)
        --clipFrames;
    if (limit > .1f)
        limitFrames = 15;
    else if (limitFrames > 0)
        --limitFrames;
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
    const double upper = std::min(20000.0, double(frame.sampleRate) / 2);
    g.setColour(live::line.withAlpha(.42f));
    for (double hz : {20., 100., 1000., 10000., 20000.})
        if (hz <= upper)
            g.drawVerticalLine(int(xFor(hz, upper)), plot.getY(), plot.getBottom());
    for (int value : {12, 0, -24, -48, -60})
        g.drawHorizontalLine(int(eqY(value)), plot.getX(), plot.getRight());
    juce::Path area, trace;
    area.startNewSubPath(plot.getX(), plot.getBottom());
    for (size_t i = 0; i < spectrum.size(); ++i)
    {
        const float x = plot.getX() + float(i) * plot.getWidth() / float(spectrum.size() - 1),
                    y = spectrumY(spectrum[i]);
        area.lineTo(x, y);
        if (i == 0)
            trace.startNewSubPath(x, y);
        else
            trace.lineTo(x, y);
    }
    area.lineTo(plot.getRight(), plot.getBottom());
    area.closeSubPath();
    g.setColour(live::input.withAlpha(.24f));
    g.fillPath(area);
    g.setColour(live::input);
    g.strokePath(trace, juce::PathStrokeType(1.5f));
    juce::Path eq;
    for (int i = 0; i <= 500; ++i)
    {
        const double hz = 20 * std::pow(upper / 20, double(i) / 500);
        std::complex<double> response{1, 0};
        const auto z = std::polar(1.0, -2 * voice::pi * hz / frame.sampleRate);
        for (const auto &f : frame.eq)
            response *= (f.b0 + f.b1 * z + f.b2 * z * z) / (1.0 + f.a1 * z + f.a2 * z * z);
        std::complex<double> broadcastResponse{1, 0};
        for (size_t j = 0; j < 2; ++j)
        {
            const auto &f = frame.eq[j];
            broadcastResponse *= (f.b0 + f.b1 * z + f.b2 * z * z) / (1.0 + f.a1 * z + f.a2 * z * z);
        }
        for (const auto &f : frame.broadcastEq)
            broadcastResponse *= (f.b0 + f.b1 * z + f.b2 * z * z) / (1.0 + f.a1 * z + f.a2 * z * z);
        response += double(frame.broadcastMix) * (broadcastResponse - response);
        response = 1.0 + double(frame.bypassMix) * (response - 1.0);
        const float x = xFor(hz, upper), y = eqY(voice::db(std::abs(response)));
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
        {"STROMVOICE", {163, 35, 295, 65}, 38, text, left, true, FontRole::productTitle},
        {"ZERO LATENCY NARRATOR CHANNEL", {126, 101, 310, 24}, 14, gold},
        ZeroLatencyBadge::captions(latencyBadge)[0],
        ZeroLatencyBadge::captions(latencyBadge)[1],
        {"VOICE OPTIMIZATION", {42, 155, 240, 25}, 14, secondary, left, true},
        {"INPUT", {329, 157, 60, 23}, 13, live::input},
        {"EQ + LOW CUT", {422, 157, 192, 23}, 13, gold, right},
        {"+12", {28, 190, 32, 16}, 13, gold, right},
        {"0", {28, 211, 32, 16}, 13, gold, right},
        {"−24", {28, 253, 32, 16}, 13, gold, right},
        {"−48", {28, 295, 32, 16}, 13, gold, right},
        {"−60", {28, 316, 32, 16}, 13, gold, right},
        {"−12", {590, 190, 42, 18}, 13, live::input},
        {"−60", {590, 250, 42, 18}, 13, live::input},
        {"−108", {590, 310, 42, 18}, 13, live::input},
        {"EQ · dB", {42, 351, 150, 22}, 12.5f, gold},
        {"INPUT FFT · dBFS / BIN", {316, 351, 296, 22}, 12.5f, live::input, right},
        {"CLEAN", {180, 389, 144, 22}, 15, text, centre, true},
        {"ENHANCE", {336, 389, 144, 22}, 15, text, centre, true},
        {"DYNAMICS", {492, 389, 144, 22}, 15, text, centre, true},
        {"DE-REVERB", {24, 389, 144, 22}, 15, text, centre, true},
        {"SUSTAIN", {24, 414, 144, 18}, 12, gold, centre},
        {"PAUSES", {180, 414, 144, 18}, 13, secondary, centre},
        {"TONE + DE-ESS", {336, 414, 144, 18}, 13, secondary, centre},
        {"SPEECH CONTROL", {492, 414, 144, 18}, 13, secondary, centre},
        {"INPUT", {28, 590, 72, 30}, 14, secondary, left, true},
        {"OUTPUT", {336, 590, 80, 30}, 14, secondary, left, true},
        {clipFrames > 0 ? "CLIP" : limitFrames > 0 ? "LIMIT" : "PEAK",
         {584, 590, 48, 30},
         13,
         clipFrames > 0 ? juce::Colour(0xffeb8b78) : limitFrames > 0 ? gold : secondary,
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
        {"RECOMMENDED · UP TO 25 s", {326, 728, 296, 22}, 13, secondary, right},
        {"LIVE SERIES", {24, 765, 140, 22}, 12.5f, gold, left, true},
        {"v1.2", {232, 765, 190, 22}, 12.5f, secondary, centre},
        {"VST3", {523, 765, 100, 22}, 13, secondary, right}};
    const double upper = std::min(20000.0, double(frame.sampleRate) / 2);
    for (double hz : {20., 100., 1000., 10000.})
        if (hz < upper * .72)
        {
            juce::String label = hz < 1000 ? juce::String(int(hz)) : juce::String(int(hz / 1000)) + "k";
            result.emplace_back(label, juce::Rectangle<int>(int(xFor(hz, upper)) - 20, 333, 40, 18), 13,
                                secondary, centre);
        }
    const juce::String last = juce::String(upper / 1000, upper == 20000 ? 0 : 1) + "k Hz";
    result.emplace_back(last, juce::Rectangle<int>(556, 333, 62, 18), 13, secondary, right);
    result.emplace_back("GAIN REDUCTION · PEAK HOLD 250 ms", juce::Rectangle<int>(38, 663, 584, 13), 12.5f,
                        secondary, centre);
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
    if (productIcon)
        productIcon->drawWithin(g, {126, headerAxis - 15, 30, 30}, juce::RectanglePlacement::centred, 1);
    live::ZeroLatencyBadge::paintFrame(g, latencyBadge);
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
        live::label(g, c);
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
        if (juce::GlyphArrangement::getStringWidth(live::captionFont(c), c.text) >
            float(c.bounds.getWidth()) + 1)
            problems.add("Text truncated: " + c.text);
        if (c.size > float(c.bounds.getHeight()))
            problems.add("Text height: " + c.text);
        for (size_t j = i + 1; j < labels.size(); ++j)
            if (c.bounds.intersects(labels[j].bounds))
                problems.add("Overlapping labels: " + c.text + " / " + labels[j].text);
    }
    std::array<const juce::Component *, 11> controls{&macro[0], &macro[1], &macro[2], &macro[3],
                                                     &input,    &output,   &learn,    &cancel,
                                                     &reset,    &bypass,   &broadcast};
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
