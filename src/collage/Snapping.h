#pragma once

#include <QPointF>
#include <QRect>

#include <optional>

namespace stasis::collage {

class Collage;

// 自由排列时，拖动以后图片的位置。坐标和 Item::place 一样。
struct Placement {
    QRect place;
    // 对齐了的竖线和横线，没有对齐时为空。
    std::optional<double> x = {};
    std::optional<double> y = {};
};

// 可以对齐的线是每张其他图片和画布的两边、中线、四分之一线和四分之三线。离线不超过 reach 时对齐它，reach
// 是负数时不对齐。

// 第 index 张图片移动 offset。两边和中线都能对齐。
Placement moved(const Collage &collage, int index, const QPointF &offset, double reach);
// 把第 index 张图片的 corner 拖动 offset，对面的角不动。stretching 时宽和高分开变，否则长宽比不变。
Placement resized(const Collage &collage, int index, Qt::Edges corner, const QPointF &offset, bool stretching,
                  double reach);

} // namespace stasis::collage
