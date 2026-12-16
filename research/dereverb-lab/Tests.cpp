#if LAB_NATIVE_HOST
#include <juce_audio_processors/juce_audio_processors.h>
#else
#include "Editor.h"
#include "Processor.h"
#endif
#include <cstring>
#include <filesystem>
#include <iostream>
#include <random>
static int checks = 0;
void check(bool x, const char *s)
{
    ++checks;
    if (!x)
        throw std::runtime_error(s);
}
void set(juce::AudioProcessor &p, const char *name, float v)
{
    for (auto *a : p.getParameters())
        if (a->getName(64) == name)
        {
            a->setValueNotifyingHost(v);
            return;
        }
    throw std::runtime_error(name);
}
template <class T> void neutral(juce::AudioProcessor &p, int block)
{
    juce::AudioBuffer<T> b(2, block);
    juce::MidiBuffer midi;
    for (int c = 0; c < 2; ++c)
        for (int n = 0; n < block; ++n)
            b.setSample(c, n, T(.05 * std::sin(n * .31 + c)));
    b.setSample(0, 0, -T(0));
    if (block > 1)
        b.setSample(0, 1, std::numeric_limits<T>::denorm_min());
    auto original = juce::AudioBuffer<T>(b);
    p.processBlock(b, midi);
    for (int c = 0; c < 2; ++c)
        check(std::memcmp(b.getReadPointer(c), original.getReadPointer(c), size_t(block) * sizeof(T)) == 0,
              "zero amount/bypass full byte neutrality");
}
void run(juce::AudioProcessor &p)
{
    check(p.getLatencySamples() == 0, "reported latency zero");
    check(p.getParameters().size() == 3, "three LAB-only parameters");
    set(p, "De-Reverb", 0);
    set(p, "Removed signal", 0);
    set(p, "Bypass", 0);
    for (double sr : {8000., 16000., 22050., 44100., 48000., 96000., 192000., 384000.})
        for (int block : {1, 7, 64, 511, 2048})
        {
            p.setProcessingPrecision(juce::AudioProcessor::singlePrecision);
            p.prepareToPlay(sr, block);
            neutral<float>(p, block);
            p.releaseResources();
            p.setProcessingPrecision(juce::AudioProcessor::doublePrecision);
            p.prepareToPlay(sr, block);
            neutral<double>(p, block);
            p.releaseResources();
        }
    p.setProcessingPrecision(juce::AudioProcessor::doublePrecision);
    p.prepareToPlay(48000, 257);
    set(p, "De-Reverb", 1);
    juce::AudioBuffer<double> b(2, 257);
    juce::MidiBuffer midi;
    std::mt19937 rng(92);
    std::uniform_real_distribution<double> noise(-.1, .1);
    b.clear();
    for (int k = 0; k < 200; ++k)
        p.processBlock(b, midi);
    int affected = 0;
    for (int block = 0; block < 220; ++block)
    {
        for (int n = 0; n < 257; ++n)
        {
            const double t = (block * 257 + n) / 48000.;
            const double x = noise(rng) * std::exp(-std::max(0., t - .15) * 12);
            b.setSample(0, n, x);
            b.setSample(1, n, -x);
        }
        auto x = juce::AudioBuffer<double>(b);
        p.processBlock(b, midi);
        for (int n = 0; n < 257; ++n)
        {
            const double a = x.getSample(0, n), y = b.getSample(0, n);
            check(std::isfinite(y), "finite processed");
            check(std::abs(y + b.getSample(1, n)) < 1e-13, "linked stereo preserves anti-phase");
            if (std::abs(a) > 1e-10)
            {
                const double g = y / a;
                check(g >= .50118 && g <= 1.00001,
                      "whole processed sample remains current input times attenuating gain");
                if (g < .9)
                    ++affected;
            }
        }
    }
    check(affected > 100, "active current-sample path tested under meaningful attenuation");
    set(p, "Removed signal", 1);
    b.clear();
    for (int k = 0; k < 200; ++k)
        p.processBlock(b, midi);
    for (int n = 0; n < 257; ++n)
    {
        b.setSample(0, n, .037);
        b.setSample(1, n, -.037);
    }
    p.processBlock(b, midi);
    for (int n = 0; n < 257; ++n)
        check(std::abs(b.getSample(0, n)) <= .037, "removed signal is not loudness normalized");
    set(p, "Bypass", 1);
    b.clear();
    for (int k = 0; k < 200; ++k)
        p.processBlock(b, midi);
    neutral<double>(p, 257);
    juce::MemoryBlock state;
    p.getStateInformation(state);
    set(p, "De-Reverb", .13f);
    set(p, "Removed signal", 0);
    p.setStateInformation(state.getData(), int(state.getSize()));
    bool restored = false;
    for (auto *a : p.getParameters())
        if (a->getName(64) == "De-Reverb")
            restored = std::abs(a->getValue() - 1) < 1e-5;
    check(restored, "state recall");
    p.releaseResources();
}
int main(int argc, char **argv)
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
#if LAB_NATIVE_HOST
        if (argc > 1 && std::string(argv[1]) == "--vst3")
        {
            check(argc == 3, "bundle argument");
            juce::VST3PluginFormat format;
            juce::OwnedArray<juce::PluginDescription> types;
            const auto bundle = std::filesystem::canonical(argv[2]).u8string();
            format.findAllTypesForFile(types, juce::String::fromUTF8(bundle.c_str()));
            check(types.size() == 1, "scan native bundle");
            juce::String error;
            auto p = format.createInstanceFromDescription(*types[0], 48000, 257, error);
            check(p != nullptr, "create native VST3");
            check(p->getName() == "Stromvoice De-Reverb LAB R1", "separate LAB identity");
            run(*p);
        }
#else
        {
            LabProcessor p;
            run(p);
            LabProcessor display;
            LabEditor e(display);
            juce::File directory(argc > 1 ? juce::String::fromUTF8(argv[1])
                                          : juce::File::getCurrentWorkingDirectory().getFullPathName());
            directory.createDirectory();
            for (int width : {495, 660, 825, 990, 1320})
            {
                e.setSize(width, juce::roundToInt(width * 420.0 / 660));
                check(e.layoutProblems().isEmpty(), e.layoutProblems().joinIntoString(";").toRawUTF8());
                auto file = directory.getChildFile("LAB-" + juce::String(width) + ".png");
                juce::FileOutputStream stream(file);
                juce::PNGImageFormat png;
                check(png.writeImageToStream(e.createComponentSnapshot(e.getLocalBounds()), stream),
                      "screenshot");
            }
        }
#endif
        std::cout << "PASS " << checks << " LAB checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
