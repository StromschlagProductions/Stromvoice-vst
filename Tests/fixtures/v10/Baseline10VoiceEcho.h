// Frozen v1.0 361c78e; only namespace/include names changed. AGPL-3.0.
// Legacy v0.5/v0.6 research and test reference; not used by current audio or LEARN.
// Copyright (C) 2026 Stromschlag Audio. AGPL-3.0. Past-only sparse echo estimation/inversion.
#pragma once
#include "Baseline10VoiceCommon.h"
#include <vector>
namespace baseline10
{
struct EchoEstimate
{
    double milliseconds = 0, coefficient = 0, confidence = 0;
};
// Worker only: independent past LEARN windows; no reference signal or future performance data.
inline EchoEstimate learnEcho(const std::vector<std::array<float, 2>> &audio, double sr, int channels,
                              double cutoff = 90)
{
    const int step = std::max(1, int(std::lround(sr / 8000.))), order = 16;
    const double rate = sr / step;
    const size_t width = size_t(std::lround(sr * .256));
    if (audio.size() < size_t(sr * 10) || width < 256)
        return {};
    auto sample = [&](size_t n)
    {
        double a = audio[n][0];
        if (channels == 1)
            return a;
        double b = audio[n][1], m = (a + b) * .5;
        return std::abs(m) < .1 * std::abs(a) ? a : m;
    };
    Filter globalHP1, globalHP2;
    globalHP1.c = highpass(sr, cutoff, hpQ1);
    globalHP2.c = highpass(sr, cutoff, hpQ2);
    double total = 0;
    for (size_t n = 0; n < audio.size(); ++n)
    {
        double a = globalHP2.tick(globalHP1.tick(sample(n)));
        total += a * a;
    }
    total /= audio.size();
    if (total < 1e-20)
        return {};
    const int radius = 16 * step;
    std::vector<double> kernel(size_t(2 * radius + 1));
    double sum = 0;
    for (int k = -radius; k <= radius; ++k)
    {
        double t = 2 * .45 / step * k;
        double sinc = k == 0 ? 1 : std::sin(pi * t) / (pi * t);
        double a = 2 * .45 / step * sinc * .5 * (1 + std::cos(pi * k / radius));
        kernel[size_t(k + radius)] = a;
        sum += a;
    }
    for (auto &a : kernel)
        a /= sum;
    struct Proposal
    {
        int bin, lag;
        double rho;
    };
    std::vector<Proposal> proposals;
    int eligible = 0;
    for (int window = 0; window < 40; ++window)
    {
        size_t start = size_t(double(audio.size() - width) * window / 39);
        std::vector<double> raw(width);
        double energy = 0;
        Filter hp1, hp2;
        hp1.c = globalHP1.c;
        hp2.c = globalHP2.c;
        size_t prefix = size_t(sr * .1), first = start > prefix ? start - prefix : 0;
        for (size_t n = first; n < start + width; ++n)
        {
            double a = hp2.tick(hp1.tick(sample(n)));
            if (n >= start)
            {
                raw[n - start] = a;
                energy += a * a;
            }
        }
        if (energy / width < total * .03)
            continue;
        std::vector<double> dec;
        for (int n = radius; n + radius < int(width); n += step)
        {
            double a = 0;
            for (int k = -radius; k <= radius; ++k)
                a += kernel[size_t(k + radius)] * raw[size_t(n + k)];
            dec.push_back(a);
        }
        double mean = 0;
        for (double a : dec)
            mean += a / dec.size();
        for (auto &a : dec)
            a -= mean;
        std::array<double, 17> correlation{}, a{}, next{};
        for (int k = 0; k <= order; ++k)
            for (size_t n = size_t(k); n < dec.size(); ++n)
                correlation[size_t(k)] += dec[n] * dec[n - size_t(k)];
        double error = correlation[0] * 1.00001;
        a[0] = 1;
        for (int k = 1; k <= order && error > correlation[0] * 1e-10; ++k)
        {
            double c = correlation[size_t(k)];
            for (int j = 1; j < k; ++j)
                c += a[size_t(j)] * correlation[size_t(k - j)];
            double reflection = std::clamp(-c / std::max(error, 1e-24), -.98, .98);
            next = a;
            next[size_t(k)] = reflection;
            for (int j = 1; j < k; ++j)
                next[size_t(j)] = a[size_t(j)] + reflection * a[size_t(k - j)];
            a = next;
            error *= 1 - reflection * reflection;
        }
        std::vector<double> white(dec.size() - 32);
        double whitePower = 0;
        for (size_t n = 32; n < dec.size(); ++n)
        {
            double y = dec[n];
            for (int j = 1; j <= order; ++j)
                y += a[size_t(j)] * dec[n - size_t(j)];
            white[n - 32] = y;
            whitePower += y * y;
        }
        if (whitePower < std::max(1e-24, correlation[0] * .005))
            continue; // do not infer a room from a held tone
        ++eligible;
        const int lo = int(std::lround(rate * .020)),
                  hi = std::min(int(std::lround(rate * .120)), int(white.size()) / 2);
        std::vector<double> scores(size_t(hi + 2), 0);
        for (int k = std::max(1, lo - 13); k <= hi + 1; ++k)
        {
            double c = 0, left = 1e-24, right = 1e-24;
            for (size_t n = size_t(k); n < white.size(); ++n)
            {
                c += white[n] * white[n - size_t(k)];
                left += white[n] * white[n];
                right += white[n - size_t(k)] * white[n - size_t(k)];
            }
            scores[size_t(k)] = c / std::sqrt(left * right);
        }
        int bestLag = 0;
        double best = 0;
        // Periodic voiced energy must not masquerade as an echo at a pitch multiple.
        int pitch = 0;
        double pitchCorrelation = 0;
        for (int lag = int(rate / 400); lag <= int(rate / 50); ++lag)
        {
            double c = 0;
            for (size_t n = size_t(lag); n < dec.size(); ++n)
                c += dec[n] * dec[n - size_t(lag)];
            if (c > pitchCorrelation)
            {
                pitchCorrelation = c;
                pitch = lag;
            }
        }
        const bool voiced = pitchCorrelation > correlation[0] * .6;
        for (int k = lo; k <= hi; ++k)
        {
            double strength = std::abs(scores[size_t(k)]);
            if (strength <= .22 || strength < std::abs(scores[size_t(k - 1)]) ||
                strength < std::abs(scores[size_t(k + 1)]))
                continue;
            const double multiple = pitch > 0 ? std::round(double(k) / pitch) : 0;
            // Control-rate pitch quantization accumulates at high multiples; include that uncertainty.
            if (voiced && pitch > 0 && std::abs(k - multiple * pitch) < rate * .0003 + .5 * multiple)
                continue;
            std::vector<double> near;
            for (int j = std::max(lo, k - 12); j <= std::min(hi, k + 12); ++j)
                if (std::abs(j - k) > 2)
                    near.push_back(std::abs(scores[size_t(j)]));
            if (near.empty())
                continue;
            std::sort(near.begin(), near.end());
            if (strength / (near[near.size() / 2] + .025) > 3 && strength > best)
            {
                best = strength;
                bestLag = k;
            }
        }
        if (bestLag == 0)
            continue;
        std::vector<double> full(width - size_t(32 * step));
        for (size_t n = size_t(32 * step); n < width; ++n)
        {
            double y = raw[n];
            for (int j = 1; j <= order; ++j)
                y += a[size_t(j)] * raw[n - size_t(j * step)];
            full[n - size_t(32 * step)] = y;
        }
        double strongest = 0, rho = 0;
        int lag = 0;
        for (int k = std::max(int(std::lround(sr * .020)), bestLag * step - step);
             k <= std::min(int(std::lround(sr * .120)), bestLag * step + step); ++k)
        {
            double cross = 0, p = 1e-24, q = 1e-24;
            for (size_t n = size_t(k); n < full.size(); ++n)
            {
                double x = full[n], y = full[n - size_t(k)];
                cross += x * y;
                p += x * x;
                q += y * y;
            }
            double c = cross / std::sqrt(p * q);
            if (std::abs(c) > strongest)
            {
                strongest = std::abs(c);
                rho = c;
                lag = k;
            }
        }
        if (lag > 0)
            proposals.push_back({int(std::lround(lag / sr * 2000)), lag, rho});
    }
    if (proposals.empty())
        return {};
    int bestBin = 0, bestCount = 0, second = 0;
    for (int bin = 40; bin <= 240; ++bin)
    {
        int count = 0;
        for (auto p : proposals)
            count += p.bin == bin;
        if (count > bestCount)
        {
            second = bestCount;
            bestCount = count;
            bestBin = bin;
        }
        else
            second = std::max(second, count);
    }
    if (bestCount < std::max(8, int(std::ceil(eligible * .25))) || second > bestCount * .5)
        return {};
    std::vector<double> lags, coeffs;
    int positive = 0;
    for (auto p : proposals)
        if (p.bin == bestBin)
        {
            lags.push_back(p.lag);
            coeffs.push_back(p.rho);
            positive += p.rho > 0;
        }
    if (std::min(positive, bestCount - positive) > bestCount * .2)
        return {};
    std::sort(lags.begin(), lags.end());
    std::sort(coeffs.begin(), coeffs.end());
    // A fixed inverse is unsuitable when room delay moves even within a coarse consensus bin.
    if (lags[size_t(.9 * (lags.size() - 1))] - lags[size_t(.1 * (lags.size() - 1))] >
        std::max(2., sr * .00005))
        return {};
    double rho = std::clamp(coeffs[coeffs.size() / 2], -.48, .48);
    if (std::abs(rho) < .05)
        return {};
    double coefficient = (1 - std::sqrt(std::max(.01, 1 - 4 * rho * rho))) / (2 * rho);
    return {lags[lags.size() / 2] / sr * 1000, std::clamp(coefficient, -.55, .55),
            double(bestCount) / std::max(1, eligible)};
}
class CausalEcho
{
  public:
    void prepare(double rate, double milliseconds = 0, double gain = 0)
    {
        sr = rate;
        for (auto &b : past)
            b.assign(size_t(std::ceil(sr * .125)) + 2, 0);
        position = 0;
        lag = pendingLag = 0;
        coefficient = target = 0;
        smoothing = pole(100, sr);
        configure(milliseconds, gain);
        lag = pendingLag;
        coefficient = target;
    }
    void configure(double milliseconds, double gain) noexcept
    {
        pendingLag =
            milliseconds >= 20 && milliseconds <= 120 ? int(std::lround(sr * milliseconds * .001)) : 0;
        target = pendingLag ? std::clamp(gain, -.55, .55) : 0;
    }
    void tick(const double *x, double *y, double amount) noexcept
    {
        if (past[0].empty())
        {
            y[0] = x[0];
            y[1] = x[1];
            return;
        }
        double goal = lag == pendingLag ? target : 0;
        coefficient = goal + smoothing * (coefficient - goal);
        if (std::abs(coefficient) < 1e-8)
        {
            coefficient = 0;
            lag = pendingLag;
        }
        const size_t length = past[0].size();
        for (int c = 0; c < 2; ++c)
        {
            double previous = lag > 0 ? past[size_t(c)][(position + length - size_t(lag)) % length] : 0;
            // Both paths use the current sample. Keep the full causal inverse warm so that
            // amount changes scale its effect without resetting or changing feedback history.
            const double full = safe(x[c] - coefficient * previous);
            const double mix = std::clamp(amount * .01, 0., 1.);
            y[c] = mix == 0 ? x[c] : mix == 1 ? full : safe(x[c] + mix * (full - x[c]));
            past[size_t(c)][position] = full;
        }
        position = (position + 1) % length;
    }

  private:
    std::array<std::vector<double>, 2> past;
    size_t position = 0;
    int lag = 0, pendingLag = 0;
    double coefficient = 0, target = 0, smoothing = 0, sr = 48000;
};
} // namespace baseline10
