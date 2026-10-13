#pragma once
#include "PluginProcessor.h"
#include "UI.h"

class BBD60Editor : public juce::AudioProcessorEditor
{
public:
    explicit BBD60Editor (BBD60Processor&);
    ~BBD60Editor() override = default;
    void resized() override;

private:
    int  getScalePercent() const;      // 1..4
    void setScale (int s);
    void showScaleMenu();
    void runScaleMenu();
    void updateType (int t);

    BBD60Processor& proc;
    gemui::Panel panel;
    gemui::Fader noiseF, mixF, levelF;
    gemui::TypeButton tbI, tbII, tbBoth;
    gemui::PowerSwitch power;
    gemui::MenuButton menuBtn;
    juce::ParameterAttachment typeAtt, onAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBD60Editor)
};
