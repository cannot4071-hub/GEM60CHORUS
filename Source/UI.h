#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <BinaryData.h>

// Original GEM 60 CHORUS panel, drawn at a fixed base size (kW x kH) and scaled.
namespace gemui
{
inline constexpr float kW = 480.0f, kH = 560.0f;
inline constexpr float kHCompact = 330.0f;   // height when LEVEL is off (NOISE/OUTPUT hidden)

class ScaledComponent : public juce::Component
{
public:
    ScaledComponent (float bw, float bh) : baseW (bw), baseH (bh) {}

    void paint (juce::Graphics& g) override
    {
        g.addTransform (juce::AffineTransform::scale ((float) getWidth() / baseW));
        draw (g);
    }

protected:
    virtual void draw (juce::Graphics&) = 0;
    float k() const { return (float) getWidth() / baseW; }
    float baseW, baseH;
};

// ---------------------------------------------------------------- static panel
enum class UiTheme { legacy = 0, theme3d = 1 };

class Panel : public ScaledComponent
{
public:
    Panel() : ScaledComponent (kW, kH) { setOpaque (true); setInterceptsMouseClicks (false, false); }
    void setShowBottom (bool b) { if (b != showBottom) { showBottom = b; repaint(); } }
    void setTheme (UiTheme t)
    {
        if (t == theme) return;
        theme = t;
        if (theme == UiTheme::theme3d)
            ensureThemeImagesLoaded();
        repaint();
    }
    void setScalePercent (int pct)
    {
        if (pct == scalePct) return;
        scalePct = pct;
        if (theme == UiTheme::theme3d)
            repaint();
    }
    UiTheme getTheme() const { return theme; }
    void setTypeIndex (int t) { if (typeIndex != t) { typeIndex = t; if (theme == UiTheme::theme3d) repaint(); } }
    void setLevelLedOn (bool on) { if (levelLedOn != on) { levelLedOn = on; if (theme == UiTheme::theme3d) repaint(); } }
    void setSpeedLedOn (bool on) { if (speedLedOn != on) { speedLedOn = on; if (theme == UiTheme::theme3d) repaint(); } }
    void setMonoOn (bool on) { if (monoOn != on) { monoOn = on; if (theme == UiTheme::theme3d) repaint(); } }
    bool showBottom = false;

    void paint (juce::Graphics& g) override
    {
        if (theme == UiTheme::theme3d)
        {
            ensureThemeImagesLoaded();
            const bool compact = ! showBottom;
            const juce::Image& img = imageForScale (scalePct, compact);
            if (img.isValid())
            {
                // Panel art matches window aspect (full or compact) — no stretch.
                g.drawImage (img, getLocalBounds().toFloat());

                // LED overlays are full-panel canvases; crop top when compact.
                auto blitLed = [&] (const juce::Image& led)
                {
                    if (! led.isValid()) return;
                    const int srcH = compact
                        ? juce::roundToInt ((float) led.getHeight() * (kHCompact / kH))
                        : led.getHeight();
                    g.drawImage (led,
                                 0, 0, getWidth(), getHeight(),
                                 0, 0, led.getWidth(), srcH);
                };

                if (typeIndex == 0)      blitLed (ledPick (ledTypeI));
                else if (typeIndex == 1) blitLed (ledPick (ledTypeII));
                else                     blitLed (ledPick (ledTypeBoth));
                if (monoOn)              blitLed (ledPick (ledTypeMono));
                if (levelLedOn)          blitLed (ledPick (ledLevel));
                if (speedLedOn)          blitLed (ledPick (ledSpeed));
                return;
            }
        }
        ScaledComponent::paint (g);
    }

protected:
    struct LedSet { juce::Image s1, s2, s3, s4; };

    void ensureThemeImagesLoaded()
    {
        if (img1x.isValid()) return;
        auto load = [] (const char* data, int size) {
            return juce::ImageCache::getFromMemory (data, size);
        };
        img1x = load (BinaryData::panel_1x_png, BinaryData::panel_1x_pngSize);
        img2x = load (BinaryData::panel_2x_png, BinaryData::panel_2x_pngSize);
        img3x = load (BinaryData::panel_3x_png, BinaryData::panel_3x_pngSize);
        img4x = load (BinaryData::panel_4x_png, BinaryData::panel_4x_pngSize);
        imgC1x = load (BinaryData::panel_compact_1x_png, BinaryData::panel_compact_1x_pngSize);
        imgC2x = load (BinaryData::panel_compact_2x_png, BinaryData::panel_compact_2x_pngSize);
        imgC3x = load (BinaryData::panel_compact_3x_png, BinaryData::panel_compact_3x_pngSize);
        imgC4x = load (BinaryData::panel_compact_4x_png, BinaryData::panel_compact_4x_pngSize);

        auto loadLed = [&] (LedSet& L, const char* d1, int n1, const char* d2, int n2,
                            const char* d3, int n3, const char* d4, int n4)
        {
            L.s1 = load (d1, n1); L.s2 = load (d2, n2);
            L.s3 = load (d3, n3); L.s4 = load (d4, n4);
        };
        loadLed (ledTypeI,    BinaryData::led_type_i_1x_png, BinaryData::led_type_i_1x_pngSize,
                              BinaryData::led_type_i_2x_png, BinaryData::led_type_i_2x_pngSize,
                              BinaryData::led_type_i_3x_png, BinaryData::led_type_i_3x_pngSize,
                              BinaryData::led_type_i_4x_png, BinaryData::led_type_i_4x_pngSize);
        loadLed (ledTypeII,   BinaryData::led_type_ii_1x_png, BinaryData::led_type_ii_1x_pngSize,
                              BinaryData::led_type_ii_2x_png, BinaryData::led_type_ii_2x_pngSize,
                              BinaryData::led_type_ii_3x_png, BinaryData::led_type_ii_3x_pngSize,
                              BinaryData::led_type_ii_4x_png, BinaryData::led_type_ii_4x_pngSize);
        loadLed (ledTypeBoth, BinaryData::led_type_both_1x_png, BinaryData::led_type_both_1x_pngSize,
                              BinaryData::led_type_both_2x_png, BinaryData::led_type_both_2x_pngSize,
                              BinaryData::led_type_both_3x_png, BinaryData::led_type_both_3x_pngSize,
                              BinaryData::led_type_both_4x_png, BinaryData::led_type_both_4x_pngSize);
        loadLed (ledTypeMono, BinaryData::led_type_mono_1x_png, BinaryData::led_type_mono_1x_pngSize,
                              BinaryData::led_type_mono_2x_png, BinaryData::led_type_mono_2x_pngSize,
                              BinaryData::led_type_mono_3x_png, BinaryData::led_type_mono_3x_pngSize,
                              BinaryData::led_type_mono_4x_png, BinaryData::led_type_mono_4x_pngSize);
        loadLed (ledLevel,    BinaryData::led_level_1x_png, BinaryData::led_level_1x_pngSize,
                              BinaryData::led_level_2x_png, BinaryData::led_level_2x_pngSize,
                              BinaryData::led_level_3x_png, BinaryData::led_level_3x_pngSize,
                              BinaryData::led_level_4x_png, BinaryData::led_level_4x_pngSize);
        loadLed (ledSpeed,    BinaryData::led_speed_1x_png, BinaryData::led_speed_1x_pngSize,
                              BinaryData::led_speed_2x_png, BinaryData::led_speed_2x_pngSize,
                              BinaryData::led_speed_3x_png, BinaryData::led_speed_3x_pngSize,
                              BinaryData::led_speed_4x_png, BinaryData::led_speed_4x_pngSize);
    }

    const juce::Image& imageForScale (int pct, bool compact) const
    {
        if (compact)
        {
            if (pct >= 400 && imgC4x.isValid()) return imgC4x;
            if (pct >= 300 && imgC3x.isValid()) return imgC3x;
            if (pct >= 200 && imgC2x.isValid()) return imgC2x;
            return imgC1x;
        }
        if (pct >= 400 && img4x.isValid()) return img4x;
        if (pct >= 300 && img3x.isValid()) return img3x;
        if (pct >= 200 && img2x.isValid()) return img2x;
        return img1x;
    }

    const juce::Image& ledPick (const LedSet& L) const
    {
        if (scalePct >= 400 && L.s4.isValid()) return L.s4;
        if (scalePct >= 300 && L.s3.isValid()) return L.s3;
        if (scalePct >= 200 && L.s2.isValid()) return L.s2;
        return L.s1;
    }

    void header (juce::Graphics& g, float x, float y, float w, const juce::String& t,
                 juce::Colour bg, juce::Colour fg)
    {
        g.setColour (bg);   g.fillRect (x, y, w, 26.0f);
        g.setColour (fg);   g.setFont (juce::Font (18.0f, juce::Font::bold));
        g.drawText (t, (int) x, (int) y, (int) w, 26, juce::Justification::centred);
    }
    void label (juce::Graphics& g, const juce::String& t, float x, float y, float w,
                juce::Justification j = juce::Justification::centred, float size = 13.0f)
    {
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (size, juce::Font::bold));
        g.drawText (t, (int) x, (int) y, (int) w, 16, j);
    }

    void draw (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff141414));

        for (float x : { 0.0f, kW - 24.0f })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff45200f), x, 0.0f,
                                                     juce::Colour (0xff7d4128), x + 24.0f, 0.0f, false));
            g.fillRect (x, 0.0f, 24.0f, kH);
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            for (int i = 0; i < 6; ++i)
                g.drawLine (x + 3.0f + (float) i * 3.6f, 0.0f, x + 3.0f + (float) i * 3.6f, kH, 1.0f);
        }
        g.setColour (juce::Colour (0xff202020));
        g.fillRect (24.0f, 0.0f, kW - 48.0f, kH);

        g.setColour (juce::Colour (0xff070707));
        for (int i = 0; i < 38; ++i)
            g.fillRoundedRectangle (40.0f + (float) i * 10.5f, 14.0f, 5.0f, 34.0f, 2.0f);

        g.setFont (juce::Font (38.0f, juce::Font::bold));
        g.setColour (juce::Colours::black);
        g.drawText ("GEM 60", 42, 62, 300, 40, juce::Justification::left);
        g.setColour (juce::Colour (0xffeeeeee));
        g.drawText ("GEM 60", 40, 60, 300, 40, juce::Justification::left);
        g.setFont (juce::Font (34.0f, juce::Font::bold));
        g.setColour (juce::Colours::black);
        g.drawText ("CHORUS", 42, 94, 300, 36, juce::Justification::left);
        g.setColour (juce::Colour (0xffeeeeee));
        g.drawText ("CHORUS", 40, 92, 300, 36, juce::Justification::left);

        label (g, "ON",  396.0f, 50.0f, 52.0f);
        label (g, "OFF", 396.0f, 124.0f, 52.0f);

        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillRect (187.0f, 150.0f, 2.0f, 388.0f);

        const juce::Colour red (0xffc8554b), blue (0xff3f5a9a), cream (0xffe6dcc3), dark (0xff202020);

        header (g, 40.0f, 150.0f, 140.0f, "SYSTEM", red, juce::Colours::white);
        header (g, 196.0f, 150.0f, 244.0f, "TYPE",   blue, juce::Colours::white);
        label  (g, "MENU", 40.0f, 188.0f, 140.0f);
        g.setColour (red);  g.fillRect (40.0f, 292.0f, 140.0f, 9.0f);
        g.setColour (blue); g.fillRect (196.0f, 292.0f, 244.0f, 9.0f);

        label (g, "SPEED", 196.0f, 254.0f, 48.0f, juce::Justification::centred, 11.0f);
        label (g, "0.5x",  246.0f, 272.0f, 36.0f, juce::Justification::centred, 10.0f);
        label (g, "2x",    370.0f, 272.0f, 30.0f, juce::Justification::centred, 10.0f);

        if (! showBottom) return;
        header (g, 40.0f, 316.0f, 140.0f, "NOISE",  cream, dark);
        header (g, 196.0f, 316.0f, 244.0f, "OUTPUT", blue, juce::Colours::white);
        label  (g, "LEVEL", 40.0f, 350.0f, 140.0f);
        label  (g, "MIX",   209.0f, 350.0f, 120.0f);
        label  (g, "LEVEL", 312.0f, 350.0f, 120.0f);
        label  (g, "WET", 196.0f, 376.0f, 42.0f, juce::Justification::right, 12.0f);
        label  (g, "DRY", 196.0f, 508.0f, 42.0f, juce::Justification::right, 12.0f);
        label  (g, "MAX", 404.0f, 376.0f, 40.0f, juce::Justification::left, 12.0f);
        label  (g, "MIN", 404.0f, 508.0f, 40.0f, juce::Justification::left, 12.0f);
        g.setColour (cream); g.fillRect (40.0f, 530.0f, 140.0f, 8.0f);
        g.setColour (blue);  g.fillRect (196.0f, 530.0f, 244.0f, 8.0f);
    }

    UiTheme theme = UiTheme::legacy;
    int scalePct = 100;
    int typeIndex = 0;
    bool levelLedOn = false;
    bool speedLedOn = true;
    bool monoOn = false;
    juce::Image img1x, img2x, img3x, img4x;
    juce::Image imgC1x, imgC2x, imgC3x, imgC4x;
    LedSet ledTypeI, ledTypeII, ledTypeBoth, ledTypeMono, ledLevel, ledSpeed;
};

// ---------------------------------------------------------------- vertical fader
class Fader : public ScaledComponent
{
public:
    explicit Fader (juce::RangedAudioParameter& p)
        : ScaledComponent (60.0f, 150.0f), param (p),
          att (p, [this] (float v) { value = v; repaint(); }, nullptr)
    {
        att.sendInitialUpdate();
    }

    // 3D faceplate already has track + scale marks — only draw the movable thumb
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }

    void mouseDown (const juce::MouseEvent& e) override { att.beginGesture(); setFromY (e.position.y / k()); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromY (e.position.y / k()); }
    void mouseUp   (const juce::MouseEvent&) override   { att.endGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        // reset to the parameter's own default (LEVEL: kOutputDefaultDb, MIX: 50, NOISE: 0)
        att.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (w.deltaY == 0.0f) return;
        const float n = juce::jlimit (0.0f, 1.0f, param.convertTo0to1 (value) + w.deltaY * 0.1f);
        att.setValueAsCompleteGesture (param.convertFrom0to1 (n));
    }

protected:
    void setFromY (float y)
    {
        const float n = juce::jlimit (0.0f, 1.0f, 1.0f - (y - 14.0f) / 122.0f);
        att.setValueAsPartOfGesture (param.convertFrom0to1 (n));
    }

    void draw (juce::Graphics& g) override
    {
        const float n = param.convertTo0to1 (value);

        if (! artMode)
        {
            g.setColour (juce::Colour (0xff050505));
            g.fillRoundedRectangle (27.0f, 8.0f, 6.0f, 134.0f, 3.0f);
            g.setColour (juce::Colour (0xff3c3c3c));
            g.drawRoundedRectangle (27.0f, 8.0f, 6.0f, 134.0f, 3.0f, 0.8f);

            for (int i = 0; i <= 10; ++i)
            {
                const float y = 14.0f + (float) i * 12.2f;
                const bool major = (i % 5 == 0);
                g.setColour (juce::Colours::white.withAlpha (major ? 0.95f : 0.6f));
                g.drawLine (major ? 4.0f : 9.0f, y, 20.0f, y, 1.0f);
                g.drawLine (40.0f, y, major ? 56.0f : 51.0f, y, 1.0f);
            }
        }

        // Thumb (always) — 36 x 16
        const float ty = 14.0f + (1.0f - n) * 122.0f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffdcdcdc), 0.0f, ty - 8.0f,
                                                 juce::Colour (0xff767676), 0.0f, ty + 8.0f, false));
        g.fillRoundedRectangle (12.0f, ty - 8.0f, 36.0f, 16.0f, 2.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (12.0f, ty - 8.0f, 36.0f, 16.0f, 2.0f, 1.0f);
        g.fillRect (14.0f, ty - 1.0f, 32.0f, 2.0f);
    }

private:
    juce::RangedAudioParameter& param;
    float value = 0.0f;
    juce::ParameterAttachment att;
    bool artMode = false;
};

// ---------------------------------------------------------------- horizontal speed bar (0.5 .. 2.0)
class SpeedFader : public ScaledComponent
{
public:
    explicit SpeedFader (juce::RangedAudioParameter& p)
        : ScaledComponent (160.0f, 28.0f), param (p),
          att (p, [this] (float v) { value = v; repaint(); }, nullptr)
    {
        att.sendInitialUpdate();
    }

    void setActive (bool e)      // (not setEnabled: that would hide juce::Component::setEnabled)
    {
        if (e != enabled)
        {
            enabled = e;
            setInterceptsMouseClicks (e, e);
            repaint();
        }
    }
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! enabled) return;
        att.beginGesture();
        setFromX (e.position.x / k());
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! enabled) return;
        setFromX (e.position.x / k());
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (! enabled) return;
        att.endGesture();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (! enabled) return;
        att.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (! enabled || w.deltaY == 0.0f) return;   // deltaY == 0 (horizontal wheel) used to step DOWN
        const float step = w.deltaY > 0 ? 0.1f : -0.1f;
        const float next = juce::jlimit (0.5f, 2.0f, value + step);
        att.setValueAsCompleteGesture (next);
    }

protected:
    void setFromX (float x)
    {
        const float n = juce::jlimit (0.0f, 1.0f, (x - 8.0f) / 144.0f);
        att.setValueAsPartOfGesture (param.convertFrom0to1 (n));
    }

    void draw (juce::Graphics& g) override
    {
        const float n = param.convertTo0to1 (value);
        const float darkMul = enabled ? 1.0f : 0.5f;
        auto col = [darkMul] (juce::Colour c) { return c.withMultipliedBrightness (darkMul); };

        if (! artMode)
        {
            g.setColour (col (juce::Colour (0xff050505)));
            g.fillRoundedRectangle (6.0f, 11.0f, 148.0f, 6.0f, 3.0f);
            g.setColour (col (juce::Colour (0xff3c3c3c)));
            g.drawRoundedRectangle (6.0f, 11.0f, 148.0f, 6.0f, 3.0f, 0.8f);

            for (int i = 0; i <= 3; ++i)
            {
                const float x = 8.0f + (float) i * (144.0f / 3.0f);
                const bool major = (i == 0 || i == 3 || i == 1);
                g.setColour (col (juce::Colours::white.withAlpha (major ? 0.9f : 0.5f)));
                g.drawLine (x, 4.0f, x, 10.0f, 1.0f);
                g.drawLine (x, 18.0f, x, 24.0f, 1.0f);
            }
        }

        const float tx = 8.0f + n * 144.0f;
        g.setGradientFill (juce::ColourGradient (col (juce::Colour (0xffdcdcdc)), tx - 8.0f, 0.0f,
                                                 col (juce::Colour (0xff767676)), tx + 8.0f, 0.0f, false));
        g.fillRoundedRectangle (tx - 8.0f, 6.0f, 16.0f, 16.0f, 2.0f);
        g.setColour (col (juce::Colours::black));
        g.drawRoundedRectangle (tx - 8.0f, 6.0f, 16.0f, 16.0f, 2.0f, 1.0f);
        g.fillRect (tx - 1.0f, 8.0f, 2.0f, 12.0f);
    }

private:
    juce::RangedAudioParameter& param;
    float value = 1.0f;
    bool enabled = true;
    bool artMode = false;
    juce::ParameterAttachment att;
};

// ---------------------------------------------------------------- green LED button for speed enable (right of bar)
class SpeedToggle : public ScaledComponent
{
public:
    SpeedToggle() : ScaledComponent (22.0f, 22.0f) {}
    std::function<void (bool)> onChange;

    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    bool isOn() const { return on; }
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override { if (onChange) onChange (! on); }

protected:
    void draw (juce::Graphics& g) override
    {
        if (artMode) return;
        // green LED: bright when ON, dim dark-green when OFF (matches LEVEL LED style)
        if (on)
        {
            g.setColour (juce::Colour (0xff2bff4a).withAlpha (0.35f));
            g.fillEllipse (0.0f, 0.0f, 22.0f, 22.0f);
        }
        g.setColour (juce::Colours::black);
        g.fillEllipse (3.0f, 3.0f, 16.0f, 16.0f);
        g.setColour (on ? juce::Colour (0xff2bff4a) : juce::Colour (0xff0f3a16));
        g.fillEllipse (4.5f, 4.5f, 13.0f, 13.0f);
        if (on)
        {
            g.setColour (juce::Colour (0xffa8ffb8).withAlpha (0.55f));
            g.fillEllipse (7.0f, 6.5f, 5.0f, 4.0f); // small highlight
        }
    }

private:
    bool on = true;
    bool artMode = false;
};

// ---------------------------------------------------------------- type button + LED  (compact height for SPEED bar)
class TypeButton : public ScaledComponent
{
public:
    TypeButton (const juce::String& t, juce::Colour c) : ScaledComponent (64.0f, 60.0f), text (t), cap (c) {}
    std::function<void()> onClick;

    void setSelected (bool s) { if (s != selected) { selected = s; repaint(); } }
    // 3D faceplate already draws the caps — keep hit-testing, skip vector chrome
    void setArtMode (bool on) { if (artMode != on) { artMode = on; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }

protected:
    void draw (juce::Graphics& g) override
    {
        if (artMode) return;

        // label
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (12.0f, juce::Font::bold));
        g.drawText (text, 0, 0, 64, 12, juce::Justification::centred);

        // LED (glow + core)
        if (selected)
        {
            g.setColour (juce::Colour (0xffff3b30).withAlpha (0.35f));
            g.fillEllipse (20.0f, 12.0f, 24.0f, 24.0f);
        }
        g.setColour (selected ? juce::Colour (0xffff4a3d) : juce::Colour (0xff5a1410));
        g.fillEllipse (26.0f, 18.0f, 12.0f, 12.0f);
        g.setColour (juce::Colours::black);
        g.drawEllipse (26.0f, 18.0f, 12.0f, 12.0f, 1.0f);

        // button body — pressed state sits a few px lower
        const float bodyY = selected ? 36.0f : 33.0f;
        const float bodyH = 60.0f - bodyY - 2.0f;

        // shadow / bezel
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (2.0f, 32.0f, 60.0f, 26.0f, 3.0f);

        // coloured cap
        g.setGradientFill (juce::ColourGradient (cap.brighter (0.22f), 0.0f, bodyY,
                                                 cap.darker (selected ? 0.30f : 0.08f), 0.0f, bodyY + bodyH, false));
        g.fillRoundedRectangle (5.0f, bodyY, 54.0f, bodyH, 2.5f);

        // subtle top edge highlight
        g.setColour (cap.brighter (0.45f).withAlpha (0.55f));
        g.fillRoundedRectangle (7.0f, bodyY + 1.0f, 50.0f, 3.0f, 1.5f);
    }

private:
    juce::String text;
    juce::Colour cap;
    bool selected = false;
    bool artMode = false;
};

// ---------------------------------------------------------------- ON/OFF lever
class PowerSwitch : public ScaledComponent
{
public:
    PowerSwitch() : ScaledComponent (36.0f, 56.0f) {}
    std::function<void (bool)> onChange;

    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override { if (onChange) onChange (! on); }

protected:
    void draw (juce::Graphics& g) override
    {
        if (artMode) return;

        g.setColour (juce::Colour (0xff0a0a0a));
        g.fillRoundedRectangle (4.0f, 2.0f, 28.0f, 52.0f, 5.0f);
        g.setColour (juce::Colour (0xff6a6a6a));
        g.drawRoundedRectangle (4.0f, 2.0f, 28.0f, 52.0f, 5.0f, 1.5f);
        const float y = on ? 12.0f : 44.0f;
        g.setColour (juce::Colour (0xffbfbfbf));
        g.fillEllipse (13.0f, y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xff888888));
        g.drawEllipse (13.0f, y - 5.0f, 10.0f, 10.0f, 1.0f);
        g.setColour (juce::Colour (0xffd0d0d0));
        g.drawLine (18.0f, 28.0f, 18.0f, y, 7.0f);
        g.setColour (juce::Colour (0xffe8e8e8));
        g.fillEllipse (13.0f, y - 5.0f, 10.0f, 10.0f);
    }

private:
    bool on = true;
    bool artMode = false;
};

// ---------------------------------------------------------------- MENU button
class MenuButton : public ScaledComponent
{
public:
    MenuButton() : ScaledComponent (46.0f, 46.0f) {}
    std::function<void()> onClick;
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }

protected:
    void draw (juce::Graphics& g) override
    {
        if (artMode) return;

        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (1.0f, 1.0f, 44.0f, 44.0f, 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1e8cf), 0.0f, 4.0f,
                                                 juce::Colour (0xffc9bfa2), 0.0f, 42.0f, false));
        g.fillRoundedRectangle (4.0f, 4.0f, 38.0f, 38.0f, 3.0f);
    }
private:
    bool artMode = false;
};

// ---------------------------------------------------------------- LEVEL button + green light
class LevelButton : public ScaledComponent
{
public:
    LevelButton() : ScaledComponent (46.0f, 24.0f) {}
    std::function<void()> onClick;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void setOn (bool b) { on = b; }
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }
protected:
    void draw (juce::Graphics& g) override
    {
        if (artMode) return;

        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (1.0f, 1.0f, 44.0f, 22.0f, 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1e8cf), 0.0f, 3.0f,
                                                 juce::Colour (0xffc9bfa2), 0.0f, 21.0f, false));
        g.fillRoundedRectangle (3.0f, 3.0f, 40.0f, 18.0f, 3.0f);
        g.setColour (juce::Colours::black);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("LEVEL", 3, 3, 40, 18, juce::Justification::centred);
    }
    bool on = false;
    bool artMode = false;
};

class GreenLight : public ScaledComponent
{
public:
    GreenLight() : ScaledComponent (14.0f, 14.0f) { setInterceptsMouseClicks (false, false); }
    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    void setArtMode (bool a) { if (artMode != a) { artMode = a; repaint(); } }
protected:
    void draw (juce::Graphics& g) override
    {
        if (artMode) return;
        if (on) { g.setColour (juce::Colour (0xff2bff4a).withAlpha (0.30f)); g.fillEllipse (0.0f, 0.0f, 14.0f, 14.0f); }
        g.setColour (juce::Colours::black);                 g.fillEllipse (2.0f, 2.0f, 10.0f, 10.0f);
        g.setColour (on ? juce::Colour (0xff2bff4a) : juce::Colour (0xff0f3a16));
        g.fillEllipse (3.0f, 3.0f, 8.0f, 8.0f);
    }
    bool on = false;
    bool artMode = false;
};
} // namespace gemui
