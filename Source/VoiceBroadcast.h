// Copyright (C) 2026 Stromschlag Audio. AGPL-3.0.
// Causal speech tone and bounded phrase leveling. No audio delay, lookahead, saturation or limiter.
#pragma once
#include "VoiceDeesser.h"
namespace voice
{
class Broadcast
{
  public:
    static constexpr int toneStages = 5;
    bool peakEnabled = true; // Internal comparison only, not a host parameter.
    struct Reading
    {
        double rider = 0, body = 0, peak = 0, makeup = 0, deess = 0, before = 0, after = 0, control = 0;
    };
    void prepare(double rate, const Profile &p) noexcept
    {
        sr = rate;
        profile = p;
        phase = 0;
        speechSamples = 0;
        voiceHold = 0;
        history = {};
        correlations = {};
        delayedPowers = {};
        historyAt = 0;
        correlationPower = periodicity = 0;
        for (int k = 0; k < 40; ++k)
            lags[size_t(k)] = std::clamp(int(std::round(sr / (60 * std::pow(400. / 60, k / 39.)))), 2, 16383);
        periodicSamples = 0;
        correlationPole = pole(35, sr);
        bandPower = {};
        gatePower = rmsPower = peakEnvelope = rider = bodyReduction = peakReduction = speechMix = 0;
        filters = {};
        detectors = {};
        detectorCoeffs = {};
        const double centers[6]{190, 1000, 400, 1050, 2800, 6500};
        for (int k = 0; k < 6; ++k)
            detectorCoeffs[size_t(k)] = bandpass(sr, std::min(centers[k], sr * .36), k == 1 ? .45 : .7);
        for (auto &s : tone)
            s.prepare(sr, 900, 0);
        bandA = pole(35, sr);
        bandR = pole(220, sr);
        rmsA = pole(20, sr);
        rmsR = pole(160, sr);
        gateA = pole(8, sr);
        gateR = pole(70, sr);
        speechA = pole(15, sr);
        speechR = pole(90, sr);
        riderA = pole(1800, sr);
        riderR = pole(450, sr);
        peakA = pole(.2, sr);
        peakR = pole(35, sr);
        fastA = pole(.25, sr);
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 6; ++k)
                detectors[size_t(c)][size_t(k)].c = detectorCoeffs[size_t(k)];
        deHz.prepare(sr, 250, p.v[Profile::DeessHz]);
        bodyHz.prepare(sr, 250, std::clamp(p.v[Profile::BodyHz], 140., 220.));
        mudHz.prepare(sr, 250, std::clamp(p.v[Profile::MudHz], 280., 600.));
        presenceHz.prepare(sr, 250, std::clamp(p.v[Profile::PresenceHz], 2200., 3400.));
        referenceRms.prepare(sr, 250,
                             p.v[Profile::Valid] > .5 ? std::clamp(p.v[Profile::Rms50], -35., -14.) : -23.);
        deesser.prepare(sr);
        setProfile(p);
        updateFilters(0);
    }
    void setProfile(const Profile &p) noexcept
    {
        profile = p;
        deHz.target = p.v[Profile::DeessHz];
        bodyHz.target = std::clamp(p.v[Profile::BodyHz], 140., 220.);
        mudHz.target = std::clamp(p.v[Profile::MudHz], 280., 600.);
        presenceHz.target = std::clamp(p.v[Profile::PresenceHz], 2200., 3400.);
        referenceRms.target = p.v[Profile::Valid] > .5 ? std::clamp(p.v[Profile::Rms50], -35., -14.) : -23.;
    }
    const std::array<Coeff, toneStages> &coefficients() const noexcept
    {
        return coeffs;
    }
    // Test hook: true when no decaying correlation state is stuck at a tiny nonzero value.
    bool detectorsAtRest() const noexcept
    {
        for (int k = 0; k < 40; ++k)
            if (correlations[size_t(k)] != 0 || delayedPowers[size_t(k)] != 0)
                return false;
        return correlationPower == 0;
    }
    Reading reading() const noexcept
    {
        return last;
    }
    void tick(const double *input, double *output, int channels, double enhance, double dynamics,
              double speechLevel, double activityFloor, double inputOffset, bool toneOn = true,
              bool deessOn = true) noexcept
    {
        deHz.tick();
        bodyHz.tick();
        mudHz.tick();
        presenceHz.tick();
        referenceRms.tick();
        const double en = std::clamp(enhance, 0., 1.), d = std::clamp(dynamics, 0., 1.);
        const double gate = std::max({activityFloor + 3, profile.v[Profile::NoiseMeasured] + inputOffset + 10,
                                      profile.v[Profile::Valid] > .5 ? -110. : -48.});
        double power = 0;
        for (int c = 0; c < channels; ++c)
        {
            power += input[c] * input[c] / channels;
            for (int k = 0; k < 6; ++k)
            {
                const double b = detectors[size_t(c)][size_t(k)].tick(input[c]);
                // The linked energy is accumulated before its envelope update below.
                instantaneous[size_t(k)] += b * b / channels;
            }
        }
        double voiceSample = input[0];
        if (channels > 1 && std::abs(input[1]) > std::abs(voiceSample))
            voiceSample = input[1];
        correlationPower =
            voiceSample * voiceSample + correlationPole * (correlationPower - voiceSample * voiceSample);
        for (int k = 0; k < 40; ++k)
        {
            const double past = history[size_t((historyAt - lags[size_t(k)] + 16384) & 16383)];
            const double product = voiceSample * past, delayed = past * past;
            correlations[size_t(k)] = product + correlationPole * (correlations[size_t(k)] - product);
            delayedPowers[size_t(k)] = delayed + correlationPole * (delayedPowers[size_t(k)] - delayed);
        }
        // Decaying correlations must reach true zero in digital silence, not linger as denormals.
        if (correlationPower < 1e-30)
            correlationPower = 0;
        for (int k = 0; k < 40; ++k)
        {
            if (std::abs(correlations[size_t(k)]) < 1e-30)
                correlations[size_t(k)] = 0;
            if (delayedPowers[size_t(k)] < 1e-30)
                delayedPowers[size_t(k)] = 0;
        }
        history[size_t(historyAt)] = voiceSample;
        historyAt = (historyAt + 1) & 16383;
        for (int k = 0; k < 6; ++k)
        {
            bandPower[size_t(k)] = follow(bandPower[size_t(k)], instantaneous[size_t(k)], bandA, bandR);
            instantaneous[size_t(k)] = 0;
        }
        gatePower = follow(gatePower, power, gateA, gateR);
        const bool speech = speechLevel > gate + 3 && db(std::sqrt(gatePower + 1e-30)) > gate - 6;
        speechSamples = speech ? std::min(speechSamples + 1, int(sr)) : 0;
        periodicSamples = periodicity > .55 ? std::min(periodicSamples + 1, int(sr * .1))
                                            : std::max(0, periodicSamples - 2);
        if (periodicSamples > int(sr * .03) && speech)
            voiceHold = int(sr * .16);
        else if (voiceHold > 0)
            --voiceHold;
        speechMix = follow(speechMix, speechLevel > gate && voiceHold > 0 ? 1. : 0., speechA, speechR);
        if ((phase++ % 64) == 0)
        {
            for (int k = 0; k < 6; ++k)
                for (int c = 0; c < 2; ++c)
                    detectors[size_t(c)][size_t(k)].c = detectorCoeffs[size_t(k)];
            periodicity = 0;
            for (int k = 0; k < 40; ++k)
                periodicity =
                    std::max(periodicity, correlations[size_t(k)] /
                                              std::sqrt(correlationPower * delayedPowers[size_t(k)] + 1e-30));
            // Adapt only on sustained, predominantly voiced activity, not each S burst or pause.
            if (periodicSamples > int(sr * .02) && speechSamples > int(sr * .08) &&
                bandPower[5] < bandPower[1] * .3)
            {
                const auto ratio = [&](int a, int b)
                { return 10 * std::log10((bandPower[size_t(a)] + 1e-25) / (bandPower[size_t(b)] + 1e-25)); };
                const bool learned = profile.v[Profile::Valid] > .5;
                const double body = std::clamp((0 - ratio(0, 1)) * .24, -2.2, 2.4);
                const double mud = -std::clamp((ratio(2, 1) + 2) * .24, 0., 3.0);
                const double nasal = -std::clamp((ratio(3, 1) + 1) * .32, 0., 2.2);
                const double presence = std::clamp((-4 - ratio(4, 1)) * .30, 0., 2.8);
                const double air = std::clamp((-22 - ratio(5, 1)) * .07, 0., .9);
                tone[0].target =
                    body * .85 + (learned ? std::clamp(profile.v[Profile::Body] * .25, -.6, .6) : 0);
                tone[1].target =
                    mud * .85 + (learned ? std::clamp(profile.v[Profile::Mud] * .15, -.5, 0.) : 0);
                tone[2].target = nasal;
                tone[3].target = presence;
                tone[4].target = air;
            }
            bodyA = pole(24 - 12 * d, sr);
            bodyR = pole(150 + 12 * std::min(6., bodyReduction), sr);
            fastR = pole(55 + 5 * std::min(6., peakReduction), sr);
            updateFilters(toneOn ? en : 0);
            deesser.configure(float(deHz.value), 12000);
        }
        for (auto &t : tone)
            t.tick();
        std::array<double, 2> shaped{}, deessed{};
        double before = 0, after = 0;
        for (int c = 0; c < channels; ++c)
        {
            double x = input[c];
            for (int k = 0; k < toneStages; ++k)
                x = filters[size_t(c)][size_t(k)].tick(x);
            shaped[size_t(c)] = en == 0 || !toneOn ? input[c] : x;
            before += shaped[size_t(c)] * shaped[size_t(c)];
        }
        deesser.tick(shaped.data(), deessed.data(), channels,
                     deessOn ? NaturalDeesser::amountForEnhance(en * 100) : 0);
        double p = 0, peak = 0;
        for (int c = 0; c < channels; ++c)
        {
            p += deessed[size_t(c)] * deessed[size_t(c)] / channels;
            peak = std::max(peak, std::abs(deessed[size_t(c)]));
            after += deessed[size_t(c)] * deessed[size_t(c)];
        }
        rmsPower = follow(rmsPower, p, rmsA, rmsR);
        peakEnvelope = follow(peakEnvelope, peak, peakA, peakR);
        // A fixed reference, never a peak-normalizer target. Optional LEARN supplies a speech median.
        const double reference = std::clamp(referenceRms.value + inputOffset, -35., -14.);
        const bool phrase =
            periodicity > .55 && speechSamples > int(sr * .12) && bandPower[5] < bandPower[1] * .5;
        // Hold the estimate across consonants/pauses; gate its application instead of chasing noise.
        const double target = d == 0   ? 0
                              : phrase ? std::clamp(reference - db(std::sqrt(rmsPower + 1e-30)), -6., 4.) * d
                                       : rider;
        const double candidate = follow(rider, target, riderA, riderR);
        // Raising quieter phrases is deliberately slower than reducing loud ones.
        rider += std::clamp(candidate - rider, -2. / sr, .7 / sr);
        const double appliedRider = d == 0 ? 0 : std::clamp(rider, -6 * d, 4 * d) * speechMix;
        const double threshold = reference - (3 + 6 * d), ratio = 1 + 3 * d;
        const double bodyTarget =
            d == 0 ? 0
                   : std::min(18., kneeAbove(db(std::sqrt(rmsPower + 1e-30)) + appliedRider, threshold, 6) *
                                       (1 - 1 / ratio));
        bodyReduction = follow(bodyReduction, bodyTarget, bodyA, bodyR);
        const double peakThreshold = std::min(-8., reference + 10) - 3 * d;
        const double peakTarget =
            d == 0 || !peakEnabled
                ? 0
                : std::min(6., kneeAbove(db(peakEnvelope) + appliedRider - bodyReduction, peakThreshold, 4) *
                                   (1 - 1 / (1 + 7 * d)));
        peakReduction = follow(peakReduction, peakTarget, fastA, fastR);
        const double predicted = kneeAbove(reference, threshold, 6) * (1 - 1 / ratio);
        const double baseMakeup = std::min(5.5 * d, predicted * .8);
        const double makeup =
            d == 0 ? 0 : baseMakeup * speechMix + std::min(baseMakeup, bodyReduction * .8) * (1 - speechMix);
        const double reduction = d == 0 ? 0 : bodyReduction + peakReduction;
        const double amplitude = gain(appliedRider + makeup - reduction);
        for (int c = 0; c < channels; ++c)
            output[c] = (en == 0 ? input[c] : deessed[size_t(c)]) * amplitude;
        last = {appliedRider,
                d == 0 ? 0 : bodyReduction,
                d == 0 ? 0 : peakReduction,
                makeup,
                before > 1e-24 ? std::clamp(10 * std::log10(before / std::max(after, 1e-24)), 0., 14.) : 0,
                before,
                after,
                deesser.controlReductionDb()};
    }

  private:
    Profile profile;
    double sr = 48000;
    uint64_t phase = 0;
    int speechSamples = 0, voiceHold = 0;
    std::array<std::array<Filter, toneStages>, 2> filters{};
    std::array<std::array<Filter, 6>, 2> detectors{};
    std::array<Coeff, 6> detectorCoeffs{};
    std::array<double, 6> bandPower{}, instantaneous{};
    std::array<Smooth, toneStages> tone{};
    std::array<Coeff, toneStages> coeffs{};
    NaturalDeesser deesser;
    Smooth deHz, bodyHz, mudHz, presenceHz, referenceRms;
    double gatePower = 0, rmsPower = 0, peakEnvelope = 0, rider = 0, bodyReduction = 0, peakReduction = 0,
           speechMix = 0;
    double gateA = 0, gateR = 0, bandA = 0, bandR = 0, rmsA = 0, rmsR = 0, speechA = 0, speechR = 0,
           riderA = 0, riderR = 0, peakA = 0, peakR = 0, bodyA = 0, bodyR = 0, fastA = 0, fastR = 0;
    std::array<double, 16384> history{}; // Past samples for CONTROL ONLY; never an audio output path.
    std::array<double, 40> correlations{}, delayedPowers{};
    std::array<int, 40> lags{};
    int historyAt = 0, periodicSamples = 0;
    double correlationPole = 0, correlationPower = 0, periodicity = 0;
    Reading last;
    void updateFilters(double en) noexcept
    {
        const double amount = std::pow(en, .85);
        coeffs = {peak(sr, bodyHz.value, tone[0].value * amount, .75),
                  peak(sr, mudHz.value, tone[1].value * amount, .85),
                  peak(sr, 1050, tone[2].value * amount, 1.4),
                  peak(sr, presenceHz.value, tone[3].value * amount, .85),
                  shelf(sr, 7500, tone[4].value * amount, true)};
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < toneStages; ++k)
                filters[size_t(c)][size_t(k)].c = coeffs[size_t(k)];
    }
};
} // namespace voice
