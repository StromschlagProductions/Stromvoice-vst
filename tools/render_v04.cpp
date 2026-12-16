// Frozen v0.4 CLI/engine baseline for reproducible comparisons.
// Offline test harness: all file I/O, FFT and statistics are outside process().
#include "BaselineVoiceEngine.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
using namespace baseline04;
int main(int argc, char **argv)
{
    if (argc < 9 || argc > 11)
    {
        std::cerr << "input.f32 output.f32 samplerate clean enhance dynamics learn|factory|PROFILE "
                     "METRICS.json [DEREVERB_PERCENT [removed]]\n";
        return 1;
    }
    std::ifstream input(argv[1], std::ios::binary | std::ios::ate);
    if (!input)
        return 2;
    const auto bytes = input.tellg();
    if (bytes <= 0 || bytes > 1000000000 || bytes % 4 != 0)
        return 2;
    std::vector<float> original(size_t(bytes) / 4);
    input.seekg(0);
    input.read(reinterpret_cast<char *>(original.data()), bytes);
    const double sr = std::stod(argv[3]);
    const Controls controls{0,
                            std::stod(argv[4]),
                            std::stod(argv[5]),
                            std::stod(argv[6]),
                            0,
                            false,
                            argc > 9 ? std::stod(argv[9]) : 0};
    const std::string mode = argv[7];
    Profile profile;
    LearnStatus learnStatus = LearnStatus::Ready;
    const auto start = std::chrono::steady_clock::now();
    if (mode == "learn")
    {
        auto learner = std::make_unique<Engine>();
        learner->prepare(sr);
        learner->command.store(1);
        std::array<float, 256> block{};
        float *p[]{block.data()};
        for (size_t i = 0; i < original.size(); i += block.size())
        {
            const int n = int(std::min(block.size(), original.size() - i));
            std::copy_n(original.data() + i, n, block.data());
            learner->process(p, 1, n, controls);
            learner->serviceAnalysis();
            if (learner->status.load() != LearnStatus::Learning && i > 0)
                break;
        }
        learner->serviceAnalysis();
        block.fill(0);
        learner->process(p, 1, 1, controls);
        learnStatus = learner->status.load();
        learner->published.load(profile);
        std::ofstream state(std::string(argv[8]) + ".profile");
        state << std::setprecision(17);
        for (double v : profile.v)
            state << v << '\n';
        if (learnStatus != LearnStatus::Calibrated)
        {
            std::cerr << "calibration status " << int(learnStatus) << '\n';
            return 4;
        }
    }
    else if (mode != "factory")
    {
        std::ifstream state(mode);
        for (auto &v : profile.v)
            if (!(state >> v))
                return 5;
        if (!profile.plausible())
            return 5;
        learnStatus = profile.v[Profile::Valid] > .5 ? LearnStatus::Calibrated : LearnStatus::Ready;
    }
    auto engine = std::make_unique<Engine>();
    engine->auditionRemoved.store(argc > 10 && std::string(argv[10]) == "removed");
    engine->prepare(sr);
    engine->restored.store(profile);
    engine->monitor.enabled.store(true);
    std::array<float, 256> warm{};
    float *wp[]{warm.data()};
    for (int n = 0; n < int(sr * 2); n += 256)
    {
        warm.fill(0);
        engine->process(wp, 1, std::min(256, int(sr * 2) - n), controls);
    }
    MeterFrame stale;
    while (engine->monitor.pop(stale))
    {
    }
    std::vector<float> audio = original;
    std::array<std::vector<double>, 6> reductions;
    uint64_t frameCount = 0;
    MeterFrame f;
    for (size_t i = 0; i < audio.size(); i += 256)
    {
        const int n = int(std::min(size_t(256), audio.size() - i));
        float *p[]{audio.data() + i};
        engine->process(p, 1, n, controls);
        while (engine->monitor.pop(f))
        {
            ++frameCount;
            if (frameCount > 50)
            {
                reductions[0].push_back(f.expander);
                reductions[1].push_back(f.compressor);
                reductions[2].push_back(f.deesser);
                reductions[3].push_back(f.deesserControl);
                reductions[4].push_back(f.makeup);
                reductions[5].push_back(f.dereverb);
            }
        }
    }
    std::ofstream output(argv[2], std::ios::binary);
    output.write(reinterpret_cast<const char *>(audio.data()), std::streamsize(audio.size() * 4));
    if (!output)
        return 3;
    std::ofstream metrics(argv[8]);
    metrics << std::setprecision(10) << "{\"model\":3,\"learn_status\":" << int(learnStatus)
            << ",\"render_seconds\":"
            << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count()
            << ",\"audio_seconds\":" << audio.size() / sr << ",\"macros\":[" << controls.clean << ','
            << controls.enhance << ',' << controls.dynamics << "],\"dereverb_percent\":" << controls.dereverb
            << ",\"calibration\":{";
    for (size_t i = 0; i < profile.v.size(); ++i)
    {
        if (i)
            metrics << ',';
        metrics << '"' << Profile::names[i] << "\":" << profile.v[i];
    }
    metrics << "},\"gain_reduction\":[";
    for (size_t stage = 0; stage < 6; ++stage)
    {
        auto &values = reductions[stage];
        if (stage)
            metrics << ',';
        double sum = 0;
        for (auto v : values)
            sum += v;
        std::sort(values.begin(), values.end());
        auto q = [&](double v) { return values.empty() ? 0 : values[size_t(v * (values.size() - 1))]; };
        metrics << "{\"mean\":" << (values.empty() ? 0 : sum / values.size()) << ",\"p50\":" << q(.5)
                << ",\"p90\":" << q(.9) << ",\"max\":" << q(1) << '}';
    }
    metrics << "]}\n";
    return metrics ? 0 : 3;
}
