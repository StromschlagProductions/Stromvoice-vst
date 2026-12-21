// Frozen v1.0 361c78e; only namespace/include names changed. AGPL-3.0.
// Stromvoice causal R1 sustain processing. Copyright (C) 2026 Stromschlag Audio. AGPL-3.0.
// Legacy v0.4 reference only; current Stromvoice uses VoiceEcho.h. No code change to this R1 reference.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace dereverb
{
enum class Method
{
    Sustain,
    ProtectedSustain,
    MultiSustain,
    Modulation,
    DecayQualified,
    LatePower,
    Prediction,
    Frozen
};
inline Method method(const std::string &s)
{
    if (s == "sustain")
        return Method::Sustain;
    if (s == "protected")
        return Method::ProtectedSustain;
    if (s == "multisustain")
        return Method::MultiSustain;
    if (s == "modulation")
        return Method::Modulation;
    if (s == "decay")
        return Method::DecayQualified;
    if (s == "latepower")
        return Method::LatePower;
    if (s == "prediction")
        return Method::Prediction;
    return Method::Frozen;
}
inline double pole(double ms, double sr)
{
    return std::exp(-1000.0 / (ms * sr));
}
inline double follow(double old, double value, double attack, double release)
{
    const double result = value + (value > old ? attack : release) * (old - value);
    return std::abs(result) < 1e-25 ? 0 : result; // numerical denormal floor, not a speech gate
}

class Prototype
{
  public:
    static constexpr int bands = 7;
    void prepare(double rate, int channels, Method type)
    {
        sr = rate;
        ch = channels;
        mode = type;
        counter = 0;
        fastAttack = pole(2, sr);
        fastRelease = pole(16, sr);
        slowAttack = pole(45, sr);
        slowRelease = pole(120, sr);
        open = pole(.6, sr);
        close = pole(12, sr);
        const double cutoffs[] = {160, 400, 900, 1800, 3600, 7200};
        for (int k = 0; k < bands - 1; ++k)
            lpCoefficient[k] =
                1 - std::exp(-2 * 3.14159265358979323846 * std::min(cutoffs[k], sr * .43) / sr);
        lowpass = {};
        fast = {};
        slow = {};
        gain = {};
        historyDb = {};
        evidence = {};
        rt60.fill(.45);
        gain.fill(1);
        fixed.fill(1);
        amount = 0;
        historyIndex = 0;
        historyCount = 0;
        pitchHistory.fill(0);
        pitchPosition = pitchCount = pitchClock = 0;
        pitchLowpass = pitchConfidence = 0;
        pitchStep = std::max(1, static_cast<int>(std::lround(sr / 4000)));
        pitchCoefficient = 1 - std::exp(-2 * 3.14159265358979323846 * 1200 / sr);
        broadbandFast = broadbandSlow = broadbandGain = 0;
        broadbandGain = 1;
        hold.fill(0);
        period = std::max(1, static_cast<int>(std::lround(sr * .02)));
        taps = std::clamp(static_cast<int>(std::lround(sr * .008)), 64, 512);
        delay = std::max(1, static_cast<int>(std::lround(sr * .016)));
        size_t size = 1;
        while (size < static_cast<size_t>(delay + taps + 1))
            size *= 2;
        mask = size - 1;
        position = 0;
        for (int c = 0; c < 2; ++c)
        {
            past[c].assign(size, 0);
            weights[c].assign(taps, 0);
        }
    }
    void setAmount(double percent)
    {
        amount = std::clamp(percent * .01, 0., 1.);
    }
    void setFrozen(const std::array<double, bands> &values)
    {
        fixed = values;
    }
    const std::array<double, bands> &gains() const
    {
        return gain;
    }
    const std::array<double, bands> &decayTimes() const
    {
        return rt60;
    }
    const std::array<double, bands> &confidence() const
    {
        return evidence;
    }

    void tick(const double *input, double *output)
    {
        if (mode == Method::Prediction)
        {
            predict(input, output);
            return;
        }
        if (mode == Method::Sustain || mode == Method::ProtectedSustain || mode == Method::MultiSustain)
            updatePitch(input);
        double split[2][bands]{};
        for (int c = 0; c < ch; ++c)
        {
            double previous = 0;
            for (int k = 0; k < bands - 1; ++k)
            {
                double &state = lowpass[c][k];
                state += lpCoefficient[k] * (input[c] - state);
                if (std::abs(state) < 1e-25)
                    state = 0;
                split[c][k] = state - previous;
                previous = state;
            }
            split[c][bands - 1] = input[c] - previous;
        }
        for (int k = 0; k < bands; ++k)
        {
            double power = 0;
            for (int c = 0; c < ch; ++c)
                power += split[c][k] * split[c][k] / ch;
            fast[k] = follow(fast[k], power, fastAttack, fastRelease);
            slow[k] = follow(slow[k], power, slowAttack, slowRelease);
        }
        if (mode == Method::Sustain || mode == Method::ProtectedSustain)
        {
            double power = 0;
            for (int c = 0; c < ch; ++c)
                power += input[c] * input[c] / ch;
            broadbandFast = follow(broadbandFast, power, fastAttack, fastRelease);
            broadbandSlow = follow(broadbandSlow, power, slowAttack, slowRelease);
            if (mode == Method::ProtectedSustain)
                for (int k = 3; k < bands; ++k)
                {
                    const bool onset = fast[k] > slow[k] * 1.6 && fast[k] > .015 * broadbandFast;
                    const bool spectralChange = fast[k] / std::max(1e-24, broadbandFast) >
                                                    1.5 * slow[k] / std::max(1e-24, broadbandSlow) &&
                                                fast[k] > .06 * broadbandFast;
                    if ((onset || spectralChange) && broadbandFast > 1e-22)
                        hold[0] = static_cast<int>(sr * .10);
                }
            const double reduction = sustainReduction(broadbandFast, broadbandSlow, 0);
            const double target = std::pow(10., -amount * reduction / 20);
            broadbandGain = follow(broadbandGain, target, open, close);
            gain.fill(broadbandGain);
            for (int c = 0; c < ch; ++c)
                output[c] = amount == 0 ? input[c] : broadbandGain * input[c];
            return;
        }
        if (++counter >= period)
        {
            counter = 0;
            updateDecay();
        }
        for (int k = 0; k < bands; ++k)
        {
            // Signal-relative operation: no absolute gate/noise threshold.
            const double maxReduction = k < 2 ? 4.0 : 10.0;
            const double fall = 10 * std::log10(std::max(1e-24, slow[k]) / std::max(1e-24, fast[k]));
            double reduction = std::clamp((fall - 1.5) * .85, 0., maxReduction);
            if (mode == Method::MultiSustain)
                reduction = sustainReduction(fast[k], slow[k], k);
            if (mode == Method::DecayQualified)
                reduction *= evidence[k];
            if (mode == Method::LatePower)
            {
                // Causal late-power proxy. No claim that slow energy uniquely identifies room energy.
                const double lateFraction = std::clamp(.65 * slow[k] / std::max(1e-24, fast[k]), 0., .94);
                reduction = std::min(maxReduction, -10 * std::log10(1 - amount * lateFraction));
            }
            else
                reduction *= amount;
            const double target = mode == Method::Frozen ? fixed[k] : std::pow(10., -reduction / 20);
            gain[k] = mode == Method::Frozen ? target : follow(gain[k], target, open, close);
        }
        for (int c = 0; c < ch; ++c)
        {
            // Entire processed output is the sum of causal bands. No delayed wet path/dry masking.
            double y = 0;
            for (int k = 0; k < bands; ++k)
                y += gain[k] * split[c][k];
            output[c] = amount == 0 && mode != Method::Frozen ? input[c] : y;
        }
    }

  private:
    double sustainReduction(double f, double s, int band)
    {
        if (f > s * 1.6 && f > 1e-22)
            hold[band] = static_cast<int>(sr * .10);
        else if (hold[band] > 0)
            --hold[band];
        const double fall = 10 * std::log10(std::max(1e-24, s) / std::max(1e-24, f));
        const double protection = std::clamp((pitchConfidence - .45) / .30, 0., 1.);
        return hold[band] > 0 ? 0 : std::clamp((fall - 1.5) * .85, 0., 6.) * (1 - protection);
    }
    void updatePitch(const double *input)
    {
        // A past-only periodicity guard for fading voiced endings. Control data only.
        // 4kHz control-rate,96 previous samples; no resampling in the audible path.
        double mono = 0;
        for (int c = 0; c < ch; ++c)
            mono += input[c] / ch;
        if (ch == 2 && std::abs(mono) < .1 * std::abs(input[0]))
            mono = input[0];
        pitchLowpass += pitchCoefficient * (mono - pitchLowpass);
        if (std::abs(pitchLowpass) < 1e-25)
            pitchLowpass = 0;
        if (++pitchClock < pitchStep)
            return;
        pitchClock = 0;
        pitchHistory[pitchPosition] = pitchLowpass;
        pitchPosition = (pitchPosition + 1) & 255;
        ++pitchCount;
        if ((pitchCount & 15) != 0 || pitchCount < 160)
            return;
        double best = 0;
        const double controlRate = sr / pitchStep;
        const int lo = std::max(2, static_cast<int>(controlRate / 400)),
                  hi = std::min(100, static_cast<int>(controlRate / 75));
        for (int lag = lo; lag <= hi; ++lag)
        {
            double a = 1e-24, b = 1e-24, cross = 0;
            for (int j = 0; j < 96; ++j)
            {
                const double x = pitchHistory[(pitchPosition - 1 - j) & 255],
                             y = pitchHistory[(pitchPosition - 1 - j - lag) & 255];
                a += x * x;
                b += y * y;
                cross += x * y;
            }
            best = std::max(best, cross / std::sqrt(a * b));
        }
        pitchConfidence += .35 * (best - pitchConfidence);
    }
    void updateDecay()
    {
        for (int k = 0; k < bands; ++k)
            historyDb[k][historyIndex] = 10 * std::log10(std::max(1e-24, fast[k]));
        historyIndex = (historyIndex + 1) % 8;
        historyCount = std::min(8, historyCount + 1);
        if (historyCount < 8)
            return;
        for (int k = 0; k < bands; ++k)
        {
            double mean = 0, slope = 0, error = 0;
            for (int j = 0; j < 8; ++j)
                mean += historyDb[k][(historyIndex + j) % 8] / 8;
            for (int j = 0; j < 8; ++j)
                slope += (j - 3.5) * historyDb[k][(historyIndex + j) % 8] / 42;
            for (int j = 0; j < 8; ++j)
            {
                const double e = historyDb[k][(historyIndex + j) % 8] - mean - slope * (j - 3.5);
                error += e * e / 8;
            }
            const double dbPerSecond = slope / .02;
            const bool plausible =
                dbPerSecond < -15 && dbPerSecond > -240 && error < 1.5 * 1.5 && mean > -180;
            evidence[k] += (plausible ? .35 : .20) * ((plausible ? 1. : 0.) - evidence[k]);
            if (plausible)
                rt60[k] += .15 * (std::clamp(-60 / dbPerSecond, .25, 2.) - rt60[k]);
        }
    }
    void predict(const double *input, double *output)
    {
        for (int c = 0; c < ch; ++c)
        {
            double prediction = 0, norm = 1e-12;
            for (int j = 0; j < taps; ++j)
            {
                const double ref = past[c][(position - delay - j) & mask];
                prediction += weights[c][j] * ref;
                norm += ref * ref;
            }
            const double error = input[c] - prediction;
            const double update = .008 * error / norm;
            for (int j = 0; j < taps; ++j)
            {
                const double ref = past[c][(position - delay - j) & mask];
                weights[c][j] = std::clamp(weights[c][j] * .9999998 + update * ref, -.75, .75);
            }
            // Adaptive inverse filter: current sample minus predicted past-correlated component.
            output[c] = input[c] - amount * prediction;
            past[c][position] = input[c];
        }
        position = (position + 1) & mask;
    }
    double sr = 48000, amount = 0, fastAttack = 0, fastRelease = 0, slowAttack = 0, slowRelease = 0, open = 0,
           close = 0;
    int ch = 1, counter = 0, period = 960, historyIndex = 0, historyCount = 0, taps = 384, delay = 768;
    size_t mask = 0, position = 0;
    Method mode = Method::Modulation;
    std::array<double, bands - 1> lpCoefficient{};
    std::array<std::array<double, bands - 1>, 2> lowpass{};
    std::array<double, bands> fast{}, slow{}, gain{}, fixed{}, evidence{}, rt60{};
    std::array<std::array<double, 8>, bands> historyDb{};
    std::array<int, bands> hold{};
    std::array<double, 256> pitchHistory{};
    int pitchPosition = 0, pitchClock = 0, pitchStep = 12;
    std::uint64_t pitchCount = 0;
    double pitchCoefficient = 0;
    double pitchLowpass = 0, pitchConfidence = 0, broadbandFast = 0, broadbandSlow = 0, broadbandGain = 1;
    std::array<std::vector<double>, 2> past, weights;
};
} // namespace dereverb
