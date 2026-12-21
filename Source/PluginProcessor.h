// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0
#pragma once
#include "EditorGeometry.h"
#include "VoiceEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <mutex>
#include <thread>
class StromvoiceProcessor final : public juce::AudioProcessor, private juce::Timer
{
  public:
    explicit StromvoiceProcessor(bool automaticAnalysis = true);
    ~StromvoiceProcessor() override
    {
        stopTimer();
        stopWorker();
    }
    void prepareToPlay(double, int) override;
    void releaseResources() override
    {
        stopWorker();
    }
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlock(juce::AudioBuffer<double> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<double> &, juce::MidiBuffer &) override;
    bool supportsDoublePrecisionProcessing() const override
    {
        return true;
    }
    juce::AudioProcessorParameter *getBypassParameter() const override
    {
        return parameters.getParameter("sv_bypass");
    }
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override
    {
        return true;
    }
    const juce::String getName() const override
    {
        return "Stromvoice";
    }
    bool acceptsMidi() const override
    {
        return false;
    }
    bool producesMidi() const override
    {
        return false;
    }
    double getTailLengthSeconds() const override
    {
        return 2;
    }
    int getNumPrograms() override
    {
        return 1;
    }
    int getCurrentProgram() override
    {
        return 0;
    }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override
    {
        return "Default";
    }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::AudioProcessorValueTreeState parameters;
    voice::Engine engine;
    int editorWidth() const noexcept
    {
        return uiWidth.load(std::memory_order_relaxed);
    }
    void rememberEditorWidth(int w)
    {
        w = live::EditorGeometry::limit(w);
        if (uiWidth.exchange(w, std::memory_order_relaxed) != w)
            updateHostDisplay(
                juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
    }
    void requestLearn(int command)
    {
        engine.command.store(command, std::memory_order_release);
    }
    voice::Profile currentProfile() const;

  private:
    bool automaticAnalysis = true;
    std::atomic<bool> workerRunning{false};
    std::thread analysisThread;
    void stopWorker();
    std::array<std::atomic<float> *, 8> raw{};
    std::atomic<int> uiWidth{live::EditorGeometry::width};
    void timerCallback() override;
    uint64_t notifiedProfile = 2;
    voice::Profile profileSnapshot() const;
    mutable voice::Profile lastSnapshot;
    mutable std::mutex stateWriter; // state callbacks only; never accessed by the audio path
    template <class T> void process(juce::AudioBuffer<T> &b, bool hostBypass = false) noexcept
    {
        // Preserve dry subnormal samples in full bypass; filter/detector states suppress denormals
        // explicitly.
        for (int c = getTotalNumInputChannels(); c < b.getNumChannels(); ++c)
            b.clear(c, 0, b.getNumSamples());
        voice::Controls controls{raw[0]->load(), raw[1]->load(),      raw[2]->load(),
                                 raw[3]->load(), raw[4]->load(),      hostBypass || raw[5]->load() > .5f,
                                 raw[6]->load(), raw[7]->load() > .5f};
        engine.process(b.getArrayOfWritePointers(), std::min(getTotalNumInputChannels(), b.getNumChannels()),
                       b.getNumSamples(), controls);
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StromvoiceProcessor)
};
