#pragma once
#include "PluginProcessor.h"

class BBD60Editor : public juce::AudioProcessorEditor
{
public:
    explicit BBD60Editor (BBD60Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label  label;
        std::unique_ptr<SliderAtt> att;
    };

    void addKnob (Knob&, const juce::String& text, const juce::String& paramId);

    BBD60Processor& proc;
    juce::TextButton btnI { "I" }, btnII { "II" };
    Knob mix, noise, drive, out;
    std::unique_ptr<ButtonAtt> attI, attII;
};
