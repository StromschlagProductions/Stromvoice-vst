// Research only. No product integration or perceptual acceptance implied.
#pragma once
#include "VoiceCommon.h"
namespace room_prototype
{
class Sustain
{
    double sr = 48000;
    voice::Filter low, upper;
    std::array<double, 3> fast{}, slow{}, reduction{}, previous{};
    std::array<int, 3> hold{};
    double fa = 0, fr = 0, sa = 0, srPole = 0, ga = 0, gr = 0;
    bool multi = false;

  public:
    void prepare(double rate, bool multiband)
    {
        sr = rate;
        multi = multiband;
        low.c = voice::shelf(sr, 500, 0, false);
        upper.c = low.c;
        // Complementary first-order partitions; the gains sum to an exact current-sample path at unity.
        auto lp = [&](double hz)
        {
            const double k = std::tan(voice::pi * hz / sr), d = 1 + k;
            return voice::Coeff{k / d, k / d, 0, (k - 1) / d, 0};
        };
        low.c = lp(500);
        upper.c = lp(3200);
        low.reset();
        upper.reset();
        fast.fill(0);
        slow.fill(0);
        reduction.fill(0);
        previous.fill(0);
        hold.fill(0);
        fa = voice::pole(.5, sr);
        fr = voice::pole(8, sr);
        sa = voice::pole(20, sr);
        srPole = voice::pole(140, sr);
        ga = voice::pole(6, sr);
        gr = voice::pole(1, sr);
    }
    double tick(double x, double amount)
    {
        double a = low.tick(x), rest = x - a, b = upper.tick(rest);
        std::array<double, 3> bands =
            multi ? std::array<double, 3>{a, b, rest - b} : std::array<double, 3>{x, 0, 0};
        double result = x;
        for (int j = 0; j < (multi ? 3 : 1); ++j)
        {
            double power = bands[j] * bands[j];
            fast[j] = voice::follow(fast[j], power, fa, fr);
            slow[j] = voice::follow(slow[j], power, sa, srPole);
            // New band attacks reopen promptly, including quiet attacks. No absolute gate threshold.
            if (fast[j] > previous[j] * 1.18 && fast[j] > slow[j] * .03)
                hold[j] = int(sr * .025);
            else if (hold[j] > 0)
                --hold[j];
            previous[j] = fast[j];
            const double decay = -10 * std::log10(std::max(1e-20, fast[j]) / std::max(1e-20, slow[j]));
            double target = hold[j] ? 0 : std::clamp((decay - 3) * .65, 0., multi ? (j == 0 ? 3. : 6.) : 6.);
            reduction[j] = voice::follow(reduction[j], target, ga, gr);
            result += (voice::gain(-reduction[j] * amount * .01) - 1) * bands[j];
        }
        return amount == 0 ? x : voice::safe(result);
    }
};
} // namespace room_prototype
