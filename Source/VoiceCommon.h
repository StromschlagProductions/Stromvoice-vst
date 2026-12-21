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
constexpr int spectrumPoints = 512, analysisBands = 64, eqStages = 7;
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
inline Coeff highpass(double sr, double hz, double q = 0.7071067811865476) noexcept
{
    hz = std::clamp(hz, 10.0, sr * 0.42);
    const double c = std::cos(2 * pi * hz / sr), a = std::sin(2 * pi * hz / sr) / (2 * q), d = 1 + a;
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
// RBJ low/high shelving biquads, shelf slope S=1. No nonlinear harmonic stage.
inline Coeff shelf(double sr, double hz, double dB, bool high) noexcept
{
    hz = std::clamp(hz, 10.0, sr * .42);
    const double A = std::pow(10.0, dB / 40), w = 2 * pi * hz / sr;
    const double c = std::cos(w), beta = std::sqrt(2 * A) * std::sin(w);
    if (high)
    {
        const double d = (A + 1) - (A - 1) * c + beta;
        return {A * ((A + 1) + (A - 1) * c + beta) / d, -2 * A * ((A - 1) + (A + 1) * c) / d,
                A * ((A + 1) + (A - 1) * c - beta) / d, 2 * ((A - 1) - (A + 1) * c) / d,
                ((A + 1) - (A - 1) * c - beta) / d};
    }
    const double d = (A + 1) + (A - 1) * c + beta;
    return {A * ((A + 1) - (A - 1) * c + beta) / d, 2 * A * ((A - 1) - (A + 1) * c) / d,
            A * ((A + 1) - (A - 1) * c - beta) / d, -2 * ((A - 1) + (A + 1) * c) / d,
            ((A + 1) + (A - 1) * c - beta) / d};
}
constexpr double hpQ1 = .541196100146197, hpQ2 = 1.306562964876377;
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
        Mud,
        FastComp,
        Rms50,
        Rms90,
        Peak80,
        ExpNoise,
        PresenceHz,
        BodyHz,
        AirHz,
        Relearn,
        MudHz,
        Activity,
        DeessRatio,
        Makeup25,
        Makeup50,
        Makeup75,
        Makeup100,
        DeessRelearn,
        EchoMs,
        EchoGain,
        EchoConfidence,
        Count
    };
    static constexpr std::array<const char *, Count> names{
        "hp",       "body",        "presence",      "air",      "comp",          "noise",     "deess",
        "deessHz",  "reference",   "speech",        "peak",     "noiseMeasured", "dynamic",   "confidence",
        "valid",    "resonanceHz", "resonanceDb",   "mud",      "fastComp",      "rms50",     "rms90",
        "peak80",   "expNoise",    "presenceHz",    "bodyHz",   "airHz",         "relearn",   "mudHz",
        "activity", "deessRatio",  "makeup25",      "makeup50", "makeup75",      "makeup100", "deessRelearn",
        "echoMs",   "echoGain",    "echoConfidence"};
    std::array<double, Count> v{90,  3.2,  4, 3.5,  -27, -55,  -42, 5500, 0,   -22, -10, -70,
                                25,  0,    0, 1000, 0,   -2.5, -13, -22,  -18, -12, -65, 2800,
                                170, 7500, 0, 500,  -55, .18,  1,   2,    3,   4,   0};
    static constexpr std::array<double, Count> low{
        85,   -3,   -2,   -2,   -110, -115, -110, 4000, -24, -110, -120, -130, 0, 0, 0, 180, -5, -5,   -105,
        -110, -110, -110, -130, 2000, 120,  6000, 0,    250, -120, .06,  0,    0, 0, 0, 0,   0,  -.55, 0};
    static constexpr std::array<double, Count> high{
        100, 5,  5,  4.5, 12,   -20, 10,    8500, 24,  20, 40,  -15, 100, 1,  1,  4800, 0,   2,   24,
        20,  24, 30, -15, 3800, 300, 10000, 1,    850, 10, .55, 14,  14,  14, 14, 1,    120, .55, 1};
    void migrateModel3() noexcept
    {
        // Old de-esser learned after EQ100; the new detector is pre-EQ. Keep all DYNAMICS fields.
        if (v[Valid] < .5)
        {
            v[Deess] = -42;
            v[DeessRatio] = .12;
            v[DeessHz] = 6000;
            return;
        }
        const double previousRatio = v[DeessRatio];
        const double hz = v[DeessHz], rate = 48000;
        double response = shelf(rate, v[BodyHz], v[Body], false).magnitude(hz, rate) *
                          peak(rate, v[MudHz], v[Mud], .8).magnitude(hz, rate) *
                          peak(rate, v[PresenceHz], v[Presence], .7).magnitude(hz, rate) *
                          shelf(rate, v[AirHz], v[Air], true).magnitude(hz, rate) *
                          peak(rate, v[ResonanceHz], v[ResonanceDb], 2).magnitude(hz, rate);
        v[Deess] = std::clamp(v[Deess] - std::clamp(db(response), 0., 9.), -110., 10.);
        v[DeessRatio] = std::clamp(previousRatio * 1.5, .10, .45);
        v[DeessRelearn] = v[Valid]; // approximate bridge; UI explicitly asks for a new DE-ESS learning pass
    }
    void migrateModel4() noexcept
    {
        // Wider detector: conservative bridge, preserve all DYNAMICS/LC/EQ/echo fields.
        v[DeessRatio] = v[Valid] > .5 ? std::clamp(v[DeessRatio] * 1.35, .18, .55) : .18;
        v[DeessRelearn] = v[Valid]; // optional calibration, factory processing remains usable
    }
    void migrateModel5() noexcept
    {
        // Old qualified echoes changed the former de-esser detector path. The current detector
        // was pre-sustain in model6; retain this historical migration before the model7 bridge.
        if (v[Valid] > .5 && v[EchoConfidence] > 0)
            v[DeessRelearn] = 1;
    }
    void migrateModel6() noexcept
    {
        // Old frequency was a band centre; Natural uses a lower detector edge.
        // Preserve all other profile/automation values and offer optional range recalibration.
        v[DeessHz] = v[Valid] > .5 ? std::clamp(v[DeessHz] * .85, 4000., 7500.) : 5500.;
        v[DeessRelearn] = v[Valid];
    }
    void migrateDynamics() noexcept; // VoiceDynamics.h: makeup learned with the pre-1.2 control law
    bool plausible() const noexcept
    {
        for (size_t i = 0; i < v.size(); ++i)
            if (!std::isfinite(v[i]) || v[i] < low[i] || v[i] > high[i])
                return false;
        return (v[Valid] == 0 || v[Valid] == 1) && (v[Relearn] == 0 || v[Relearn] == 1) &&
               !(v[Valid] > .5 && v[Relearn] > .5) && (v[DeessRelearn] == 0 || v[DeessRelearn] == 1) &&
               ((v[EchoMs] == 0 && v[EchoGain] == 0 && v[EchoConfidence] == 0) ||
                (v[EchoMs] >= 20 && v[EchoMs] <= 120 && std::abs(v[EchoGain]) >= .01 &&
                 v[EchoConfidence] >= .25));
    }
};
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
    double dereverb = 0;    // appended: existing aggregate initializers and IDs retain their meaning
    bool broadcast = false; // v1.1 appended only; legacy projects remain off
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
    Cancelled,
    AnalysisOverload,
    Relearn,
    RelearnDeess
};
struct MeterFrame
{
    float input = 0, output = 0, expander = 0, compressor = 0, deesser = 0, deesserControl = 0, makeup = 0,
          dereverb = 0;
    std::array<Coeff, eqStages> eq{};
    float sampleRate = 48000, bypassMix = 1;
    float protect = 0; // sample-peak protection, dB
    float broadcastMix = 0, rider = 0, broadcastBody = 0, broadcastPeak = 0;
    std::array<Coeff, 5> broadcastEq{};
};
template <class T, size_t N> struct Spsc
{
    std::array<T, N> data{};
    std::atomic<unsigned> write{0}, read{0};
    bool push(const T &value) noexcept
    {
        const auto w = write.load(std::memory_order_relaxed);
        const unsigned next = unsigned((w + 1) % N);
        if (next == read.load(std::memory_order_acquire))
            return false;
        data[w] = value;
        write.store(unsigned(next), std::memory_order_release);
        return true;
    }
    bool pop(T &value) noexcept
    {
        const auto r = read.load(std::memory_order_relaxed);
        if (r == write.load(std::memory_order_acquire))
            return false;
        value = data[r];
        read.store(unsigned((r + 1) % N), std::memory_order_release);
        return true;
    }
    void reset() noexcept
    {
        read.store(0);
        write.store(0);
    } // only with producer/consumer stopped
};
struct Monitor : Spsc<MeterFrame, 64>
{
    std::atomic<bool> enabled{false};
};
struct SpectrumFrame
{
    std::array<float, spectrumPoints> db{};
    float sampleRate = 48000;
    int fftSize = 8192;
    uint64_t serial = 0;
};
struct SpectrumExchange
{
    std::atomic<uint64_t> version{0}, serial{0};
    std::array<std::atomic<float>, spectrumPoints> values{};
    std::atomic<float> rate{48000};
    std::atomic<int> size{8192};
    void store(const SpectrumFrame &f) noexcept
    {
        version.fetch_add(1, std::memory_order_acq_rel);
        for (size_t i = 0; i < values.size(); ++i)
            values[i].store(f.db[i], std::memory_order_relaxed);
        rate.store(f.sampleRate, std::memory_order_relaxed);
        size.store(f.fftSize, std::memory_order_relaxed);
        serial.store(f.serial, std::memory_order_relaxed);
        version.fetch_add(1, std::memory_order_release);
    }
    bool load(SpectrumFrame &f) const noexcept
    {
        const auto before = version.load(std::memory_order_acquire);
        if (before & 1)
            return false;
        SpectrumFrame next;
        for (size_t i = 0; i < values.size(); ++i)
            next.db[i] = values[i].load(std::memory_order_relaxed);
        next.sampleRate = rate.load(std::memory_order_relaxed);
        next.fftSize = size.load(std::memory_order_relaxed);
        next.serial = serial.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (before != version.load(std::memory_order_acquire))
            return false;
        f = next;
        return true;
    }
};
} // namespace voice
