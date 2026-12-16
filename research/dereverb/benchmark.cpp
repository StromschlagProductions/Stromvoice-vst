#include "ChainEngine.h"
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    std::ofstream out(argv[1]);
    out << std::setprecision(12) << "[\n";
    bool first = true;
    for (bool complete : {false, true})
        for (double sr : {16000., 44100., 48000., 96000., 192000.})
            for (int channels : {1, 2})
                for (int block : {64, 256, 1024})
                    for (int version : {0, 1, 2})
                    {
                        const auto mode =
                            version == 1 ? dereverb::Method::ProtectedSustain : dereverb::Method::Sustain;
                        const bool enabled = version < 2;
                        if (!complete && !enabled)
                            continue;
                        dereverb::Prototype p;
                        p.prepare(sr, channels, mode);
                        p.setAmount(100);
                        auto e = std::make_unique<voice::Engine>();
                        e->prepare(sr);
                        if (enabled)
                            e->configureResearch(channels, mode, 100);
                        voice::Controls c;
                        c.clean = c.enhance = c.dynamics = 100;
                        std::mt19937 rng(31);
                        std::uniform_real_distribution<double> noise(-.1, .1);
                        std::array<std::vector<double>, 2> x;
                        for (auto &channel : x)
                            channel.resize(size_t(block));
                        std::vector<double> times;
                        times.reserve(size_t(sr * 6 / block) + 1);
                        double maximum = 0;
                        size_t misses = 0;
                        const auto cpuStart = std::clock();
                        double processedTime = 0;
                        for (int start = 0; start < int(sr * 6); start += block)
                        {
                            const int count = std::min(block, int(sr * 6) - start);
                            for (int j = 0; j < count; ++j)
                            {
                                const double t = (start + j) / sr;
                                const double envelope = std::exp(-std::max(0., std::fmod(t, 1.5) - .4) * 12);
                                for (int ch = 0; ch < channels; ++ch)
                                    x[ch][j] = noise(rng) * envelope;
                            }
                            const auto time = std::chrono::steady_clock::now();
                            if (complete)
                            {
                                double *ptr[]{x[0].data(), x[1].data()};
                                e->process(ptr, channels, count, c);
                            }
                            else
                                for (int j = 0; j < count; ++j)
                                {
                                    double in[2] = {x[0][j], x[1][j]}, y[2]{};
                                    p.tick(in, y);
                                    for (int ch = 0; ch < channels; ++ch)
                                        x[ch][j] = y[ch];
                                }
                            const double seconds =
                                std::chrono::duration<double>(std::chrono::steady_clock::now() - time)
                                    .count();
                            for (int ch = 0; ch < channels; ++ch)
                                for (int j = 0; j < count; ++j)
                                    if (!std::isfinite(x[ch][j]))
                                        return 2;
                            times.push_back(seconds);
                            processedTime += seconds;
                            maximum = std::max(maximum, seconds);
                            if (seconds > count / sr)
                                ++misses;
                        }
                        const double cpu = double(std::clock() - cpuStart) / CLOCKS_PER_SEC;
                        std::sort(times.begin(), times.end());
                        if (!first)
                            out << ",\n";
                        first = false;
                        out << "{\"complete_chain\":" << (complete ? "true" : "false")
                            << ",\"sample_rate\":" << sr << ",\"channels\":" << channels
                            << ",\"block\":" << block << ",\"method\":\""
                            << (!enabled                            ? "baseline"
                                : mode == dereverb::Method::Sustain ? "sustain"
                                                                    : "protected")
                            << "\",\"audio_seconds\":6,\"process_wall_seconds\":" << processedTime
                            << ",\"cpu_seconds_including_input_generation\":" << cpu
                            << ",\"max_block_seconds\":" << maximum
                            << ",\"p99_block_seconds\":" << times[size_t((times.size() - 1) * .99)]
                            << ",\"observed_wall_deadline_misses\":" << misses << "}";
                    }
    out << "\n]\n";
    std::cout << "Benchmark complete; offline wall-clock observations are not a real-time DAW guarantee\n";
}
