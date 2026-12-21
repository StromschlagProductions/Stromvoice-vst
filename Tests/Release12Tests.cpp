// Behaviour introduced with Stromvoice 1.2: DYNAMICS law, peak protection, CLEAN release, settled start.
#include "Test.h"
#include "VoiceEngine.h"
#include "fixtures/v10/Baseline10VoiceEngine.h"
#include <cfloat>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
using namespace voice;
namespace
{
double level(const std::vector<double> &x, size_t from)
{
    double sum = 0;
    for (size_t n = from; n < x.size(); ++n)
        sum += x[n] * x[n];
    return 10 * std::log10(sum / double(x.size() - from) + 1e-30);
}
std::vector<double> tone(double sr, double seconds, double dB)
{
    std::vector<double> x(size_t(sr * seconds), 0);
    for (size_t n = 0; n < x.size(); ++n)
        x[n] = gain(dB) * std::sin(2 * pi * 300 * double(n) / sr);
    return x;
}
std::vector<double> run(Engine &e, std::vector<double> x, const Controls &c)
{
    for (size_t n = 0; n < x.size(); n += 256)
    {
        double *p[]{x.data() + n};
        e.process(p, 1, int(std::min(size_t(256), x.size() - n)), c);
    }
    return x;
}
} // namespace
int main()
{
    try
    {
        // 1. Louder speech must never leave DYNAMICS quieter. The former summed law did exactly that.
        for (double sr : {44100., 48000., 96000.})
            for (double amount : {25., 40., 70., 100.})
            {
                double previous = -200;
                for (double in = -45; in <= -6; in += 3)
                {
                    auto e = std::make_unique<Engine>();
                    Controls c{0, 0, 0, amount, -12, false, 0, false};
                    e->prepare(sr);
                    const auto y = run(*e, tone(sr, 1.2, in), c);
                    const double out = level(y, y.size() / 2);
                    check(out > previous + .05, "DYNAMICS static curve rises monotonically");
                    previous = out;
                }
            }
        {
            auto old = std::make_unique<baseline10::Engine>();
            old->prepare(48000);
            baseline10::Controls c{0, 0, 0, 100, -12, false, 0};
            auto loud = tone(48000, 1.2, -9), soft = tone(48000, 1.2, -21);
            double *a[]{loud.data()}, *b[]{soft.data()};
            old->process(a, 1, int(loud.size()), c);
            old->prepare(48000);
            old->process(b, 1, int(soft.size()), c);
            check(level(loud, loud.size() / 2) < level(soft, soft.size() / 2),
                  "test signal reproduces the v1.0/v1.1 fold-back");
        }
        // 2. No finite sample exceeds the ceiling; below the knee the stage is bit exact; no delay.
        const double ceiling = gain(PeakProtect::ceilingDb);
        for (double sr : {44100., 48000., 192000.})
            for (bool broadcast : {false, true})
            {
                auto e = std::make_unique<Engine>();
                Controls c{24, 30, 100, 100, 24, false, 0, broadcast};
                e->prepare(sr);
                std::mt19937 rng(7);
                std::uniform_real_distribution<double> noise(-1, 1);
                std::vector<double> x(size_t(sr), 0);
                for (size_t n = 0; n < x.size(); ++n)
                    x[n] = n % 9001 < 4000 ? noise(rng) : (n % 9001 == 6000 ? 1. : 0.);
                for (double v : run(*e, x, c))
                    check(std::isfinite(v) && std::abs(v) <= ceiling, "output never exceeds the peak ceiling");
            }
        {
            PeakProtect p;
            p.prepare(48000);
            for (int n = 0; n < 48000; ++n)
                check(p.tick(gain(-4.001) * std::abs(std::sin(n * .03))) == 1, "exactly neutral below the knee");
            double before = 0;
            for (double x = .01; x < 40; x *= 1.01)
            {
                PeakProtect q;
                q.prepare(48000);
                const double y = x * q.tick(x);
                check(y > before && y < ceiling, "continuous, monotone and bounded curve");
                before = y;
            }
            auto e = std::make_unique<Engine>();
            e->prepare(48000);
            std::vector<double> x(480, 0);
            x[100] = 1;
            const auto y = run(*e, x, Controls{0, 0, 0, 0, 12, false, 0, false});
            for (int n = 0; n < 100; ++n)
                check(y[size_t(n)] == 0, "no pre-echo");
            check(std::abs(y[100]) > .5, "protected impulse leaves in its own input sample");
        }
        // 3. CLEAN: later and softer closing, unchanged depth, unchanged fast opening.
        for (double sr : {44100., 48000., 96000.})
        {
            auto e = std::make_unique<Engine>();
            auto dry = std::make_unique<Engine>();
            e->prepare(sr);
            dry->prepare(sr);
            std::mt19937 rng(5);
            std::normal_distribution<double> noise(0, gain(-75));
            std::vector<double> x(size_t(sr * 2.2), 0);
            for (size_t n = 0; n < x.size(); ++n)
            {
                const double t = double(n) / sr;
                x[n] = noise(rng) + (t < 1 || t >= 2 ? .1 * std::sin(2 * pi * 200 * t) : 0);
            }
            const Controls on{0, 25, 0, 0, 0, false, 0, false}, off{0, 0, 0, 0, 0, false, 0, false};
            const auto a = run(*e, x, on), b = run(*dry, x, off);
            auto reduction = [&](double from, double to)
            {
                double p = 0, q = 0;
                for (size_t n = size_t(from * sr); n < size_t(to * sr); ++n)
                {
                    p += a[n] * a[n];
                    q += b[n] * b[n];
                }
                return 10 * std::log10(q / p);
            };
            check(reduction(1.0, 1.12) < .5, "word ending stays open");
            check(reduction(1.16, 1.20) < 5, "CLEAN closes gently");
            const double depth = reduction(1.7, 1.95);
            check(depth > 9.5 && depth < 10.5, "established pause depth unchanged");
            check(reduction(2.004, 2.1) < .3, "next word opens immediately");
        }
        // 4. A stored profile and stored controls are effective from the first sample.
        {
            Profile p;
            p.v[Profile::Valid] = 1;
            p.v[Profile::Body] = -2;
            p.v[Profile::Mud] = -4;
            p.v[Profile::Comp] = -36;
            p.v[Profile::Makeup100] = 9;
            const Controls c{6, 60, 90, 90, -8, false, 40, true};
            auto fresh = std::make_unique<Engine>(), settled = std::make_unique<Engine>();
            fresh->prepare(48000);
            fresh->restored.store(p);
            settled->prepare(48000);
            settled->restored.store(p);
            run(*settled, std::vector<double>(48000, 0), c);
            settled->prepare(48000);
            const auto x = tone(48000, .5, -20);
            const auto a = run(*fresh, x, c), b = run(*settled, x, c);
            for (size_t n = 0; n < a.size(); ++n)
                check(a[n] == b[n], "first block after loading equals the settled plug-in");
        }
        // 5. Digital silence must not leave denormal detector states behind (CPU load in BROADCAST).
        {
            auto stage = std::make_unique<Broadcast>();
            stage->prepare(8000, {});
            double in[1], out[1];
            for (int n = 0; n < 8000 * 60; ++n)
            {
                in[0] = n < 8000 ? .1 * std::sin(2 * pi * 150 * n / 8000.) : 0;
                stage->tick(in, out, 1, .5, .4, n < 8000 ? -23 : -120, -55, 0);
            }
            check(stage->detectorsAtRest(), "detectors reach true zero in digital silence");
        }
        // 6. Makeup learned by v1.1 is only ever lowered, stays plausible, and factory data is untouched.
        {
            Profile factory, before;
            factory.migrateDynamics();
            check(factory.v == before.v, "factory profile unchanged");
            Profile learned;
            learned.v[Profile::Valid] = 1;
            learned.v[Profile::Rms50] = -22;
            learned.v[Profile::Rms90] = -17;
            learned.v[Profile::Peak80] = -11;
            learned.v[Profile::Comp] = -27;
            learned.v[Profile::FastComp] = -10;
            learned.v[Profile::Makeup25] = 3;
            learned.v[Profile::Makeup50] = 6;
            learned.v[Profile::Makeup75] = 9;
            learned.v[Profile::Makeup100] = 13;
            const Profile original = learned;
            learned.migrateDynamics();
            check(learned.plausible(), "migrated profile plausible");
            for (size_t i = 0; i < learned.v.size(); ++i)
                check(i >= Profile::Makeup25 && i <= Profile::Makeup100 ? learned.v[i] <= original.v[i]
                                                                        : learned.v[i] == original.v[i],
                      "only makeup knots change, and never upwards");
            check(learned.v[Profile::Makeup100] < 12, "excess makeup actually removed");
        }
        std::cout << "PASS " << checks << " Stromvoice 1.2 checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
