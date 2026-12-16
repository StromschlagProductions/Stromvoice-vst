#include "Prototype.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main(int argc, char **argv)
{
    try
    {
        if (argc != 10)
            throw std::runtime_error(
                "IN.f32 OUT.f32 REMOVED.f32 SR CHANNELS METHOD PERCENT BLOCK METRICS.json");
        const double sr = std::stod(argv[4]);
        const int channels = std::stoi(argv[5]), block = std::stoi(argv[8]);
        if (channels < 1 || channels > 2 || block < 1 || sr < 8000 || sr > 384000)
            throw std::runtime_error("range");
        std::ifstream in(argv[1], std::ios::binary | std::ios::ate);
        if (!in)
            throw std::runtime_error("input");
        const auto bytes = in.tellg();
        if (bytes < 0 || bytes % (channels * sizeof(float)))
            throw std::runtime_error("input size");
        std::vector<float> x(static_cast<size_t>(bytes) / sizeof(float));
        in.seekg(0);
        in.read(reinterpret_cast<char *>(x.data()), bytes);
        std::vector<float> y(x.size()), removed(x.size());
        dereverb::Prototype p;
        p.prepare(sr, channels, dereverb::method(argv[6]));
        p.setAmount(std::stod(argv[7]));
        double maximum = 0, elapsed = 0;
        size_t blocks = 0;
        for (size_t start = 0; start < x.size() / channels; start += block)
        {
            const auto time = std::chrono::steady_clock::now();
            for (size_t n = start; n < std::min(start + block, x.size() / channels); ++n)
            {
                double input[2]{}, output[2]{};
                for (int c = 0; c < channels; ++c)
                    input[c] = x[n * channels + c];
                p.tick(input, output);
                for (int c = 0; c < channels; ++c)
                {
                    y[n * channels + c] = static_cast<float>(output[c]);
                    removed[n * channels + c] = x[n * channels + c] - y[n * channels + c];
                }
            }
            const double seconds =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - time).count();
            maximum = std::max(maximum, seconds);
            elapsed += seconds;
            ++blocks;
        }
        std::ofstream out(argv[2], std::ios::binary);
        out.write(reinterpret_cast<const char *>(y.data()), y.size() * sizeof(float));
        std::ofstream rem(argv[3], std::ios::binary);
        rem.write(reinterpret_cast<const char *>(removed.data()), removed.size() * sizeof(float));
        std::ofstream log(argv[9]);
        log << std::setprecision(17) << "{\"processing_seconds\":" << elapsed
            << ",\"audio_seconds\":" << x.size() / (channels * sr) << ",\"max_block_seconds\":" << maximum
            << ",\"blocks\":" << blocks << ",\"sample_rate\":" << sr << ",\"channels\":" << channels
            << ",\"block_size\":" << block << "}\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
