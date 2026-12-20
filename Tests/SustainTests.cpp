#include "Test.h"
#include "VoiceSustain.h"
#include <iostream>
#include <random>
using namespace voice;
int main()
{
    try
    {
        check(std::abs(Sustain::drive(50) - .75) < 1e-12, "new midpoint equals old 75-percent drive");
        check(std::abs(Sustain::drive(100) - 1.12) < 1e-12, "top has 12-percent depth reserve");
        for (double sr : {8000., 16000., 22050., 44100., 48000., 96000., 192000., 384000.})
        {
            std::array<Sustain, 5> stages;
            Sustain quiet, loud;
            for (auto &s : stages)
                s.prepare(sr);
            quiet.prepare(sr);
            loud.prepare(sr);
            double tailIn = 0, tailOut = 0, holdIn = 0, holdOut = 0;
            for (int n = 0; n < int(sr * 1.8); ++n)
            {
                const double t = n / sr;
                const double envelope = t < .2 ? 1 : std::exp(-(t - .2) / .15);
                const double v = .15 * std::cos(2 * pi * 723 * t) * envelope;
                double input[2]{v, -v}, out[2]{}, previous = 1;
                for (int k = 0; k < 5; ++k)
                {
                    stages[size_t(k)].tick(input, out, k * 25);
                    check(out[0] == -out[1], "stereo detector does not cancel antiphase channels");
                    check(out[0] == input[0] * stages[size_t(k)].currentGain() || k == 0,
                          "entire wet output equals CURRENT sample times current gain, no delayed path");
                    check(std::isfinite(out[0]) && stages[size_t(k)].currentGain() <= previous + 1e-12,
                          "control effect increases continuously and monotonically");
                    previous = stages[size_t(k)].currentGain();
                    if (k == 0)
                        check(out[0] == input[0], "zero percent is exactly neutral");
                }
                check(stages[4].currentGain() >= gain(-26.88) - 1e-12 && stages[4].currentGain() <= 1,
                      "bounded attenuation without attack gain or hidden makeup");
                if (t > .1 && t < .19)
                {
                    holdIn += v * v;
                    holdOut += out[0] * out[0];
                }
                if (t > .65 && t < .8)
                {
                    tailIn += v * v;
                    tailOut += out[0] * out[0];
                }
                double low[2]{v * .001, -v * .001}, lowOut[2]{}, highOut[2]{};
                quiet.tick(low, lowOut, 100);
                loud.tick(input, highOut, 100);
                check(std::abs(quiet.currentGain() - loud.currentGain()) < 1e-8,
                      "60-dB input scaling preserves envelope gain above numerical floor");
            }
            check(10 * std::log10(tailOut / tailIn) < -6,
                  "substantial real tail-energy reduction without learning");
            check(10 * std::log10(holdOut / holdIn) > -.5, "held vowel-like carrier protected");
            double input[2]{.01, -.02}, out[2]{};
            stages[4].tick(input, out, 0);
            check(out[0] == input[0] && out[1] == input[1],
                  "return to zero bypasses residual gain state exactly");
        }
        std::cout << "PASS " << checks << " sustain checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
