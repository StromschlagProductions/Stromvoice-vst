#include "DelayedPredictionPrototype.h"
#include <fstream>
#include <vector>
int main(int argc, char **argv)
{
    if (argc != 7)
        return 1;
    std::ifstream f(argv[1], std::ios::binary | std::ios::ate);
    if (!f)
        return 2;
    std::vector<float> x(size_t(f.tellg()) / 4);
    f.seekg(0);
    f.read(reinterpret_cast<char *>(x.data()), x.size() * 4);
    room_prototype::DelayedPrediction stage;
    stage.prepare(std::stod(argv[3]), std::string(argv[4]) == "protected");
    std::vector<float> y(x.size()), r(x.size());
    double amount = std::stod(argv[5]);
    for (size_t n = 0; n < x.size(); ++n)
    {
        y[n] = float(stage.tick(x[n], amount));
        r[n] = x[n] - y[n];
    }
    std::ofstream o(argv[2], std::ios::binary), removed(argv[6], std::ios::binary);
    o.write(reinterpret_cast<char *>(y.data()), y.size() * 4);
    removed.write(reinterpret_cast<char *>(r.data()), r.size() * 4);
}
