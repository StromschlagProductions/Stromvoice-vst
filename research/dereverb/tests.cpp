#include "Prototype.h"
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <new>
#include <random>
#include <stdexcept>

static std::atomic<size_t> allocations{0};
void *operator new(size_t n)
{
    ++allocations;
    if (void *p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void *p) noexcept
{
    std::free(p);
}
void operator delete(void *p, size_t) noexcept
{
    std::free(p);
}
void *operator new[](size_t n)
{
    return ::operator new(n);
}
void operator delete[](void *p) noexcept
{
    std::free(p);
}
void operator delete[](void *p, size_t) noexcept
{
    std::free(p);
}
static size_t checks = 0;
static void require(bool v, const char *s)
{
    ++checks;
    if (!v)
        throw std::runtime_error(s);
}

int main()
{
    try
    {
        std::mt19937 rng(9811);
        std::uniform_real_distribution<double> noise(-.1, .1);
        const dereverb::Method modes[] = {
            dereverb::Method::Sustain,    dereverb::Method::ProtectedSustain, dereverb::Method::MultiSustain,
            dereverb::Method::Modulation, dereverb::Method::DecayQualified,   dereverb::Method::LatePower,
            dereverb::Method::Prediction};
        for (double sr : {8000., 16000., 22050., 44100., 48000., 96000., 192000., 384000.})
            for (int ch : {1, 2})
                for (auto mode : modes)
                {
                    dereverb::Prototype p, q, z;
                    p.prepare(sr, ch, mode);
                    q.prepare(sr, ch, mode);
                    z.prepare(sr, ch, mode);
                    p.setAmount(100);
                    q.setAmount(100);
                    z.setAmount(0);
                    // Same causal prefix followed by DIFFERENT futures. No output read-ahead or pending
                    // block.
                    const size_t count = allocations.load();
                    for (int n = 0; n < 8192; ++n)
                    {
                        double in[2] = {noise(rng), noise(rng)}, a[2]{}, b[2]{}, neutral[2]{};
                        if (n % 17 == 0)
                            in[0] = 0; // include true zeros while past signal/control history remains nonzero
                        if (n > 4096)
                            in[0] *= .002;
                        p.tick(in, a);
                        q.tick(in, b);
                        z.tick(in, neutral);
                        for (int c = 0; c < ch; ++c)
                        {
                            require(a[c] == b[c], "samplewise prefix reproducibility");
                            require(std::isfinite(a[c]) && std::abs(a[c]) < 100, "finite bounded output");
                            require(neutral[c] == in[c], "zero percent must be bit-neutral");
                            if (mode == dereverb::Method::Sustain ||
                                mode == dereverb::Method::ProtectedSustain)
                            {
                                require(a[c] == in[c] * p.gains()[0],
                                        "entire broadband output must be current sample times scalar; no "
                                        "concealed delayed wet component");
                                require(p.gains()[0] >= .50118723362727 && p.gains()[0] <= 1.0000000000001,
                                        "broadband gain outside six dB attenuation bound");
                            }
                        }
                    }
                    require(allocations.load() == count, "audio tick allocated");
                    // An unannounced current input change must be consumed immediately in the full processed
                    // path.
                    double zero[2]{}, pulse[2] = {.1, .1}, a[2]{}, b[2]{};
                    p.tick(zero, a);
                    q.tick(pulse, b);
                    for (int c = 0; c < ch; ++c)
                        require(std::abs(b[c] - a[c]) > .003, "current processed sample missing");
                }
        for (double sr : {8000., 16000., 44100., 48000., 96000., 192000., 384000.})
        {
            dereverb::Prototype p;
            p.prepare(sr, 1, dereverb::Method::Frozen);
            p.setAmount(100);
            std::array<double, 7> gains{.25, .25, .25, .25, .25, .25, .25};
            p.setFrozen(gains);
            for (int n = 0; n < 8192; ++n)
            {
                double x[2] = {noise(rng), 0}, y[2]{};
                p.tick(x, y);
                require(std::abs(y[0] - .25 * x[0]) < 2e-15,
                        "whole wet path is not instantaneous equal-band attenuation");
            }
            p.prepare(sr, 1, dereverb::Method::Frozen);
            p.setAmount(100);
            gains = {.25, .4, .7, .5, .9, .3, .6};
            p.setFrozen(gains);
            std::array<double, 6> states{}, coeff{};
            double cutoffs[] = {160, 400, 900, 1800, 3600, 7200};
            for (int k = 0; k < 6; ++k)
                coeff[k] = 1 - std::exp(-2 * 3.14159265358979323846 * std::min(cutoffs[k], sr * .43) / sr);
            double wrongMax = 0;
            std::array<double, 64> delayed{};
            for (int n = 0; n < 8192; ++n)
            {
                double x[2] = {noise(rng), 0}, y[2]{};
                p.tick(x, y);
                double previous = 0, expected = 0;
                for (int k = 0; k < 6; ++k)
                {
                    states[k] = coeff[k] * x[0] + (1 - coeff[k]) * states[k];
                    expected += gains[k] * (states[k] - previous);
                    previous = states[k];
                }
                expected += gains[6] * (x[0] - previous);
                require(std::abs(expected - y[0]) < 2e-14,
                        "full causal filter response differs from zero-shift analytical recurrence");
                const double fake = .03 * x[0] + .97 * delayed[n % 64];
                delayed[n % 64] = x[0];
                wrongMax = std::max(wrongMax, std::abs(fake - expected));
            }
            require(wrongMax > .05, "negative control concealed delayed-wet branch was not rejected");
        }
        std::cout << "PASS " << checks
                  << " isolated prototype checks; no plugin integration or listening claim\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
