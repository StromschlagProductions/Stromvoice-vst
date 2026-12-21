#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Signals.h"
#include <iostream>
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc != 2)
        return 1;
    juce::File output(juce::String::fromUTF8(argv[1]));
    output.createDirectory();
    auto processor = std::make_unique<StromvoiceProcessor>(false);
    processor->parameters.getParameter("sv_broadcast")->setValueNotifyingHost(1);
    processor->prepareToPlay(48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
    auto *actual = static_cast<StromvoiceEditor *>(editor.get());
    juce::AudioBuffer<float> buffer(2, 512);
    juce::MidiBuffer midi;
    juce::Array<juce::var> images;
    int sample = 0;
    for (int percent : {75, 100, 125, 150, 200})
    {
        sample = 0;
        const int w = 660 * percent / 100;
        editor->setSize(w, live::EditorGeometry::heightFor(w));
        for (int block = 0; block < 100; ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float v = float(speechSample(uint64_t(sample++), 48000));
                buffer.setSample(0, i, v);
                buffer.setSample(1, i, v * .8f);
            }
            processor->processBlock(buffer, midi);
            processor->engine.serviceAnalysis();
            if (block % 3 == 0)
                actual->refreshVisualisation();
        }
        actual->refreshVisualisation();
        const auto issues = actual->layoutProblems();
        if (!issues.isEmpty())
        {
            std::cerr << issues.joinIntoString("\n") << '\n';
            return 3;
        }
        const auto name = "Stromvoice-v1.2-" + juce::String(percent) + ".png";
        const auto file = output.getChildFile(name);
        file.deleteFile();
        juce::FileOutputStream stream(file);
        if (!stream.openedOk() ||
            !juce::PNGImageFormat().writeImageToStream(
                editor->createComponentSnapshot(editor->getLocalBounds(), true, 1), stream))
            return 2;
        images.add(name);
        std::cout << name << ": " << editor->getWidth() << " x " << editor->getHeight()
                  << "; layout passed\n";
    }
    editor->setSize(660, 790);
    const auto hi = output.getChildFile("Stromvoice-v1.2-100-HiDPI.png");
    hi.deleteFile();
    juce::FileOutputStream hiStream(hi);
    if (!juce::PNGImageFormat().writeImageToStream(
            editor->createComponentSnapshot(editor->getLocalBounds(), true, 2), hiStream))
        return 2;
    processor->parameters.getParameter("sv_broadcast")->setValueNotifyingHost(0);
    for (int k = 0; k < 100; ++k)
    {
        for (int i = 0; i < 512; ++i)
        {
            const float v = float(speechSample(uint64_t(sample++), 48000));
            buffer.setSample(0, i, v);
            buffer.setSample(1, i, v * .8f);
        }
        processor->processBlock(buffer, midi);
    }
    actual->refreshVisualisation();
    const auto off = output.getChildFile("Stromvoice-v1.2-100-OFF.png");
    off.deleteFile();
    juce::FileOutputStream offStream(off);
    if (!juce::PNGImageFormat().writeImageToStream(
            editor->createComponentSnapshot(editor->getLocalBounds(), true, 1), offStream))
        return 2;
    auto *manifest = new juce::DynamicObject();
    manifest->setProperty("version", "1.2.0");
    manifest->setProperty("images", images);
    manifest->setProperty("hidpi", hi.getFileName());
    manifest->setProperty("signal", "synthetic modulated harmonic speech surrogate; no human listening test");
    output.getChildFile("screenshots.json").replaceWithText(juce::JSON::toString(juce::var(manifest)));
    return 0;
}
