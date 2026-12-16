// Copyright (C) 2026 Stromschlag Audio. AGPL-3.0. Separate experimental audition plugin.
#pragma once
#include "Prototype.h"
#include "VoiceCommon.h"
#include <juce_audio_processors/juce_audio_processors.h>

class LabProcessor final : public juce::AudioProcessor
{
  public:
    LabProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &) override
    {
        process(b, false);
    }
    void processBlock(juce::AudioBuffer<double> &b, juce::MidiBuffer &) override
    {
        process(b, false);
    }
    void processBlockBypassed(juce::AudioBuffer<float> &b, juce::MidiBuffer &) override
    {
        process(b, true);
    }
    void processBlockBypassed(juce::AudioBuffer<double> &b, juce::MidiBuffer &) override
    {
        process(b, true);
    }
    bool supportsDoublePrecisionProcessing() const override
    {
        return true;
    }
    juce::AudioProcessorParameter *getBypassParameter() const override
    {
        return parameters.getParameter("lab_bypass");
    }
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override
    {
        return true;
    }
    const juce::String getName() const override
    {
        return "Stromvoice De-Reverb LAB R1";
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
        return 0;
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
    std::atomic<float> reduction{0};
    std::atomic<int> width{660};
    float appliedGain() const noexcept
    {
        return lastGain.load();
    }

  private:
    dereverb::Prototype stage;
    voice::Smooth amount, removed, bypass;
    std::atomic<float> *amountRaw = nullptr, *removedRaw = nullptr, *bypassRaw = nullptr;
    std::atomic<float> lastGain{1};
    template <class T> void process(juce::AudioBuffer<T> &b, bool hostBypass) noexcept
    {
        const int channels = std::min(2, std::min(getTotalNumInputChannels(), b.getNumChannels()));
        for (int c = channels; c < b.getNumChannels(); ++c)
            b.clear(c, 0, b.getNumSamples());
        const double requested = amountRaw->load();
        amount.target = std::isfinite(requested) ? std::clamp(requested, 0., 100.) : 0;
        removed.target = removedRaw->load() > .5f ? 1 : 0;
        bypass.target = hostBypass || bypassRaw->load() > .5f ? 0 : 1;
        float peak = 0;
        for (int n = 0; n < b.getNumSamples(); ++n)
        {
            double input[2]{}, output[2]{};
            for (int c = 0; c < channels; ++c)
                input[c] = voice::safe(double(b.getSample(c, n)));
            const double a = amount.tick(), audition = removed.tick(), wet = bypass.tick();
            stage.setAmount(a);
            stage.tick(input, output);
            const double g = a == 0 ? 1 : stage.gains()[0];
            lastGain.store(float(g), std::memory_order_relaxed);
            peak = std::max(peak, float(-voice::db(g) * wet));
            for (int c = 0; c < channels; ++c)
            {
                const double residual = input[c] - double(T(output[c]));
                const double selected = audition == 0   ? output[c]
                                        : audition == 1 ? residual
                                                        : output[c] + audition * (residual - output[c]);
                const double y = wet == 0   ? input[c]
                                 : wet == 1 ? selected
                                            : input[c] + wet * (selected - input[c]);
                b.setSample(c, n, T(voice::safe(y)));
            }
        }
        reduction.store(peak, std::memory_order_relaxed);
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LabProcessor)
};
