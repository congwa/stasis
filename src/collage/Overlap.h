#pragma once

#include <QImage>
#include <QList>

#include <optional>

namespace stasis::collage {

// 图片每行的指纹。每行分成几格，每格一个。整格只有一种颜色时是 0：空白处到处都一样，不能用来找位置。
using RowPrints = QList<size_t>;
// 网页两边固定的侧栏不跟着滚动，分成几格比较，只要有一部分内容移动就能认出来。
inline constexpr int kPrintsPerRow = 16;

// image 的 [top, bottom) 行的指纹。image 是 32 位像素。
RowPrints rowPrints(const QImage &image, int top, int bottom);

// 从 last 到 next，内容向上移动了多少行。看不出移动时为空。
std::optional<int> findShift(const RowPrints &last, const RowPrints &next);

// 两张图片里有一段相同的内容，比如同一个页面滚动前后的两张截图。
struct Overlap {
    // 竖向时 after 接在 before 下面，横向时接在右边。横向的两张都已经转成竖向。
    Qt::Orientation direction;
    QImage before;
    QImage after;
    // after 的第一行是 before 的哪一行。
    int shift;
    // 合成时从 after 的这一行开始用它，前面的用 before 的。
    int cut;
};

// 两张图片能不能合成一张，不分先后。不能时为空。都是 32 位像素。
std::optional<Overlap> findOverlap(const QImage &first, const QImage &second);

// 重叠的部分只留一份，合成一张。
QImage join(const Overlap &overlap);

} // namespace stasis::collage
