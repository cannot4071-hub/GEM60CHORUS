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

namespace
{
// Wine exposes this export from ntdll. Stock Wine / proton docs and JUCE's own
// juce_isRunningInWine() use the same check. Under Wine, accelerated peers
// (Direct2D in JUCE 8+, and some host-composited paths) often leave plugin
// editors painted but non-interactive — force the software/GDI engine instead.
bool runningUnderWine() noexcept
{
#if JUCE_WINDOWS
    static const bool wine = []() noexcept
    {
        if (HMODULE ntdll = ::GetModuleHandleW (L"ntdll.dll"))
            if (::GetProcAddress (ntdll, "wine_get_version") != nullptr)
                return true;
        return false;
    }();
    return wine;
#else
    return false;
#endif
}
} // namespace

BBD60Editor::BBD60Editor (BBD60Processor& p)
    : AudioProcessorEditor (&p), proc (p),
      noiseF (*p.apvts.getParameter ("noise")),
      mixF   (*p.apvts.getParameter ("mix")),
      levelF (*p.apvts.getParameter ("out")),
      speedF (*p.apvts.getParameter ("speed")),
      tbI    ("I",    juce::Colour (0xffe9dfc4)),
      tbII   ("II",   juce::Colour (0xffe8c84a)),
      tbBoth ("I+II", juce::Colour (0xffe58a1f)),
      tbMono ("MONO", juce::Colour (0xffb4b4b4)),
      typeAtt (*p.apvts.getParameter ("type"), [this] (float v) { updateType ((int) std::lround (v)); }, nullptr),
      onAtt   (*p.apvts.getParameter ("on"),   [this] (float v) { power.setOn (v > 0.5f); }, nullptr),
      monoAtt (*p.apvts.getParameter ("mono"), [this] (float v) {
          monoOn = v > 0.5f;
          tbMono.setSelected (monoOn);
          panel.setMonoOn (monoOn);
      }, nullptr),
      levelAtt (*p.apvts.getParameter ("level"), [this] (float v) { applyLevel (v > 0.5f); }, nullptr),
      speedOnAtt (*p.apvts.getParameter ("speedOn"),
                  [this] (float v)
                  {
                      const bool on = v > 0.5f;
                      speedToggle.setOn (on);
                      speedF.setEnabled (on);
                      panel.setSpeedLedOn (on);
                  }, nullptr)
{
    setOpaque (true);
    setWantsKeyboardFocus (false);
    addAndMakeVisible (panel);
    // setBufferedToImage helps on native Windows. Under Wine the extra bitmap
    // path is a common contributor to frozen / non-hit-testable editors.
    if (! runningUnderWine())
        panel.setBufferedToImage (true);
    addAndMakeVisible (noiseF);  addAndMakeVisible (mixF);   addAndMakeVisible (levelF);
    addAndMakeVisible (speedF);  addAndMakeVisible (speedToggle);
    addAndMakeVisible (tbI);     addAndMakeVisible (tbII);   addAndMakeVisible (tbBoth);
    addAndMakeVisible (tbMono);
    addAndMakeVisible (power);   addAndMakeVisible (menuBtn);
    addAndMakeVisible (levelBtn); addAndMakeVisible (levelLed);

    tbI.onClick    = [this] { typeAtt.setValueAsCompleteGesture (0.0f); };
    tbII.onClick   = [this] { typeAtt.setValueAsCompleteGesture (1.0f); };
    tbBoth.onClick = [this] { typeAtt.setValueAsCompleteGesture (2.0f); };
    tbMono.onClick = [this] { monoAtt.setValueAsCompleteGesture (monoOn ? 0.0f : 1.0f); };
    power.onChange = [this] (bool b) { onAtt.setValueAsCompleteGesture (b ? 1.0f : 0.0f); };
    menuBtn.onClick = [this] { showScaleMenu(); };
    levelBtn.onClick = [this] { levelAtt.setValueAsCompleteGesture (levelOn ? 0.0f : 1.0f); };
    speedToggle.onChange = [this] (bool b) { speedOnAtt.setValueAsCompleteGesture (b ? 1.0f : 0.0f); };

    typeAtt.sendInitialUpdate();
    onAtt.sendInitialUpdate();
    monoAtt.sendInitialUpdate();
    levelAtt.sendInitialUpdate();
    speedOnAtt.sendInitialUpdate();

    setResizable (false, false);
    const float s = (float) getScalePercent() * 0.01f;
    applyScaledSize (s);
    applyTheme (getThemeId());
}

void BBD60Editor::applyScaledSize (float s)
{
    const float h = levelOn ? gemui::kH : gemui::kHCompact;
    setSize (juce::roundToInt (gemui::kW * s), juce::roundToInt (h * s));
}

void BBD60Editor::applyWineFriendlyRendering()
{
#if JUCE_WINDOWS
    auto* peer = getPeer();
    if (peer == nullptr)
        return;

    // JUCE docs: getPeer() is null until the component is on a platform window —
    // call from parentHierarchyChanged / visibilityChanged, not the constructor.
    //
    // Engine 0 = Software / GDI (WM_PAINT path). Accelerated engines (Direct2D in
    // newer JUCE, OpenGL) are a well-documented source of frozen / non-interactive
    // plugin editors under Wine and in some hosts (FL Studio). Always pin to GDI
    // on Windows for this UI; re-assert if the host recreates the peer.
    const auto engines = peer->getAvailableRenderingEngines();
    if (! engines.isEmpty() && peer->getCurrentRenderingEngine() != 0)
        peer->setCurrentRenderingEngine (0);

    if (! wineRenderApplied)
    {
        wineRenderApplied = true;
        // Nudge a full repaint once the software peer is active (Wine often shows
        // a static first frame until the next WM_PAINT).
        repaint();
    }
#else
    juce::ignoreUnused (wineRenderApplied);
#endif
}

void BBD60Editor::visibilityChanged()
{
    if (isShowing())
        applyWineFriendlyRendering();
}

void BBD60Editor::parentHierarchyChanged()
{
    // VST3 hosts (incl. FL under Wine) re-parent the editor HWND here — peer may
    // be new each time the window is opened.
    wineRenderApplied = false; // allow re-apply if peer was recreated
    if (getPeer() != nullptr)
        applyWineFriendlyRendering();
}

void BBD60Editor::applyLevel (bool on)
{
    levelOn = on;
    levelBtn.setOn (on);
    levelLed.setOn (on);
    panel.setShowBottom (on);
    panel.setLevelLedOn (on);
    noiseF.setVisible (on);  mixF.setVisible (on);  levelF.setVisible (on);
    if (getWidth() > 0) applyScaledSize ((float) getWidth() / gemui::kW);
}

void BBD60Editor::resized()
{
    const float s = (float) getWidth() / gemui::kW;
    auto place = [s] (juce::Component& c, float x, float y, float w, float h)
    {
        c.setBounds (juce::roundToInt (x * s), juce::roundToInt (y * s),
                     juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    // Panel must match editor height — using full kH while LEVEL is off stretches the compact art
    panel.setBounds (0, 0, getWidth(), getHeight());

    const bool threed = (getThemeId() == 1);

    if (threed)
    {
        // ---- 3D Theme: hit-targets aligned to faceplate art (480×560 base) ----
        // TYPE caps measured from panel_1x (centers ~226 / 288 / 347 / 407, y≈205–230)
        place (tbI,    206.0f, 200.0f, 40.0f, 32.0f);
        place (tbII,   268.0f, 200.0f, 40.0f, 32.0f);
        place (tbBoth, 327.0f, 200.0f, 40.0f, 32.0f);
        place (tbMono, 387.0f, 200.0f, 40.0f, 32.0f);

        // SPEED track + enable LED (LED glow center ≈ 424, 262)
        place (speedF,      248.0f, 246.0f, 155.0f, 28.0f);
        place (speedToggle, 413.0f, 251.0f, 22.0f, 22.0f);

        // Power keyhole, MENU pad, LEVEL pad + LED (LED ≈ 70, 271)
        place (power,   405.0f, 52.0f, 48.0f, 72.0f);
        place (menuBtn,  78.0f, 208.0f, 50.0f, 48.0f);
        place (levelBtn, 72.0f, 256.0f, 56.0f, 28.0f);
        place (levelLed, 63.0f, 264.0f, 14.0f, 14.0f);

        // Faders on printed scales
        place (noiseF,  80.0f, 378.0f, 60.0f, 145.0f);
        place (mixF,   240.0f, 378.0f, 60.0f, 145.0f);
        place (levelF, 345.0f, 378.0f, 60.0f, 145.0f);
    }
    else
    {
        // ---- Legacy Theme: vector JUNO-style interface (labels/LEDs/chrome drawn) ----
        // TYPE: full TypeButton (label + LED + cap), matches drawn panel chrome
        const float bw = 52.0f, bh = bw * 60.0f / 64.0f;
        place (tbI,    202.0f, 188.0f, bw, bh);
        place (tbII,   262.0f, 188.0f, bw, bh);
        place (tbBoth, 322.0f, 188.0f, bw, bh);
        place (tbMono, 382.0f, 188.0f, bw, bh);

        place (speedF,      246.0f, 250.0f, 160.0f, 28.0f);
        place (speedToggle, 414.0f, 253.0f, 22.0f, 22.0f);

        place (power,   404.0f, 66.0f, 36.0f, 56.0f);
        place (menuBtn,  87.0f, 208.0f, 46.0f, 46.0f);
        place (levelBtn, 87.0f, 260.0f, 46.0f, 24.0f);
        place (levelLed, 62.0f, 265.0f, 14.0f, 14.0f);

        place (noiseF,  80.0f, 372.0f, 60.0f, 150.0f);
        place (mixF,   239.0f, 372.0f, 60.0f, 150.0f);
        place (levelF, 342.0f, 372.0f, 60.0f, 150.0f);
    }
}

void BBD60Editor::updateType (int t)
{
    tbI.setSelected (t == 0);
    tbII.setSelected (t == 1);
    tbBoth.setSelected (t == 2);
    panel.setTypeIndex (t);
}

namespace { constexpr int kScales[] = { 100, 200, 300, 400 }; }

int BBD60Editor::getScalePercent() const
{
    const int v = (int) proc.apvts.state.getProperty ("uiScalePct", 100);   // default 100%
    for (int s : kScales) if (s == v) return v;
    return 100; // unknown / removed 50% → 100%
}

void BBD60Editor::setScale (int pct)
{
    proc.apvts.state.setProperty ("uiScalePct", pct, nullptr);
    applyScaledSize ((float) pct * 0.01f);
    panel.setScalePercent (pct);
}

int BBD60Editor::getThemeId() const
{
    const int v = (int) proc.apvts.state.getProperty ("uiTheme", 0);
    return (v == 1) ? 1 : 0;
}

void BBD60Editor::applyTheme (int id)
{
    proc.apvts.state.setProperty ("uiTheme", id, nullptr);
    panel.setTheme (id == 1 ? gemui::UiTheme::theme3d : gemui::UiTheme::legacy);
    panel.setScalePercent (getScalePercent());

    // 3D: faceplate art supplies chrome — controls stay as invisible hit-targets
    // (and sliders/lights stay drawn until skinned assets arrive).
    const bool art = (id == 1);
    tbI.setArtMode (art);
    tbII.setArtMode (art);
    tbBoth.setArtMode (art);
    tbMono.setArtMode (art);
    power.setArtMode (art);
    menuBtn.setArtMode (art);
    levelBtn.setArtMode (art);
    levelLed.setArtMode (art);
    speedToggle.setArtMode (art);
    noiseF.setArtMode (art);
    mixF.setArtMode (art);
    levelF.setArtMode (art);
    speedF.setArtMode (art);

    tbI.setVisible (true);
    tbII.setVisible (true);
    tbBoth.setVisible (true);
    tbMono.setVisible (true);

    resized(); // re-layout for theme-specific offsets
}

void BBD60Editor::showScaleMenu()
{
    // run after the mouse event has finished so the click is fully handled first
    juce::Component::SafePointer<BBD60Editor> safe (this);
    juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->runScaleMenu(); });
}

void BBD60Editor::runScaleMenu()
{
    const int curScale = getScalePercent();
    const int curTheme = getThemeId();
    // Menu IDs: 1 = Legacy theme, 2 = 3D theme; 100/200/300/400 = scale
    constexpr int kThemeLegacy = 1, kTheme3d = 2;

#if JUCE_WINDOWS
    // Real Win32 drop-down menu (not a JUCE-drawn popup)
    if (auto* peer = getPeer())
    {
        if (auto hwnd = (HWND) peer->getNativeHandle())
        {
            if (HMENU menu = CreatePopupMenu())
            {
                AppendMenuW (menu, MF_STRING | (curTheme == 0 ? MF_CHECKED : 0),
                             (UINT_PTR) kThemeLegacy, L"Legacy Theme - by MrGemStar");
                AppendMenuW (menu, MF_STRING | (curTheme == 1 ? MF_CHECKED : 0),
                             (UINT_PTR) kTheme3d, L"3D Theme - by 1987RickJoy");
                AppendMenuW (menu, MF_SEPARATOR, 0, nullptr);

                static const wchar_t* names[] = { L"Scale to 100%", L"Scale to 200%",
                                                  L"Scale to 300%", L"Scale to 400%" };
                for (int i = 0; i < 4; ++i)
                    AppendMenuW (menu, MF_STRING | (kScales[i] == curScale ? MF_CHECKED : 0),
                                 (UINT_PTR) kScales[i], names[i]);

                POINT pt {};
                GetCursorPos (&pt);
                const int cmd = (int) TrackPopupMenu (menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
                                                      pt.x, pt.y, 0, hwnd, nullptr);
                DestroyMenu (menu);
                if (cmd == kThemeLegacy)      applyTheme (0);
                else if (cmd == kTheme3d)     applyTheme (1);
                else if (cmd > 0)             setScale (cmd);
                return;
            }
        }
    }
#endif

    // Fallback (Linux / macOS / if no native window)
    juce::PopupMenu m;
    m.addItem (kThemeLegacy, "Legacy Theme - by MrGemStar", true, curTheme == 0);
    m.addItem (kTheme3d,     "3D Theme - by 1987RickJoy",   true, curTheme == 1);
    m.addSeparator();
    for (int s : kScales)
        m.addItem (s, "Scale to " + juce::String (s) + "%", true, s == curScale);
    juce::Component::SafePointer<BBD60Editor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options(), [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        if (r == 1) safe->applyTheme (0);
        else if (r == 2) safe->applyTheme (1);
        else safe->setScale (r);
    });
}
