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
        e.serviceAnalysis();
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
        e.serviceAnalysis();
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
        e.serviceAnalysis();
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
        check(db(low / high) < -50 && db(low / high) > -55, "90Hz fourth-order Butterworth highpass");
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
        check(exp >= -30.1 && exp < -29, "bounded stronger established-pause attenuation");
        const double whisperOff = tone(*a, 1000, .004, 1, neutral),
                     whisperOn = tone(*b, 1000, .004, 1, clean);
        check(db(whisperOn / whisperOff) > -.3, "audible whisper preserved");
        // Fast reopening preserves consonants, hold preserves short pauses and natural tails.
        zeros(*b, 48000, clean);
        std::array<double, 64> onset{};
        onset.fill(.03);
        double *op[]{onset.data()};
        b->process(op, 1, 64, clean);
        auto onsetReference = make();
        zeros(*onsetReference, 48000, neutral);
        std::array<double, 64> referenceOnset;
        referenceOnset.fill(.03);
        double *refp[]{referenceOnset.data()};
        onsetReference->process(refp, 1, 64, neutral);
        check(std::abs(onset[32] / referenceOnset[32]) > .75,
              "word onset opens within submillisecond relative to the same causal low cut");
        a = make();
        b = make();
        Controls compression = neutral;
        compression.dynamics = 100;
        const double loudOff = tone(*a, 1000, .65, 2, neutral), loudOn = tone(*b, 1000, .65, 2, compression);
        const double comp = db(loudOn / loudOff);
        std::cout << "Compressor net at -3.74 dBFS peak: " << comp << " dB\n";
        check(comp < -15 && comp > -32, "two-stage narration compression");
        const double softOff = tone(*a, 1000, .003, 1, neutral),
                     softOn = tone(*b, 1000, .003, 1, compression);
        check(db(softOn / softOff) < 4.1, "factory makeup bounded at 4 dB; no quiet normalization");
        auto unbounded = make();
        Controls loud = neutral;
        loud.input = 24;
        loud.output = 24;
        const double protectedRms = tone(*unbounded, 1000, .5, 1, loud);
        check(protectedRms > .5 && protectedRms < gain(PeakProtect::ceilingDb),
              "v1.2 peak protection keeps extreme gain below the ceiling");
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
            Controls activeRoom;
            activeRoom.dereverb = 100;
            e->process(stereo, 2, 257, activeRoom);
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
        check(gr > 4 && gr <= 11.21, "sibilant dynamic attenuation capped");
        e = make();
        e->monitor.enabled.store(true);
        tone(*e, 500, .1, .4, de);
        gr = 0;
        while (e->monitor.pop(f))
            gr = std::max(gr, f.deesser);
        check(gr < .15, "de-esser avoids body tone");
        // Post-EQ single-pass integration: complete engine equals tone EQ followed once by Natural.
        // An old dynamic presence cut, duplicate de-esser or pre-EQ sidechain would break this equality.
        for (double rate : {22050., 48000., 96000.})
            for (double amount : {0., 25., 50., 75., 100.})
            {
                auto eqOnly = make(rate), combined = make(rate);
                eqOnly->deessEnabled.store(false);
                Controls c = neutral;
                c.enhance = amount;
                zeros(*eqOnly, int(rate * 2), c);
                zeros(*combined, int(rate * 2), c);
                NaturalDeesser isolated;
                isolated.prepare(rate);
                double zero[1]{0}, ignored[1]{};
                const double strength = NaturalDeesser::amountForEnhance(amount);
                for (int n = 0; n < int(rate * 2); ++n)
                    isolated.tick(zero, ignored, 1, strength);
                for (int start = 0; start < int(rate * .4); start += 257)
                {
                    std::array<double, 257> x{}, y{};
                    for (int i = 0; i < 257; ++i)
                    {
                        const double t = (start + i) / rate;
                        x[size_t(i)] = y[size_t(i)] =
                            speechSample(uint64_t(start + i), rate) +
                            (t > .05 && t < .1 ? .2 * std::sin(2 * pi * 6500 * t) : 0);
                    }
                    double *px[]{x.data()}, *py[]{y.data()};
                    eqOnly->process(px, 1, 257, c);
                    combined->process(py, 1, 257, c);
                    for (int i = 0; i < 257; ++i)
                    {
                        double in[1]{x[size_t(i)]}, out[1]{};
                        isolated.tick(in, out, 1, strength);
                        check(
                            std::abs(y[size_t(i)] - out[0]) < 1e-10,
                            "integrated Natural de-esser exactly once after EQ, no old presence attenuation");
                    }
                }
            }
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
        Profile calibrated;
        calibrated.v[Profile::Valid] = 1;
        a->restored.store(calibrated);
        b->restored.store(calibrated);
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
        check(release[9].expander < .05 && release[39].expander > 20 && release[49].expander > 28 &&
                  release.back().expander > 29 && release.back().expander <= 30.01,
              "expander protects short gaps and reaches deep attenuation promptly");
        check(release[9].compressor > release.back().compressor && release.back().compressor < 1,
              "compressor releases without stuck gain reduction");
        std::cout << "Burst response: comp first/last attack=" << attack.front().compressor << "/"
                  << attack.back().compressor << " dB; exp at 50/500ms=" << release[4].expander << "/"
                  << release[49].expander << " dB; comp after 1s=" << release.back().compressor << " dB\n";
        // Physical low-cut response, including the two different Butterworth SOS Q values.
        for (double cutoff : {85., 90., 100.})
        {
            auto hpEngine = make();
            Profile hpProfile;
            hpProfile.v[Profile::HP] = cutoff;
            hpEngine->restored.store(hpProfile);
            zeros(*hpEngine, 96000, neutral);
            const double pass = tone(*hpEngine, 1000, .05, 1, neutral);
            const double atCut = tone(*hpEngine, cutoff, .05, 1, neutral);
            const double octave = tone(*hpEngine, cutoff / 2, .05, 1, neutral);
            check(std::abs(db(atCut / pass) + 3.0103) < .1, "fourth-order Butterworth -3dB cutoff");
            check(db(octave / pass) < -23.9 && db(octave / pass) > -24.3,
                  "24dB per octave low-cut characteristic");
        }
        // Independent, substantial macro transfer functions: 0/25/50/75/100, with makeup cancelled.
        double lastEnhance = -100, lastClean = 1;
        for (int percent : {0, 25, 50, 75, 100})
        {
            auto eq = make();
            Controls c = neutral;
            c.enhance = percent;
            const double level = tone(*eq, 2800, .02, 1.4, c);
            auto referenceEngine = make();
            const double baseline = tone(*referenceEngine, 2800, .02, 1.4, neutral);
            const double eqDb = db(level / baseline);
            check(eqDb > lastEnhance - .02, "ENHANCE response monotonic");
            lastEnhance = eqDb;
            if (percent == 50)
                check(eqDb > .8 && eqDb < 1.8, "ENHANCE50 has moderate presence correction");
            if (percent == 100)
                check(eqDb > 1.5 && eqDb < 3.0,
                      "ENHANCE100 has bounded useful presence rather than excessive lift");
            auto compEngine = make();
            Profile curve;
            curve.v[Profile::Valid] = 1;
            curve.v[Profile::Comp] = -25;
            curve.v[Profile::FastComp] = 24;
            compEngine->restored.store(curve);
            c = neutral;
            c.dynamics = percent;
            zeros(*compEngine, 96000, c);
            const double lowTone = tone(*compEngine, 1000, gain(-16), 2, c),
                         highTone = tone(*compEngine, 1000, gain(-8), 2, c);
            const double measuredRatio = 8 / db(highTone / lowTone),
                         expectedRatio = 1 + 3.5 * percent / 100.0;
            check(std::abs(measuredRatio - expectedRatio) < .08, "actual DYNAMICS ratio mapping");
            auto cleanEngine = make();
            c = neutral;
            c.clean = percent;
            const double cleaned = tone(*cleanEngine, 1000, .0001, 2, c);
            auto cleanRef = make();
            const double unclean = tone(*cleanRef, 1000, .0001, 2, neutral);
            const double cleanDb = db(cleaned / unclean);
            check(cleanDb <= lastClean + .02 && cleanDb >= -30.1, "CLEAN monotonic bounded attenuation");
            lastClean = cleanDb;
            std::cout << "Macro " << percent << ": enhance2.8k=" << eqDb << " dB, ratio=" << measuredRatio
                      << ", clean=" << cleanDb << " dB\n";
        }
        // FFT is data-only: no processing until the explicit non-audio pump, correct SR/Nyquist.
        for (double sr : {44100., 48000., 96000.})
        {
            auto fftEngine = make(sr);
            fftEngine->analysis.displayEnabled.store(true);
            fftEngine->monitor.enabled.store(true);
            tone(*fftEngine, 1000, .1, .7, neutral);
            SpectrumFrame spec;
            check(fftEngine->analysis.spectrum.load(spec) && spec.serial > 0,
                  "off-audio full FFT produced data");
            const double upper = std::min(20000.0, sr / 2);
            auto nearest = [&](double hz)
            { return size_t(std::round(std::log(hz / 20) / std::log(upper / 20) * (spectrumPoints - 1))); };
            const auto index = nearest(1000);
            float measured = -120;
            for (size_t k = index - 1; k <= index + 1; ++k)
                measured = std::max(measured, spec.db[k]);
            check(std::abs(measured + 20) < 1.7, "FFT dBFS/bin calibration for -20dBFS tone");
            check(spec.db[nearest(100)] < -60, "FFT does not invent bass signal");
            check(spec.fftSize >= 8192, "FFT resolution at primary sample rates");
            for (double hz : {30., 19000.})
            {
                auto edge = make(sr);
                edge->analysis.displayEnabled.store(true);
                tone(*edge, hz, .1, .7, neutral);
                SpectrumFrame measuredEdge;
                check(edge->analysis.spectrum.load(measuredEdge), "FFT edge signal published");
                const auto centre = nearest(hz);
                float peakDb = -120;
                for (size_t k = centre > 1 ? centre - 2 : 0;
                     k <= std::min(size_t(spectrumPoints - 1), centre + 2); ++k)
                    peakDb = std::max(peakDb, measuredEdge.db[k]);
                check(peakDb > -24 && peakDb < -18, "FFT measures actual low and high frequency coverage");
            }
        }
        // Consumer backlog never stalls or allocates on audio; calibration fails safely.
        auto overloaded = make();
        Profile prior;
        prior.v[Profile::Valid] = 1;
        overloaded->restored.store(prior);
        zeros(*overloaded, 1);
        overloaded->command.store(1);
        std::array<double, 1024> overloadSignal{};
        double *overloadPtr[]{overloadSignal.data()};
        for (int n = 0; n < 300; ++n)
        {
            overloadSignal.fill(.02);
            overloaded->process(overloadPtr, 1, 1024, {});
        }
        check(overloaded->status.load() == LearnStatus::AnalysisOverload,
              "analysis overflow rejected without waiting");
        Profile retained;
        overloaded->published.load(retained);
        check(retained.v == prior.v, "analysis overflow retains valid calibration");
        auto finishing = make();
        finishing->command.store(1);
        finishing->process(overloadPtr, 1, 1, {});
        finishing->analysis.progress.store(1); // Training window complete; analysis worker is replaying.
        finishing->analysis.displayEnabled.store(true);
        for (int n = 0; n < 300; ++n)
        {
            overloadSignal.fill(.02);
            finishing->process(overloadPtr, 1, 1024, {});
        }
        check(finishing->analysis.dropped.load() > 0 && finishing->status.load() == LearnStatus::Learning,
              "display overflow during final replay does not reject a complete training window");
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
        changed.input = .5;
        zeros(*e, 4800, changed);
        check(e->status.load() == LearnStatus::InputChanged,
              "one0.5dB button step invalidates partial learn");
        e->command.store(1);
        zeros(*e, 4800);
        changed.input = .01;
        zeros(*e, 4800, changed);
        check(e->status.load() == LearnStatus::InputChanged,
              "fine direct gain entry invalidates partial learn");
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
            c.dereverb = random() % 101;
            e->process(stereo, 2, 257, c);
            for (auto v : l)
                check(std::isfinite(v), "invalid sample containment");
        }
        e = make();
        e->monitor.enabled.store(true);
        e->command.store(1);
#ifndef __SANITIZE_ADDRESS__
        allocations.store(0);

#endif
        const auto start = std::chrono::steady_clock::now();
        for (int k = 0; k < 5000; ++k)
        {
            for (int i = 0; i < 257; ++i)
            {
                l[size_t(i)] = speechSample(uint64_t(k * 257 + i), 48000);
                r[size_t(i)] = l[size_t(i)];
            }
#ifndef __SANITIZE_ADDRESS__
            watchAlloc.store(true);
#endif
            Controls activeRoom;
            activeRoom.dereverb = 100;
            e->process(stereo, 2, 257, activeRoom);
#ifndef __SANITIZE_ADDRESS__
            watchAlloc.store(false);
#endif
            e->serviceAnalysis();
            while (e->monitor.pop(f))
            {
            };
        }
#ifndef __SANITIZE_ADDRESS__
        watchAlloc.store(false);
        check(allocations.load() == 0,
              "no audio-path allocations, including mailbox acceptance and telemetry");
#endif
        check(e->status.load() == LearnStatus::Calibrated,
              "off-thread analysis completed while real-time path remained allocation-free");
#ifndef __SANITIZE_ADDRESS__
        allocations.store(0);
        Controls broadcastControl{0, 70, 80, 85, 0, false, 100, true};
        for (int k = 0; k < 400; ++k)
        {
            for (int i = 0; i < 257; ++i)
                l[size_t(i)] = r[size_t(i)] = speechSample(uint64_t(k * 257 + i), 48000);
            watchAlloc.store(true);
            e->process(stereo, 2, 257, broadcastControl);
            watchAlloc.store(false);
        }
        check(allocations.load() == 0,
              "Broadcast activation, detector history, automation and active audio allocate nothing");
#endif
        std::cout << "Stereo 26.77s DSP + worker FFT + synthetic generator wall time: "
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
