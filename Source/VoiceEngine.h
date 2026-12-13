// Stromvoice · Copyright (C) 2026 Stromschlag Audio · AGPL-3.0, see LICENSE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>

namespace voice
{
constexpr double pi = 3.14159265358979323846;
constexpr int bands = 10;
inline constexpr std::array<double, bands> frequencies{100,  180,  320,  560,  1000,
                                                       1800, 3000, 4800, 6800, 9600};
inline double db(double x) noexcept
{
    return 20.0 * std::log10(std::max(x, 1.0e-12));
}
inline double gain(double d) noexcept
{
    return std::pow(10.0, d / 20.0);
}
inline double safe(double x) noexcept
{
    return std::isfinite(x) && std::abs(x) < 1.0e100 ? x : 0.0;
}
inline double pole(double ms, double sr) noexcept
{
    return std::exp(-1.0 / (0.001 * ms * sr));
}
inline double follow(double old, double target, double attack, double release) noexcept
{
    const double c = target > old ? attack : release;
    const double result = target + c * (old - target);
    return std::abs(result) < 1e-25 ? 0 : result;
}
inline double kneeAbove(double level, double threshold, double knee) noexcept
{
    const double x = level - threshold;
    if (x <= -knee * 0.5)
        return 0;
    if (x >= knee * 0.5)
        return x;
    return (x + knee * 0.5) * (x + knee * 0.5) / (2 * knee);
}
struct Coeff
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double magnitude(double hz, double sr) const noexcept
    {
        const double w = 2 * pi * hz / sr, c = std::cos(w), s = std::sin(w), c2 = std::cos(2 * w),
                     s2 = std::sin(2 * w);
        const double nr = b0 + b1 * c + b2 * c2, ni = -b1 * s - b2 * s2, dr = 1 + a1 * c + a2 * c2,
                     di = -a1 * s - a2 * s2;
        return std::sqrt((nr * nr + ni * ni) / std::max(1.0e-30, dr * dr + di * di));
    }
};
inline Coeff highpass(double sr, double hz) noexcept
{
    hz = std::clamp(hz, 10.0, sr * 0.42);
    const double c = std::cos(2 * pi * hz / sr), a = std::sin(2 * pi * hz / sr) / std::sqrt(2.0), d = 1 + a;
    return {(1 + c) / (2 * d), -(1 + c) / d, (1 + c) / (2 * d), -2 * c / d, (1 - a) / d};
}
inline Coeff selectiveHighpass(double sr, double hz) noexcept
{
    const double k = std::tan(pi * std::clamp(hz, 10.0, sr * .42) / sr), d = 1 + k;
    return {1 / d, -1 / d, 0, (k - 1) / d, 0};
}
inline Coeff bandpass(double sr, double hz, double q = 1.0) noexcept
{
    hz = std::clamp(hz, 10.0, sr * 0.42);
    const double c = std::cos(2 * pi * hz / sr), a = std::sin(2 * pi * hz / sr) / (2 * q), d = 1 + a;
    return {a / d, 0, -a / d, -2 * c / d, (1 - a) / d};
}
inline Coeff peak(double sr, double hz, double dB, double q) noexcept
{
    hz = std::clamp(hz, 10.0, sr * 0.42);
    const double A = std::pow(10.0, dB / 40), w = 2 * pi * hz / sr, a = std::sin(w) / (2 * q),
                 c = std::cos(w), d = 1 + a / A;
    return {(1 + a * A) / d, -2 * c / d, (1 - a * A) / d, -2 * c / d, (1 - a / A) / d};
}
struct Filter
{
    Coeff c;
    double z1 = 0, z2 = 0;
    double tick(double x) noexcept
    {
        const double y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        if (std::abs(z1) < 1e-25)
            z1 = 0;
        if (std::abs(z2) < 1e-25)
            z2 = 0;
        return y;
    }
    void reset() noexcept
    {
        z1 = z2 = 0;
    }
};
struct Smooth
{
    double value = 0, target = 0, coefficient = 0;
    void prepare(double sr, double ms, double v) noexcept
    {
        coefficient = pole(ms, sr);
        value = target = v;
    }
    double tick() noexcept
    {
        value = target + coefficient * (value - target);
        if (std::abs(value - target) < 1e-10)
            value = target;
        return value;
    }
};
// Fixed, versioned data only. No speech recording is stored in this structure.
struct Profile
{
    enum Field
    {
        HP,
        Body,
        Presence,
        Air,
        Comp,
        Noise,
        Deess,
        DeessHz,
        Reference,
        Speech,
        Peak,
        NoiseMeasured,
        Dynamic,
        Confidence,
        Valid,
        ResonanceHz,
        ResonanceDb,
        Count
    };
    std::array<double, Count> v{75, -0.6, 1.0, 0.2, -24, -56, -29, 6000, 0, -24, -12, -65, 18, 0, 0, 1000, 0};
    static constexpr std::array<double, Count> low{55,  -3,   -2,   -1.2, -40, -80, -50, 3500, -24,
                                                   -90, -100, -100, 0,    0,   0,   180, -2.5};
    static constexpr std::array<double, Count> high{95, 0.8, 2,   1.2, -10, -35, -10,  8500, 24,
                                                    0,  12,  -20, 60,  1,   1,   4800, 0};
    bool plausible() const noexcept
    {
        for (int i = 0; i < Count; ++i)
            if (!std::isfinite(v[size_t(i)]) || v[size_t(i)] < low[size_t(i)] ||
                v[size_t(i)] > high[size_t(i)])
                return false;
        return v[Valid] == 0 || v[Valid] == 1;
    }
};
// Single writer, arbitrary readers. Audio reader makes one bounded attempt and never waits.
struct ProfileExchange
{
    std::array<std::atomic<double>, Profile::Count> values{};
    std::atomic<uint64_t> sequence{0};
    static_assert(std::atomic<double>::is_always_lock_free, "Lock-free DSP telemetry required");
    void store(const Profile &p) noexcept
    {
        sequence.fetch_add(1, std::memory_order_acq_rel);
        for (size_t i = 0; i < values.size(); ++i)
            values[i].store(p.v[i], std::memory_order_relaxed);
        sequence.fetch_add(1, std::memory_order_release);
    }
    bool load(Profile &p, uint64_t *revision = nullptr) const noexcept
    {
        const auto first = sequence.load(std::memory_order_acquire);
        if (first & 1)
            return false;
        Profile candidate;
        for (size_t i = 0; i < values.size(); ++i)
            candidate.v[i] = values[i].load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (first != sequence.load(std::memory_order_acquire) || !candidate.plausible())
            return false;
        p = candidate;
        if (revision)
            *revision = first;
        return true;
    }
};
struct Controls
{
    double input = 0, clean = 25, enhance = 50, dynamics = 40, output = 0;
    bool bypass = false;
};
enum class LearnStatus : int
{
    Ready,
    Learning,
    Calibrated,
    Insufficient,
    Clipped,
    NoPauses,
    Unsuitable,
    InputChanged,
    Cancelled
};
struct MeterFrame
{
    float input = 0, output = 0, expander = 0, compressor = 0, deesser = 0;
    std::array<float, bands> energy{};
    std::array<Coeff, 5> eq{};
    float sampleRate = 48000, bypassMix = 1;
};
// SPSC. Full queue drops display updates; it never stalls audio.
struct Monitor
{
    std::array<MeterFrame, 64> data{};
    std::atomic<unsigned> write{0}, read{0};
    std::atomic<bool> enabled{false};
    bool push(const MeterFrame &f) noexcept
    {
        const auto w = write.load(std::memory_order_relaxed), next = (w + 1) % 64;
        if (next == read.load(std::memory_order_acquire))
            return false;
        data[w] = f;
        write.store(next, std::memory_order_release);
        return true;
    }
    bool pop(MeterFrame &f) noexcept
    {
        const auto r = read.load(std::memory_order_relaxed);
        if (r == write.load(std::memory_order_acquire))
            return false;
        f = data[r];
        read.store((r + 1) % 64, std::memory_order_release);
        return true;
    }
};
struct Feature
{
    double power = 0, peak = 0;
    std::array<double, bands> energy{};
};
struct Learner
{
    static constexpr int totalFrames = 2500;
    std::array<Feature, totalFrames> frames{};
    int count = 0;
    uint64_t clipped = 0, samples = 0;
    double reference = 0;
    void start(double input) noexcept
    {
        count = 0;
        clipped = samples = 0;
        reference = input;
    }
    void add(const Feature &f) noexcept
    {
        if (count < totalFrames)
            frames[size_t(count++)] = f;
    }
    // Histogram quantiles keep finish bounded and allocation-free (no sorting on audio).
    static double quantile(const std::array<int, 121> &hist, int n, double fraction) noexcept
    {
        const int wanted = std::max(1, int(std::ceil(n * fraction)));
        int sum = 0;
        for (int i = 0; i < 121; ++i)
        {
            sum += hist[size_t(i)];
            if (sum >= wanted)
                return double(i) - 100;
        }
        return 20;
    }
    LearnStatus finish(Profile &result) const noexcept
    {
        if (count < 2000 || samples == 0)
            return LearnStatus::Insufficient;
        if (double(clipped) / double(samples) > 0.005)
            return LearnStatus::Clipped;
        std::array<int, 121> hist{};
        for (int i = 0; i < count; ++i)
            ++hist[size_t(std::clamp(int(db(std::sqrt(frames[size_t(i)].power))) + 100, 0, 120))];
        const double noise = quantile(hist, count, .10), speech = quantile(hist, count, .70),
                     top = quantile(hist, count, .90);
        if (speech < -48)
            return LearnStatus::Insufficient;
        if (speech - noise < 8)
            return LearnStatus::NoPauses;
        int speechFrames = 0, pauseFrames = 0;
        double maximum = 0;
        std::array<double, bands> energy{};
        for (int i = 0; i < count; ++i)
        {
            const auto &f = frames[size_t(i)];
            const double level = db(std::sqrt(f.power));
            maximum = std::max(maximum, f.peak);
            if (level < speech - 10)
                ++pauseFrames;
            if (level > std::max(noise + 8, speech - 12))
            {
                ++speechFrames;
                for (size_t b = 0; b < bands; ++b)
                    energy[b] += f.energy[b];
            }
        }
        if (speechFrames < 800)
            return LearnStatus::Insufficient;
        if (pauseFrames < 70)
            return LearnStatus::NoPauses;
        double total = 0;
        for (auto e : energy)
            total += e;
        int occupied = 0;
        double maximumBand = 0;
        for (auto e : energy)
        {
            if (e > total * .025)
                ++occupied;
            maximumBand = std::max(maximumBand, e);
        }
        if (occupied < 4 || total < 1e-16 || maximumBand > total * .70)
            return LearnStatus::Unsuitable;
        Profile p;
        p.v[Profile::HP] = energy[0] + energy[1] > total * .25 ? 60 : 75;
        const double bodyRatio = (energy[2] + energy[3]) / std::max(1e-16, energy[4] + energy[5]);
        p.v[Profile::Body] = std::clamp(-0.65 * 10 * std::log10(std::max(.1, bodyRatio)), -2.5, .4);
        const double presence = energy[6] / total;
        p.v[Profile::Presence] =
            presence > .008 ? std::clamp(10 * std::log10(.09 / std::max(.008, presence)) * .28, -1.5, 1.8)
                            : 0;
        const double high = (energy[8] + energy[9]) / total;
        p.v[Profile::Air] = high > .006 ? std::clamp(10 * std::log10(.025 / high) * .12, -.8, .7) : 0;
        p.v[Profile::Comp] = std::clamp(top - 5, -35.0, -12.0);
        p.v[Profile::Noise] = std::clamp(noise + 5, -78.0, -40.0);
        p.v[Profile::Deess] = std::clamp(speech + 10 * std::log10(std::max(.001, high)) + 5, -44.0, -17.0);
        p.v[Profile::DeessHz] = energy[8] > energy[9] * 1.8 ? 4800 : 6500;
        double prominence = 0;
        int resonance = 4;
        for (int b = 2; b <= 7; ++b)
        {
            const double contrast =
                10 * std::log10(std::max(1e-18, energy[size_t(b)]) /
                                std::max(1e-18, std::sqrt(energy[size_t(b - 1)] * energy[size_t(b + 1)])));
            if (contrast > prominence && energy[size_t(b)] > total * .08)
            {
                prominence = contrast;
                resonance = b;
            }
        }
        p.v[Profile::ResonanceHz] = frequencies[size_t(resonance)];
        p.v[Profile::ResonanceDb] = -std::clamp((prominence - 5) * .4, 0.0, 2.5);
        p.v[Profile::Reference] = reference;
        p.v[Profile::Speech] = speech;
        p.v[Profile::Peak] = std::clamp(db(maximum), -100.0, 12.0);
        p.v[Profile::NoiseMeasured] = std::clamp(noise, -100.0, -20.0);
        p.v[Profile::Dynamic] = std::clamp(top - noise, 0.0, 60.0);
        p.v[Profile::Confidence] = std::clamp((speech - noise - 8) / 25, .2, 1.0);
        p.v[Profile::Valid] = 1;
        if (!p.plausible())
            return LearnStatus::Unsuitable;
        result = p;
        return LearnStatus::Calibrated;
    }
};
class Engine
{
  public:
    Monitor monitor;
    ProfileExchange restored, published;
    std::atomic<int> command{0}; // 1 start, 2 cancel, 3 factory calibration
    std::atomic<LearnStatus> status{LearnStatus::Ready};
    std::atomic<float> progress{0};
    std::atomic<uint64_t> consumedRestore{0};
    Engine() noexcept
    {
        restored.store(profile);
        published.store(profile);
    }
    void prepare(double rate) noexcept
    {
        sr = std::isfinite(rate) && rate >= 8000 && rate <= 768000 ? rate : 48000;
        frameSamples = std::max(1, int(std::round(sr * .01)));
        phase = 0;
        frameCount = 0;
        feature = {};
        meter = {};
        for (auto &channel : filters)
            for (auto &f : channel)
                f.reset();
        for (int c = 0; c < 2; ++c)
            for (int b = 0; b < bands; ++b)
            {
                analysers[size_t(c)][size_t(b)].c = bandpass(sr, frequencies[size_t(b)], 1.35);
                analysers[size_t(c)][size_t(b)].reset();
            }
        input.prepare(sr, 20, controls.input);
        output.prepare(sr, 20, controls.output);
        clean.prepare(sr, 30, controls.clean / 100);
        enhance.prepare(sr, 30, controls.enhance / 100);
        dynamics.prepare(sr, 30, controls.dynamics / 100);
        wet.prepare(sr, 5, controls.bypass ? 0 : 1);
        hp.prepare(sr, 200, profile.v[Profile::HP]);
        body.prepare(sr, 200, profile.v[Profile::Body]);
        presence.prepare(sr, 200, profile.v[Profile::Presence]);
        air.prepare(sr, 200, profile.v[Profile::Air]);
        compThreshold.prepare(sr, 200, profile.v[Profile::Comp]);
        noiseThreshold.prepare(sr, 200, profile.v[Profile::Noise]);
        deThreshold.prepare(sr, 200, profile.v[Profile::Deess]);
        deHz.prepare(sr, 200, profile.v[Profile::DeessHz]);
        reference.prepare(sr, 200, profile.v[Profile::Reference]);
        resHz.prepare(sr, 200, profile.v[Profile::ResonanceHz]);
        resDb.prepare(sr, 200, profile.v[Profile::ResonanceDb]);
        fastEnv = rmsEnv = expEnv = deEnv = expReduction = slowReduction = fastReduction = deReduction = 0;
        hold = 0;
        expDetA = pole(.2, sr);
        expDetR = pole(35, sr);
        rmsA = pole(25, sr);
        rmsR = pole(180, sr);
        peakA = pole(.8, sr);
        peakR = pole(65, sr);
        expA = pole(80, sr);
        expR = pole(.25, sr);
        compA = pole(12, sr);
        compR = pole(160, sr);
        deA = pole(.6, sr);
        deR = pole(65, sr);
        deEnvA = pole(2, sr);
        deEnvR = pole(45, sr);
        if (status.load() == LearnStatus::Learning)
            status.store(profile.v[Profile::Valid] ? LearnStatus::Calibrated : LearnStatus::Ready);
        updateFilters();
    }
    void setControls(Controls next) noexcept
    {
        auto valid = [](double x, double lo, double hi, double fallback)
        { return std::isfinite(x) ? std::clamp(x, lo, hi) : fallback; };
        next.input = valid(next.input, -24, 24, 0);
        next.output = valid(next.output, -24, 24, 0);
        next.clean = valid(next.clean, 0, 100, 25);
        next.enhance = valid(next.enhance, 0, 100, 50);
        next.dynamics = valid(next.dynamics, 0, 100, 40);
        controls = next;
        input.target = next.input;
        output.target = next.output;
        clean.target = next.clean / 100;
        enhance.target = next.enhance / 100;
        dynamics.target = next.dynamics / 100;
        wet.target = next.bypass ? 0 : 1;
    }
    double sampleRate() const noexcept
    {
        return sr;
    }
    template <class T> void process(T *const *audio, int channels, int samples, Controls next) noexcept
    {
        setControls(next);
        acceptCommands();
        channels = std::clamp(channels, 0, 2);
        if (channels == 0)
            return;
        for (int i = 0; i < samples; ++i)
        {
            const double inDb = input.tick(), inGain = gain(inDb), outGain = gain(output.tick()),
                         cl = clean.tick(), en = enhance.tick(), dy = dynamics.tick(), mix = wet.tick();
            hp.tick();
            body.tick();
            presence.tick();
            air.tick();
            compThreshold.tick();
            noiseThreshold.tick();
            deThreshold.tick();
            deHz.tick();
            reference.tick();
            resHz.tick();
            resDb.tick();
            if ((phase++ % 32) == 0)
                updateFilters();
            std::array<double, 2> raw{}, x{}, hf{};
            double detector = 0, hfDetector = 0, framePower = 0;
            for (int c = 0; c < channels; ++c)
            {
                raw[size_t(c)] = safe(double(audio[c][i]));
                const double pre = raw[size_t(c)] * inGain;
                framePower += pre * pre / double(channels);
                feature.peak = std::max(feature.peak, std::abs(pre));
                meter.input = std::max(meter.input, float(std::abs(pre)));
                for (int b = 0; b < bands; ++b)
                {
                    const double v = analysers[size_t(c)][size_t(b)].tick(pre);
                    feature.energy[size_t(b)] += v * v / double(channels);
                }
                auto &f = filters[size_t(c)];
                x[size_t(c)] = f[0].tick(pre);
                detector = std::max(detector, std::abs(x[size_t(c)]));
                // EQ gains are 0 dB at ENHANCE=0 (identity biquads); low cut remains independent.
                for (int k = 1; k <= 4; ++k)
                    x[size_t(c)] = f[size_t(k)].tick(x[size_t(c)]);
                hf[size_t(c)] = f[5].tick(x[size_t(c)]);
                hfDetector = std::max(hfDetector, std::abs(hf[size_t(c)]));
                if (status.load(std::memory_order_relaxed) == LearnStatus::Learning &&
                    std::abs(raw[size_t(c)]) >= .999)
                    ++learner.clipped;
            }
            feature.power += framePower;
            if (status.load(std::memory_order_relaxed) == LearnStatus::Learning)
                learner.samples += uint64_t(channels);
            // Linked detectors keep stereo position intact, including anti-phase input.
            expEnv = follow(expEnv, detector, expDetA, expDetR);
            rmsEnv = follow(rmsEnv, detector * detector, rmsA, rmsR);
            fastEnv = follow(fastEnv, detector, peakA, peakR);
            deEnv = follow(deEnv, hfDetector * hfDetector, deEnvA, deEnvR);
            const double level = db(std::sqrt(std::max(0.0, rmsEnv))), peakLevel = db(fastEnv),
                         offset = inDb - reference.value;
            const double expThreshold = noiseThreshold.value + offset;
            if (detector > gain(expThreshold + 5))
            {
                hold = int(sr * .12);
            }
            else if (hold > 0)
                --hold;
            const double expTarget =
                hold > 0 ? 0 : std::min(12.0, kneeAbove(-db(expEnv), -expThreshold, 8) * .65) * cl;
            expReduction = follow(expReduction, expTarget, expA, expR);
            const double slowTarget = kneeAbove(level, compThreshold.value + offset, 10) * (.32 * dy);
            const double fastTarget = kneeAbove(peakLevel, compThreshold.value + offset + 10, 6) * (.52 * dy);
            slowReduction = follow(slowReduction, slowTarget, compA, compR);
            fastReduction = follow(fastReduction, fastTarget, peakA, peakR);
            const double hfLevel = db(std::sqrt(std::max(0.0, deEnv))),
                         hfRatio = deEnv / std::max(1e-18, rmsEnv);
            const double deTarget =
                hfRatio > .10 ? std::min(4.5, kneeAbove(hfLevel, deThreshold.value + offset, 6) * .6) * en
                              : 0;
            deReduction = follow(deReduction, deTarget, deA, deR);
            const double amplitude = gain(-expReduction - slowReduction - fastReduction + 2 * dy) * outGain;
            const double highGain = gain(-deReduction);
            for (int c = 0; c < channels; ++c)
            {
                const double processed = (x[size_t(c)] + (highGain - 1) * hf[size_t(c)]) * amplitude;
                const double result = mix == 0   ? raw[size_t(c)]
                                      : mix == 1 ? processed
                                                 : raw[size_t(c)] + mix * (processed - raw[size_t(c)]);
                audio[c][i] =
                    std::abs(result) <= double(std::numeric_limits<T>::max()) ? T(safe(result)) : T(0);
                meter.output = std::max(meter.output, float(std::abs(double(audio[c][i]))));
            }
            meter.expander = std::max(meter.expander, float(expReduction * mix));
            meter.compressor = std::max(meter.compressor, float((slowReduction + fastReduction) * mix));
            meter.deesser = std::max(meter.deesser, float(deReduction * mix));
            if (++frameCount == frameSamples)
                finishFrame();
        }
    }

  private:
    Profile profile;
    Controls controls;
    double sr = 48000;
    int frameSamples = 480, frameCount = 0;
    uint64_t phase = 0, restoredRevision = 0;
    std::array<std::array<Filter, 6>, 2> filters{};
    std::array<std::array<Filter, bands>, 2> analysers{};
    Smooth input, output, clean, enhance, dynamics, wet, hp, body, presence, air, compThreshold,
        noiseThreshold, deThreshold, deHz, reference, resHz, resDb;
    Learner learner;
    Feature feature;
    MeterFrame meter;
    double rmsEnv = 0, expEnv = 0, fastEnv = 0, deEnv = 0, expReduction = 0, slowReduction = 0,
           fastReduction = 0, deReduction = 0;
    double expDetA = 0, expDetR = 0, rmsA = 0, rmsR = 0, peakA = 0, peakR = 0, expA = 0, expR = 0, compA = 0,
           compR = 0, deA = 0, deR = 0, deEnvA = 0, deEnvR = 0;
    int hold = 0;
    void apply(const Profile &p) noexcept
    {
        const bool changed = p.v != profile.v;
        profile = p;
        hp.target = p.v[Profile::HP];
        body.target = p.v[Profile::Body];
        presence.target = p.v[Profile::Presence];
        air.target = p.v[Profile::Air];
        compThreshold.target = p.v[Profile::Comp];
        noiseThreshold.target = p.v[Profile::Noise];
        deThreshold.target = p.v[Profile::Deess];
        deHz.target = p.v[Profile::DeessHz];
        reference.target = p.v[Profile::Reference];
        resHz.target = p.v[Profile::ResonanceHz];
        resDb.target = p.v[Profile::ResonanceDb];
        if (changed)
            published.store(p);
    }
    void acceptCommands() noexcept
    {
        Profile p;
        uint64_t version = 0;
        if (restored.load(p, &version) && version != restoredRevision)
        {
            restoredRevision = version;
            apply(p);
            consumedRestore.store(version, std::memory_order_release);
            status.store(p.v[Profile::Valid] ? LearnStatus::Calibrated : LearnStatus::Ready);
            progress.store(0);
        }
        const int cmd = command.exchange(0, std::memory_order_acq_rel);
        if (cmd == 1)
        {
            learner.start(controls.input);
            status.store(LearnStatus::Learning);
            progress.store(0);
        }
        if (cmd == 2)
        {
            status.store(LearnStatus::Cancelled);
            progress.store(0);
        }
        if (cmd == 3)
        {
            apply(Profile{});
            status.store(LearnStatus::Ready);
            progress.store(0);
        }
    }
    void updateFilters() noexcept
    {
        const double en = enhance.value;
        const std::array<Coeff, 6> c{highpass(sr, hp.value),
                                     peak(sr, 320, body.value * en, .85),
                                     peak(sr, 2900, presence.value * en, .7),
                                     peak(sr, 8200, air.value * en, .65),
                                     peak(sr, resHz.value, resDb.value * en, 2),
                                     selectiveHighpass(sr, deHz.value)};
        for (auto &channel : filters)
            for (size_t i = 0; i < c.size(); ++i)
                channel[i].c = c[i];
    }
    void finishFrame() noexcept
    {
        feature.power /= double(frameSamples);
        for (auto &e : feature.energy)
            e /= double(frameSamples);
        if (status.load(std::memory_order_relaxed) == LearnStatus::Learning)
        {
            if (std::abs(controls.input - learner.reference) > .5)
            {
                status.store(LearnStatus::InputChanged);
                progress.store(0);
            }
            else
            {
                learner.add(feature);
                progress.store(float(learner.count) / float(Learner::totalFrames), std::memory_order_relaxed);
                if (learner.count == Learner::totalFrames)
                {
                    Profile candidate = profile;
                    const auto s = learner.finish(candidate);
                    if (s == LearnStatus::Calibrated)
                        apply(candidate);
                    status.store(s, std::memory_order_release);
                }
            }
        }
        if (monitor.enabled.load(std::memory_order_relaxed))
        {
            for (size_t i = 0; i < bands; ++i)
                meter.energy[i] = float(feature.energy[i]);
            for (size_t i = 0; i < 5; ++i)
                meter.eq[i] = filters[0][i].c;
            meter.sampleRate = float(sr);
            meter.bypassMix = float(wet.value);
            monitor.push(meter);
        }
        feature = {};
        meter = {};
        frameCount = 0;
    }
};
} // namespace voice
