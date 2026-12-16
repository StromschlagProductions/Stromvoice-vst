#include "Test.h"
#include "VoiceEngine.h"
#include "fixtures/BaselineV03Engine.h"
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
template <class E> std::vector<double> render(E &engine, const std::vector<double> &x, int block, Controls c)
{
    auto y = x;
    std::vector<double> right(y.size());
    for (size_t n = 0; n < y.size(); ++n)
        right[n] = -y[n];
    for (size_t n = 0; n < y.size(); n += size_t(block))
    {
        double *p[]{y.data() + n, right.data() + n};
        engine.process(p, 2, int(std::min(size_t(block), y.size() - n)), c);
    }
    for (size_t n = 0; n < y.size(); ++n)
        check(std::abs(y[n] + right[n]) < 1e-12, "linked stereo remains linked");
    return y;
}
int main()
{
    try
    {
        for (double sr : {8000., 16000., 44100., 48000., 96000., 192000., 384000.})
        {
            auto x = signal(sr, int(sr * .8));
            for (int block : {1, 7, 64, 511, 2048})
            {
                auto current = std::make_unique<Engine>();
                auto old = std::make_unique<BaselineV03Engine>();
                current->prepare(sr);
                old->prepare(sr);
                Controls c{3, 73, 91, 82, -4, false, 0};
                auto y = render(*current, x, block, c), before = render(*old, x, block, c);
                check(std::memcmp(y.data(), before.data(), y.size() * sizeof(double)) == 0,
                      "0% is byte-identical complete v0.3 processing");
            }
            // Vary block segmentation under active processing; previous/future block boundaries cannot shift
            // audio.
            std::vector<double> reference;
            for (int block : {1, 7, 64, 511, 2048})
            {
                auto current = std::make_unique<Engine>();
                current->prepare(sr);
                Controls c{0, 0, 0, 0, 0, false, 100};
                auto y = render(*current, x, block, c);
                if (reference.empty())
                    reference = y;
                else
                    check(std::memcmp(y.data(), reference.data(), y.size() * sizeof(double)) == 0,
                          "active path independent of block boundaries");
            }
        }
        auto x = signal(48000, 96000);
        auto base = std::make_unique<Engine>(), active = std::make_unique<Engine>(),
             removed = std::make_unique<Engine>();
        removed->auditionRemoved.store(true);
        for (auto *e : {base.get(), active.get(), removed.get()})
            e->prepare(48000);
        Controls c{0, 100, 100, 100, 0, false, 0};
        auto original = render(*base, x, 257, c);
        c.dereverb = 100;
        auto y = render(*active, x, 257, c), residual = render(*removed, x, 257, c);
        int affected = 0;
        for (size_t n = 0; n < x.size(); ++n)
        {
            check(std::isfinite(y[n]) && std::isfinite(residual[n]), "full controls active finite");
            check(std::abs(original[n] - y[n] - residual[n]) < 1e-13,
                  "removed monitor is actual linear difference through unchanged CLEAN/DYNAMICS gain");
            if (std::abs(original[n]) > 1e-9)
            {
                double g = y[n] / original[n];
                check(g >= .50118 && g <= 1.00001, "complete chain has no shifted wet signal");
                if (g < .9)
                    ++affected;
            }
        }
        check(affected > 1000, "combined full controls exercise meaningful dereverb");
        // Bypass must override the hidden removed monitor and every processing stage.
        c.bypass = true;
        std::vector<double> silence(48000, 0);
        render(*removed, silence, 257, c);
        auto bypass = render(*removed, x, 257, c);
        check(std::memcmp(bypass.data(), x.data(), x.size() * sizeof(double)) == 0,
              "global bypass remains byte-identical even with dereverb and removed active");
        auto neutralRemoved = std::make_unique<Engine>();
        neutralRemoved->auditionRemoved.store(true);
        neutralRemoved->prepare(48000);
        c.bypass = false;
        c.dereverb = 0;
        auto none = render(*neutralRemoved, x, 257, c);
        for (double s : none)
            check(s == 0, "removed monitor silent at zero amount");
        std::cout << "PASS " << checks << " De-Reverb integration checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
