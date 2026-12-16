#include "ChainEngine.h"
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>
size_t checks = 0;
void check(bool value, const char *message)
{
    ++checks;
    if (!value)
        throw std::runtime_error(message);
}
int main()
{
    try
    {
        std::mt19937 rng(7891);
        std::uniform_real_distribution<double> noise(-.1, .1);
        for (double sr : {8000., 16000., 22050., 44100., 48000., 96000., 192000., 384000.})
            for (auto method : {dereverb::Method::Sustain, dereverb::Method::ProtectedSustain})
            {
                auto a = std::make_unique<voice::Engine>(), b = std::make_unique<voice::Engine>();
                a->prepare(sr);
                b->prepare(sr);
                a->configureResearch(2, method, 100);
                voice::Controls c;
                c.clean = c.enhance = c.dynamics = 100;
                // Full original EQ/de-esser/CLEAN/DYNAMICS remain active; compare complete outputs.
                size_t active = 0;
                for (int n = 0; n < int(sr * .85); ++n)
                {
                    const double envelope = std::exp(-std::max(0., n / sr - .1) * 15);
                    double x[2] = {noise(rng) * envelope, noise(rng) * envelope}, y[2] = {x[0], x[1]};
                    double *ap[]{&x[0], &x[1]};
                    double *bp[]{&y[0], &y[1]};
                    a->process(ap, 2, 1, c);
                    b->process(bp, 2, 1, c);
                    const double gain = a->researchStage.gains()[0];
                    if (gain < .9)
                        ++active;
                    for (int ch = 0; ch < 2; ++ch)
                        check(
                            std::abs(x[ch] - gain * y[ch]) < 1e-12,
                            "entire DSP output must equal current baseline sample times current scalar gain");
                }
                check(active > 100, "full-chain latency check never reached meaningful attenuation");
                c.bypass = true;
                std::array<double, 257> x{}, y{};
                double *p[]{x.data(), y.data()};
                for (int n = 0; n < int(sr); n += 257)
                {
                    x.fill(0);
                    y.fill(0);
                    a->process(p, 2, 257, c);
                }
                x.fill(.123);
                y.fill(-.456);
                a->process(p, 2, 257, c);
                for (size_t n = 0; n < x.size(); ++n)
                    check(x[n] == .123 && y[n] == -.456,
                          "global bypass must ignore active prototype and every original stage");
            }
        // Independent renderer block partitions are also checked in Python at several rates.
        std::cout << "PASS " << checks
                  << " complete DSP-chain checks; isolated fixture, not an integrated VST3\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
