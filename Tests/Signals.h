#pragma once
#include "VoiceEngine.h"
#include <cmath>
#include <cstdint>
inline double speechSample(uint64_t sample, double sr)
{
    const double t = double(sample) / sr, cycle = std::fmod(t, 2.5);
    if (cycle > 2.05)
        return .000035 * std::sin(2 * voice::pi * 1937 * t);
    const double envelope = (.035 + .035 * (1 + std::sin(2 * voice::pi * .37 * t))) *
                            std::min(1.0, cycle * 40) * std::min(1.0, (2.05 - cycle) * 40);
    const double syllable = .35 + .65 * std::pow(std::sin(2 * voice::pi * 2.7 * t), 2);
    double x = 0;
    for (int h = 1; h <= 32; ++h)
    {
        const double f = (123 + 2 * std::sin(t)) * h;
        const double formant =
            1 + 3 * std::exp(-std::pow((f - 650) / 300, 2)) + 2 * std::exp(-std::pow((f - 2000) / 800, 2));
        x += std::sin(2 * voice::pi * f * t) * formant / (h * 2.8);
    }
    return envelope * syllable * x +
           .003 * std::sin(2 * voice::pi * 6800 * t) * std::pow(std::sin(2 * voice::pi * 1.1 * t), 16);
}
