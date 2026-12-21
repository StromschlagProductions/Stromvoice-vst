// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0.
#pragma once
#include "LiveSeries.h"
#include <charconv>
#include <juce_audio_processors/juce_audio_processors.h>
// Paint the sign as a vector: the shared18px button font can elide '+' in a narrow gain button.
class GainStepButton final : public juce::TextButton
{
  public:
    GainStepButton(const char *label, bool increase) : juce::TextButton(label), positive(increase) {}
    void paintButton(juce::Graphics &g, bool over, bool down) override
    {
        getLookAndFeel().drawButtonBackground(g, *this, findColour(juce::TextButton::buttonColourId), over,
                                              down);
        g.setColour(isEnabled() ? live::text : live::secondary);
        const float cx = getWidth() * .5f, cy = getHeight() * .5f,
                    r = std::min(getWidth(), getHeight()) * .24f;
        g.drawLine(cx - r, cy, cx + r, cy, 1.8f);
        if (positive)
            g.drawLine(cx, cy - r, cx, cy + r, 1.8f);
    }

  private:
    bool positive = false;
};
class GainControl final : public juce::Component
{
  public:
    void attach(juce::RangedAudioParameter &parameter, const juce::String &name)
    {
        setName(name);
        addAndMakeVisible(value);
        addAndMakeVisible(minus);
        addAndMakeVisible(plus);
        value.setName(name + " value");
        value.setEditable(true, true, false);
        value.setJustificationType(juce::Justification::centred);
        value.setFont(live::font(16));
        value.setColour(juce::Label::textColourId, live::text);
        value.setColour(juce::Label::backgroundColourId, live::display);
        value.setColour(juce::Label::outlineColourId, live::line);
        value.setTooltip(juce::String::fromUTF8("Wert anklicken und direkt eingeben (−24 bis +24 dB)."));
        minus.setName(name + " minus");
        plus.setName(name + " plus");
        for (auto *b : {&minus, &plus})
        {
            b->setTriggeredOnMouseDown(true);
            b->setRepeatSpeed(400, 95, 55);
        }
        minus.setTooltip(juce::String::fromUTF8("-0.5 dB pro Klick; gedrückt halten: Wiederholung."));
        plus.setTooltip(juce::String::fromUTF8("+0.5 dB pro Klick; gedrückt halten: Wiederholung."));
        minus.onClick = [this] { set(current - .5f); };
        plus.onClick = [this] { set(current + .5f); };
        value.onTextChange = [this]
        {
            auto text = value.getText()
                            .replace("dB", "")
                            .replace(",", ".")
                            .replace(juce::String::fromUTF8("−"), "-")
                            .trim();
            if (text.startsWithChar('+'))
                text = text.substring(1);
            double parsed = 0;
            const auto *begin = text.toRawUTF8();
            const auto result = std::from_chars(begin, begin + text.getNumBytesAsUTF8(), parsed);
            if (result.ec == std::errc{} && result.ptr == begin + text.getNumBytesAsUTF8() &&
                std::isfinite(parsed))
                set(float(parsed));
            else
                refresh();
        };
        attachment = std::make_unique<juce::ParameterAttachment>(
            parameter,
            [this](float v)
            {
                current = v;
                refresh();
            },
            nullptr);
        attachment->sendInitialUpdate();
    }
    void resized() override
    {
        value.setBounds(0, 0, 106, getHeight());
        minus.setBounds(108, 0, 22, getHeight());
        plus.setBounds(130, 0, 24, getHeight());
    }

  private:
    juce::Label value;
    GainStepButton minus{"-", false}, plus{"+", true};
    std::unique_ptr<juce::ParameterAttachment> attachment;
    float current = 0;
    void refresh()
    {
        const int digits = std::abs(current * 10 - std::round(current * 10)) < .001f ? 1 : 2;
        value.setText(juce::String(current, digits) + " dB", juce::dontSendNotification);
    }
    void set(float v)
    {
        if (attachment)
            attachment->setValueAsCompleteGesture(std::clamp(v, -24.f, 24.f));
        refresh();
    }
};
