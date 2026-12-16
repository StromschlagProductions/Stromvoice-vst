#include "SustainPrototype.h"
#include <fstream>
#include <iostream>
#include <vector>
int main(int argc, char **argv)
{
    if (argc != 7)
    {
        std::cerr << "IN.f32 OUT.f32 SR broadband|multiband AMOUNT REMOVED.f32\n";
        return 1;
    }
    std::ifstream f(argv[1], std::ios::binary | std::ios::ate);
    if (!f)
        return 2;
    std::vector<float> x(size_t(f.tellg()) / 4);
    f.seekg(0);
    f.read(reinterpret_cast<char *>(x.data()), x.size() * 4);
    room_prototype::Sustain stage;
    stage.prepare(std::stod(argv[3]), std::string(argv[4]) == "multiband");
    std::vector<float> y(x.size()), removed(x.size());
    for (size_t n = 0; n < x.size(); ++n)
    {
        y[n] = float(stage.tick(x[n], std::stod(argv[5])));
        removed[n] = x[n] - y[n];
    }
    std::ofstream o(argv[2], std::ios::binary), r(argv[6], std::ios::binary);
    o.write(reinterpret_cast<char *>(y.data()), y.size() * 4);
    r.write(reinterpret_cast<char *>(removed.data()), removed.size() * 4);
}
