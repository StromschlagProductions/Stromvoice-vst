// Isolated research: causal delayed NLMS prediction, not a released De-Reverb stage.
#pragma once
#include "VoiceCommon.h"
#include <vector>
namespace room_prototype
{
class DelayedPrediction
{
    std::vector<double> history, weights;
    size_t pos = 0, delay = 0;
    double previous = 0, zcr = 0, zPole = 0;
    bool protect = false;

  public:
    void prepare(double sr, bool voiceProtection)
    {
        delay = size_t(std::lround(sr * .005));
        weights.assign(size_t(std::lround(sr * .012)), 0);
        history.assign(delay + weights.size() + 2, 0);
        pos = 0;
        previous = zcr = 0;
        zPole = voice::pole(10, sr);
        protect = voiceProtection;
    }
    double tick(double x, double amount)
    {
        zcr = (x * previous < 0 ? 1. : 0.) * (1 - zPole) + zcr * zPole;
        previous = x;
        double prediction = 0, power = 1e-10;
        for (size_t k = 0; k < weights.size(); ++k)
        {
            double past = history[(pos + history.size() - delay - k) % history.size()];
            prediction += weights[k] * past;
            power += past * past;
        }
        double strength = protect ? std::clamp((zcr - .06) / .08, 0., 1.) : 1.;
        double error = x - prediction, norm = 0;
        for (size_t k = 0; k < weights.size(); ++k)
        {
            double past = history[(pos + history.size() - delay - k) % history.size()];
            weights[k] = .999995 * weights[k] + .01 * strength * error * past / power;
            norm += std::abs(weights[k]);
        }
        if (norm > .8)
            for (auto &w : weights)
                w *= .8 / norm;
        history[pos] = x;
        pos = (pos + 1) % history.size();
        return amount == 0 ? x : voice::safe(x - amount * .01 * strength * prediction);
    }
};
} // namespace room_prototype
