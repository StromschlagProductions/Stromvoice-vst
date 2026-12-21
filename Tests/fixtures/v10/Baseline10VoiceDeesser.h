// Frozen v1.0 361c78e; only namespace/include names changed. AGPL-3.0.
// Copyright (C) 2026 Stromschlag Audio. AGPL-3.0.
// Natural de-esser extracted from the owner's Doppelganger v2.7 (82f1ff6).
// Detector, focus, gain envelope and dynamic shelf belong together. No gain rider/other engine stages.
#pragma once
#include "Baseline10VoiceCommon.h"
namespace baseline10
{
class NaturalDeesser
{
  public:
    void prepare(double rate) noexcept
    {
        sr = std::isfinite(rate) && rate >= 8000 && rate <= 768000 ? rate : 48000;
        envAtt = 1 - std::exp(-1 / (.0005 * sr));
        envRel = 1 - std::exp(-1 / (.015 * sr));
        detAtt = 1 - std::exp(-1 / (.001 * sr));
        detRel = 1 - std::exp(-1 / (.004 * sr));
        lowHz = topHz = -1;
        configure(5500, 12000);
        reset();
    }
    void reset() noexcept
    {
        states = {};
        hiPow = lowPow = broadPow = 0;
        deessGain = 1;
        shelfDb = 0;
        shelf = {};
        clock = 0;
    }
    void configure(float lower, float upper = 12000) noexcept
    {
        lower = std::isfinite(lower) ? std::clamp(lower, 3000.f, 10000.f) : 5500.f;
        upper = std::isfinite(upper) ? std::clamp(upper, lower + 500.f, 20000.f) : 12000.f;
        if (lower == lowHz && upper == topHz)
            return;
        lowHz = lower;
        topHz = upper;
        const double fHi = std::min(double(lower), .40 * sr);
        const double fLo = std::min(3000., .55 * fHi);
        hp1 = pass(fHi, .5412, true);
        hp2 = pass(fHi, 1.3066, true);
        lpTop = pass(std::min(double(upper), .45 * sr), .7071, false);
        lp1 = pass(fLo, .5412, false);
        lp2 = pass(fLo, 1.3066, false);
        shelfDb = 1; // Same refresh sentinel as Doppelganger, no state reset on range changes.
    }
    static double amountForEnhance(double percent) noexcept
    {
        // 50% -> Natural strength .4 / maximum 5.6 dB; 100% -> .8 / 11.2 dB reserve.
        return .8 * std::clamp(percent * .01, 0., 1.);
    }
    void tick(const double *input, double *output, int channels, double amount) noexcept
    {
        channels = std::clamp(channels, 1, 2);
        if (++clock >= 16)
            clock = 0;
        double high = 0, low = 0, broad = 0;
        std::array<double, 2> signal{};
        for (int c = 0; c < channels; ++c)
        {
            auto &s = states[size_t(c)];
            const double x = std::isfinite(input[c]) ? input[c] : 0;
            signal[size_t(c)] = x;
            const double h = s.top.tick(lpTop, s.hp2.tick(hp2, s.hp1.tick(hp1, x)));
            const double l = s.lp2.tick(lp2, s.lp1.tick(lp1, x));
            high += h * h;
            low += l * l;
            broad += x * x;
        }
        const double inv = 1. / channels;
        high *= inv;
        low *= inv;
        broad *= inv;
        hiPow += (high > hiPow ? detAtt : detRel) * (high - hiPow);
        lowPow += (low > lowPow ? detAtt : detRel) * (low - lowPow);
        broadPow += (broad > broadPow ? detAtt : detRel) * (broad - broadPow);
        const float requested = float(amount);
        const double strength = std::isfinite(requested) ? double(std::clamp(requested, 0.f, 1.f)) : .25;
        const double threshold = -6 * strength, maximum = 14 * strength;
        double target = 1;
        if (strength > 0 && hiPow > 1e-8)
        {
            const double ratio = 10 * std::log10(hiPow / (lowPow + 1e-20));
            const double focus = std::clamp((hiPow / (broadPow + 1e-20) - .02) / .08, 0., 1.);
            if (ratio > threshold)
                target = std::pow(10., -std::min(maximum, ratio - threshold) * focus / 20);
        }
        deessGain += (target < deessGain ? envAtt : envRel) * (target - deessGain);
        deessGain = std::max(deessGain, std::pow(10., -maximum / 20));
        if (clock == 0)
        {
            double red = 20 * std::log10(deessGain);
            if (red > -.025)
                red = 0;
            if (std::abs(red - shelfDb) > .05 || (red == 0 && shelfDb != 0))
            {
                shelfDb = red;
                shelf = highShelf(std::min(double(lowHz) * .85, .42 * sr), red);
            }
        }
        for (int c = 0; c < channels; ++c)
            output[c] = states[size_t(c)].shelf.tick(shelf, signal[size_t(c)]);
    }
    double controlReductionDb() const noexcept
    {
        return -20 * std::log10(deessGain);
    }
    double highLevelDb() const noexcept
    {
        return db(std::sqrt(std::max(0., hiPow)));
    }

  private:
    struct State
    {
        double z1 = 0, z2 = 0;
        double tick(const Coeff &c, double x) noexcept
        {
            const double y = c.b0 * x + z1;
            z1 = c.b1 * x - c.a1 * y + z2;
            z2 = c.b2 * x - c.a2 * y;
            // Numerical denormal guard only; differences from the reference are below -600 dBFS.
            if (std::abs(z1) < 1e-30)
                z1 = 0;
            if (std::abs(z2) < 1e-30)
                z2 = 0;
            return y;
        }
    };
    struct Channel
    {
        State hp1, hp2, top, lp1, lp2, shelf;
    };
    std::array<Channel, 2> states{};
    Coeff hp1, hp2, lpTop, lp1, lp2, shelf;
    double sr = 48000, envAtt = 0, envRel = 0, detAtt = 0, detRel = 0, hiPow = 0, lowPow = 0, broadPow = 0,
           deessGain = 1, shelfDb = 0;
    float lowHz = -1, topHz = -1;
    int clock = 0;
    static Coeff normalized(double b0, double b1, double b2, double a0, double a1, double a2) noexcept
    {
        return {b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0};
    }
    Coeff pass(double f, double q, bool high) const noexcept
    {
        const double w = 2 * pi * f / sr, alpha = std::sin(w) / (2 * q), c = std::cos(w);
        return high ? normalized((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + alpha, -2 * c, 1 - alpha)
                    : normalized((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }
    Coeff highShelf(double f, double d) const noexcept
    {
        if (d == 0)
            return {};
        const double a = std::pow(10., d / 40), w = 2 * pi * f / sr, c = std::cos(w),
                     alpha = std::sin(w) / 2 * std::sqrt(2.);
        const double sq = 2 * std::sqrt(a) * alpha;
        return normalized(a * ((a + 1) + (a - 1) * c + sq), -2 * a * ((a - 1) + (a + 1) * c),
                          a * ((a + 1) + (a - 1) * c - sq), (a + 1) - (a - 1) * c + sq,
                          2 * ((a - 1) - (a + 1) * c), (a + 1) - (a - 1) * c - sq);
    }
};
} // namespace baseline10
