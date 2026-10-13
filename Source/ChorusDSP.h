#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <cstdint>

/*  GEM 60 Chorus engine
    ---------------------
    Modelled from publicly documented behaviour of 1980s Roland Juno-6/60/106
    style BBD choruses (circuit analyses / service-manual level info):

      * Mono input -> two independent 256-stage BBDs (MN3009 class).
      * A BBD is a FIFO clocked at fclk. 256 stages = 128 samples in flight,
        so delay T = 128 / fclk  (= N / 2fclk). The LFO modulates the CLOCK,
        and the delay change (and its tiny pitch shift) falls out naturally.
      * Triangle LFO; left/right clocks move in opposite directions.
      * Mode I ~0.51 Hz, II ~0.86 Hz (both ~1.5-5.2 ms), I+II ~9.75 Hz
        shallow around ~3.5 ms.
      * Input anti-alias and output reconstruction low-pass filters track
        the clock, the BBD output is a sample-and-hold staircase that is
        averaged over each host sample (box filter) and then smoothed by the
        reconstruction filter.
      * Rounded triangle LFO (analog integrator), slow mode crossfades,
        input saturation, filtered BBD hiss, dry + wet at equal level.

    All constants are approximations: tune by ear.                         */

namespace bbd60
{
struct ModeSpec { float rateHz, minMs, maxMs; };

inline constexpr ModeSpec kModeI    { 0.513f, 1.54f, 5.15f };
inline constexpr ModeSpec kModeII   { 0.863f, 1.54f, 5.15f };
inline constexpr ModeSpec kModeBoth { 9.750f, 3.30f, 3.70f };
inline constexpr int      kBbdFifo  = 128;      // 256 stages / 2

struct Params
{
    bool  on = true;
    int   type = 0;          // 0 = I, 1 = II, 2 = I+II
    float mix = 0.5f;        // 0 dry .. 1 wet; 0.5 = hardware-like equal dry + wet
    float noise = 0.3f;      // 0..1  -> -90 .. -60 dBFS hiss
    float outputDb = 0.0f;
};

// 3 cascaded one-poles (~18 dB/oct); cutoff compensated to be the -3 dB point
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
    std::array<float, kBbdFifo> fifo {};
    int   idx = 0;
    float held = 0.0f, prevIn = 0.0f, clkPhase = 0.0f;
    Lowpass3 pre, post;
    float delayMs = 3.0f;
    uint32_t seed = 0x1234567u;

    void reset()
    {
        fifo.fill (0.0f); idx = 0; held = prevIn = clkPhase = 0.0f;
        pre.reset(); post.reset();
    }

    float noise()
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;     // xorshift32
        return (float) (int32_t) seed * (1.0f / 2147483648.0f);
    }

    // one host-rate sample in -> one host-rate sample out
    float process (float x, float fs, float noiseAmp)
    {
        const float in   = pre.process (x);
        const float fclk = (float) kBbdFifo / (juce::jmax (0.5f, delayMs) * 0.001f);
        const float inc  = fclk / fs;                 // clock ticks per host sample
        float acc = 0.0f, pos = 0.0f;

        clkPhase += inc;
        while (clkPhase >= 1.0f)
        {
            clkPhase -= 1.0f;
            const float tau = juce::jlimit (0.0f, 1.0f, 1.0f - clkPhase / inc);  // tick time in this sample
            const float s   = prevIn + (in - prevIn) * tau;                      // input sampled at the tick
            acc  += held * (tau - pos);                                          // integrate the staircase
            pos   = tau;
            held  = fifo[(size_t) idx];                                          // oldest bucket -> output
            fifo[(size_t) idx] = s;                                              // newest sample in
            if (++idx >= kBbdFifo) idx = 0;
        }
        acc += held * (1.0f - pos);
        prevIn = in;

        acc += noiseAmp * noise();
        return post.process (acc);
    }
};

class ChorusEngine
{
public:
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        voices[0].reset(); voices[1].reset();
        voices[0].seed = 0x1234567u; voices[1].seed = 0x9e3779b9u;
        modSmooth = 1.0f - std::exp (-1.0f / (0.12f * fs));      // slow, click-free mode changes
        wetEn.reset (sampleRate, 0.03); wetEn.setCurrentAndTargetValue (0.0f);
        mixSm.reset (sampleRate, 0.03); mixSm.setCurrentAndTargetValue (0.5f);
        outSm.reset (sampleRate, 0.03); outSm.setCurrentAndTargetValue (1.0f);
        const auto m = kModeI;
        rate = tRate = m.rateHz;
        centerMs = tCenter = 0.5f * (m.minMs + m.maxMs);
        halfMs   = tHalf   = 0.5f * (m.maxMs - m.minMs);
        phase = 0.0f; triS = 0.0f; ctr = 0;
        updateControl();
    }

    void setParams (const Params& p)
    {
        wetEn.setTargetValue (p.on ? 1.0f : 0.0f);
        mixSm.setTargetValue (p.mix);
        outSm.setTargetValue (juce::Decibels::decibelsToGain (p.outputDb));

        ModeSpec m = kModeI;
        if (p.type == 1) m = kModeII;
        else if (p.type == 2) m = kModeBoth;
        tRate = m.rateHz; tCenter = 0.5f * (m.minMs + m.maxMs); tHalf = 0.5f * (m.maxMs - m.minMs);

        noiseAmp  = juce::Decibels::decibelsToGain (-90.0f + 30.0f * p.noise);
        driveGain = 1.75f;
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
            const float tri = 4.0f * std::abs (phase - 0.5f) - 1.0f;     // -1..1
            triS += triA * (tri - triS);                                  // rounded corners

            voices[0].delayMs = centerMs + halfMs * triS;                 // left
            voices[1].delayMs = centerMs - halfMs * triS;                 // right (inverted)

            if ((ctr++ & 15) == 0) updateControl();

            const float dryL = L[i], dryR = R[i];
            const float in = std::tanh (0.5f * (dryL + dryR) * driveGain) / driveGain;

            const float wl = voices[0].process (in, fs, noiseAmp);
            const float wr = voices[1].process (in, fs, noiseAmp);

            const float en   = wetEn.getNextValue();
            const float mix  = mixSm.getNextValue();
            const float og   = outSm.getNextValue();
            const float dryG = 1.0f + en * (juce::jmin (1.0f, 2.0f * (1.0f - mix)) - 1.0f);
            const float wetG = en * juce::jmin (1.0f, 2.0f * mix);

            L[i] = (dryL * dryG + wl * wetG) * og;
            R[i] = (dryR * dryG + wr * wetG) * og;
        }
    }

private:
    void updateControl()
    {
        for (auto& v : voices)
        {
            const float fclk = (float) kBbdFifo / (juce::jmax (0.5f, v.delayMs) * 0.001f);
            v.pre.setCutoff  (juce::jlimit (3000.0f, 12500.0f, 0.40f * fclk), fs);
            v.post.setCutoff (juce::jlimit (2500.0f, 12000.0f, 0.32f * fclk), fs);
        }
        triA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * juce::jmax (rate, 0.1f) * 6.0f / fs);
    }

    std::array<BbdVoice, 2> voices;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetEn, mixSm, outSm;
    float fs = 44100.0f, phase = 0.0f, triS = 0.0f, triA = 0.01f;
    float rate = 0.5f, centerMs = 3.3f, halfMs = 1.8f;
    float tRate = 0.5f, tCenter = 3.3f, tHalf = 1.8f, modSmooth = 0.001f;
    float noiseAmp = 0.0f, driveGain = 1.75f;
    int ctr = 0;
};
} // namespace bbd60
