#pragma once
#include <algorithm>
namespace live
{
// Stromclip's transformed content surface / fixed aspect / screen fitting architecture.
struct EditorGeometry
{
    static constexpr int width = 660, height = 790, minWidth = 495, maxWidth = 1320;
    static constexpr double aspect = double(width) / height;
    static int limit(int w) noexcept
    {
        return std::clamp(w, minWidth, maxWidth);
    }
    static int heightFor(int w) noexcept
    {
        return int(double(w) * height / width + .5);
    }
    static int fitToScreen(int w, int availableWidth, int availableHeight) noexcept
    {
        const int room =
            std::max(minWidth, std::min(availableWidth - 64, int(double(availableHeight - 64) * aspect)));
        return std::min(limit(w), room);
    }
};
} // namespace live
