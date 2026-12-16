// Frozen v0.4 at 20391a9a301f029c8dd284c8c08fdd3de5bf24dd; namespace/include names only changed.
// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0. Shared causal control law for audio and LEARN replay.
#pragma once
#include "BaselineVoiceCommon.h"
namespace baseline04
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
        const double peakTarget =
            std::min(9.0, kneeAbove(peak, fastThreshold + (.5 - d) * 8, 5) * (1 - 1 / peakRatio));
        slow = follow(slow, target, a, r);
        fast = follow(fast, peakTarget, fa, fr);
        return slow + fast;
    }
};
} // namespace baseline04
