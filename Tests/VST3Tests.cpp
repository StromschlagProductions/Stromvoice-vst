#include "Signals.h"
#include "Test.h"
#include "VoiceCommon.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <juce_audio_processors/juce_audio_processors.h>
#include <random>
#include <thread>
std::unique_ptr<juce::XmlElement> processorXml(const juce::MemoryBlock &hostState)
{
    auto host = juce::AudioProcessor::getXmlFromBinary(hostState.getData(), int(hostState.getSize()));
    check(host && host->hasTagName("VST3PluginState"), "JUCE host VST3 state container");
    const auto *component = host->getChildByName("IComponent");
    check(component != nullptr, "VST3 component state present");
    juce::MemoryBlock state;
    check(state.fromBase64Encoding(component->getAllSubText()), "decode VST3 component state");
    return juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
}
int main(int argc, char **argv)
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        check(argc == 3, "VST3 bundle argument");
        juce::VST3PluginFormat format;
        juce::OwnedArray<juce::PluginDescription> types;
        const auto bundle = std::filesystem::canonical(argv[1]).u8string();
        format.findAllTypesForFile(types, juce::String::fromUTF8(bundle.c_str()));
        check(types.size() == 1, "scan actual VST3 bundle");
        juce::String error;
        auto plugin = format.createInstanceFromDescription(*types[0], 48000, 512, error);
        check(plugin != nullptr, error.toStdString());
        check(plugin->getName() == "Stromvoice", "wrapper identity");
        check(plugin->getLatencySamples() == 0, "wrapper reported zero latency");
        auto set = [&](const char *name, float v)
        {
            bool found = false;
            for (auto *p : plugin->getParameters())
                if (p->getName(64) == name)
                {
                    p->setValueNotifyingHost(v);
                    found = true;
                    check(std::abs(p->getValue() - v) < .001f, "wrapper parameter forwarding");
                }
            check(found, std::string("wrapper parameter ") + name);
        };
        const std::array<const char *, 7> order{"Input Gain",  "Clean",  "Enhance",  "Dynamics",
                                                "Output Gain", "Bypass", "De-Reverb"};
        check(plugin->getParameters().size() == 7, "only one new parameter");
        for (int i = 0; i < 7; ++i)
            check(plugin->getParameters()[i]->getName(64) == order[size_t(i)],
                  "existing native parameter order");
        check(plugin->getParameters()[6]->getValue() == 0, "native De-Reverb defaults to zero");
        juce::MemoryBlock original03;
        check(juce::File(juce::String::fromUTF8(argv[2]))
                  .getSiblingFile("calibration-v03.bin")
                  .loadFileAsData(original03),
              "native old v0.3 fixture");
        set("De-Reverb", .91f);
        juce::XmlElement oldHost("VST3PluginState");
        oldHost.createNewChildElement("IComponent")->addTextElement(original03.toBase64Encoding());
        juce::MemoryBlock oldWrapped;
        juce::AudioProcessor::copyXmlToBinary(oldHost, oldWrapped);
        plugin->setStateInformation(oldWrapped.getData(), int(oldWrapped.getSize()));
        check(plugin->getParameters()[6]->getValue() == 0, "native genuine v0.3 recall sets De-Reverb zero");
        auto fresh = format.createInstanceFromDescription(*types[0], 48000, 512, error);
        check(fresh != nullptr, "second native instance for full active-path comparison");
        plugin.swap(fresh); // leave following pre-existing tests on a fresh factory instance
        fresh.reset();
        juce::AudioBuffer<float> audio(2, 512);
        juce::MidiBuffer midi;
        plugin->prepareToPlay(48000, 512);
        auto tone = [&](float enhance, float dynamics)
        {
            set("Clean", 0);
            set("Enhance", enhance);
            set("Dynamics", dynamics);
            double sum = 0;
            for (int block = 0; block < 220; ++block)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const float x =
                        float(.2 * std::sin(2 * voice::pi * 2800 * double(block * 512 + i) / 48000));
                    audio.setSample(0, i, x);
                    audio.setSample(1, i, -x);
                }
                plugin->processBlock(audio, midi);
                if (block > 150)
                    for (int i = 0; i < 512; ++i)
                        sum += audio.getSample(0, i) * audio.getSample(0, i);
            }
            return std::sqrt(sum / (69 * 512));
        };
        const double dry = tone(0, 0), enhanced = tone(1, 0), compressed = tone(0, 1);
        std::cout << "Native VST3 enhance gain at 2.8kHz: " << voice::db(enhanced / dry)
                  << " dB; compression net: " << voice::db(compressed / dry) << " dB\n";
        check(voice::db(enhanced / dry) > 1.5 && voice::db(enhanced / dry) < 3,
              "actual wrapper ENHANCE has bounded presence response");
        check(voice::db(compressed / dry) < -8, "actual wrapper DYNAMICS compresses");
        // A genuine LEARN result from ProcessorTests is recalled through the delivered VST3 state API.
        juce::MemoryBlock state;
        plugin->getStateInformation(state);
        auto xml = processorXml(state);
        check(xml && xml->getIntAttribute("schema") == 5, "native wrapper state schema5");
        auto *c = xml->getChildByName("CALIBRATION");
        check(c && c->getIntAttribute("model") == 5, "native calibration model5");
        juce::MemoryBlock learnedState;
        check(juce::File(juce::String::fromUTF8(argv[2])).loadFileAsData(learnedState),
              "read actual learned fixture");
        auto learnedXml =
            juce::AudioProcessor::getXmlFromBinary(learnedState.getData(), int(learnedState.getSize()));
        check(learnedXml && learnedXml->getChildByName("CALIBRATION")->getDoubleAttribute("valid") == 1,
              "genuine LEARN fixture is valid");
        const double factoryMedium = tone(0, .5f);
        juce::XmlElement hostRecall("VST3PluginState");
        hostRecall.createNewChildElement("IComponent")->addTextElement(learnedState.toBase64Encoding());
        juce::MemoryBlock wrapped;
        juce::AudioProcessor::copyXmlToBinary(hostRecall, wrapped);
        plugin->setStateInformation(wrapped.getData(), int(wrapped.getSize()));
        set("Input Gain", .5f);
        set("Output Gain", .5f);
        const double calibrated = tone(0, .5f);
        plugin->getStateInformation(state);
        xml = processorXml(state);
        c = xml->getChildByName("CALIBRATION");
        for (const auto *name : voice::Profile::names)
            check(std::abs(c->getDoubleAttribute(name) -
                           learnedXml->getChildByName("CALIBRATION")->getDoubleAttribute(name)) < 1e-9,
                  "native wrapper retains actual learned values");
        std::cout << "Native VST3 calibrated/factory dynamics50 difference: "
                  << voice::db(calibrated / factoryMedium) << " dB; measured learned compressor threshold "
                  << c->getDoubleAttribute("comp") << " dBFS\n";
        const double learnedMakeup =
            learnedXml->getChildByName("CALIBRATION")->getDoubleAttribute("makeup50");
        const double thresholdEffect = voice::db(calibrated / factoryMedium) - learnedMakeup + 2;
        std::cout << "Native VST3 threshold effect after removing known static makeup: " << thresholdEffect
                  << " dB\n";
        check(std::abs(thresholdEffect) > .5, "actual learned thresholds affect audio in delivered VST3");
        set("Bypass", 1);
        for (int i = 0; i < 150; ++i)
        {
            audio.clear();
            plugin->processBlock(audio, midi);
        }
        audio.clear();
        audio.setSample(0, 0, .125f);
        plugin->processBlock(audio, midi);
        check(audio.getSample(0, 0) == .125f, "actual wrapper neutral bypass");
        plugin->releaseResources();
        auto baseline = format.createInstanceFromDescription(*types[0], 48000, 257, error);
        auto active = format.createInstanceFromDescription(*types[0], 48000, 257, error);
        check(baseline && active, "paired native instances for whole inverse response");
        for (auto *instance : {baseline.get(), active.get()})
        {
            juce::MemoryBlock state;
            instance->getStateInformation(state);
            auto xml = processorXml(state);
            auto *cal = xml->getChildByName("CALIBRATION");
            cal->setAttribute("valid", 1);
            cal->setAttribute("deessRelearn", 0);
            cal->setAttribute("echoMs", 31);
            cal->setAttribute("echoGain", .5);
            cal->setAttribute("echoConfidence", 1);
            juce::MemoryBlock raw;
            juce::AudioProcessor::copyXmlToBinary(*xml, raw);
            juce::XmlElement host("VST3PluginState");
            host.createNewChildElement("IComponent")->addTextElement(raw.toBase64Encoding());
            juce::MemoryBlock wrapped;
            juce::AudioProcessor::copyXmlToBinary(host, wrapped);
            instance->setStateInformation(wrapped.getData(), int(wrapped.getSize()));
            for (auto *a : instance->getParameters())
                if (a->getName(64) == "Clean" || a->getName(64) == "Enhance" || a->getName(64) == "Dynamics")
                    a->setValueNotifyingHost(0);
            instance->setProcessingPrecision(juce::AudioProcessor::doublePrecision);
            instance->prepareToPlay(48000, 257);
        }
        active->getParameters()[6]->setValueNotifyingHost(1);
        juce::AudioBuffer<double> baseAudio(2, 257), roomAudio(2, 257);
        for (int k = 0; k < 1600; ++k)
        {
            baseAudio.clear();
            roomAudio.clear();
            baseline->processBlock(baseAudio, midi);
            active->processBlock(roomAudio, midi);
        }
        constexpr int delay = 1488;
        std::vector<double> history(size_t(delay), 0);
        int position = 0;
        std::mt19937 rng(44);
        std::uniform_real_distribution<double> noise(-.1, .1);
        for (int k = 0; k < 300; ++k)
        {
            for (int n = 0; n < 257; ++n)
            {
                double x = noise(rng);
                double wet = x + .5 * history[size_t(position)];
                history[size_t(position)] = x;
                position = (position + 1) % delay;
                baseAudio.setSample(0, n, x);
                baseAudio.setSample(1, n, -x);
                roomAudio.setSample(0, n, wet);
                roomAudio.setSample(1, n, -wet);
            }
            baseline->processBlock(baseAudio, midi);
            active->processBlock(roomAudio, midi);
            for (int n = 0; n < 257; ++n)
            {
                double dry = baseAudio.getSample(0, n), y = roomAudio.getSample(0, n);
                check(std::isfinite(y), "active native finite");
                check(std::abs(y - dry) < 1e-10, "complete native wet output restores matching dry reference "
                                                 "at same sample, no delayed wet masking");
                check(std::abs(y + roomAudio.getSample(1, n)) < 1e-12, "native linked stereo inverse");
            }
        }
        check(active->getLatencySamples() == 0, "active native reported zero");
        check(active->getTailLengthSeconds() > 1,
              "IIR tail is reported separately from zero transport latency");
        baseline->releaseResources();
        active->releaseResources();
        std::cout << "PASS " << checks << " native VST3 wrapper checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
