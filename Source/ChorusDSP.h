#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

/*  GEM 60 CHORUS engine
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
      * Wet-only 12 dB/oct treble roll-off in mode II (see kTrebleCutHz / kTrebleCutAmount).
      * Rounded triangle LFO (analog integrator), slow mode crossfades,
        input saturation, filtered BBD hiss, dry + wet at equal level.

    All constants are approximations: tune by ear.                         */

namespace bbd60
{
struct ModeSpec { float rateHz, minMs, maxMs; };

// Rates: bench measurements of real Juno-60s (triangle LFO) average to
//        measured range I 0.43-0.5 Hz, II 0.7-0.83 Hz, I+II a little over 8 Hz.
//        Set to the FAST end of that range (I 0.50, II 0.83, I+II 8.3).
// Depth: modes I and II are NOT equal. Values follow a published Juno-106 emulation
//        (I = +-0.5 ms, II = +-1.1 ms around ~3.5 ms). I+II depth is an assumption.
// Mode I: slower + shallower (±0.55 ms) — less pitch wobble
// Mode II: classic Juno depth (±1.1 ms around ~3.5 ms) — matches published 106-style figures
//          (previous ±1.95 ms produced an overly "pitchy" LFO on sustained notes)
// I+II: narrow/shallow as on the 60
inline constexpr ModeSpec kModeI    { 0.50f, 2.95f, 4.05f };   // ~3.5 ms ±0.55 ms
inline constexpr ModeSpec kModeII   { 1.64f, 2.40f, 4.60f };   // ~3.5 ms ±1.10 ms, LFO 2× (was 0.82 Hz)
inline constexpr ModeSpec kModeBoth { 1.00f, 3.15f, 3.65f };   // ~3.4 ms ±0.25 ms
inline constexpr int      kBbdFifo  = 128;      // 256 stages / 2

// Wet-path treble roll-off ("voicing").  Published analyses of the Juno-60 chorus describe a 12 dB/oct
// low-pass in front of the BBD and a BBD that is effectively clocked around 70 kHz, i.e. a dark,
// band-limited wet signal.  The BBD engine below on its own leaves the wet path quite bright
// (about -3 dB @ 6 kHz, -7 dB @ 10 kHz, identical in every mode), which is most obvious in mode II.
//
// kTrebleCutHz     corner of a 2nd-order (12 dB/oct) Butterworth low-pass applied to the WET signal only.
//                  The dry signal is never filtered.
// kTrebleCutAmount per mode {I, II, I+II}: 0 = wet untouched, 1 = full roll-off, in between = blend.
//                  Mode II gets the full cut; I and I+II are unchanged (bit-identical to before).
//                  Tune by ear, or measure with tools/measure_wet.cpp + tools/analyze.py and compare
//                  against a recording of the hardware / your reference plugin.
// Wet level trim: measured on mono + stereo mode II recordings of a real Juno-60 chorus, the wet
// signal sat ~2.3 dB above where this engine put it at 250 Hz (dry path level already matched).
// Final wet-path correction, fitted to a 100%-wet Juno-60 mode II recording vs this engine:
//   +0.75 dB overall, +1.93 dB high-shelf above ~756 Hz, 4th-order Butterworth low-pass at ~12.6 kHz.
inline constexpr float kWetGain    = 1.0908f;   // +0.75 dB
inline constexpr float kShelfHz    = 756.0f;
inline constexpr float kShelfGain  = 1.2490f;   // +1.93 dB above the shelf corner
inline constexpr float kTopCutHz   = 12577.0f;

inline constexpr float kTrebleCutHz = 9000.0f;      // 2nd-order stage
inline constexpr float kTrebleCutPoleHz = 4500.0f;  // extra 1-pole stage (fitted to a Juno-60 mode II recording)
inline constexpr float kTrebleCutAmount[3] = { 1.0f, 1.0f, 1.0f };   // fitted to a real Juno-60 recording (mode II measured)

// Bit-level finite test: std::isfinite() may be folded to "true" under -ffast-math / /fp:fast.
inline bool isFiniteBits (float x) noexcept
{
    std::uint32_t u; std::memcpy (&u, &x, sizeof u);
    return (u & 0x7f800000u) != 0x7f800000u;
}

struct Params
{
    bool  on = true;
    int   type = 0;          // 0 = I, 1 = II, 2 = I+II
    float mix = 0.5f;        // 0 dry .. 1 wet; 0.5 = hardware-like equal dry + wet
    float noise = 0.0f;      // 0..1  -> ~-84 .. -30 dBFS hiss
    float outputDb = 0.0f;
    bool  mono = false;      // false = stereo (default), true = both outputs share one BBD
    float speed = 1.0f;      // LFO rate multiplier 0.5 .. 2.0 (0.1 steps)
    bool  speedOn = true;    // when false, speed is forced to 1.0x (slider position kept)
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

// RBJ biquad low-pass (used as the anti-alias filter before going back to host rate)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0.0f; }
    void setLowpass (float fc, float fs, float q)
    {
        const float w = juce::MathConstants<float>::twoPi * fc / fs;
        const float cw = std::cos (w), alpha = std::sin (w) / (2.0f * q);
        const float a0 = 1.0f + alpha;
        b0 = (1.0f - cw) * 0.5f / a0;  b1 = (1.0f - cw) / a0;  b2 = b0;
        a1 = -2.0f * cw / a0;          a2 = (1.0f - alpha) / a0;
    }
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

inline constexpr int kOversample = 8;  // was 4 — residual clock images looked like noise/sweeps on wet-only

// Cheap rational tanh approximation (exact at 0 and +-3, saturates beyond)
inline float fastTanh (float x)
{
    x = juce::jlimit (-3.0f, 3.0f, x);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// One BBD line. Runs at kOversample x host rate so the clock-rate staircase and
// its images are removed by the reconstruction filter BEFORE going back down to
// the host rate (otherwise the images fold back as sweeping whistles).
struct BbdVoice
{
    std::array<float, kBbdFifo> fifo {};
    int   idx = 0;
    float held = 0.0f, prevU = 0.0f, prevHost = 0.0f, clkPhase = 0.0f;
    float delaySm = 3.0f;   // smoothed delay — stops per-sample clock chatter (sweepy images)
    Lowpass3 pre, post;
    Biquad   dec1, dec2;
    float    delayMs = 3.0f;
    uint32_t seed = 0x1234567u;

    void reset()
    {
        fifo.fill (0.0f); idx = 0;
        held = prevU = prevHost = clkPhase = 0.0f;
        delaySm = delayMs;
        pre.reset(); post.reset(); dec1.reset(); dec2.reset();
    }

    float noise()
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;     // xorshift32
        return (float) (int32_t) seed * (1.0f / 2147483648.0f);
    }

    // one host-rate sample in -> one host-rate sample out; fi = internal rate
    float process (float x, float fi, float noiseAmp)
    {
        // Smooth delay toward target (~0.4 ms time constant @ 44.1k) so fclk does not
        // jump every sample — that was creating moving spectral images that read as
        // "noise" / sine-sweeps even with the hiss generator fully off.
        delaySm += 0.05f * (delayMs - delaySm);

        const float fclk = (float) kBbdFifo / (juce::jmax (0.5f, delaySm) * 0.001f);
        const float inc  = fclk / fi;                       // clock ticks per internal sample
        float out = 0.0f;
        const bool addNoise = noiseAmp > 1.0e-12f;

        for (int j = 0; j < kOversample; ++j)
        {
            const float t = (float) (j + 1) / (float) kOversample;
            const float u = pre.process (prevHost + (x - prevHost) * t);

            clkPhase += inc;
            while (clkPhase >= 1.0f)
            {
                clkPhase -= 1.0f;
                const float tau = juce::jlimit (0.0f, 1.0f, 1.0f - clkPhase / inc);
                held = fifo[(size_t) idx];                               // oldest bucket -> output
                fifo[(size_t) idx] = prevU + (u - prevU) * tau;          // newest sample in
                if (++idx >= kBbdFifo) idx = 0;
            }
            prevU = u;

            // Hiss only when the fader asks for it — never touch the clean path otherwise
            const float yIn = addNoise ? (held + noiseAmp * noise()) : held;
            const float y = post.process (yIn);
            out = dec2.process (dec1.process (y));
        }
        prevHost = x;
        return out;
    }
};

class ChorusEngine
{
public:
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        fi = fs * (float) kOversample;
        for (auto& v : voices)
        {
            v.reset();
            v.dec1.setLowpass (0.40f * fs, fi, 0.5412f);     // 4th-order Butterworth anti-alias
            v.dec2.setLowpass (0.40f * fs, fi, 1.3066f);
        }
        bypassed = false;
        voices[0].seed = 0x1234567u; voices[1].seed = 0x9e3779b9u;
        modSmooth = 1.0f - std::exp (-1.0f / (0.12f * fs));      // slow, click-free mode changes
        wetEn.reset (sampleRate, 0.03); wetEn.setCurrentAndTargetValue (0.0f);
        mixSm.reset (sampleRate, 0.03); mixSm.setCurrentAndTargetValue (0.5f);
        outSm.reset (sampleRate, 0.03); outSm.setCurrentAndTargetValue (1.0f);
        monoSm.reset (sampleRate, 0.03); monoSm.setCurrentAndTargetValue (0.0f);
        for (auto& b : wetLp)
        {
            b.reset();
            b.setLowpass (juce::jmin (kTrebleCutHz, 0.45f * fs), fs, 0.70710678f);   // Butterworth
        }
        poleA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * kTrebleCutPoleHz / fs);
        shelfA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * kShelfHz / fs);
        shelfLp[0] = shelfLp[1] = 0.0f;
        for (int c = 0; c < 2; ++c)
        {
            topA[(size_t) c].reset(); topB[(size_t) c].reset();
            topA[(size_t) c].setLowpass (juce::jmin (kTopCutHz, 0.45f * fs), fs, 0.5412f);
            topB[(size_t) c].setLowpass (juce::jmin (kTopCutHz, 0.45f * fs), fs, 1.3066f);
        }
        poleBA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 12500.0f / fs);
        pole[0] = pole[1] = poleB[0] = poleB[1] = 0.0f;
        trebleAmt = tTrebleAmt = kTrebleCutAmount[0];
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
        monoSm.setTargetValue (p.mono ? 1.0f : 0.0f);

        ModeSpec m = kModeI;
        if (p.type == 1) m = kModeII;
        else if (p.type == 2) m = kModeBoth;
        const float speedMul = p.speedOn ? juce::jlimit (0.5f, 2.0f, p.speed) : 1.0f;
        tRate = m.rateHz * speedMul;
        tCenter = 0.5f * (m.minMs + m.maxMs);
        tHalf   = 0.5f * (m.maxMs - m.minMs);
        tTrebleAmt = kTrebleCutAmount[juce::jlimit (0, 2, p.type)];

        // Noise fader: silent at bottom, up to ~-30 dBFS at full (was -50, too quiet)
        noiseAmp  = (p.noise < 0.02f) ? 0.0f
                                      : juce::Decibels::decibelsToGain (-84.0f + 54.0f * p.noise);
        driveGain = 1.0f;
    }

    void process (float* L, float* R, int n)
    {
        // Chorus OFF (and fade finished): true bypass, nothing from the BBD path reaches the output
        if (wetEn.getTargetValue() == 0.0f && ! wetEn.isSmoothing())
        {
            if (! bypassed) { resetWetPath(); bypassed = true; }
            for (int i = 0; i < n; ++i)
            {
                mixSm.getNextValue();  monoSm.getNextValue();
                const float og = outSm.getNextValue();
                L[i] *= og;  R[i] *= og;
            }
            return;
        }
        bypassed = false;

        for (int i = 0; i < n; ++i)
        {
            rate     += modSmooth * (tRate   - rate);
            centerMs += modSmooth * (tCenter - centerMs);
            halfMs   += modSmooth * (tHalf   - halfMs);
            trebleAmt += modSmooth * (tTrebleAmt - trebleAmt);           // slow, click-free mode II voicing change

            phase += rate / fs;
            if (phase >= 1.0f) phase -= 1.0f;
            const float tri = 4.0f * std::abs (phase - 0.5f) - 1.0f;     // -1..1
            triS += triA * (tri - triS);                                  // rounded corners

            voices[0].delayMs = centerMs + halfMs * triS;                 // left
            voices[1].delayMs = centerMs - halfMs * triS;                 // right (inverted)

            if ((ctr++ & 31u) == 0) updateControl();

            float dryL = L[i], dryR = R[i];
            if (! isFiniteBits (dryL)) dryL = 0.0f;      // one NaN/inf from the host must never latch the IIR states
            if (! isFiniteBits (dryR)) dryR = 0.0f;
            const float in = fastTanh (0.5f * (dryL + dryR) * driveGain) / driveGain;

            const float wlRaw  = voices[0].process (in, fi, noiseAmp);
            const float wrRaw  = voices[1].process (in, fi, noiseAmp);
            // wet-only treble roll-off (filters always run so their state stays continuous)
            const float wl  = wlRaw + trebleAmt * (wetLp[0].process (onePole (0, wlRaw)) - wlRaw);
            const float wr0 = wrRaw + trebleAmt * (wetLp[1].process (onePole (1, wrRaw)) - wrRaw);
            const float monoSmV = monoSm.getNextValue();
            const float mix  = mixSm.getNextValue();
            // Measured: the real Juno-60 chorus-only level is flat from 0-50% mix and rises ~2.5 dB (gain + upper-mid
            // shelf) towards 100% wet, so the fitted level correction is scaled in with the mix above 50%.
            const float amt = juce::jlimit (0.0f, 1.0f, (mix - 0.5f) * 2.0f);
            curShelf = 1.0f + amt * (kShelfGain - 1.0f);
            curGain  = 1.0070f + amt * (kWetGain - 1.0070f);     // +0.06 dB at/below 50% (fits the 50% recording)
            const float wl1 = voiceCorrect (0, wl);
            const float wr1 = voiceCorrect (1, wr0 + monoSmV * (wl - wr0));   // mono: right follows left

            const float en   = wetEn.getNextValue();
            const float og   = outSm.getNextValue();
            const float dryG = 1.0f + en * (juce::jmin (1.0f, 2.0f * (1.0f - mix)) - 1.0f);
            const float wetG = en * juce::jmin (1.0f, 2.0f * mix) * curGain;

            float outL = (dryL * dryG + wl1 * wetG) * og;
            float outR = (dryR * dryG + wr1 * wetG) * og;
            if (! isFiniteBits (outL) || ! isFiniteBits (outR))   // self-heal if a filter ever blew up
            {
                resetWetPath();
                outL = dryL * og;  outR = dryR * og;
            }
            L[i] = outL;
            R[i] = outR;
        }
    }

private:
    void resetWetPath()
    {
        for (auto& v : voices) v.reset();
        for (auto& b : wetLp) b.reset();
        for (auto& b : topA) b.reset();
        for (auto& b : topB) b.reset();
        shelfLp[0] = shelfLp[1] = 0.0f;
        pole[0] = pole[1] = poleB[0] = poleB[1] = 0.0f;
    }
    float voiceCorrect (int c, float x)
    {
        shelfLp[c] += shelfA * (x - shelfLp[c]);
        const float y = shelfLp[c] + curShelf * (x - shelfLp[c]);
        return topB[(size_t) c].process (topA[(size_t) c].process (y));
    }
    float onePole (int c, float x) { pole[c] += poleA * (x - pole[c]); poleB[c] += poleBA * (pole[c] - poleB[c]); return poleB[c]; }
    void updateControl()
    {
        for (auto& v : voices)
        {
            const float fclk = (float) kBbdFifo / (juce::jmax (0.5f, v.delayMs) * 0.001f);
            v.pre.setCutoff  (juce::jlimit (3000.0f, 12000.0f, 0.38f * fclk), fi);
            // Slightly darker reconstruction — residual clock images were audible as hiss/sweeps
            v.post.setCutoff (juce::jlimit (2200.0f, 10000.0f, 0.28f * fclk), fi);
        }
        // Stronger smoothing (~14x rate) rounds the triangle corners more, cutting the
        // abrupt pitch jumps that showed up as "weird pitch LFO" on spectrograms.
        triA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * juce::jmax (rate, 0.1f) * 14.0f / fs);
    }

    std::array<BbdVoice, 2> voices;
    std::array<Biquad, 2>   wetLp;
    std::array<Biquad, 2>   topA, topB;            // 4th-order top-end cut, per channel
    float curShelf = 1.0f, curGain = 1.0f;
    float shelfLp[2] = { 0.0f, 0.0f }, shelfA = 0.1f;
    float pole[2] = { 0.0f, 0.0f }, poleB[2] = { 0.0f, 0.0f }, poleA = 0.5f, poleBA = 0.5f;                 // wet-path treble roll-off, one per channel
    float trebleAmt = 0.0f, tTrebleAmt = 0.0f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetEn, mixSm, outSm, monoSm;
    bool  bypassed = false;
    float fs = 44100.0f, fi = 176400.0f, phase = 0.0f, triS = 0.0f, triA = 0.01f;
    float rate = 0.5f, centerMs = 3.3f, halfMs = 1.8f;
    float tRate = 0.5f, tCenter = 3.3f, tHalf = 1.8f, modSmooth = 0.001f;
    float noiseAmp = 0.0f, driveGain = 1.75f;
    std::uint32_t ctr = 0;   // unsigned: a signed counter overflows after ~13 h at 44.1 kHz (UB)
};
} // namespace bbd60
