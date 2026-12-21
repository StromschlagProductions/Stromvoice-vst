// Offline timing only. Clock reads and input generation are outside process().
#include "VoiceEngine.h"
#include <chrono>
#include <iostream>
#include <memory>
#include <vector>
int main()
{
    std::cout << "sample_rate,block,amount,audio_seconds,process_seconds,realtime_ratio,worst_block_seconds,"
                 "broadcast\n";
    for (double sr : {44100., 48000., 96000., 192000.})
        for (int block : {1, 7, 64, 511, 2048})
            for (double amount : {0., 100.})
                for (bool mode : {false, true})
                {
                    auto e = std::make_unique<voice::Engine>();
                    e->prepare(sr);
                    voice::Profile profile;
                    profile.v[voice::Profile::EchoMs] = 31;
                    profile.v[voice::Profile::EchoGain] = .5;
                    profile.v[voice::Profile::EchoConfidence] = 1;
                    e->restored.store(profile);
                    voice::Controls c{0, 100, 100, 100, 0, false, amount, mode};
                    std::vector<float> l(size_t(block), 0), r(size_t(block), 0);
                    float *p[]{l.data(), r.data()};
                    for (int n = 0; n < int(sr * 2); n += block)
                        e->process(p, 2, std::min(block, int(sr * 2) - n), c);
                    double elapsed = 0, worst = 0;
                    uint32_t seed = 73;
                    int count = int(sr * 1.1);
                    for (int offset = 0; offset < count; offset += block)
                    {
                        int n = std::min(block, count - offset);
                        for (int k = 0; k < n; ++k)
                        {
                            seed = 1664525u * seed + 1013904223u;
                            l[size_t(k)] = float((double(seed) / 4294967296. - .5) * .1);
                            r[size_t(k)] = -l[size_t(k)];
                        }
                        auto start = std::chrono::steady_clock::now();
                        e->process(p, 2, n, c);
                        double duration =
                            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                        elapsed += duration;
                        worst = std::max(worst, duration);
                    }
                    std::cout << sr << ',' << block << ',' << amount << ',' << count / sr << ',' << elapsed
                              << ',' << elapsed / (count / sr) << ',' << worst << ',' << mode << '\n';
                }
}
