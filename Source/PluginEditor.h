#pragma once
#include "PluginProcessor.h"
#include "UI.h"

class BBD60Editor : public juce::AudioProcessorEditor
{
public:
    explicit BBD60Editor (BBD60Processor&);
    ~BBD60Editor() override = default;
    void resized() override;
    void visibilityChanged() override;
    void parentHierarchyChanged() override;

private:
    int  getScalePercent() const;      // 100, 200, 300 or 400 (default 100)
    void setScale (int s);
    int  getThemeId() const;           // 0 = Legacy, 1 = 3D
    void applyTheme (int id);
    void applyScaledSize (float s);
    void showScaleMenu();
    void runScaleMenu();
    void updateType (int t);
    void applyWineFriendlyRendering();

    BBD60Processor& proc;
    gemui::Panel panel;
    gemui::Fader noiseF, mixF, levelF;
    gemui::SpeedFader speedF;
    gemui::SpeedToggle speedToggle;
    gemui::TypeButton tbI, tbII, tbBoth, tbMono;
    gemui::PowerSwitch power;
    gemui::MenuButton menuBtn;
    gemui::LevelButton levelBtn;
    gemui::GreenLight  levelLed;
    bool levelOn = false;
    void applyLevel (bool on);
    bool monoOn = false;
    bool wineRenderApplied = false;
    juce::ParameterAttachment typeAtt, onAtt, monoAtt, levelAtt, speedOnAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBD60Editor)
};
