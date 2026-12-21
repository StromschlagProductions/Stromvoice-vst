#include "Signals.h"
#include "Test.h"
#include "VoiceDynamics.h"
#include "VoiceEngine.h"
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
        const std::array<const char *, 8> order{"Input Gain",  "Clean",  "Enhance",   "Dynamics",
                                                "Output Gain", "Bypass", "De-Reverb", "Broadcast"};
        check(plugin->getParameters().size() == 8, "only one new parameter");
        for (int i = 0; i < 8; ++i)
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
        check(xml && xml->getIntAttribute("schema") == 6, "native wrapper state schema6");
        auto *c = xml->getChildByName("CALIBRATION");
        check(c && c->getIntAttribute("model") == 7, "native calibration model7");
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
        set("Broadcast", 0); // Keep the accepted legacy calibration regression separate from the new mode.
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
        // The synthetic voice learns nearly the factory threshold. Prove the dependency unambiguously:
        // the same state with 10 dB lower thresholds must compress clearly more through the native wrapper.
        auto lowered = juce::AudioProcessor::getXmlFromBinary(learnedState.getData(), int(learnedState.getSize()));
        auto *loweredCalibration = lowered->getChildByName("CALIBRATION");
        for (const auto *name : {"comp", "fastComp"})
            loweredCalibration->setAttribute(name, loweredCalibration->getDoubleAttribute(name) - 10);
        juce::MemoryBlock loweredState;
        juce::AudioProcessor::copyXmlToBinary(*lowered, loweredState);
        auto recall = [&](const juce::MemoryBlock &inner)
        {
            juce::XmlElement host("VST3PluginState");
            host.createNewChildElement("IComponent")->addTextElement(inner.toBase64Encoding());
            juce::MemoryBlock outer;
            juce::AudioProcessor::copyXmlToBinary(host, outer);
            plugin->setStateInformation(outer.getData(), int(outer.getSize()));
            set("Broadcast", 0);
            set("Input Gain", .5f);
            set("Output Gain", .5f);
        };
        recall(loweredState);
        const double loweredEffect = voice::db(tone(0, .5f) / calibrated);
        std::cout << "Native VST3 effect of 10 dB lower learned thresholds: " << loweredEffect << " dB\n";
        check(loweredEffect < -4, "actual learned thresholds affect audio in delivered VST3");
        recall(learnedState);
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
        check(baseline && active, "paired native factory instances, no LEARN or echo model");
        for (auto *instance : {baseline.get(), active.get()})
        {
            for (auto *parameter : instance->getParameters())
                if (parameter->getName(64) == "Clean" || parameter->getName(64) == "Enhance" ||
                    parameter->getName(64) == "Dynamics")
                    parameter->setValueNotifyingHost(0);
            instance->setProcessingPrecision(juce::AudioProcessor::doublePrecision);
            instance->prepareToPlay(48000, 257);
        }
        auto expected = std::make_unique<voice::Engine>();
        voice::Controls controls{0, 0, 0, 0, 0, false, 100};
        expected->setControls(controls);
        expected->prepare(48000);
        active->getParameters()[6]->setValueNotifyingHost(1);
        juce::AudioBuffer<double> baseAudio(2, 257), roomAudio(2, 257), expectedAudio(2, 257);
        for (int k = 0; k < 1600; ++k)
        {
            baseAudio.clear();
            roomAudio.clear();
            baseline->processBlock(baseAudio, midi);
            active->processBlock(roomAudio, midi);
            expectedAudio.clear();
            expected->process(expectedAudio.getArrayOfWritePointers(), 2, 257, controls);
        }
        std::mt19937 rng(44);
        std::uniform_real_distribution<double> noise(-.1, .1);
        double tailBaseline = 0, tailActive = 0;
        for (int k = 0; k < 300; ++k)
        {
            for (int n = 0; n < 257; ++n)
            {
                const double t = double(k * 257 + n) / 48000;
                const double envelope = t < .2 ? 1 : std::exp(-(t - .2) / .15);
                const double x = (noise(rng) + .15 * std::cos(2 * voice::pi * 723 * t)) * envelope;
                for (auto *buffer : {&baseAudio, &roomAudio, &expectedAudio})
                {
                    buffer->setSample(0, n, x);
                    buffer->setSample(1, n, -x);
                }
            }
            baseline->processBlock(baseAudio, midi);
            active->processBlock(roomAudio, midi);
            expected->process(expectedAudio.getArrayOfWritePointers(), 2, 257, controls);
            for (int n = 0; n < 257; ++n)
            {
                const double y = roomAudio.getSample(0, n), ref = expectedAudio.getSample(0, n);
                check(std::isfinite(y), "active native finite");
                check(std::abs(y - ref) < 1e-10,
                      "WHOLE native wet output matches causal current-sample core, no transport shift");
                check(std::abs(y + roomAudio.getSample(1, n)) < 1e-12, "native linked stereo sustain");
                const double t = double(k * 257 + n) / 48000;
                if (t > .65 && t < .8)
                {
                    tailBaseline += std::pow(baseAudio.getSample(0, n), 2);
                    tailActive += y * y;
                }
            }
        }
        check(10 * std::log10(tailActive / tailBaseline) < -6,
              "native factory De-Reverb substantially reduces tail without learning");
        check(active->getLatencySamples() == 0, "active native reported zero");
        check(active->getTailLengthSeconds() > 1,
              "IIR tail is reported separately from zero transport latency");
        baseline->releaseResources();
        active->releaseResources();
        {
            auto imported = format.createInstanceFromDescription(*types[0], 48000, 64, error);
            check(imported != nullptr, "native old-state import instance");
            for (auto *parameter : imported->getParameters())
                if (parameter->getName(64) == "Broadcast")
                    parameter->setValueNotifyingHost(1);
            juce::MemoryBlock old10;
            check(juce::File(juce::String::fromUTF8(argv[2]))
                      .getSiblingFile("calibration-v10.bin")
                      .loadFileAsData(old10),
                  "native genuine v1.0 state fixture");
            juce::XmlElement hostRecall("VST3PluginState");
            hostRecall.createNewChildElement("IComponent")->addTextElement(old10.toBase64Encoding());
            juce::MemoryBlock wrapper;
            juce::AudioProcessor::copyXmlToBinary(hostRecall, wrapper);
            imported->setStateInformation(wrapper.getData(), int(wrapper.getSize()));
            juce::MemoryBlock now;
            imported->getStateInformation(now);
            auto actual = processorXml(now);
            auto previous = juce::AudioProcessor::getXmlFromBinary(old10.getData(), int(old10.getSize()));
            check(actual->getIntAttribute("schema") == 6, "native v1.0 import saves new schema6");
            bool broadcastOff = false;
            for (auto *child : actual->getChildIterator())
                if (child->getStringAttribute("id") == "sv_broadcast")
                    broadcastOff = child->getDoubleAttribute("value") == 0;
            check(broadcastOff, "actual native old-state import forces Broadcast OFF");
            voice::Profile expected;
            for (size_t i = 0; i < voice::Profile::Count; ++i)
                expected.v[i] = previous->getChildByName("CALIBRATION")->getDoubleAttribute(voice::Profile::names[i]);
            expected.migrateDynamics();
            for (size_t i = 0; i < voice::Profile::Count; ++i)
                check(std::abs(actual->getChildByName("CALIBRATION")->getDoubleAttribute(voice::Profile::names[i]) -
                               expected.v[i]) < 1e-9,
                      "native old model7 calibration retained, makeup converted once");
        }
        for (double rate : {44100., 48000., 96000.})
            for (int block : {31, 257})
            {
                auto native = format.createInstanceFromDescription(*types[0], rate, block, error);
                check(native != nullptr, "native Broadcast instance");
                for (auto *parameter : native->getParameters())
                {
                    const auto name = parameter->getName(64);
                    const float v = name == "Input Gain" || name == "Output Gain" ? .5f
                                    : name == "Enhance"                           ? .75f
                                    : name == "Dynamics"                          ? .8f
                                    : name == "De-Reverb"                         ? .5f
                                    : name == "Broadcast"                         ? 1.f
                                                                                  : 0.f;
                    parameter->setValueNotifyingHost(v);
                }
                native->setProcessingPrecision(juce::AudioProcessor::doublePrecision);
                native->prepareToPlay(rate, block);
                check(native->getLatencySamples() == 0, "ON native latency report remains zero");
                auto core = std::make_unique<voice::Engine>();
                core->prepare(rate);
                voice::Controls controls{0, 0, 75, 80, 0, false, 50, true};
                juce::AudioBuffer<double> a(2, block), b(2, block);
                for (int start = 0; start < int(rate * .4); start += block)
                {
                    for (int n = 0; n < block; ++n)
                    {
                        const double x = speechSample(uint64_t(start + n), rate);
                        a.setSample(0, n, x);
                        a.setSample(1, n, -x);
                        b.setSample(0, n, x);
                        b.setSample(1, n, -x);
                    }
                    native->processBlock(a, midi);
                    core->process(b.getArrayOfWritePointers(), 2, block, controls);
                    for (int n = 0; n < block; ++n)
                        for (int ch = 0; ch < 2; ++ch)
                            check(std::abs(a.getSample(ch, n) - b.getSample(ch, n)) < 1e-10,
                                  "complete native Broadcast wet output matches causal core across sample "
                                  "rates and host blocks");
                }
                native->releaseResources();
            }
        std::cout << "PASS " << checks << " native VST3 wrapper checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
