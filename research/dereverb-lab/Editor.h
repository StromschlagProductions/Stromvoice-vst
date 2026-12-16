#pragma once
#include "LiveSeries.h"
#include "Processor.h"
class LabEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
  public:
    explicit LabEditor(LabProcessor &);
    ~LabEditor() override
    {
        stopTimer();
        setLookAndFeel(nullptr);
    }
    void paint(juce::Graphics &g) override
    {
        g.fillAll(live::chassis);
    }
    void resized() override;
    juce::StringArray layoutProblems() const;

  private:
    struct Content : juce::Component
    {
        explicit Content(LabEditor &e) : owner(e) {}
        void paint(juce::Graphics &g) override
        {
            owner.paintContent(g);
        }
        LabEditor &owner;
    };
    void paintContent(juce::Graphics &);
    std::vector<live::Caption> captions() const;
    void timerCallback() override
    {
        content.repaint();
    }
    LabProcessor &processor;
    live::Look look;
    Content content{*this};
    juce::Slider amount;
    juce::TextButton removed{"REMOVED"}, bypass{"BYPASS"};
    juce::AudioProcessorValueTreeState::SliderAttachment amountAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment removedAttachment, bypassAttachment;
    juce::TooltipWindow tips{this, 600};
    juce::Image logo;
    std::unique_ptr<juce::Drawable> icon;
    bool ready = false;
};
