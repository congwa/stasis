#pragma once

namespace stasis::collage {

// 拖到看得见的范围的边缘附近时，鼠标不动也一直滚动。每隔这么多毫秒滚动一次。
inline constexpr int kEdgeScrollInterval = 16;

// 每次滚动多少，越靠近边缘越快，往左或往上是负数。start 是开始拖动时鼠标的位置，pos 是现在的，length
// 是看得见的长度。只有朝着边缘拖才滚动，从边缘附近开始拖时不会马上滚走。
int edgeScroll(double start, double pos, double length);

} // namespace stasis::collage
