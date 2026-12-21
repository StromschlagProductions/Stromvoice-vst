#pragma once
#include "GainControl.h"
#include "LiveSeries.h"
#include "PluginProcessor.h"
class StromvoiceEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
  public:
    explicit StromvoiceEditor(StromvoiceProcessor &);
    ~StromvoiceEditor() override;
    void paint(juce::Graphics &g) override
    {
        g.fillAll(live::chassis);
    }
    void resized() override;
    void refreshVisualisation()
    {
        timerCallback();
    }
    juce::StringArray layoutProblems() const;
    float contentScale() const noexcept
    {
        return scale;
    }

  private:
    struct Content final : juce::Component
    {
        explicit Content(StromvoiceEditor &e) : owner(e) {}
        void paint(juce::Graphics &g) override
        {
            owner.paintContent(g);
        }
        StromvoiceEditor &owner;
    };
    void timerCallback() override;
    void paintContent(juce::Graphics &);
    void drawSpectrum(juce::Graphics &);
    std::vector<live::Caption> captions() const;
    int fittedWidth(int) const;
    StromvoiceProcessor &processor;
    live::Look look;
    Content content{*this};
    std::array<juce::Slider, 4> macro;
    GainControl input, output;
    juce::TextButton learn{"LEARN VOICE"}, cancel{"CANCEL"}, reset{"RESET"}, bypass{"BYPASS"},
        broadcast{"BROADCAST"};
    juce::TooltipWindow tips{this, 600};
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment,
        broadcastAttachment;
    juce::Image logo;
    std::unique_ptr<juce::Drawable> productIcon;
    voice::MeterFrame frame;
    std::array<double, voice::spectrumPoints> spectrum{};
    uint64_t spectrumSerial = 0;
    std::array<float, 3> shownReduction{};
    std::array<int, 3> reductionHold{};
    float scale = 1;
    bool sizeReady = false;
    int clipFrames = 0, limitFrames = 0;
    juce::Rectangle<int> lastUserArea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StromvoiceEditor)
};
