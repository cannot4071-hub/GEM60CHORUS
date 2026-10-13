// Offline wet-path probe for the GEM 60 CHORUS engine (no plug-in host needed).
// Feeds white noise through the engine with Mix = 100 % wet and writes interleaved float32
// pairs (input, wet-left).  Analyse with tools/analyze.py.   Build + run: see tools/run_measure.sh
//   measure_wet <mode 0=I | 1=II | 2=I+II> <out.raw>
#include <juce_audio_basics/juce_audio_basics.h>
#include "ChorusDSP.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

int main (int argc, char** argv)
{
    if (argc < 3) return 1;
    const int mode = std::atoi (argv[1]);
    const double fs = 44100.0;
    const int total = (int) (fs * 24.0), block = 512;

    bbd60::ChorusEngine eng;
    eng.prepare (fs);
    bbd60::Params p; p.on = true; p.type = mode; p.mix = 1.0f; p.noise = 0.0f; p.outputDb = 0.0f; p.mono = false;
    eng.setParams (p);

    std::mt19937 rng (12345);
    std::normal_distribution<float> nd (0.0f, 0.07f);   // ~ -23 dBFS rms, stays in the linear region

    FILE* f = std::fopen (argv[2], "wb");
    std::vector<float> L (block), R (block), in (block);
    for (int done = 0; done < total; done += block)
    {
        for (int i = 0; i < block; ++i) { in[i] = nd (rng); L[i] = R[i] = in[i]; }
        eng.process (L.data(), R.data(), block);
        for (int i = 0; i < block; ++i) { float pr[2] = { in[i], L[i] }; std::fwrite (pr, 4, 2, f); }
    }
    std::fclose (f);
    return 0;
}
