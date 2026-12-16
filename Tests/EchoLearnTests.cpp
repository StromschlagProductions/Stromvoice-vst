#include "Test.h"
#include "VoiceEcho.h"
#include <iostream>
#include <random>
#include <vector>
using namespace voice;
int main()
{
    try
    {
        const double sr = 48000;
        const int count = int(sr * 30);
        std::mt19937 rng(914);
        std::uniform_real_distribution<double> noise(-.1, .1);
        std::vector<std::array<float, 2>> dry(size_t(count), {0, 0});
        for (int n = 0; n < count; ++n)
        {
            double t = n / sr;
            double envelope = std::fmod(t, .7) < .48 ? 1 : .06;
            float x = float(noise(rng) * envelope);
            dry[size_t(n)] = {x, -x};
        }
        auto estimate = [&](const std::vector<std::array<float, 2>> &x)
        {
            std::vector<std::array<float, 2>> past(x.begin(), x.begin() + int(sr * 25));
            return learnEcho(past, sr, 2);
        };
        auto none = estimate(dry);
        check(none.confidence == 0, "dry aperiodic source has no echo hypothesis");
        for (auto hypothesis : {std::pair<double, double>{31, .5}, {65, .5}, {31, -.35}, {7, .5}})
        {
            int lag = int(std::lround(sr * hypothesis.first * .001));
            auto wet = dry;
            for (int n = lag; n < count; ++n)
                for (int c = 0; c < 2; ++c)
                    wet[size_t(n)][size_t(c)] += float(hypothesis.second * dry[size_t(n - lag)][size_t(c)]);
            auto p = estimate(wet);
            std::cout << "Echo " << hypothesis.first << "ms " << hypothesis.second << ": learned "
                      << p.milliseconds << "ms " << p.coefficient << " confidence " << p.confidence << '\n';
            if (hypothesis.first < 20)
            {
                check(p.confidence == 0, "ambiguous sub20ms echoes are explicitly not claimed");
                continue;
            }
            check(std::abs(p.milliseconds - hypothesis.first) < .03,
                  "learned delay from wet-only past audio");
            check(std::abs(p.coefficient) <= .55 && p.confidence >= .25, "bounded qualified model");
            CausalEcho stage;
            stage.prepare(sr, p.milliseconds, p.coefficient);
            double input[2]{}, output[2]{};
            double before = 0, after = 0;
            for (int n = 0; n < count; ++n)
            {
                for (int c = 0; c < 2; ++c)
                    input[c] = wet[size_t(n)][size_t(c)];
                stage.tick(input, output, 100);
                if (n >= int(sr * 25))
                {
                    double ref = dry[size_t(n)][0];
                    before += (input[0] - ref) * (input[0] - ref);
                    after += (output[0] - ref) * (output[0] - ref);
                }
            }
            double improvement = 10 * std::log10(before / std::max(1e-30, after));
            std::cout << "Held-out improvement " << improvement << " dB\n";
            check(improvement > 12, "learned inverse improves held-out data, not only its training window");
        }
        auto moving = dry;
        for (int n = int(sr * .032); n < count; ++n)
        {
            int lag = int(std::lround(sr * (.031 + .0002 * std::sin(2 * pi * n / (sr * 7)))));
            for (int c = 0; c < 2; ++c)
                moving[size_t(n)][size_t(c)] += .5f * dry[size_t(n - lag)][size_t(c)];
        }
        auto uncertain = estimate(moving);
        check(uncertain.confidence == 0,
              "moving delay is rejected instead of imposing a wrong fixed inverse");
        for (double fundamental : {55., 110., 220.})
        {
            std::vector<std::array<float, 2>> tone(size_t(count), {0, 0});
            for (int n = 0; n < count; ++n)
            {
                double t = n / sr;
                double x = 0;
                for (int harmonic = 1; harmonic <= 40; ++harmonic)
                    x += .03 / harmonic * std::sin(2 * pi * fundamental * harmonic * t);
                tone[size_t(n)] = {float(x), float(x)};
            }
            auto p = estimate(tone);
            std::cout << "Held vowel proxy " << fundamental << " Hz: " << p.milliseconds << "ms confidence "
                      << p.confidence << '\n';
            check(p.confidence == 0, "held voiced harmonics cannot be learned as a room echo");
        }
        for (double amount : {25., 50., 75.})
        {
            CausalEcho stage;
            stage.prepare(sr, 31, .5);
            double x[2]{}, y[2]{};
            int lag = int(sr * .031);
            for (int n = 0; n < lag * 6; ++n)
            {
                x[0] = x[1] = n == 0 ? 1 : 0;
                stage.tick(x, y, amount);
                double expected = n == 0 ? 1 : n % lag == 0 ? amount * .01 * std::pow(-.5, n / lag) : 0;
                check(std::abs(y[0] - expected) < 1e-12,
                      "partial amount scales the current-sample inverse response without extra echoes");
            }
        }
        std::cout << "PASS " << checks << " echo learning checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
