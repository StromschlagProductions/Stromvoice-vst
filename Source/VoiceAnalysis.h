// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0. Worker analysis, never called by process().
#pragma once
#include "VoiceCommon.h"
#include "VoiceDynamics.h"
#include "VoiceEcho.h"
#include <complex>
#include <vector>
namespace voice
{
constexpr int analysisChunk = 128;
struct DetectorFeature
{
    double power = 0, peak = 0, rmsDb = 0, peakDb = 0, expDb = 0, hfDb = 0, inputDb = 0;
    double activityDb = 0, loudPower = 0;
    std::array<double, 4> sibDb{}, sibRatio{};
};
struct AnalysisPacket
{
    std::array<std::array<float, analysisChunk>, 2> audio{};
    DetectorFeature feature;
    uint64_t token = 0;
    int channels = 1;
    unsigned clipped = 0;
    double targetInput = 0, hp = 90;
};
class RadixFFT
{
  public:
    void prepare(int count)
    {
        n = count;
        reverse.resize(size_t(n));
        window.resize(size_t(n));
        twiddle.resize(size_t(n / 2));
        for (int i = 0; i < n; ++i)
        {
            unsigned r = 0, v = unsigned(i);
            for (int bit = 1; bit < n; bit *= 2)
            {
                r = (r << 1) | (v & 1);
                v >>= 1;
            }
            reverse[size_t(i)] = r;
            window[size_t(i)] = .5 - .5 * std::cos(2 * pi * i / (n - 1));
        }
        for (int i = 0; i < n / 2; ++i)
            twiddle[size_t(i)] = std::polar(1.0, -2 * pi * i / n);
    }
    void transform(std::vector<std::complex<double>> &x) const noexcept
    {
        for (int i = 0; i < n; ++i)
            if (unsigned(i) < reverse[size_t(i)])
                std::swap(x[size_t(i)], x[reverse[size_t(i)]]);
        for (int width = 2; width <= n; width *= 2)
        {
            const int half = width / 2, step = n / width;
            for (int base = 0; base < n; base += width)
                for (int j = 0; j < half; ++j)
                {
                    const auto t = x[size_t(base + j + half)] * twiddle[size_t(j * step)],
                               u = x[size_t(base + j)];
                    x[size_t(base + j)] = u + t;
                    x[size_t(base + j + half)] = u - t;
                }
        }
    }
    std::vector<double> window;

  private:
    int n = 0;
    std::vector<unsigned> reverse;
    std::vector<std::complex<double>> twiddle;
};
struct SpectralFeature
{
    std::array<double, analysisBands> energy{};
    double level = 0, rumble = 0;
};
class Analysis
{
  public:
    Spsc<AnalysisPacket, 2048> queue;
    std::atomic<bool> allowEarlyFinish{true};
    std::atomic<float> completedSeconds{0};
    SpectrumExchange spectrum;
    ProfileExchange result;
    std::atomic<uint64_t> requestedToken{0}, completedToken{0};
    std::atomic<LearnStatus> resultStatus{LearnStatus::Ready};
    std::atomic<float> progress{0};
    std::atomic<bool> displayEnabled{false};
    std::atomic<uint64_t> dropped{0};
    void prepare(double rate)
    {
        sr = rate;
        fftSize = 2048;
        while (fftSize < int(sr / 6) && fftSize < 65536)
            fftSize *= 2;
        fft.prepare(fftSize);
        for (auto &r : ring)
            r.assign(size_t(fftSize), 0);
        bins.assign(size_t(fftSize / 2 + 1), 0);
        hpWeights.assign(bins.size(), 1);
        cachedHP = -1;
        work.resize(size_t(fftSize));
        learningAudio.clear();
        learningAudio.reserve(size_t(std::ceil(sr * 25)) + analysisChunk * 2);
        features.clear();
        features.reserve(size_t(std::ceil(sr * 25 / analysisChunk)) + 2);
        spectral.clear();
        spectral.reserve(2500);
        scratch.clear();
        scratch.reserve(features.capacity());
        queue.reset();
        requestedToken.store(0);
        completedToken.store(0);
        progress.store(0);
        dropped.store(0);
        workerToken = finishedToken = 0;
        write = filled = hop = 0;
        sampleCount = clipCount = totalCount = 0;
        nextEarlyCheck = 0;
        earlyMatches = 0;
        completedSeconds.store(0);
        serial = 0;
        SpectrumFrame empty;
        empty.db.fill(-120);
        empty.sampleRate = float(sr);
        empty.fftSize = fftSize;
        spectrum.store(empty);
    }
    // Single consumer. Real plug-in: background thread. Offline tools/tests: explicit non-audio pump.
    void service()
    {
        if (workerToken && requestedToken.load(std::memory_order_acquire) != workerToken)
        {
            learningAudio.clear();
            workerToken = 0;
        }
        AnalysisPacket p;
        int processed = 0;
        while (processed++ < 256 && queue.pop(p))
        {
            const uint64_t requested = requestedToken.load(std::memory_order_acquire);
            const bool learn = p.token != 0 && p.token == requested && p.token != finishedToken;
            if (learn && p.token != workerToken)
            {
                workerToken = p.token;
                features.clear();
                learningAudio.clear();
                learnedChannels = p.channels;
                spectral.clear();
                sampleCount = clipCount = totalCount = 0;
                nextEarlyCheck = 0;
                earlyMatches = 0;
                completedSeconds.store(0);
                reference = p.targetInput;
                write = filled = hop = 0;
            }
            if (learn)
            {
                features.push_back(p.feature);
                for (int i = 0; i < analysisChunk; ++i)
                    learningAudio.push_back(
                        {p.audio[0][size_t(i)], p.audio[size_t(p.channels - 1)][size_t(i)]});
                sampleCount += analysisChunk;
                clipCount += p.clipped;
                totalCount += uint64_t(analysisChunk * p.channels);
                progress.store(float(std::min(1.0, double(sampleCount) / (25 * sr))),
                               std::memory_order_relaxed);
            }
            for (int i = 0; i < analysisChunk; ++i)
            {
                ring[0][size_t(write)] = p.audio[0][size_t(i)];
                ring[1][size_t(write)] = p.audio[size_t(p.channels - 1)][size_t(i)];
                write = (write + 1) % fftSize;
                filled = std::min(filled + 1, fftSize);
                if (++hop >= fftSize / 4 && filled == fftSize)
                {
                    hop = 0;
                    analyse(p.channels, p.hp, learn, p.feature.rmsDb);
                }
            }
            const bool maximum = learn && sampleCount >= uint64_t(std::ceil(25 * sr));
            bool early = false;
            if (learn && !maximum && allowEarlyFinish.load() && sampleCount >= uint64_t(12 * sr) &&
                sampleCount >= nextEarlyCheck)
            {
                nextEarlyCheck = sampleCount + uint64_t(2 * sr);
                earlyMatches = enoughForEarly() ? earlyMatches + 1 : 0;
                early = earlyMatches >= 2;
            }
            if (maximum || early)
            {
                Profile candidate;
                const auto state = finish(candidate, maximum ? 8. : 4.);
                if (!maximum && state != LearnStatus::Calibrated)
                    continue;
                completedSeconds.store(float(sampleCount / sr));
                progress.store(1);
                if (requestedToken.load(std::memory_order_acquire) == workerToken)
                {
                    if (state == LearnStatus::Calibrated)
                        result.store(candidate);
                    resultStatus.store(state, std::memory_order_relaxed);
                    completedToken.store(workerToken, std::memory_order_release);
                }
                learningAudio.clear(); // transient LEARN material never enters saved state
                workerToken = 0;       // ignore further packets of this completed session
                finishedToken = p.token;
            }
        }
    }
    int transformSize() const noexcept
    {
        return fftSize;
    }

  private:
    double sr = 48000, reference = 0;
    int fftSize = 8192, write = 0, filled = 0, hop = 0;
    uint64_t nextEarlyCheck = 0;
    int earlyMatches = 0;
    uint64_t workerToken = 0, finishedToken = 0, sampleCount = 0, clipCount = 0, totalCount = 0, serial = 0;
    RadixFFT fft;
    std::array<std::vector<double>, 2> ring;
    std::vector<std::complex<double>> work;
    std::vector<double> bins, scratch, hpWeights;
    double cachedHP = -1;
    std::vector<DetectorFeature> features;
    std::vector<std::array<float, 2>> learningAudio;
    int learnedChannels = 1;
    std::vector<SpectralFeature> spectral;
    static double center(int b) noexcept
    {
        return 20 * std::pow(1000.0, double(b) / (analysisBands - 1));
    }
    double samplePower(double hz) const noexcept
    {
        const double bin = std::clamp(hz * fftSize / sr, 0.0, double(fftSize / 2));
        const auto lo = size_t(bin), hi = std::min(lo + 1, bins.size() - 1);
        const double fraction = bin - double(lo);
        return bins[lo] * (1 - fraction) + bins[hi] * fraction;
    }
    double rangePower(double low, double high) const noexcept
    {
        if (low >= sr / 2)
            return 0;
        const int a = std::clamp(int(std::ceil(low * fftSize / sr)), 0, fftSize / 2),
                  b = std::clamp(int(std::floor(high * fftSize / sr)), 0, fftSize / 2);
        if (a > b)
            return samplePower(std::sqrt(low * high));
        double sum = 0;
        for (int k = a; k <= b; ++k)
            sum += bins[size_t(k)];
        return sum / double(b - a + 1);
    }
    void analyse(int channels, double cutoff, bool learning, double /*level*/)
    {
        std::fill(bins.begin(), bins.end(), 0);
        double windowSum = 0;
        for (double w : fft.window)
            windowSum += w;
        for (int c = 0; c < channels; ++c)
        {
            for (int i = 0; i < fftSize; ++i)
                work[size_t(i)] = {ring[size_t(c)][size_t((write + i) % fftSize)] * fft.window[size_t(i)], 0};
            fft.transform(work);
            for (int i = 0; i <= fftSize / 2; ++i)
                bins[size_t(i)] += std::norm(work[size_t(i)]) * (i == 0 || i == fftSize / 2 ? 1 : 4) /
                                   (windowSum * windowSum * channels);
        }
        SpectrumFrame frame;
        frame.sampleRate = float(sr);
        frame.fftSize = fftSize;
        frame.serial = ++serial;
        const double upper = std::min(20000.0, sr / 2);
        for (int i = 0; i < spectrumPoints; ++i)
        {
            const double f = 20 * std::pow(upper / 20, double(i) / (spectrumPoints - 1)),
                         half = std::pow(upper / 20, .5 / (spectrumPoints - 1));
            const int a = int(std::ceil(f / half * fftSize / sr)),
                      b = std::min(fftSize / 2, int(std::floor(f * half * fftSize / sr)));
            double power = samplePower(f);
            for (int k = a; k <= b; ++k)
                if (k >= 0)
                    power = std::max(power, bins[size_t(k)]);
            frame.db[size_t(i)] = float(std::clamp(10 * std::log10(std::max(1e-24, power)), -120.0, 60.0));
        }
        if (displayEnabled.load(std::memory_order_relaxed))
            spectrum.store(frame);
        if (learning && spectral.size() < spectral.capacity())
        {
            SpectralFeature f;
            const auto h1 = highpass(sr, cutoff, hpQ1), h2 = highpass(sr, cutoff, hpQ2);
            if (std::abs(cachedHP - cutoff) > 1e-5)
            {
                cachedHP = cutoff;
                for (int k = 0; k <= fftSize / 2; ++k)
                {
                    const double hz = double(k) * sr / fftSize;
                    const double a = h1.magnitude(hz, sr) * h2.magnitude(hz, sr);
                    hpWeights[size_t(k)] = a * a;
                }
            }
            double weighted = 0;
            for (int k = 1; k <= fftSize / 2; ++k)
                weighted += bins[size_t(k)] * hpWeights[size_t(k)] / 3;
            f.level = db(std::sqrt(weighted));
            f.rumble = rangePower(20, 65) / std::max(1e-24, rangePower(110, 300));
            for (int b = 0; b < analysisBands; ++b)
            {
                const double hz = center(b);
                if (hz < sr / 2)
                {
                    const double a = h1.magnitude(hz, sr) * h2.magnitude(hz, sr);
                    f.energy[size_t(b)] = rangePower(hz / 1.065, hz * 1.065) * a * a;
                }
            }
            spectral.push_back(f);
        }
    }
    double quantile(double DetectorFeature::*field, double fraction, double minimum = -1000,
                    double maximum = 1000)
    {
        scratch.clear();
        for (const auto &f : features)
        {
            const double level = db(std::sqrt(std::max(0.0, f.power)));
            if (level >= minimum && level <= maximum)
                scratch.push_back(f.*field);
        }
        if (scratch.empty())
            return -120;
        std::sort(scratch.begin(), scratch.end());
        const double where = fraction * double(scratch.size() - 1);
        const auto i = size_t(where);
        const auto j = std::min(i + 1, scratch.size() - 1);
        return scratch[i] + (scratch[j] - scratch[i]) * (where - double(i));
    }
    // Worker only: legacy DYNAMICS features see the final low cut. The matched de-esser
    // sidechain sees low cut plus the qualified room inverse, before CLEAN and tone EQ.
    void replay(Profile &p, double gate, double noise)
    {
        std::array<std::array<Filter, eqStages>, 2> eq;
        std::array<std::array<Filter, 4>, 2> hf;
        std::array<std::array<Filter, 2>, 2> kweight;
        const std::array<double, 4> centers{4800, 6000, 7500, 8500};
        const std::array<Coeff, eqStages> coeff{
            highpass(sr, p.v[Profile::HP], hpQ1),
            highpass(sr, p.v[Profile::HP], hpQ2),
            shelf(sr, p.v[Profile::BodyHz], p.v[Profile::Body], false),
            peak(sr, p.v[Profile::MudHz], p.v[Profile::Mud], .8),
            peak(sr, p.v[Profile::PresenceHz], p.v[Profile::Presence], .7),
            shelf(sr, p.v[Profile::AirHz], p.v[Profile::Air], true),
            peak(sr, p.v[Profile::ResonanceHz], p.v[Profile::ResonanceDb], 2)};
        for (int c = 0; c < 2; ++c)
        {
            for (int j = 0; j < eqStages; ++j)
                eq[size_t(c)][size_t(j)].c = coeff[size_t(j)];
            for (int j = 0; j < 4; ++j)
                hf[size_t(c)][size_t(j)].c = bandpass(sr, centers[size_t(j)], 1.5);
            kweight[size_t(c)][0].c = shelf(sr, 1682, 4, true);
            kweight[size_t(c)][1].c = highpass(sr, 38.135, .500327);
        }
        double rms = 0, pk = 0, exp = 0, shortPower = 0, full = 0;
        std::array<double, 4> hfPower{};
        const double ra = pole(8, sr), rr = pole(100, sr), pa = pole(.25, sr), pr = pole(45, sr),
                     ea = pole(.2, sr), er = pole(35, sr), sa = pole(1, sr), st = pole(18, sr),
                     ha = pole(.7, sr), hr = pole(6, sr);
        CausalEcho echoReplay;
        echoReplay.prepare(sr, p.v[Profile::EchoMs], p.v[Profile::EchoGain]);
        size_t index = 0;
        for (auto &f : features)
        {
            f.rmsDb = f.peakDb = f.expDb = f.activityDb = f.loudPower = 0;
            f.sibDb.fill(0);
            f.sibRatio.fill(0);
            for (int n = 0; n < analysisChunk && index < learningAudio.size(); ++n, ++index)
            {
                double detect = 0, power = 0, postPower = 0, loud = 0;
                std::array<double, 4> h{};
                std::array<double, 2> deInput{}, deOutput{};
                for (int c = 0; c < learnedChannels; ++c)
                {
                    auto &bank = eq[size_t(c)];
                    double v = bank[1].tick(bank[0].tick(learningAudio[index][size_t(c)]));
                    detect = std::max(detect, std::abs(v));
                    power += v * v / learnedChannels;
                    const double k = kweight[size_t(c)][1].tick(kweight[size_t(c)][0].tick(v));
                    loud += k * k / learnedChannels;
                    deInput[size_t(c)] = v;
                    for (int j = 2; j < eqStages; ++j)
                        v = bank[size_t(j)].tick(v);
                }
                if (learnedChannels == 1)
                    deInput[1] = deInput[0];
                echoReplay.tick(deInput.data(), deOutput.data(), 100);
                for (int c = 0; c < learnedChannels; ++c)
                {
                    postPower += deOutput[size_t(c)] * deOutput[size_t(c)] / learnedChannels;
                    for (int j = 0; j < 4; ++j)
                    {
                        double hv = hf[size_t(c)][size_t(j)].tick(deOutput[size_t(c)]);
                        h[size_t(j)] += hv * hv / learnedChannels;
                    }
                }
                rms = follow(rms, detect * detect, ra, rr);
                pk = follow(pk, detect, pa, pr);
                exp = follow(exp, detect, ea, er);
                shortPower = follow(shortPower, power, sa, st);
                full = follow(full, postPower, ha, hr);
                f.rmsDb += db(std::sqrt(rms));
                f.peakDb += db(pk);
                f.expDb += db(exp);
                f.activityDb += db(std::sqrt(shortPower));
                f.loudPower += loud;
                for (int j = 0; j < 4; ++j)
                {
                    hfPower[size_t(j)] = follow(hfPower[size_t(j)], h[size_t(j)], ha, hr);
                    f.sibDb[size_t(j)] += db(std::sqrt(hfPower[size_t(j)]));
                    f.sibRatio[size_t(j)] += hfPower[size_t(j)] / std::max(1e-24, full);
                }
            }
            for (auto *v : {&f.rmsDb, &f.peakDb, &f.expDb, &f.activityDb, &f.loudPower})
                *v /= analysisChunk;
            for (int j = 0; j < 4; ++j)
            {
                f.sibDb[size_t(j)] /= analysisChunk;
                f.sibRatio[size_t(j)] /= analysisChunk;
            }
        }
        p.v[Profile::Rms50] = quantile(&DetectorFeature::rmsDb, .5, gate);
        p.v[Profile::Rms90] = quantile(&DetectorFeature::rmsDb, .9, gate);
        p.v[Profile::Peak80] = quantile(&DetectorFeature::peakDb, .8, gate);
        p.v[Profile::Comp] = std::clamp(p.v[Profile::Rms50] - 5, -105.0, 8.0);
        p.v[Profile::FastComp] = std::clamp(p.v[Profile::Peak80] + 1, -100.0, 20.0);
        const double pause = quantile(&DetectorFeature::activityDb, .75, -1000, noise + 5);
        p.v[Profile::Activity] = std::clamp(
            std::min(pause + 4, quantile(&DetectorFeature::activityDb, .1, gate) - 8), -120.0, 5.0);
        // Sibilant candidates use the same pre-EQ bandpasses and matched full/HF envelopes as audio.
        int selected = 0;
        double best = -1;
        for (int j = 0; j < 4; ++j)
        {
            scratch.clear();
            for (const auto &f : features)
                if (db(std::sqrt(f.power)) > gate)
                    scratch.push_back(f.sibRatio[size_t(j)]);
            std::sort(scratch.begin(), scratch.end());
            const double score = scratch[size_t(.92 * (scratch.size() - 1))];
            if (score > best)
            {
                best = score;
                selected = j;
            }
        }
        scratch.clear();
        for (const auto &f : features)
            if (db(std::sqrt(f.power)) > gate)
                scratch.push_back(f.sibRatio[size_t(selected)]);
        std::sort(scratch.begin(), scratch.end());
        const double relative = std::clamp(scratch[size_t(.6 * (scratch.size() - 1))] * 1.8, .18, .55);
        p.v[Profile::DeessRatio] = relative;
        p.v[Profile::DeessHz] = centers[size_t(selected)];
        scratch.clear();
        for (const auto &f : features)
            if (db(std::sqrt(f.power)) > gate && f.sibRatio[size_t(selected)] < relative)
                scratch.push_back(f.sibDb[size_t(selected)]);
        std::sort(scratch.begin(), scratch.end());
        p.v[Profile::Deess] =
            scratch.empty() ? -45 : std::clamp(scratch[size_t(.6 * (scratch.size() - 1))] - 6, -105.0, 5.0);
        // Four static compensation knots from the learned speech. No live loudness follower.
        for (int knot = 1; knot <= 4; ++knot)
        {
            Compression compressor;
            compressor.prepare(sr);
            std::vector<std::array<double, 4>> prediction;
            prediction.reserve(features.size());
            double baseline = 0, activity = 0;
            for (const auto &f : features)
            {
                const double gr = compressor.tick(f.rmsDb, f.peakDb, knot * .25, p.v[Profile::Comp],
                                                  p.v[Profile::FastComp], analysisChunk);
                activity = follow(activity, activityFraction(f.activityDb, p.v[Profile::Activity]),
                                  pole(1.5, sr / analysisChunk), pole(50, sr / analysisChunk));
                if (db(std::sqrt(f.power)) > gate)
                {
                    baseline += f.loudPower;
                    prediction.push_back({f.loudPower, gr, activity});
                }
            }
            double lo = 0, hi = 14;
            for (int n = 0; n < 18; ++n)
            {
                double m = (lo + hi) * .5, power = 0;
                for (const auto &v : prediction)
                    power += v[0] * std::pow(10.0, (-v[1] + m * v[2]) / 10);
                if (power < baseline)
                    lo = m;
                else
                    hi = m;
            }
            p.v[size_t(Profile::Makeup25 + knot - 1)] = (lo + hi) * .5;
        }
    }
    bool enoughForEarly() const
    {
        if (features.size() < 100 || spectral.size() < 40 || totalCount == 0 ||
            double(clipCount) / totalCount > .005)
            return false;
        auto quant = [](std::vector<double> x, double q)
        {
            if (x.empty())
                return -200.;
            std::sort(x.begin(), x.end());
            return x[size_t(q * (x.size() - 1))];
        };
        std::vector<double> all;
        for (auto &f : features)
            all.push_back(db(std::sqrt(std::max(0., f.power))));
        const double noise = quant(all, .1), speech = quant(all, .7), gate = std::max(noise + 8, speech - 13);
        if (speech < -72 || speech - noise < 8)
            return false;
        std::array<std::vector<double>, 2> levels, active, peaks;
        size_t pauses = 0;
        for (size_t n = 0; n < features.size(); ++n)
        {
            int half = n < features.size() / 2 ? 0 : 1;
            double level = all[n];
            levels[half].push_back(level);
            if (level > gate)
            {
                active[half].push_back(level);
                peaks[half].push_back(db(features[n].peak));
            }
            pauses += level < speech - 10;
        }
        if ((active[0].size() + active[1].size()) * analysisChunk / sr < 4 ||
            std::min(active[0].size(), active[1].size()) * analysisChunk / sr < 1.5 ||
            pauses * analysisChunk / sr < .7)
            return false;
        if (std::abs(quant(active[0], .5) - quant(active[1], .5)) > 1 ||
            std::abs(quant(peaks[0], .8) - quant(peaks[1], .8)) > 2 ||
            std::abs(quant(levels[0], .1) - quant(levels[1], .1)) > 6)
            return false;
        std::array<std::array<double, 3>, 2> energy{};
        std::array<int, 2> count{};
        for (size_t n = 0; n < spectral.size(); ++n)
        {
            auto &f = spectral[n];
            if (f.level <= gate)
                continue;
            int half = n < spectral.size() / 2 ? 0 : 1;
            ++count[half];
            for (int b = 0; b < analysisBands; ++b)
            {
                double hz = center(b);
                if (hz < 150 || hz > 10000 || hz >= sr * .5)
                    continue;
                int region = hz < 650 ? 0 : hz < 2500 ? 1 : 2;
                energy[half][region] += f.energy[size_t(b)];
            }
        }
        if (std::min(count[0], count[1]) < 10)
            return false;
        for (int band : {0, 2})
        {
            double a = 10 * std::log10(std::max(1e-24, energy[0][band]) / std::max(1e-24, energy[0][1]));
            double b = 10 * std::log10(std::max(1e-24, energy[1][band]) / std::max(1e-24, energy[1][1]));
            if (std::abs(a - b) > 4)
                return false;
        }
        return true;
    }
    LearnStatus finish(Profile &p, double minimumActive = 8)
    {
        if (features.size() < 100 || spectral.size() < 20)
            return LearnStatus::Insufficient;
        if (totalCount == 0 || double(clipCount) / double(totalCount) > .005)
            return LearnStatus::Clipped;
        scratch.clear();
        for (const auto &f : features)
            scratch.push_back(db(std::sqrt(std::max(0.0, f.power))));
        std::sort(scratch.begin(), scratch.end());
        const auto q = [&](double f) { return scratch[size_t(f * double(scratch.size() - 1))]; };
        const double noise = std::max(-130.0, q(.10)), speech = q(.70), upper = q(.90);
        if (speech < -72)
            return LearnStatus::Insufficient;
        if (speech - noise < 8)
            return LearnStatus::NoPauses;
        const double gate = std::max(noise + 8, speech - 13);
        size_t active = 0, pauses = 0;
        double peak = -120;
        for (const auto &f : features)
        {
            const double l = db(std::sqrt(std::max(0.0, f.power)));
            if (l > gate)
                ++active;
            if (l < speech - 10)
                ++pauses;
            peak = std::max(peak, db(f.peak));
        }
        if (double(active) * analysisChunk / sr < minimumActive)
            return LearnStatus::Insufficient;
        if (double(pauses) * analysisChunk / sr < .7)
            return LearnStatus::NoPauses;
        std::array<double, analysisBands> energy{};
        double rumble = 0;
        scratch.clear();
        size_t spectra = 0;
        for (const auto &f : spectral)
            if (f.level > gate)
            {
                ++spectra;
                for (size_t b = 0; b < energy.size(); ++b)
                    energy[b] += f.energy[b];
                scratch.push_back(10 * std::log10(std::max(.000001, f.rumble)));
            }
        if (spectra < 20)
            return LearnStatus::Unsuitable;
        double total = 0, largest = 0;
        for (double v : energy)
        {
            total += v;
            largest = std::max(largest, v);
        }
        int occupied = 0;
        for (double v : energy)
            if (v > total * .01)
                ++occupied;
        if (total < 1e-20 || occupied < 7 || largest > total * .65)
            return LearnStatus::Unsuitable;
        const auto region = [&](double low, double high)
        {
            double sum = 0;
            int n = 0;
            for (int b = 0; b < analysisBands; ++b)
                if (center(b) >= low && center(b) <= high && center(b) < sr / 2)
                {
                    sum += energy[size_t(b)];
                    ++n;
                }
            return sum / std::max(1, n);
        };
        const double mid = std::max(1e-24, region(650, 1800));
        const auto ratio = [&](double low, double high)
        { return 10 * std::log10(std::max(1e-24, region(low, high)) / mid); };
        const double bass = ratio(100, 230), mud = ratio(250, 500), presence = ratio(2100, 4200),
                     air = ratio(6500, 11000);
        std::sort(scratch.begin(), scratch.end());
        rumble = scratch.empty() ? -60 : scratch[scratch.size() / 2];
        const double fundamental = region(90, 140) / std::max(1e-24, region(150, 260));
        const double rumbleBoost = std::clamp((rumble + 6) / 24, 0.0, 1.0);
        p.v[Profile::HP] = std::clamp((fundamental > 2 ? 85.0 : 90.0) + 10 * rumbleBoost, 85.0, 100.0);
        p.v[Profile::Body] = std::clamp(3.2 - .20 * (bass - 15), -2.0, 4.8);
        p.v[Profile::Mud] =
            mud < -6 ? std::clamp((-mud - 6) * .18, 0.0, 1.8) : std::clamp(-2.8 - .1 * (mud - 8), -4.5, -2.8);
        p.v[Profile::Presence] =
            region(2100, 4200) > total * 1e-7 ? std::clamp(4.5 - .08 * (presence + 10), 2.8, 5.0) : 0;
        p.v[Profile::Air] =
            region(6500, 11000) > total * 1e-8 ? std::clamp(3.3 + .06 * (-air - 20), 1.0, 4.5) : 0;
        p.v[Profile::PresenceHz] = presence > -5 ? 3200 : 2700;
        p.v[Profile::MudHz] = std::clamp(600 - 8 * bass, 350.0, 750.0);
        p.v[Profile::BodyHz] = bass > 10 ? 170 : 260;
        p.v[Profile::AirHz] = air < -20 ? 6500 : 8000;
        p.v[Profile::Rms50] = quantile(&DetectorFeature::rmsDb, .5, gate);
        p.v[Profile::Rms90] = quantile(&DetectorFeature::rmsDb, .9, gate);
        p.v[Profile::Peak80] = quantile(&DetectorFeature::peakDb, .8, gate);
        p.v[Profile::Comp] = std::clamp(p.v[Profile::Rms50] - 5, -105.0, 8.0);
        p.v[Profile::FastComp] = std::clamp(p.v[Profile::Peak80] + 1, -100.0, 20.0);
        p.v[Profile::ExpNoise] = std::max(-130.0, quantile(&DetectorFeature::expDb, .25, -1000, noise + 5));
        p.v[Profile::Noise] = std::clamp(
            std::min(p.v[Profile::ExpNoise] + 10, quantile(&DetectorFeature::expDb, .1, gate) - 10), -110.0,
            -25.0);
        p.v[Profile::Deess] = std::clamp(quantile(&DetectorFeature::hfDb, .75, gate) + 4, -105.0, 5.0);
        p.v[Profile::DeessHz] = region(4500, 6000) > region(6500, 9000) * 2 ? 4800 : 6500;
        double contrast = 0;
        int resonance = 35;
        for (int b = 22; b < 51; ++b)
            if (center(b) > 180 && center(b) < 4800)
            {
                const double surrounding = (energy[size_t(b - 2)] + energy[size_t(b + 2)]) * .5;
                const double d =
                    10 * std::log10(std::max(1e-24, energy[size_t(b)]) / std::max(1e-24, surrounding));
                if (d > contrast && energy[size_t(b)] > total * .025)
                {
                    contrast = d;
                    resonance = b;
                }
            }
        p.v[Profile::ResonanceHz] = std::clamp(center(resonance), 180.0, 4800.0);
        p.v[Profile::ResonanceDb] = -std::clamp((contrast - 5) * .45, 0.0, 4.5);
        const auto echo = learnEcho(learningAudio, sr, learnedChannels, p.v[Profile::HP]);
        p.v[Profile::EchoMs] = echo.milliseconds;
        p.v[Profile::EchoGain] = echo.coefficient;
        p.v[Profile::EchoConfidence] = echo.confidence;
        replay(p, gate, noise);
        p.v[Profile::Reference] = reference;
        p.v[Profile::Speech] = speech;
        p.v[Profile::Peak] = peak;
        p.v[Profile::NoiseMeasured] = noise;
        p.v[Profile::Dynamic] = std::clamp(upper - noise, 0.0, 100.0);
        p.v[Profile::Confidence] = std::clamp((speech - noise - 8) / 25, .2, 1.0);
        p.v[Profile::Valid] = 1;
        p.v[Profile::Relearn] = 0;
        return p.plausible() ? LearnStatus::Calibrated : LearnStatus::Unsuitable;
    }
};
} // namespace voice
