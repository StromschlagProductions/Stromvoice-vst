#include "Signals.h"
#include "Test.h"
#include "VoiceEngine.h"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <new>
#include <random>
#include <vector>
#ifndef __SANITIZE_ADDRESS__
static std::atomic<bool> watchAlloc{false};
static std::atomic<int> allocations{0};
void *operator new(std::size_t n)
{
    if (watchAlloc.load())
        ++allocations;
    if (void *p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void *p) noexcept
{
    std::free(p);
}
void operator delete(void *p, std::size_t) noexcept
{
    std::free(p);
}
void *operator new[](std::size_t n)
{
    return ::operator new(n);
}
void operator delete[](void *p) noexcept
{
    ::operator delete(p);
}
void operator delete[](void *p, std::size_t) noexcept
{
    ::operator delete(p);
}
#endif
namespace
{
using namespace voice;
std::unique_ptr<Engine> make(double sr = 48000)
{
    auto e = std::make_unique<Engine>();
    e->prepare(sr);
    return e;
}
void zeros(Engine &e, int samples, Controls c = {})
{
    std::array<double, 257> x{};
    double *p[]{x.data()};
    while (samples > 0)
    {
        const int n = std::min(samples, 257);
        x.fill(0);
        e.process(p, 1, n, c);
        samples -= n;
    }
}
double tone(Engine &e, double frequency, double amplitude, double seconds, Controls c = {})
{
    double sum = 0;
    uint64_t used = 0;
    std::array<double, 257> x{};
    double *p[]{x.data()};
    const auto n = uint64_t(e.sampleRate() * seconds);
    for (uint64_t i = 0; i < n;)
    {
        const int block = int(std::min(uint64_t(257), n - i));
        for (int j = 0; j < block; ++j)
            x[size_t(j)] =
                amplitude * std::sin(2 * pi * frequency * double(i + uint64_t(j)) / e.sampleRate());
        e.process(p, 1, block, c);
        for (int j = 0; j < block; ++j)
            if (i + uint64_t(j) > n / 2)
            {
                sum += x[size_t(j)] * x[size_t(j)];
                ++used;
            }
        i += uint64_t(block);
    }
    return std::sqrt(sum / double(used));
}
void learn(Engine &e, bool silence = false, bool continuous = false, bool clipped = false)
{
    e.command.store(1);
    std::array<double, 317> x{};
    double *p[]{x.data()};
    const auto n = uint64_t(e.sampleRate() * 25.1);
    for (uint64_t i = 0; i < n;)
    {
        const int block = int(std::min(uint64_t(317), n - i));
        for (int j = 0; j < block; ++j)
        {
            const uint64_t k = i + uint64_t(j);
            x[size_t(j)] = silence      ? 0
                           : continuous ? .08 * std::sin(2 * pi * 300 * double(k) / e.sampleRate())
                           : clipped    ? 1.1 * std::sin(2 * pi * 1000 * double(k) / e.sampleRate())
                                        : speechSample(k, e.sampleRate());
        }
        e.process(p, 1, block, {});
        i += uint64_t(block);
    }
}
} // namespace
int main()
{
    try
    {
        using namespace voice;
        // Current sample feed-through at all rates / arbitrary block sizes; no hidden block delay.
        for (double sr : {8000., 22050., 44100., 48000., 88200., 96000., 192000., 384000.})
            for (int block : {1, 7, 64, 511, 2048})
            {
                auto e = make(sr);
                Controls c;
                c.clean = c.enhance = c.dynamics = 0;
                zeros(*e, int(sr * .1), c);
                std::vector<double> x(size_t(block), 0);
                x[0] = .5;
                double *p[]{x.data()};
                e->process(p, 1, block, c);
                check(std::abs(x[0]) > .1, "current-sample response / zero transport latency");
                for (auto v : x)
                    check(std::isfinite(v), "finite impulse");
            }
        auto e = make();
        Controls neutral;
        neutral.clean = neutral.enhance = neutral.dynamics = 0;
        const double low = tone(*e, 20, .1, 1, neutral), high = tone(*e, 1000, .1, 1, neutral);
        std::cout << "Low cut 20/1000 Hz: " << db(low / high) << " dB\n";
        check(db(low / high) < -20 && db(low / high) > -28, "moderate 75Hz second-order highpass");
        // Full neutral bypass ignores both gains and all filters after the documented transition.
        Controls by;
        by.input = 24;
        by.output = -24;
        by.bypass = true;
        zeros(*e, 48000, by);
        std::array<double, 19> dry{.123, -.98, 1.2, -2.5, 0, 1e-14};
        auto saved = dry;
        double *p[]{dry.data()};
        e->process(p, 1, int(dry.size()), by);
        check(dry == saved, "full exact bypass at settled endpoint");
        // Clean=0, enhance=0 and dynamics=0 leave only the documented low cut, no makeup.
        auto a = make(), b = make();
        Controls clean = neutral;
        clean.clean = 100;
        const double quietOff = tone(*a, 1000, .0001, 2, neutral), quietOn = tone(*b, 1000, .0001, 2, clean);
        const double exp = db(quietOn / quietOff);
        std::cout << "Expander quiet attenuation: " << exp << " dB\n";
        check(exp >= -12.1 && exp < -10, "limited gentle downward expansion");
        const double whisperOff = tone(*a, 1000, .004, 1, neutral),
                     whisperOn = tone(*b, 1000, .004, 1, clean);
        check(db(whisperOn / whisperOff) > -.3, "audible whisper preserved");
        // Fast reopening preserves consonants, hold preserves short pauses and natural tails.
        zeros(*b, 48000, clean);
        std::array<double, 64> onset{};
        onset.fill(.03);
        double *op[]{onset.data()};
        b->process(op, 1, 64, clean);
        check(std::abs(onset[32]) > .01, "word onset opens within submillisecond");
        a = make();
        b = make();
        Controls compression = neutral;
        compression.dynamics = 100;
        const double loudOff = tone(*a, 1000, .65, 2, neutral), loudOn = tone(*b, 1000, .65, 2, compression);
        const double comp = db(loudOn / loudOff);
        std::cout << "Compressor net at -3.74 dBFS peak: " << comp << " dB\n";
        check(comp < -4 && comp > -20, "two-stage narration compression");
        const double softOff = tone(*a, 1000, .003, 1, neutral),
                     softOn = tone(*b, 1000, .003, 1, compression);
        check(db(softOn / softOff) < 2.1, "makeup bounded at 2 dB; no quiet normalization");
        auto unbounded = make();
        Controls loud = neutral;
        loud.input = 24;
        loud.output = 24;
        check(tone(*unbounded, 1000, .5, 1, loud) > 10, "regular output peaks are not clipped or limited");
        // Detector is linked for stereo, with mirrored anti-phase signal preserving coherence.
        e = make();
        std::array<double, 257> l{}, r{};
        double *stereo[]{l.data(), r.data()};
        for (int block = 0; block < 90; ++block)
        {
            for (int i = 0; i < 257; ++i)
            {
                l[size_t(i)] = speechSample(uint64_t(block * 257 + i), 48000);
                r[size_t(i)] = -l[size_t(i)];
            }
            e->process(stereo, 2, 257, {});
            for (int i = 0; i < 257; ++i)
                check(l[size_t(i)] == -r[size_t(i)], "stereo anti-phase coherence");
        }
        // High frequency bursts cause selective dynamic reduction; low tones do not.
        e = make();
        e->monitor.enabled.store(true);
        Controls de = neutral;
        de.enhance = 100;
        tone(*e, 6800, .3, .4, de);
        MeterFrame f;
        float gr = 0;
        while (e->monitor.pop(f))
            gr = std::max(gr, f.deesser);
        std::cout << "De-esser 6.8kHz maximum reduction: " << gr << " dB\n";
        check(gr > 1 && gr <= 4.51, "sibilant dynamic attenuation capped");
        e = make();
        e->monitor.enabled.store(true);
        tone(*e, 500, .1, .4, de);
        gr = 0;
        while (e->monitor.pop(f))
            gr = std::max(gr, f.deesser);
        check(gr < .15, "de-esser avoids body tone");
        // Identical sample stream across irregular host blocks and full monitor queue.
        a = make();
        b = make();
        b->monitor.enabled.store(true);
        std::vector<double> whole(12007), chunked(12007);
        for (size_t i = 0; i < whole.size(); ++i)
            whole[i] = chunked[i] = speechSample(i, 48000);
        double *wp[]{whole.data()};
        a->process(wp, 1, int(whole.size()), {});
        for (size_t i = 0; i < chunked.size(); i += 37)
        {
            double *cp[]{chunked.data() + i};
            b->process(cp, 1, int(std::min(size_t(37), chunked.size() - i)), {});
        }
        check(whole == chunked, "block partition and telemetry overflow do not affect audio");
        // Calibrated thresholds follow manual input gain, without permanent re-analysis.
        a = make();
        b = make();
        Controls compensated;
        compensated.input = 6;
        compensated.output = -6;
        zeros(*a, 48000);
        zeros(*b, 48000, compensated);
        const double baseLevel = tone(*a, 1000, .08, 2), shiftedLevel = tone(*b, 1000, .08, 2, compensated);
        check(std::abs(db(shiftedLevel / baseLevel)) < .03, "input gain threshold compensation");
        // Measure burst attack / release and pause hold independently of steady-state curves.
        e = make();
        Controls burst = neutral;
        burst.clean = burst.dynamics = 100;
        zeros(*e, 48000, burst);
        e->monitor.enabled.store(true);
        tone(*e, 1000, .4, .25, burst);
        std::vector<MeterFrame> attack;
        while (e->monitor.pop(f))
            attack.push_back(f);
        check(attack.size() >= 24 && attack.front().compressor > 0 &&
                  attack.back().compressor > attack.front().compressor,
              "compressor attack responds and builds density");
        std::vector<MeterFrame> release;
        for (int window = 0; window < 100; ++window)
        {
            zeros(*e, 480, burst);
            while (e->monitor.pop(f))
                release.push_back(f);
        }
        check(release.size() == 100, "10ms telemetry cadence");
        check(release[4].expander < .05, "expander hold preserves a 50ms breath pause");
        check(release[49].expander > 6 && release.back().expander <= 12.01,
              "expander closes gently during a sustained pause");
        check(release[9].compressor > release.back().compressor && release.back().compressor < .5,
              "compressor releases without stuck gain reduction");
        std::cout << "Burst response: comp first/last attack=" << attack.front().compressor << "/"
                  << attack.back().compressor << " dB; exp at 50/500ms=" << release[4].expander << "/"
                  << release[49].expander << " dB; comp after 1s=" << release.back().compressor << " dB\n";
        // Learn paths: success, silence, unsuitable material, no pauses, clipping, cancellation.
        e = make();
        learn(*e);
        std::cout << "Synthetic speech learn status: " << int(e->status.load()) << '\n';
        check(e->status.load() == LearnStatus::Calibrated, "25-second modulated speech accepted");
        Profile learned;
        check(e->published.load(learned) && learned.v[Profile::Valid] == 1 && learned.plausible(),
              "learned bounded profile");
        learn(*e, true);
        check(e->status.load() == LearnStatus::Insufficient, "silence rejected");
        Profile kept;
        e->published.load(kept);
        check(kept.v == learned.v, "failed relearn retains valid calibration");
        learn(*e, false, true);
        check(e->status.load() == LearnStatus::NoPauses, "continuous tone rejected");
        learn(*e, false, false, true);
        check(e->status.load() == LearnStatus::Clipped, "clipping rejected");
        e->command.store(1);
        zeros(*e, 4800);
        e->command.store(2);
        zeros(*e, 1);
        check(e->status.load() == LearnStatus::Cancelled, "abort");
        e->published.load(kept);
        check(kept.v == learned.v, "abort preserves profile");
        e->command.store(1);
        zeros(*e, 4800);
        Controls changed;
        changed.input = 6;
        zeros(*e, 4800, changed);
        check(e->status.load() == LearnStatus::InputChanged, "gain changes invalidate partial learn");
        e->command.store(3);
        zeros(*e, 1);
        e->published.load(kept);
        check(kept.v == Profile{}.v, "factory calibration reset");
        // Repeated valid calibration is deterministic and has no runaway adaptation.
        zeros(*e, 48000);
        learn(*e);
        e->published.load(kept);
        for (size_t i = 0; i < kept.v.size(); ++i)
            check(std::abs(kept.v[i] - learned.v[i]) < .5, "repeat calibration stable within 0.5 dB / Hz");
        // Invalid samples / extreme input / automation never poison later finite samples.
        e = make();
        std::mt19937 random(17);
        for (int k = 0; k < 200; ++k)
        {
            l.fill(k % 3 == 0   ? std::numeric_limits<double>::quiet_NaN()
                   : k % 3 == 1 ? std::numeric_limits<double>::infinity()
                                : 1000);
            r.fill(-.05);
            Controls c;
            c.input = k % 2 ? 24 : -24;
            c.output = k % 2 ? -24 : 24;
            c.clean = random() % 101;
            c.enhance = random() % 101;
            c.dynamics = random() % 101;
            e->process(stereo, 2, 257, c);
            for (auto v : l)
                check(std::isfinite(v), "invalid sample containment");
        }
        e = make();
        e->monitor.enabled.store(true);
        e->command.store(1);
#ifndef __SANITIZE_ADDRESS__
        allocations.store(0);
        watchAlloc.store(true);
#endif
        const auto start = std::chrono::steady_clock::now();
        for (int k = 0; k < 5000; ++k)
        {
            for (int i = 0; i < 257; ++i)
            {
                l[size_t(i)] = speechSample(uint64_t(k * 257 + i), 48000);
                r[size_t(i)] = l[size_t(i)];
            }
            e->process(stereo, 2, 257, {});
            while (e->monitor.pop(f))
            {
            };
        }
#ifndef __SANITIZE_ADDRESS__
        watchAlloc.store(false);
        check(allocations.load() == 0, "no allocations, including learn completion and telemetry");
#endif
        std::cout << "Stereo 26.77s DSP + synthetic generator wall time: "
                  << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count()
                  << " s\n";
        std::cout << "PASS " << checks << " checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
