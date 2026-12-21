#include "Signals.h"
#include "Test.h"
#include "VoiceEngine.h"
#include "fixtures/v10/Baseline10VoiceEngine.h"
#include <cstring>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
using namespace voice;
int main()
{
    try
    {
        double maximumError = 0;
        for (double sr : {22050., 44100., 48000., 96000., 192000.})
            for (int block : {1, 64, 511})
                for (double amount : {0., 25., 50., 75., 100.})
                    for (bool learned : {false, true})
                    {
                        auto current = std::make_unique<Engine>();
                        auto old = std::make_unique<baseline10::Engine>();
                        // v1.2 intentionally changes CLEAN timing, the DYNAMICS law and output peaks.
                        // Everything else (gain, low cut, tone, de-essing, De-Reverb) stays v1.0.
                        Controls c{2, 0, amount, 0, -9, false, amount, false};
                        baseline10::Controls b{2, 0, amount, 0, -9, false, amount};
                        Profile p;
                        baseline10::Profile bp;
                        if (learned)
                        {
                            p.v[Profile::Valid] = 1;
                            p.v[Profile::Noise] = -58;
                            p.v[Profile::Activity] = -48;
                            p.v[Profile::Body] = 1.7;
                            p.v[Profile::Presence] = 1.2;
                            p.v[Profile::Comp] = -32;
                        }
                        bp.v = p.v;
                        current->restored.store(p);
                        old->restored.store(bp);
                        current->setControls(c);
                        old->setControls(b);
                        current->prepare(sr);
                        old->prepare(sr);
                        // v1.0 faded in to a stored profile. Adopt it first, then start both settled.
                        double zero = 0, *silent[]{&zero, &zero};
                        current->process(silent, 2, 1, c);
                        old->process(silent, 2, 1, b);
                        current->prepare(sr);
                        old->prepare(sr);
                        std::mt19937 rng(43);
                        std::uniform_real_distribution<double> noise(-.08, .08);
                        for (int n = 0; n < int(sr * .32); n += block)
                        {
                            const int count = std::min(block, int(sr * .32) - n);
                            std::vector<double> a(size_t(count), 0), q(size_t(count), 0),
                                ar(size_t(count), 0), qr(size_t(count), 0);
                            for (int i = 0; i < count; ++i)
                            {
                                double t = (n + i) / sr;
                                a[size_t(i)] = q[size_t(i)] = noise(rng) + .2 * std::sin(2 * pi * 171 * t);
                                ar[size_t(i)] = qr[size_t(i)] = -a[size_t(i)];
                            }
                            double *pa[]{a.data(), ar.data()}, *pq[]{q.data(), qr.data()};
                            current->process(pa, 2, count, c);
                            old->process(pq, 2, count, b);
                            for (int i = 0; i < count; ++i)
                            {
                                maximumError = std::max(maximumError, std::abs(a[size_t(i)] - q[size_t(i)]));
                                check(a[size_t(i)] == q[size_t(i)] && ar[size_t(i)] == qr[size_t(i)],
                                      "OFF tone, de-ess, De-Reverb and gains exactly equal frozen v1.0");
                            }
                        }
                    }
        std::cout << "v1.0 OFF (CLEAN/DYNAMICS 0) maximum double difference=" << maximumError << '\n';
        for (double sr : {8000., 22050., 48000., 96000., 192000., 384000.})
        {
            auto stage = std::make_unique<Broadcast>();
            stage->prepare(sr, {});
            for (int n = 0; n < int(sr * .3); ++n)
            {
                double x = .1 * std::sin(2 * pi * 172 * n / sr), input[2]{x, -x}, out[2]{};
                stage->tick(input, out, 2, 0, 1, -24, -55, 0);
                auto m = stage->reading();
                double g = gain(m.rider + m.makeup - m.body - m.peak);
                check(out[0] == input[0] * g && out[1] == input[1] * g,
                      "entire Broadcast dynamics wet path uses current sample, not a dry latency mask");
                stage->tick(input, out, 2, 0, 0, -24, -55, 0);
                check(out[0] == input[0] && out[1] == input[1],
                      "EN0 and DYN0 neutral including leveler/makeup");
            }
        }
        // Bounded phrase lift must decay in pauses instead of accumulating background gain.
        auto stage = std::make_unique<Broadcast>();
        stage->prepare(48000, {});
        double lift = 0, pauseGain = 0;
        for (int n = 0; n < 48000 * 9; ++n)
        {
            bool voice = n < 48000 * 6;
            double x = (voice ? .022 : .0001) * std::sin(2 * pi * 170 * n / 48000.);
            double in[1]{x}, out[1]{};
            stage->tick(in, out, 1, 0, 1, voice ? -36 : -78, -55, 0);
            auto m = stage->reading();
            check(m.rider <= 4.000001 && m.rider >= -6.000001 && m.makeup <= 5.500001,
                  "separate bounded phrase leveler and makeup");
            if (voice)
                lift = std::max(lift, m.rider);
            if (n > 48000 * 7)
                pauseGain = std::max(pauseGain, m.rider + m.makeup - m.body - m.peak);
        }
        check(lift > .5, "quiet sustained phrase receives meaningful slow lift");
        check(pauseGain < .01, "established pause noise is not increasingly amplified");
        std::cout << "Phrase lift=" << lift << "dB; established-pause maximum gain=" << pauseGain << "dB\n";
        // A steady low-pass fan at -40dBFS must not acquire phrase lift/makeup without LEARN.
        auto fan = std::make_unique<Broadcast>();
        fan->prepare(48000, {});
        std::mt19937 fanRandom(918);
        std::normal_distribution<double> fanNoise(0, .06);
        double fanFirst = 0, fanSecond = 0, fanMaximum = 0;
        const double fanPole = std::exp(-2 * pi * 700 / 48000.);
        for (int n = 0; n < 48000 * 4; ++n)
        {
            const double noise = fanNoise(fanRandom);
            fanFirst = noise + fanPole * (fanFirst - noise);
            fanSecond = fanFirst + fanPole * (fanSecond - fanFirst);
            double x = fanSecond;
            double in[1]{x}, out[1]{};
            fan->tick(in, out, 1, 0, 1, -40, -55, 0);
            auto m = fan->reading();
            if (n > 48000)
                fanMaximum = std::max(fanMaximum, m.rider + m.makeup - m.body - m.peak);
        }
        check(fanMaximum < .01, "unlearned stationary noise cannot accumulate rider or makeup boost");
        std::cout << "Stationary fan maximum gain=" << fanMaximum << "dB\n";
        // A pre-CLEAN speech hold must not keep positive makeup alive on deeply attenuated tails.
        auto closed = std::make_unique<Broadcast>();
        closed->prepare(48000, {});
        double closedMaximum = 0;
        for (int n = 0; n < 96000; ++n)
        {
            double x = .00005 * std::sin(2 * pi * 170 * n / 48000.);
            double in[1]{x}, out[1]{};
            closed->tick(in, out, 1, 0, 1, -30, -55, 0);
            auto m = closed->reading();
            if (n > 48000)
                closedMaximum = std::max(closedMaximum, m.rider + m.makeup - m.body - m.peak);
        }
        check(closedMaximum < .01,
              "post-CLEAN qualification prevents positive gain on attenuated periodic room/noise tails");
        std::cout << "Deeply attenuated periodic tail maximum gain=" << closedMaximum << "dB\n";
        // All active processing is independent of host windows and future samples.
        for (double sr : {22050., 48000., 96000.})
        {
            std::vector<double> reference;
            for (int block : {1, 7, 64, 511, 2048})
            {
                auto e = std::make_unique<Engine>();
                Controls c{0, 80, 85, 90, 0, false, 70, true};
                e->setControls(c);
                e->prepare(sr);
                std::vector<double> x(size_t(sr * .25), 0);
                for (size_t n = 0; n < x.size(); ++n)
                    x[n] = speechSample(n, sr);
                for (size_t n = 0; n < x.size(); n += size_t(block))
                {
                    double *p[]{x.data() + n};
                    e->process(p, 1, int(std::min(size_t(block), x.size() - n)), c);
                }
                if (reference.empty())
                    reference = x;
                else
                    check(std::memcmp(x.data(), reference.data(), x.size() * sizeof(double)) == 0,
                          "ON whole output invariant to block boundaries");
            }
            auto a = std::make_unique<Engine>(), b = std::make_unique<Engine>();
            Controls c{0, 80, 85, 90, 0, false, 70, true};
            a->setControls(c);
            b->setControls(c);
            a->prepare(sr);
            b->prepare(sr);
            std::vector<double> x(size_t(sr * .3), 0), y;
            for (size_t n = 0; n < x.size(); ++n)
                x[n] = speechSample(n, sr);
            y = x;
            for (size_t n = y.size() / 2; n < y.size(); ++n)
                y[n] *= -3;
            double *px[]{x.data()}, *py[]{y.data()};
            a->process(px, 1, int(x.size()), c);
            b->process(py, 1, int(y.size()), c);
            check(std::memcmp(x.data(), y.data(), x.size() / 2 * sizeof(double)) == 0,
                  "ON future suffix cannot change earlier complete wet output");
        }
        auto both = std::make_unique<Broadcast>();
        auto bodyOnly = std::make_unique<Broadcast>();
        both->prepare(48000, {});
        bodyOnly->prepare(48000, {});
        bodyOnly->peakEnabled = false;
        double fullPeak = 0, bodyPeak = 0, fastMaximum = 0;
        for (int n = 0; n < 96000; ++n)
        {
            double t = n / 48000., x = .06 * std::sin(2 * pi * 190 * t);
            const double local = std::fmod(t, .4);
            if (local > .2 && local < .206)
                x += .8 * std::sin(pi * (local - .2) / .006);
            double in[1]{x}, a[1]{}, b[1]{};
            both->tick(in, a, 1, 0, 1, -24, -55, 0);
            bodyOnly->tick(in, b, 1, 0, 1, -24, -55, 0);
            if (n > 24000)
            {
                fullPeak = std::max(fullPeak, std::abs(a[0]));
                bodyPeak = std::max(bodyPeak, std::abs(b[0]));
                fastMaximum = std::max(fastMaximum, both->reading().peak);
            }
        }
        std::cout << "Measured shaped full/body peaks " << fullPeak << "/" << bodyPeak << " fast "
                  << fastMaximum << "\n";
        check(fastMaximum > 1 && fullPeak < bodyPeak * .9,
              "fast second stage provides measurable shaped-transient benefit beyond body compression");
        std::cout << "Two-stage vs body-only shaped peak=" << db(fullPeak / bodyPeak)
                  << "dB; fast maximum=" << fastMaximum << "dB\n";
        auto switched = std::make_unique<Engine>(), fixed = std::make_unique<Engine>();
        switched->prepare(48000);
        fixed->prepare(48000);
        Controls c{0, 0, 75, 75, 0, false, 0, false};
        double previousDelta = 0, maxChange = 0;
        for (int n = 0; n < 48000 * 4; ++n)
        {
            double a = .1 * std::cos(2 * pi * 200 * n / 48000.), b = a;
            double *pa[]{&a}, *pb[]{&b};
            c.broadcast = false;
            fixed->process(pb, 1, 1, c);
            c.broadcast = n >= 48000 && n < 96000;
            switched->process(pa, 1, 1, c);
            const double delta = a - b;
            maxChange = std::max(maxChange, std::abs(delta - previousDelta));
            previousDelta = delta;
            check(std::isfinite(a), "mode automation remains finite");
            if (n < 48000 || n > 144000)
                check(a == b, "OFF before and after a mode transition returns exactly to the normal path");
        }
        check(maxChange < .004,
              "bounded switching residual on a controlled 200Hz signal, no hard mode discontinuity");
        std::cout << "Mode-switch residual maximum per-sample change=" << maxChange << "\n";
        std::cout << "PASS " << checks << " Broadcast checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
