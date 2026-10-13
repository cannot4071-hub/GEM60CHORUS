#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

// Original GEM 60 CHORUS panel, drawn at a fixed base size (kW x kH) and scaled.
namespace gemui
{
inline constexpr float kW = 480.0f, kH = 560.0f;
inline constexpr float kHCompact = 330.0f;   // height when LEVEL is off (NOISE/OUTPUT hidden)

class ScaledComponent : public juce::Component
{
public:
    ScaledComponent (float bw, float bh) : baseW (bw), baseH (bh) {}

    void paint (juce::Graphics& g) final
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
class Panel : public ScaledComponent
{
public:
    Panel() : ScaledComponent (kW, kH) { setOpaque (true); setInterceptsMouseClicks (false, false); }
    void setShowBottom (bool b) { if (b != showBottom) { showBottom = b; repaint(); } }
    bool showBottom = false;

protected:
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

        for (float x : { 0.0f, kW - 24.0f })                         // wood-style side cheeks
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

        g.setColour (juce::Colour (0xff070707));                      // vent slots
        for (int i = 0; i < 38; ++i)
            g.fillRoundedRectangle (40.0f + (float) i * 10.5f, 14.0f, 5.0f, 34.0f, 2.0f);

        g.setFont (juce::Font (38.0f, juce::Font::bold));             // title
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

        g.setColour (juce::Colours::white.withAlpha (0.85f));         // column divider
        g.fillRect (187.0f, 150.0f, 2.0f, 388.0f);

        const juce::Colour red (0xffc8554b), blue (0xff3f5a9a), cream (0xffe6dcc3), dark (0xff202020);

        header (g, 40.0f, 150.0f, 140.0f, "SYSTEM", red, juce::Colours::white);
        header (g, 196.0f, 150.0f, 244.0f, "TYPE",   blue, juce::Colours::white);
        label  (g, "MENU", 40.0f, 188.0f, 140.0f);
        g.setColour (red);  g.fillRect (40.0f, 292.0f, 140.0f, 9.0f);
        g.setColour (blue); g.fillRect (196.0f, 292.0f, 244.0f, 9.0f);

        // SPEED label under TYPE buttons (always visible)
        label (g, "SPEED", 196.0f, 250.0f, 120.0f, juce::Justification::centred, 11.0f);
        label (g, "0.5x",  196.0f, 268.0f, 40.0f, juce::Justification::centred, 10.0f);
        label (g, "2x",    300.0f, 268.0f, 40.0f, juce::Justification::centred, 10.0f);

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

    void mouseDown (const juce::MouseEvent& e) override { att.beginGesture(); setFromY (e.position.y / k()); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromY (e.position.y / k()); }
    void mouseUp   (const juce::MouseEvent&) override   { att.endGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        att.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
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

        // Thumb: same size for MIX and LEVEL (36 x 16)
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
};

// ---------------------------------------------------------------- compact vertical speed fader (0.5 .. 2.0)
class SpeedFader : public ScaledComponent
{
public:
    explicit SpeedFader (juce::RangedAudioParameter& p)
        : ScaledComponent (48.0f, 70.0f), param (p),
          att (p, [this] (float v) { value = v; repaint(); }, nullptr)
    {
        att.sendInitialUpdate();
    }

    void setEnabled (bool e)
    {
        if (e != enabled)
        {
            enabled = e;
            setInterceptsMouseClicks (e, e);
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! enabled) return;
        att.beginGesture();
        setFromY (e.position.y / k());
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! enabled) return;
        setFromY (e.position.y / k());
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
        if (! enabled) return;
        // step by 0.1 via the parameter's quantised range
        const float step = w.deltaY > 0 ? 0.1f : -0.1f;
        const float cur = value;
        const float next = juce::jlimit (0.5f, 2.0f, cur + step);
        att.setValueAsCompleteGesture (next);
    }

protected:
    void setFromY (float y)
    {
        // track from y=6 to y=64 (58 px travel)
        const float n = juce::jlimit (0.0f, 1.0f, 1.0f - (y - 6.0f) / 58.0f);
        att.setValueAsPartOfGesture (param.convertFrom0to1 (n));
    }

    void draw (juce::Graphics& g) override
    {
        const float n = param.convertTo0to1 (value);
        const float darkMul = enabled ? 1.0f : 0.5f;

        auto col = [darkMul] (juce::Colour c) { return c.withMultipliedBrightness (darkMul); };

        g.setColour (col (juce::Colour (0xff050505)));
        g.fillRoundedRectangle (21.0f, 4.0f, 6.0f, 62.0f, 2.5f);
        g.setColour (col (juce::Colour (0xff3c3c3c)));
        g.drawRoundedRectangle (21.0f, 4.0f, 6.0f, 62.0f, 2.5f, 0.8f);

        // 0.5, 1.0, 1.5, 2.0 tick marks
        for (int i = 0; i <= 3; ++i)
        {
            const float y = 6.0f + (float) i * (58.0f / 3.0f);
            g.setColour (col (juce::Colours::white.withAlpha (i == 1 || i == 3 ? 0.95f : 0.55f)));
            g.drawLine (6.0f, y, 16.0f, y, 1.0f);
            g.drawLine (32.0f, y, 42.0f, y, 1.0f);
        }

        const float ty = 6.0f + (1.0f - n) * 58.0f;
        g.setGradientFill (juce::ColourGradient (col (juce::Colour (0xffdcdcdc)), 0.0f, ty - 6.0f,
                                                 col (juce::Colour (0xff767676)), 0.0f, ty + 6.0f, false));
        g.fillRoundedRectangle (10.0f, ty - 6.0f, 28.0f, 12.0f, 2.0f);
        g.setColour (col (juce::Colours::black));
        g.drawRoundedRectangle (10.0f, ty - 6.0f, 28.0f, 12.0f, 2.0f, 1.0f);
        g.fillRect (12.0f, ty - 1.0f, 24.0f, 2.0f);
    }

private:
    juce::RangedAudioParameter& param;
    float value = 1.0f;
    bool enabled = true;
    juce::ParameterAttachment att;
};

// ---------------------------------------------------------------- small ON/OFF toggle for speed (right of speed fader)
class SpeedToggle : public ScaledComponent
{
public:
    SpeedToggle() : ScaledComponent (28.0f, 40.0f) {}
    std::function<void (bool)> onChange;

    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    bool isOn() const { return on; }
    void mouseDown (const juce::MouseEvent&) override { if (onChange) onChange (! on); }

protected:
    void draw (juce::Graphics& g) override
    {
        // mini lever style matching the main power switch
        g.setColour (juce::Colour (0xff0a0a0a));
        g.fillRoundedRectangle (3.0f, 1.0f, 22.0f, 38.0f, 4.0f);
        g.setColour (juce::Colour (0xff6a6a6a));
        g.drawRoundedRectangle (3.0f, 1.0f, 22.0f, 38.0f, 4.0f, 1.2f);

        const float y = on ? 10.0f : 30.0f;
        g.setColour (juce::Colour (0xffbfbfbf));
        g.fillEllipse (7.0f, y - 5.0f, 14.0f, 14.0f);
        g.setColour (juce::Colour (0xff888888));
        g.drawEllipse (7.0f, y - 5.0f, 14.0f, 14.0f, 1.0f);

        // tiny ON/OFF text
        g.setFont (juce::Font (8.0f, juce::Font::bold));
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawText (on ? "ON" : "OFF", 0, on ? 26 : 2, 28, 10, juce::Justification::centred);
    }

private:
    bool on = true;
};

// ---------------------------------------------------------------- type button + LED  (reduced height to free space for SPEED)
class TypeButton : public ScaledComponent
{
public:
    TypeButton (const juce::String& t, juce::Colour c) : ScaledComponent (64.0f, 56.0f), text (t), cap (c) {}
    std::function<void()> onClick;

    void setSelected (bool s) { if (s != selected) { selected = s; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }

protected:
    void draw (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (13.0f, juce::Font::bold));
        g.drawText (text, 0, 0, 64, 12, juce::Justification::centred);

        if (selected) { g.setColour (juce::Colour (0xffff3b30).withAlpha (0.30f)); g.fillEllipse (21.0f, 11.0f, 22.0f, 22.0f); }
        g.setColour (selected ? juce::Colour (0xffff4a3d) : juce::Colour (0xff5a1410));
        g.fillEllipse (27.0f, 17.0f, 10.0f, 10.0f);
        g.setColour (juce::Colours::black);
        g.drawEllipse (27.0f, 17.0f, 10.0f, 10.0f, 1.0f);

        const float top = selected ? 34.0f : 30.0f;                // pressed buttons sit lower
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (1.0f, 28.0f, 62.0f, 28.0f, 3.0f);
        g.setGradientFill (juce::ColourGradient (cap.brighter (0.25f), 0.0f, top,
                                                 cap.darker (selected ? 0.35f : 0.1f), 0.0f, 54.0f, false));
        g.fillRoundedRectangle (4.0f, top, 56.0f, 54.0f - top, 3.0f);
    }

private:
    juce::String text;
    juce::Colour cap;
    bool selected = false;
};

// ---------------------------------------------------------------- ON/OFF lever
class PowerSwitch : public ScaledComponent
{
public:
    PowerSwitch() : ScaledComponent (36.0f, 56.0f) {}
    std::function<void (bool)> onChange;

    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override { if (onChange) onChange (! on); }

protected:
    void draw (juce::Graphics& g) override
    {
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
};

// ---------------------------------------------------------------- MENU button
class MenuButton : public ScaledComponent
{
public:
    MenuButton() : ScaledComponent (46.0f, 46.0f) {}
    std::function<void()> onClick;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }

protected:
    void draw (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (1.0f, 1.0f, 44.0f, 44.0f, 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1e8cf), 0.0f, 4.0f,
                                                 juce::Colour (0xffc9bfa2), 0.0f, 42.0f, false));
        g.fillRoundedRectangle (4.0f, 4.0f, 38.0f, 38.0f, 3.0f);
    }
};

// ---------------------------------------------------------------- LEVEL button + green light
class LevelButton : public ScaledComponent
{
public:
    LevelButton() : ScaledComponent (46.0f, 24.0f) {}
    std::function<void()> onClick;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void setOn (bool b) { on = b; }
protected:
    void draw (juce::Graphics& g) override
    {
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
};

class GreenLight : public ScaledComponent
{
public:
    GreenLight() : ScaledComponent (14.0f, 14.0f) { setInterceptsMouseClicks (false, false); }
    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
protected:
    void draw (juce::Graphics& g) override
    {
        if (on) { g.setColour (juce::Colour (0xff2bff4a).withAlpha (0.30f)); g.fillEllipse (0.0f, 0.0f, 14.0f, 14.0f); }
        g.setColour (juce::Colours::black);                 g.fillEllipse (2.0f, 2.0f, 10.0f, 10.0f);
        g.setColour (on ? juce::Colour (0xff2bff4a) : juce::Colour (0xff0f3a16));
        g.fillEllipse (3.0f, 3.0f, 8.0f, 8.0f);
    }
    bool on = false;
};
} // namespace gemui
