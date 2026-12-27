#include "collage/EdgeScroll.h"

#include <algorithm>
#include <cmath>

namespace stasis::collage {

int edgeScroll(double start, double pos, double length)
{
    // 离边缘这么近时开始滚动，到了边缘时最快。
    constexpr double edge = 32;
    constexpr double fastest = 20;
    const double before = std::clamp(std::min(edge, start) - pos, 0.0, edge);
    const double after = std::clamp(pos - std::max(length - edge, start), 0.0, edge);
    return int(std::ceil(after / edge * fastest) - std::ceil(before / edge * fastest));
}

} // namespace stasis::collage
