#include "Test.h"
#include "VoiceEngine.h"
#include "fixtures/v05/Baseline05VoiceEngine.h"
#include <cstring>
#include <memory>
#include <random>
#include <vector>
using namespace voice;
std::vector<double> signal(double sr, int count)
{
    std::mt19937 rng(31);
    std::uniform_real_distribution<double> noise(-.12, .12);
    std::vector<double> x(size_t(count), 0);
    for (int n = 0; n < count; ++n)
    {
        double t = n / sr;
        x[size_t(n)] = noise(rng) * std::exp(-std::fmod(t, .55) * 12) +
                       .003 * std::sin(2 * pi * 177 * t) * std::exp(-std::fmod(t, .55) * 35);
    }
    return x;
}
template <class E, class C>
std::vector<double> render(E &engine, const std::vector<double> &x, int block, C c)
{
    auto y = x;
    std::vector<double> r(y.size());
    for (size_t n = 0; n < y.size(); ++n)
        r[n] = -y[n];
    for (size_t n = 0; n < y.size(); n += size_t(block))
    {
        double *p[]{y.data() + n, r.data() + n};
        engine.process(p, 2, int(std::min(size_t(block), y.size() - n)), c);
    }
    for (size_t n = 0; n < y.size(); ++n)
        check(std::abs(y[n] + r[n]) < 1e-12, "linked stereo remains linked");
    return y;
}
int main()
{
    try
    {
        // Compare actual delivered v0.5 DYNAMICS, not a reconstruction of its current formulas.
        for (double sr : {16000., 44100., 48000., 96000., 192000.})
            for (double d : {0., 25., 50., 75., 100.})
                for (int block : {1, 64, 511})
                {
                    auto x = signal(sr, int(sr * .6));
                    auto current = std::make_unique<Engine>();
                    auto old = std::make_unique<baseline05::Engine>();
                    Controls c{3, 0, 0, d, -4, false, 0};
                    baseline05::Controls before{3, 0, 0, d, -4, false, 0};
                    current->setControls(c);
                    old->setControls(before);
                    current->prepare(sr);
                    old->prepare(sr);
                    auto y = render(*current, x, block, c), ref = render(*old, x, block, before);
                    check(std::memcmp(y.data(), ref.data(), y.size() * sizeof(double)) == 0,
                          "DYNAMICS+makeup audio byte-identical to frozen v0.5 at every macro point");
                }
        // The sparse inverse is a complete minimum-phase IIR with leading current-sample coefficient 1.
        // Check its entire expected response and exact dry recovery, not just its first impulse sample.
        for (double sr : {8000., 16000., 22050., 44100., 48000., 96000., 192000., 384000.})
            for (int block : {1, 7, 64, 511, 2048})
            {
                CausalEcho stage;
                stage.prepare(sr);
                stage.configure(31, .5);
                double in[2]{}, out[2]{};
                for (int n = 0; n < int(sr * 4); ++n)
                    stage.tick(in, out, 100);
                int lag = int(std::lround(sr * .031));
                int count = lag * 8 + 1;
                for (int offset = 0; offset < count; offset += block)
                    for (int j = 0; j < std::min(block, count - offset); ++j)
                    {
                        int n = offset + j;
                        in[0] = in[1] = n == 0 ? 1 : 0;
                        stage.tick(in, out, 100);
                        double expected = n % lag == 0 ? std::pow(-.5, n / lag) : 0;
                        check(std::abs(out[0] - expected) < 1e-11,
                              "whole IIR impulse equals analytical recurrence with zero transport shift");
                    }
                stage.prepare(sr);
                stage.configure(31, .5);
                in[0] = in[1] = 0;
                for (int n = 0; n < int(sr * 4); ++n)
                    stage.tick(in, out, 100);
                for (int n = 0; n < count; ++n)
                {
                    in[0] = in[1] = n == 0 ? 1 : n == lag ? .5 : 0;
                    stage.tick(in, out, 100);
                    check(std::abs(out[0] - (n == 0 ? 1 : 0)) < 1e-11,
                          "whole wet impulse restores dry reference, no delayed wet contribution");
                }
            }
        for (double sr : {8000., 16000., 44100., 48000., 96000., 192000., 384000.})
        {
            auto x = signal(sr, int(sr * .4));
            std::vector<double> reference;
            for (int block : {1, 7, 64, 511, 2048})
            {
                auto e = std::make_unique<Engine>();
                e->prepare(sr);
                Controls c{0, 80, 100, 100, 0, false, 100};
                auto y = render(*e, x, block, c);
                if (reference.empty())
                    reference = y;
                else
                    check(std::memcmp(reference.data(), y.data(), y.size() * sizeof(double)) == 0,
                          "all active stages independent of block boundaries");
            }
        }
        // DYNAMICS control is unchanged even with every upstream stage active and changed main audio.
        auto e = std::make_unique<Engine>();
        auto old = std::make_unique<baseline05::Engine>();
        e->prepare(48000);
        old->prepare(48000);
        e->monitor.enabled.store(true);
        old->monitor.enabled.store(true);
        auto x = signal(48000, 96000);
        Controls controls{0, 100, 100, 100, 0, false, 100};
        baseline05::Controls oldControls{0, 100, 100, 100, 0, false, 100};
        for (size_t n = 0; n < x.size(); n += 257)
        {
            int count = int(std::min(size_t(257), x.size() - n));
            std::vector<double> a(x.begin() + n, x.begin() + n + count), b = a;
            double *p[]{a.data()}, *q[]{b.data()};
            e->process(p, 1, count, controls);
            old->process(q, 1, count, oldControls);
            MeterFrame f;
            baseline05::MeterFrame g;
            while (e->monitor.pop(f))
            {
                check(old->monitor.pop(g), "aligned v0.5 meter frame");
                check(f.compressor == g.compressor && f.makeup == g.makeup,
                      "full-chain DYNAMICS/makeup gains unchanged");
            }
        }
        auto base = std::make_unique<Engine>(), active = std::make_unique<Engine>(),
             removed = std::make_unique<Engine>();
        removed->auditionRemoved.store(true);
        for (auto *p : {base.get(), active.get(), removed.get()})
        {
            Profile learned;
            learned.v[Profile::Valid] = 1;
            learned.v[Profile::EchoMs] = 31;
            learned.v[Profile::EchoGain] = .5;
            learned.v[Profile::EchoConfidence] = 1;
            p->restored.store(learned);
            p->setControls(Controls{0, 0, 0, 0, 0, false, 0});
            p->prepare(48000);
        }
        Controls c{0, 0, 0, 0, 0, false, 0};
        auto original = render(*base, x, 257, c);
        c.dereverb = 100;
        auto y = render(*active, x, 257, c), residual = render(*removed, x, 257, c);
        for (size_t n = 0; n < x.size(); ++n)
        {
            check(std::isfinite(y[n]) && std::isfinite(residual[n]), "full controls finite");
            check(std::abs(original[n] - y[n] - residual[n]) < 1e-12,
                  "actual removed monitor is the raw room-stage difference");
        }
        c.bypass = true;
        std::vector<double> silence(48000, 0);
        render(*removed, silence, 257, c);
        auto bypass = render(*removed, x, 257, c);
        check(std::memcmp(bypass.data(), x.data(), x.size() * sizeof(double)) == 0,
              "global bypass overrides every stage and removed monitor");
        // All active processing is past-only: changing a suffix cannot change any earlier output sample.
        auto a = std::make_unique<Engine>(), b = std::make_unique<Engine>();
        Profile room;
        room.v[Profile::Valid] = 1;
        room.v[Profile::EchoMs] = 31;
        room.v[Profile::EchoGain] = .5;
        room.v[Profile::EchoConfidence] = 1;
        a->restored.store(room);
        b->restored.store(room);
        a->prepare(48000);
        b->prepare(48000);
        c = Controls{0, 100, 100, 100, 0, false, 100};
        auto changed = x;
        for (size_t n = x.size() / 2; n < x.size(); ++n)
            changed[n] *= -3;
        c.bypass = false;
        auto first = render(*a, x, 511, c), second = render(*b, changed, 511, c);
        check(std::memcmp(first.data(), second.data(), x.size() / 2 * sizeof(double)) == 0,
              "future suffix cannot affect preceding output");
        std::cout << "PASS " << checks << " feedback integration checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
