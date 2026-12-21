// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0. Shared causal control law for audio and LEARN replay.
#pragma once
#include "VoiceCommon.h"
namespace voice
{
inline double activityFraction(double level, double floor) noexcept
{
    const double x = std::clamp((level - floor) / 6, 0.0, 1.0);
    return x * x * (3 - 2 * x);
}
struct Compression
{
    double slow = 0, fast = 0, sr = 48000, a = 0, r = 0, fa = 0, fr = 0;
    uint64_t phase = 0;
    void prepare(double rate) noexcept
    {
        sr = rate;
        slow = fast = 0;
        phase = 0;
    }
    double tick(double level, double peak, double d, double threshold, double fastThreshold,
                int step = 1) noexcept
    {
        if (phase % 32 == 0 || step > 1)
        {
            a = pole(8 - 4 * d, sr / step);
            r = pole(90 + 15 * std::min(10.0, slow), sr / step);
            fa = pole(.35, sr / step);
            fr = pole(45 + 5 * std::min(6.0, fast), sr / step);
        }
        phase += uint64_t(step);
        const double ratio = 1 + 3.5 * d, peakRatio = 1 + 7 * d;
        const double target =
            std::min(24.0, kneeAbove(level, threshold + (.5 - d) * 12, 8) * (1 - 1 / ratio));
        slow = follow(slow, target, a, r);
        // The fast stage only sees what the slow stage leaves over. Summing two reductions of the same
        // level would exceed a 1:1 slope and make louder speech quieter than normal speech.
        const double peakTarget =
            std::min(9.0, kneeAbove(peak - slow, fastThreshold + (.5 - d) * 8, 5) * (1 - 1 / peakRatio));
        fast = follow(fast, peakTarget, fa, fr);
        return slow + fast;
    }
};
// Up to v1.1 both stages reduced the same input level. Their excess reduction was learned into the makeup
// knots. Estimate it at a typical loud-speech operating point and remove it, so that calibrated projects
// keep their loudness without a new LEARN pass.
inline void Profile::migrateDynamics() noexcept
{
    if (v[Valid] < .5)
        return;
    const double level = .5 * (v[Rms50] + v[Rms90]), peakLevel = v[Peak80];
    for (int knot = 1; knot <= 4; ++knot)
    {
        const double d = knot * .25, ratio = 1 + 3.5 * d, peakRatio = 1 + 7 * d;
        const double slow =
            std::min(24., kneeAbove(level, v[Comp] + (.5 - d) * 12, 8) * (1 - 1 / ratio));
        const double threshold = v[FastComp] + (.5 - d) * 8, slope = 1 - 1 / peakRatio;
        const double before = std::min(9., kneeAbove(peakLevel, threshold, 5) * slope);
        const double after = std::min(9., kneeAbove(peakLevel - slow, threshold, 5) * slope);
        auto &makeup = v[size_t(Makeup25 + knot - 1)];
        makeup = std::clamp(makeup - (before - after), 0., 14.);
    }
}
} // namespace voice
