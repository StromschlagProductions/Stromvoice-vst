// Frozen v1.0 361c78e; only namespace/include names changed. AGPL-3.0.
// Copyright (C) 2026 Stromschlag Audio. AGPL-3.0.
// Independent causal differential-envelope sustain attenuation. No room model or LEARN dependency.
#pragma once
#include "Baseline10VoiceCommon.h"
namespace baseline10
{
class Sustain
{
  public:
    static double drive(double percent) noexcept
    {
        const double p = std::clamp(percent * .01, 0.0, 1.0);
        // Monotone concave curve: new 50%=old 75%; top has 12% additional dB-depth reserve.
        return p * (1.88 - .76 * p);
    }
    void prepare(double sr) noexcept
    {
        fastAttack = pole(.5, sr);
        fastRelease = pole(16, sr);
        slowAttack = pole(18, sr);
        slowRelease = pole(90, sr);
        close = pole(4, sr);
        open = pole(.35, sr);
        fast = slow = hfFast = hfSlow = 0;
        for (auto &f : hf)
        {
            f.reset();
            f.c = highpass(sr, std::min(2500., sr * .3));
        }
        amplitude = 1;
    }
    void tick(const double *input, double *output, double percent) noexcept
    {
        // Linked stereo power is invariant under channel polarity; no cancellation in the detector.
        const double power = (input[0] * input[0] + input[1] * input[1]) * .5;
        fast = follow(fast, power, fastAttack, fastRelease);
        slow = follow(slow, power, slowAttack, slowRelease);
        // Dimensionless differential envelope: scale invariant above the numerical floor.
        // Rectifying only its falling side preserves attacks without generating positive gain.
        // Bounded spectral protection: a newly dominant HF component may be a quiet fricative.
        // Compare its relative decay with the full-band decay, never an absolute noise threshold.
        // Even maximum protection still permits 8 dB reduction; it cannot switch sustain off.
        double highPower = 0;
        for (int c = 0; c < 2; ++c)
        {
            double high = hf[size_t(c)].tick(input[c]);
            highPower += high * high * .5;
        }
        hfFast = follow(hfFast, highPower, fastAttack, fastRelease);
        hfSlow = follow(hfSlow, highPower, slowAttack, slowRelease);
        const double highFall = 10 * std::log10((hfSlow + 1e-30) / (hfFast + 1e-30));
        const double fallDb = 10 * std::log10((slow + 1e-30) / (fast + 1e-30));
        const double contrast = std::clamp((fallDb - highFall - 1) / 5, 0., 1.);
        const double fraction = std::clamp((hfFast / (fast + 1e-30) - .12) / .28, 0., 1.);
        const double limit = 24 - 16 * contrast * fraction;
        const double reduction = std::min(limit, kneeAbove(fallDb, .5, 1) * 1.5) * drive(percent);
        const double target = gain(-reduction);
        amplitude = target + (target < amplitude ? close : open) * (amplitude - target);
        for (int c = 0; c < 2; ++c)
            // Envelopes stay warm at zero; neutral audio is bit exact, independent of their state.
            output[c] = percent == 0 ? input[c] : input[c] * amplitude;
    }
    double currentGain() const noexcept
    {
        return amplitude;
    }

  private:
    double fastAttack = 0, fastRelease = 0, slowAttack = 0, slowRelease = 0;
    std::array<Filter, 2> hf;
    double hfFast = 0, hfSlow = 0;
    double close = 0, open = 0, fast = 0, slow = 0, amplitude = 1;
};
} // namespace baseline10
