// Copyright (C) 2026 Stromschlag Audio. AGPL-3.0.
// Zero-latency sample-peak protection for the finished wet signal. No lookahead, no oversampling:
// inter-sample (true) peaks may lie slightly above the sample ceiling.
#pragma once
#include "VoiceCommon.h"
namespace voice
{
class PeakProtect
{
  public:
    static constexpr double kneeDb = -4, ceilingDb = -1;
    void prepare(double sr) noexcept
    {
        release = pole(60, sr);
        knee = voice::gain(kneeDb);
        span = voice::gain(ceilingDb) - knee;
        envelope = 0;
        lastGain = 1;
    }
    // Linked gain for the current sample. The envelope never lies below the current peak, and the curve
    // stays below the ceiling, so |x| * gain can never exceed it. Below the knee the gain is exactly 1.
    double tick(double peak) noexcept
    {
        envelope = std::max(peak, envelope * release);
        if (envelope < 1e-25)
            envelope = 0;
        if (envelope <= knee)
            return lastGain = 1;
        const double over = envelope - knee;
        return lastGain = (knee + span * over / (over + span)) / envelope;
    }
    double reductionDb() const noexcept
    {
        return lastGain >= 1 ? 0 : -db(lastGain);
    }

  private:
    double release = 0, knee = 1, span = 0, envelope = 0, lastGain = 1;
};
} // namespace voice
