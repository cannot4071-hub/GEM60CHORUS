#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

/*  BBD60 chorus engine
    --------------------
    Modelled from publicly documented behaviour of the 1980s Roland
    Juno-6/60/106 chorus (not from any plugin binary):

      * Mono input -> two independent bucket-brigade delay lines (256 stage,
        MN3009 class), one per output channel.
      * Triangle LFO. Left and right delays move in OPPOSITE directions.
      * Mode I   : ~0.5 Hz,  delay ~1.5 - 5.2 ms
        Mode II  : ~0.86 Hz, delay ~1.5 - 5.2 ms
        Mode I+II: ~9.75 Hz, narrow sweep around ~3.5 ms (fast, shallow)
      * BBD clock frequency follows the delay time: fclk = N / (2 * T),
        N = 256. Anti-alias (input) and reconstruction (output) low-pass
        filters track the clock, so longer delays sound darker.
      * Companding hiss, mild saturation, dry + wet summed at equal level.

    The numbers below are approximations taken from published measurements
    and are meant to be tuned by ear / against your own hardware.        */

namespace bbd60
{
struct ModeSpec { float rateHz, minMs, maxMs; };

inline constexpr ModeSpec kModeI    { 0.513f, 1.54f, 5.15f };
inline constexpr ModeSpec kModeII   { 0.863f, 1.54f, 5.15f };
inline constexpr ModeSpec kModeBoth { 9.750f, 3.30f, 3.70f };
inline constexpr float    kBbdStages = 256.0f;

struct Params
{
    bool  modeI = false, modeII = false;
    float mix = 0.5f;       // 0.5 == hardware-like equal dry + wet
    float noise = 0.5f;     // 0..1 -> -90 .. -60 dBFS hiss
    float drive = 0.25f;    // 0..1 input saturation
    float outputDb = 0.0f;
};

// ---- helpers ---------------------------------------------------------------
class DelayLine
{
public:
    void prepare (int sizePow2) { buf.assign ((size_t) sizePow2, 0.0f); mask = sizePow2 - 1; w = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void write (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }

    // delay in samples, must be >= 3. 4-point Hermite interpolation.
    float read (float delay) const
    {
        const float p  = (float) w - delay;
        const int   i0 = (int) std::floor (p);
        const float t  = p - (float) i0;
        const float xm1 = buf[(size_t) ((i0 - 1) & mask)];
        const float x0  = buf[(size_t) ( i0      & mask)];
        const float x1  = buf[(size_t) ((i0 + 1) & mask)];
        const float x2  = buf[(size_t) ((i0 + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }
private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

// 3 cascaded one-poles (~18 dB/oct), cutoff compensated to be the -3 dB point
struct Lowpass3
{
    std::array<float, 3> z {};
    float a = 0.5f;
    void reset() { z.fill (0.0f); }
    void setCutoff (float fc, float fs)
    {
        const float fcAdj = juce::jmin (fc * 1.96f, 0.45f * fs);
        a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fcAdj / fs);
    }
    float process (float x)
    {
        for (auto& s : z) { s += a * (x - s); x = s; }
        return x;
    }
};

struct BbdVoice
{
    DelayLine line;
    Lowpass3  pre, post;
    float     delayMs = 3.0f;
    void reset() { line.reset(); pre.reset(); post.reset(); }
};

// ---- engine ----------------------------------------------------------------
class ChorusEngine
{
public:
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        for (auto& v : voices) { v.line.prepare (8192); v.reset(); }
        const auto smoothA = [this] (float sec) { return 1.0f - std::exp (-1.0f / (sec * fs)); };
        modSmooth = smoothA (0.03f);
        noiseLp.a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 7000.0f / fs);
        wetEn.reset (sampleRate, 0.02);  wetEn.setCurrentAndTargetValue (0.0f);
        mixSm.reset (sampleRate, 0.02);  mixSm.setCurrentAndTargetValue (0.5f);
        outSm.reset (sampleRate, 0.02);  outSm.setCurrentAndTargetValue (1.0f);
        const auto m = kModeI;
        rate = m.rateHz; centerMs = 0.5f * (m.minMs + m.maxMs); halfMs = 0.5f * (m.maxMs - m.minMs);
        phase = 0.0f; ctr = 0;
        updateFilters();
    }

    void reset() { for (auto& v : voices) v.reset(); }

    void setParams (const Params& p)
    {
        params = p;
        const bool on = p.modeI || p.modeII;
        wetEn.setTargetValue (on ? 1.0f : 0.0f);
        mixSm.setTargetValue (p.mix);
        outSm.setTargetValue (juce::Decibels::decibelsToGain (p.outputDb));

        ModeSpec m = kModeI;
        if (p.modeI && p.modeII) m = kModeBoth;
        else if (p.modeII)       m = kModeII;
        tRate = m.rateHz; tCenter = 0.5f * (m.minMs + m.maxMs); tHalf = 0.5f * (m.maxMs - m.minMs);

        noiseAmp  = juce::Decibels::decibelsToGain (-90.0f + 30.0f * p.noise);
        driveGain = 1.0f + 3.0f * p.drive;
    }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            rate     += modSmooth * (tRate   - rate);
            centerMs += modSmooth * (tCenter - centerMs);
            halfMs   += modSmooth * (tHalf   - halfMs);

            phase += rate / fs;
            if (phase >= 1.0f) phase -= 1.0f;
            const float tri = 4.0f * std::abs (phase - 0.5f) - 1.0f;   // -1..1

            voices[0].delayMs = centerMs + halfMs * tri;   // left
            voices[1].delayMs = centerMs - halfMs * tri;   // right (inverted)

            if ((ctr++ & 15) == 0) updateFilters();

            const float dryL = L[i], dryR = R[i];
            float in = 0.5f * (dryL + dryR);
            in = std::tanh (in * driveGain) / driveGain;

            float wet[2];
            for (int c = 0; c < 2; ++c)
            {
                auto& v = voices[(size_t) c];
                v.line.write (v.pre.process (in));
                float d = v.line.read (juce::jmax (4.0f, v.delayMs * 0.001f * fs));
                d += noiseAmp * noiseSample();
                wet[c] = v.post.process (d);
            }

            const float en   = wetEn.getNextValue();
            const float mix  = mixSm.getNextValue();
            const float og   = outSm.getNextValue();
            const float dryG = 1.0f + en * (juce::jmin (1.0f, 2.0f * (1.0f - mix)) - 1.0f);
            const float wetG = en * juce::jmin (1.0f, 2.0f * mix);

            L[i] = (dryL * dryG + wet[0] * wetG) * og;
            R[i] = (dryR * dryG + wet[1] * wetG) * og;
        }
    }

private:
    void updateFilters()
    {
        for (auto& v : voices)
        {
            const float fclk = (kBbdStages / 2.0f) / (v.delayMs * 0.001f);     // N/(2T)
            const float fc   = juce::jlimit (3000.0f, 13000.0f, 0.4f * fclk);
            v.pre.setCutoff (fc, fs);
            v.post.setCutoff (fc, fs);
        }
    }

    float noiseSample()
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;           // xorshift32
        const float w = (float) (int32_t) seed * (1.0f / 2147483648.0f);
        noiseLp.z[0] += noiseLp.a * (w - noiseLp.z[0]);
        return noiseLp.z[0] * 2.0f;
    }

    struct OnePole { float z[1] {0}; float a = 0.5f; } noiseLp;

    std::array<BbdVoice, 2> voices;
    Params params;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetEn, mixSm, outSm;
    float fs = 44100.0f, phase = 0.0f;
    float rate = 0.5f, centerMs = 3.3f, halfMs = 1.8f;
    float tRate = 0.5f, tCenter = 3.3f, tHalf = 1.8f, modSmooth = 0.001f;
    float noiseAmp = 0.0f, driveGain = 1.0f;
    uint32_t seed = 0x1234567u;
    int ctr = 0;
};
} // namespace bbd60
