#include "PluginEditor.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

BBD60Editor::BBD60Editor (BBD60Processor& p)
    : AudioProcessorEditor (&p), proc (p),
      noiseF (*p.apvts.getParameter ("noise")),
      mixF   (*p.apvts.getParameter ("mix")),
      levelF (*p.apvts.getParameter ("out")),
      tbI    ("I",    juce::Colour (0xffe9dfc4)),
      tbII   ("II",   juce::Colour (0xffe8c84a)),
      tbBoth ("I+II", juce::Colour (0xffe58a1f)),
      typeAtt (*p.apvts.getParameter ("type"), [this] (float v) { updateType ((int) std::lround (v)); }, nullptr),
      onAtt   (*p.apvts.getParameter ("on"),   [this] (float v) { power.setOn (v > 0.5f); }, nullptr)
{
    setOpaque (true);
    addAndMakeVisible (panel);
    panel.setBufferedToImage (true);          // static art is cached: cheap repaints, important under Wine
    addAndMakeVisible (noiseF);  addAndMakeVisible (mixF);   addAndMakeVisible (levelF);
    addAndMakeVisible (tbI);     addAndMakeVisible (tbII);   addAndMakeVisible (tbBoth);
    addAndMakeVisible (power);   addAndMakeVisible (menuBtn);

    tbI.onClick    = [this] { typeAtt.setValueAsCompleteGesture (0.0f); };
    tbII.onClick   = [this] { typeAtt.setValueAsCompleteGesture (1.0f); };
    tbBoth.onClick = [this] { typeAtt.setValueAsCompleteGesture (2.0f); };
    power.onChange = [this] (bool b) { onAtt.setValueAsCompleteGesture (b ? 1.0f : 0.0f); };
    menuBtn.onClick = [this] { showScaleMenu(); };

    typeAtt.sendInitialUpdate();
    onAtt.sendInitialUpdate();

    setResizable (false, false);
    const int s = getScalePercent();
    setSize (juce::roundToInt (gemui::kW * (float) s), juce::roundToInt (gemui::kH * (float) s));
}

void BBD60Editor::resized()
{
    const float s = (float) getWidth() / gemui::kW;
    auto place = [s] (juce::Component& c, float x, float y, float w, float h)
    {
        c.setBounds (juce::roundToInt (x * s), juce::roundToInt (y * s),
                     juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    panel.setBounds (getLocalBounds());
    place (noiseF, 80.0f, 372.0f, 60.0f, 150.0f);
    place (mixF,  239.0f, 372.0f, 60.0f, 150.0f);
    place (levelF, 342.0f, 372.0f, 60.0f, 150.0f);
    place (tbI,    208.0f, 190.0f, 64.0f, 86.0f);
    place (tbII,   288.0f, 190.0f, 64.0f, 86.0f);
    place (tbBoth, 368.0f, 190.0f, 64.0f, 86.0f);
    place (power,  404.0f, 66.0f, 36.0f, 56.0f);
    place (menuBtn, 87.0f, 208.0f, 46.0f, 46.0f);
}

void BBD60Editor::updateType (int t)
{
    tbI.setSelected (t == 0);
    tbII.setSelected (t == 1);
    tbBoth.setSelected (t == 2);
}

int BBD60Editor::getScalePercent() const
{
    return juce::jlimit (1, 4, (int) proc.apvts.state.getProperty ("uiScale", 1));
}

void BBD60Editor::setScale (int s)
{
    s = juce::jlimit (1, 4, s);
    proc.apvts.state.setProperty ("uiScale", s, nullptr);
    setSize (juce::roundToInt (gemui::kW * (float) s), juce::roundToInt (gemui::kH * (float) s));
}

void BBD60Editor::showScaleMenu()
{
    // run after the mouse event has finished so the click is fully handled first
    juce::Component::SafePointer<BBD60Editor> safe (this);
    juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->runScaleMenu(); });
}

void BBD60Editor::runScaleMenu()
{
    const int cur = getScalePercent();

#if JUCE_WINDOWS
    // Real Win32 drop-down menu (not a JUCE-drawn popup)
    if (auto* peer = getPeer())
    {
        if (auto hwnd = (HWND) peer->getNativeHandle())
        {
            static const wchar_t* names[] = { L"Scale to 100%", L"Scale to 200%",
                                              L"Scale to 300%", L"Scale to 400%" };
            if (HMENU menu = CreatePopupMenu())
            {
                for (int i = 1; i <= 4; ++i)
                    AppendMenuW (menu, MF_STRING | (i == cur ? MF_CHECKED : 0), (UINT_PTR) i, names[i - 1]);

                POINT pt {};
                GetCursorPos (&pt);
                const int cmd = (int) TrackPopupMenu (menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
                                                      pt.x, pt.y, 0, hwnd, nullptr);
                DestroyMenu (menu);
                if (cmd >= 1 && cmd <= 4 && cmd != cur)
                    setScale (cmd);
                return;
            }
        }
    }
#endif

    // Fallback (Linux builds / if no native window)
    juce::PopupMenu m;
    for (int i = 1; i <= 4; ++i)
        m.addItem (i, "Scale to " + juce::String (i * 100) + "%", true, i == cur);
    juce::Component::SafePointer<BBD60Editor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options(), [safe] (int r) { if (safe != nullptr && r > 0) safe->setScale (r); });
}
