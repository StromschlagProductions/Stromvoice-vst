#include "DoppelgangerDSP.h"
#include "Test.h"
#include "VoiceDeesser.h"
#include <iostream>
#include <memory>
#include <random>
#include <vector>
int main()
{
    try
    {
        double worst = 0;
        for (double sr : {22050., 44100., 48000., 96000., 192000.})
            for (int channels : {1, 2})
                for (int block : {1, 17, 256, 511})
                    for (float lower : {4000.f, 5500.f, 7500.f})
                        for (float amount : {0.f, .1f, .25f, .4f, .8f, 1.f})
                        {
                            dop::EngineParams p;
                            p.lowcutHz = 20;
                            p.leveler = 0;
                            p.takeLufs = -100;
                            p.peakGuard = false;
                            p.fineOn = false;
                            p.deessNatural = true;
                            p.deess = amount;
                            p.deessFreqHz = lower;
                            p.deessHighHz = 12000;
                            auto reference = std::make_unique<dop::Engine>();
                            reference->prepare(sr);
                            reference->setParams(p);
                            reference->reset();
                            voice::NaturalDeesser port;
                            port.prepare(sr);
                            port.configure(p.deessFreqHz, p.deessHighHz);
                            port.reset();
                            std::mt19937 rng(123);
                            std::uniform_real_distribution<float> noise(-.1f, .1f);
                            int count = int(sr * .36);
                            std::vector<float> l(size_t(count), 0), r(size_t(count), 0), expected;
                            for (int n = 0; n < count; ++n)
                            {
                                double t = n / sr;
                                l[size_t(n)] = float(.1 * std::sin(2 * voice::pi * 147 * t) +
                                                     .035 * std::sin(2 * voice::pi * 294 * t));
                                if (t > .06 && t < .12 || t > .18 && t < .22)
                                    l[size_t(n)] +=
                                        noise(rng) + float(.15 * std::sin(2 * voice::pi * 6500 * t));
                                r[size_t(n)] = -l[size_t(n)];
                            }
                            expected = l;
                            auto right = r;
                            for (int offset = 0; offset < count; offset += block)
                            {
                                int n = std::min(block, count - offset);
                                float *audio[]{l.data() + offset, r.data() + offset};
                                reference->process(audio, channels, n, nullptr);
                                for (int i = 0; i < n; ++i)
                                {
                                    double in[2]{expected[size_t(offset + i)], right[size_t(offset + i)]},
                                        out[2]{};
                                    port.tick(in, out, channels, amount);
                                    for (int c = 0; c < channels; ++c)
                                    {
                                        double error = std::abs(float(out[c]) - audio[c][i]);
                                        worst = std::max(worst, error);
                                        check(error < 1e-12, "complete extracted stage agrees with original "
                                                             "Doppelganger v2.7 Natural output");
                                    }
                                }
                            }
                        }
        std::cout << "PASS " << checks
                  << " original-reference comparisons; maximum float difference=" << worst << '\n';
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
