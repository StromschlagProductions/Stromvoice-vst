// Offline test harness. File I/O is outside the real-time processor.
#include "VoiceEngine.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
int main(int argc, char **argv)
{
    if (argc != 4)
    {
        std::cerr << "input.f32 output.f32 samplerate\n";
        return 1;
    }
    std::ifstream input(argv[1], std::ios::binary | std::ios::ate);
    if (!input)
        return 2;
    const auto bytes = input.tellg();
    if (bytes <= 0 || bytes > 1000000000 || bytes % 4 != 0)
        return 2;
    std::vector<float> audio(size_t(bytes) / 4);
    input.seekg(0);
    input.read(reinterpret_cast<char *>(audio.data()), bytes);
    const double sr = std::stod(argv[3]);
    auto engine = std::make_unique<voice::Engine>();
    engine->prepare(sr);
    engine->command.store(1);
    engine->monitor.enabled.store(true);
    double expSum = 0, compSum = 0, deSum = 0;
    float expMax = 0, compMax = 0, deMax = 0;
    uint64_t frames = 0;
    voice::MeterFrame f;
    const auto start = std::chrono::steady_clock::now();
    for (size_t i = 0; i < audio.size(); i += 256)
    {
        const int n = int(std::min(size_t(256), audio.size() - i));
        float *p[]{audio.data() + i};
        engine->process(p, 1, n, {});
        while (engine->monitor.pop(f))
        {
            ++frames;
            expSum += f.expander;
            compSum += f.compressor;
            deSum += f.deesser;
            expMax = std::max(expMax, f.expander);
            compMax = std::max(compMax, f.compressor);
            deMax = std::max(deMax, f.deesser);
        }
    }
    const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::ofstream output(argv[2], std::ios::binary);
    output.write(reinterpret_cast<const char *>(audio.data()), std::streamsize(audio.size() * 4));
    voice::Profile profile;
    engine->published.load(profile);
    std::cout << "{\"learn_status\":" << int(engine->status.load()) << ",\"render_seconds\":" << seconds
              << ",\"audio_seconds\":" << audio.size() / sr << ",\"gr_mean\":[" << expSum / double(frames)
              << "," << compSum / double(frames) << "," << deSum / double(frames) << "],\"gr_max\":["
              << expMax << "," << compMax << "," << deMax << "],\"profile\":[";
    for (size_t i = 0; i < profile.v.size(); ++i)
    {
        if (i)
            std::cout << ',';
        std::cout << profile.v[i];
    }
    std::cout << "]}\n";
    return output ? 0 : 3;
}
