#include "collage/Snapping.h"

#include "collage/Collage.h"

#include <QList>

#include <algorithm>
#include <cmath>

namespace stasis::collage {

namespace {

// 缩小时每条边至少这么长，单位是画布的像素。原来更小时不能再缩小。
constexpr double kMinSide = 16;

struct Lines {
    // 竖线和横线的位置。
    QList<double> x;
    QList<double> y;
};

void addLines(QList<double> *lines, double start, double length)
{
    if (length <= 0)
        return;
    for (int i = 0; i <= 4; ++i)
        lines->append(start + length * i / 4);
}

Lines linesAround(const Collage &collage, int index)
{
    Lines lines;
    // 画布外边距以内的范围。没有固定的方向上，画布跟着正在拖动的图片变，只算其他的图片。
    QRect canvas;
    for (int i = 0; i < collage.items().size(); ++i) {
        if (i == index)
            continue;
        const QRect &place = collage.items()[i].place;
        canvas |= place;
        addLines(&lines.x, place.x(), place.width());
        addLines(&lines.y, place.y(), place.height());
    }
    const QMargins margins = collage.margins();
    if (collage.width()) {
        canvas.moveLeft(0);
        canvas.setWidth(*collage.width() - margins.left() - margins.right());
    }
    if (collage.height()) {
        canvas.moveTop(0);
        canvas.setHeight(*collage.height() - margins.top() - margins.bottom());
    }
    addLines(&lines.x, canvas.x(), canvas.width());
    addLines(&lines.y, canvas.y(), canvas.height());
    return lines;
}

// 让从 start 开始、长 length 的一段的两头或正中对齐最近的线，返回对齐了哪一条。
std::optional<double> align(double *start, double length, const QList<double> &lines, double reach)
{
    std::optional<double> aligned;
    const double from = *start;
    for (const double part : {0.0, length / 2, length}) {
        for (const double line : lines) {
            const double distance = std::abs(line - part - from);
            if (distance > reach)
                continue;
            reach = distance;
            *start = line - part;
            aligned = line;
        }
    }
    return aligned;
}

// 改大小时，一个方向上放大多少倍。
struct Scale {
    double value;
    // 离对齐的线多远，没有对齐时是吸附的距离。
    double distance;
    std::optional<double> line = {};
};

// 从 fixed 开始、长 length 的一段放大 wanted 倍以后，让另一头对齐最近的线。往左或往上拖时 length 是负数。
Scale alignedScale(double fixed, double length, double wanted, double smallest, const QList<double> &lines,
                   double reach)
{
    Scale scale{std::max(wanted, smallest), reach};
    const double limited = scale.value;
    for (const double line : lines) {
        const double value = (line - fixed) / length;
        const double distance = std::abs((value - limited) * length);
        if (value >= smallest && distance <= scale.distance)
            scale = {value, distance, line};
    }
    return scale;
}

} // namespace

Placement moved(const Collage &collage, int index, const QPointF &offset, double reach)
{
    const QRect &from = collage.items()[index].place;
    const Lines lines = linesAround(collage, index);
    QPointF topLeft = from.topLeft() + offset;
    const auto x = align(&topLeft.rx(), from.width(), lines.x, reach);
    const auto y = align(&topLeft.ry(), from.height(), lines.y, reach);
    return {QRect(topLeft.toPoint(), from.size()), x, y};
}

Placement resized(const Collage &collage, int index, Qt::Edges corner, const QPointF &offset, bool stretching,
                  double reach)
{
    const Item &item = collage.items()[index];
    const QRect &from = item.place;
    const QSizeF size = exactSize(item);
    const bool toLeft = corner & Qt::LeftEdge;
    const bool toTop = corner & Qt::TopEdge;
    const QPoint fixed(toLeft ? from.x() + from.width() : from.x(), toTop ? from.y() + from.height() : from.y());
    const double width = toLeft ? -size.width() : size.width();
    const double height = toTop ? -size.height() : size.height();

    QPointF wanted(1 + offset.x() / width, 1 + offset.y() / height);
    QPointF smallest(std::min(1.0, kMinSide / size.width()), std::min(1.0, kMinSide / size.height()));
    if (!stretching) {
        const double larger = std::max(wanted.x(), wanted.y());
        const double limit = std::max(smallest.x(), smallest.y());
        wanted = {larger, larger};
        smallest = {limit, limit};
    }
    const Lines lines = linesAround(collage, index);
    Scale x = alignedScale(fixed.x(), width, wanted.x(), smallest.x(), lines.x, reach);
    Scale y = alignedScale(fixed.y(), height, wanted.y(), smallest.y(), lines.y, reach);
    // 长宽比不变时只能对齐一条线，取近的。
    if (!stretching && x.distance <= y.distance)
        y = {x.value, reach};
    else if (!stretching)
        x = {y.value, reach};

    const QSize now = QSizeF(size.width() * x.value, size.height() * y.value).toSize();
    const QPoint topLeft(toLeft ? fixed.x() - now.width() : fixed.x(), toTop ? fixed.y() - now.height() : fixed.y());
    return {QRect(topLeft, now), x.line, y.line};
}

} // namespace stasis::collage
