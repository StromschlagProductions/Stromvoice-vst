#include "ChainEngine.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
int main(int argc, char **argv)
{
    try
    {
        if (argc != 13)
            throw std::runtime_error(
                "IN OUT REMOVED SR CLEAN ENHANCE DYNAMICS PROFILE METHOD PERCENT BLOCK METRICS");
        const double sr = std::stod(argv[4]);
        const int block = std::stoi(argv[11]);
        if (sr < 8000 || sr > 384000 || block < 1 || block > 8192)
            throw std::runtime_error("range");
        voice::Controls c{0, std::stod(argv[5]), std::stod(argv[6]), std::stod(argv[7]), 0, false};
        voice::Profile profile;
        if (std::string(argv[8]) != "factory")
        {
            std::ifstream f(argv[8]);
            for (auto &v : profile.v)
                if (!(f >> v))
                    throw std::runtime_error("profile");
            if (!profile.plausible())
                throw std::runtime_error("profile range");
        }
        auto e = std::make_unique<voice::Engine>(), ref = std::make_unique<voice::Engine>();
        for (auto *p : {e.get(), ref.get()})
        {
            p->prepare(sr);
            p->restored.store(profile);
        }
        e->configureResearch(1, dereverb::method(argv[9]), std::stod(argv[10]));
        std::vector<float> warm(size_t(block), 0);
        float *wp[]{warm.data()};
        for (int i = 0; i < int(sr * 2); i += block)
        {
            warm.assign(size_t(block), 0);
            e->process(wp, 1, std::min(block, int(sr * 2) - i), c);
            warm.assign(size_t(block), 0);
            ref->process(wp, 1, std::min(block, int(sr * 2) - i), c);
        }
        std::ifstream in(argv[1], std::ios::binary | std::ios::ate);
        if (!in)
            throw std::runtime_error("input");
        const auto bytes = in.tellg();
        if (bytes <= 0 || bytes > 1000000000 || bytes % 4)
            throw std::runtime_error("input size");
        std::vector<float> x(size_t(bytes) / 4);
        in.seekg(0);
        in.read(reinterpret_cast<char *>(x.data()), bytes);
        auto y = x;
        auto baseline = x;
        std::vector<float> removed(x.size());
        const auto start = std::chrono::steady_clock::now();
        for (size_t i = 0; i < x.size(); i += block)
        {
            const int n = int(std::min(size_t(block), x.size() - i));
            float *p[]{y.data() + i};
            float *q[]{baseline.data() + i};
            e->process(p, 1, n, c);
            ref->process(q, 1, n, c);
        }
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        for (size_t i = 0; i < x.size(); ++i)
            removed[i] = baseline[i] - y[i];
        std::ofstream out(argv[2], std::ios::binary);
        out.write(reinterpret_cast<const char *>(y.data()), y.size() * 4);
        std::ofstream r(argv[3], std::ios::binary);
        r.write(reinterpret_cast<const char *>(removed.data()), removed.size() * 4);
        std::ofstream log(argv[12]);
        log << std::setprecision(17) << "{\"paired_engine_seconds\":" << elapsed
            << ",\"audio_seconds\":" << x.size() / sr
            << ",\"latency_added_samples\":0,\"isolated_insertion_experiment\":true}\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
