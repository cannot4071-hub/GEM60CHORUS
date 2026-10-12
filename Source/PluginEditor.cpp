#include "PluginEditor.h"

void BBD60Editor::addKnob (Knob& k, const juce::String& text, const juce::String& id)
{
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffe8702a));
    addAndMakeVisible (k.slider);
    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (k.label);
    k.att = std::make_unique<SliderAtt> (proc.apvts, id, k.slider);
}

BBD60Editor::BBD60Editor (BBD60Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    for (auto* b : { &btnI, &btnII })
    {
        b->setClickingTogglesState (true);
        b->setColour (juce::TextButton::buttonColourId,   juce::Colour (0xff3a3a3a));
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8702a));
        addAndMakeVisible (*b);
    }
    attI  = std::make_unique<ButtonAtt> (proc.apvts, "modeI",  btnI);
    attII = std::make_unique<ButtonAtt> (proc.apvts, "modeII", btnII);

    addKnob (mix,   "MIX",    "mix");
    addKnob (noise, "HISS",   "noise");
    addKnob (drive, "DRIVE",  "drive");
    addKnob (out,   "OUTPUT", "out");
    setSize (460, 260);
}

void BBD60Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e22));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("GEM 60 CHORUS", getLocalBounds().removeFromTop (44), juce::Justification::centred);
}

void BBD60Editor::resized()
{
    auto r = getLocalBounds().reduced (16);
    r.removeFromTop (36);
    auto buttons = r.removeFromTop (50);
    btnI.setBounds  (buttons.removeFromLeft (buttons.getWidth() / 2).reduced (30, 4));
    btnII.setBounds (buttons.reduced (30, 4));

    r.removeFromTop (8);
    const int w = r.getWidth() / 4;
    for (auto* k : { &mix, &noise, &drive, &out })
    {
        auto c = r.removeFromLeft (w);
        k->label.setBounds (c.removeFromTop (18));
        k->slider.setBounds (c);
    }
}
