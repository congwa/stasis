#include "collage/Collage.h"

#include "ui/Colors.h"

#include <QColorSpace>
#include <QColorTransform>
#include <QPainter>
#include <QRectF>

#include <algorithm>
#include <cmath>
#include <limits>

namespace stasis::collage {

namespace {

QSize marginsSize(const QMargins &margins)
{
    return {margins.left() + margins.right(), margins.top() + margins.bottom()};
}

// content 缩放到多少倍正好放进 room，长宽比不变。room 里是 0 的方向不限制。
double scaleToFit(const QSizeF &content, const QSize &room)
{
    if (room.isNull())
        return 1;
    constexpr double unlimited = std::numeric_limits<double>::infinity();
    return std::min(room.width() ? room.width() / content.width() : unlimited,
                    room.height() ? room.height() / content.height() : unlimited);
}

// content 在 room 的正中时，左上角离 room 的左上角多远。room 里是 0 的方向不用留空。
QPoint centeredIn(const QSize &room, const QSizeF &content)
{
    const QSizeF rest = (QSizeF(room) - content).expandedTo({0, 0}) / 2;
    return {qRound(rest.width()), qRound(rest.height())};
}

} // namespace

QSizeF exactSize(const Item &item)
{
    const QSizeF image = item.image.size();
    const QSize placed = item.place.size();
    // 按长的一边算，取整的误差最小。
    const double scale =
        image.width() > image.height() ? placed.width() / image.width() : placed.height() / image.height();
    const QSizeF size = image * scale;
    // 只差取整的误差，就是没有拉伸过。
    const bool isStretched =
        std::abs(size.width() - placed.width()) > 1 || std::abs(size.height() - placed.height()) > 1;
    return isStretched ? QSizeF(placed) : size;
}

QSize Collage::fixedInside() const
{
    const QSize margins = marginsSize(m_margins);
    return {m_width ? std::max(1, *m_width - margins.width()) : 0,
            m_height ? std::max(1, *m_height - margins.height()) : 0};
}

void Collage::add(const QList<QImage> &images)
{
    for (const QImage &image : images) {
        QRect used;
        for (const Item &item : m_items)
            used |= item.place;
        const QSize inside = fixedInside();
        const QSize room(m_width ? inside.width() : image.width(), m_height ? inside.height() : image.height());
        const QSize size = image.size().scaled(image.size().boundedTo(room), Qt::KeepAspectRatio).expandedTo({1, 1});
        const QPoint topLeft(m_width ? (inside.width() - size.width()) / 2 : used.x(),
                             m_height ? (inside.height() - size.height()) / 2 : used.y() + used.height());
        m_items.append({.image = image, .gap = {}, .place = QRect(topLeft, size)});
    }
}

void Collage::move(qsizetype from, qsizetype to)
{
    if (from == to)
        return;
    // 缝隙留在原来的位置，只换图片。
    QList<std::optional<int>> gaps;
    for (const Item &item : m_items)
        gaps.append(item.gap);
    m_items.move(from, to);
    for (qsizetype i = 0; i < m_items.size(); ++i)
        m_items[i].gap = gaps[i];
    m_isAdjusted = true;
}

void Collage::join(qsizetype index, const QImage &joined)
{
    const Item next = m_items.takeAt(index + 1);
    Item &item = m_items[index];
    const QSizeF size(double(joined.width()) * item.place.width() / item.image.width(),
                      double(joined.height()) * item.place.height() / item.image.height());
    item = {.image = joined, .gap = next.gap, .place = QRect(item.place.topLeft(), size.toSize())};
}

void Collage::setArrangement(Arrangement arrangement)
{
    const Layout layout = layOut();
    for (qsizetype i = 0; i < m_items.size(); ++i)
        m_items[i].place = layout.places[i].translated(-layout.origin);
    m_arrangement = arrangement;
    // 换成自由排列时，调好的样子还在。
    if (arrangement != Arrangement::Free)
        m_isAdjusted = false;
}

void Collage::setAlignment(Alignment alignment)
{
    if (alignment == m_alignment)
        return;
    m_alignment = alignment;
    m_isAdjusted = true;
}

void Collage::setSpacing(int spacing)
{
    if (spacing == m_spacing)
        return;
    m_spacing = spacing;
    m_isAdjusted = true;
}

void Collage::setGap(qsizetype index, int gap)
{
    if (gap == gapAfter(index))
        return;
    m_items[index].gap = gap == m_spacing ? std::nullopt : std::optional(gap);
    m_isAdjusted = true;
}

int Collage::ownGaps() const
{
    int count = 0;
    for (qsizetype i = 0; i + 1 < m_items.size(); ++i)
        count += gapAfter(i) != m_spacing;
    return count;
}

void Collage::unifyGaps()
{
    for (Item &item : m_items)
        item.gap.reset();
}

void Collage::setCanvas(std::optional<int> width, std::optional<int> height, const QMargins &margins)
{
    if (width == m_width && height == m_height && margins == m_margins)
        return;
    const Layout before = layOut();
    const QSizeF inside = (before.canvas - marginsSize(m_margins)).expandedTo({1, 1});
    // 没有固定的方向上，最左、最上的图片可能不在原点。
    const QPoint start = QPoint(m_margins.left(), m_margins.top()) - before.origin;
    m_width = width;
    m_height = height;
    m_margins = margins;
    m_isAdjusted = true;
    if (m_arrangement != Arrangement::Free)
        return;

    const QSize room = fixedInside();
    const double scale = scaleToFit(inside, room);
    const QPoint offset = centeredIn(room, inside * scale);
    for (Item &item : m_items) {
        item.place = QRect((item.place.topLeft() - start) * scale + offset,
                           (exactSize(item) * scale).toSize().expandedTo({1, 1}));
    }
}

void Collage::setPlace(qsizetype index, const QRect &place)
{
    if (place == m_items[index].place)
        return;
    m_items[index].place = place;
    m_isAdjusted = true;
}

Layout Collage::layOut() const
{
    if (m_items.isEmpty())
        return {};
    return m_arrangement == Arrangement::Free ? layOutFreely() : stack();
}

Layout Collage::stack() const
{
    const bool isVertical = m_arrangement == Arrangement::Vertical;
    const auto turned = [isVertical](const QSize &size) { return isVertical ? size : size.transposed(); };
    QSize content(0, 0);
    int gaps = 0;
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        const QSize size = turned(m_items[i].image.size());
        content = {std::max(content.width(), size.width()), content.height() + size.height()};
        if (i + 1 < m_items.size())
            gaps += gapAfter(i);
    }
    // 间距不跟着缩放。
    const QSize inside = turned(fixedInside());
    const QSize room(inside.width(), inside.height() ? std::max(1, inside.height() - gaps) : 0);
    const double scale = scaleToFit(content, room);
    const QPoint start = centeredIn(room, content * scale);
    const int widest = std::max(1, qRound(content.width() * scale));

    Layout layout{.canvas = {}, .places = {}, .origin = {m_margins.left(), m_margins.top()}};
    QRect used;
    // 前面的图片一共多高，不算间距。
    double done = 0;
    gaps = 0;
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        const QSizeF size = QSizeF(turned(m_items[i].image.size())) * scale;
        // 按累计的高度取整，加起来正好是固定的高度。
        const int top = qRound(done);
        done += size.height();
        const QSize shown = QSize(qRound(size.width()), qRound(done) - top).expandedTo({1, 1});
        // 靠左、居中、靠右时，左边留出多出来的宽度的 0、1/2 和全部。
        const int left = (widest - shown.width()) * int(m_alignment) / 2;
        const QRect place(start + QPoint(left, top + gaps), shown);
        used |= place;
        gaps += gapAfter(i);
        layout.places.append((isVertical ? place : QRect(place.topLeft().transposed(), place.size().transposed()))
                                 .translated(layout.origin));
    }
    const QSize canvas = turned(used.size()) + marginsSize(m_margins);
    layout.canvas = {m_width.value_or(canvas.width()), m_height.value_or(canvas.height())};
    return layout;
}

Layout Collage::layOutFreely() const
{
    QRect used;
    for (const Item &item : m_items)
        used |= item.place;
    const QSize size = used.size() + marginsSize(m_margins);
    Layout layout{.canvas = {m_width.value_or(size.width()), m_height.value_or(size.height())},
                  .places = {},
                  .origin = {m_margins.left() - (m_width ? 0 : used.x()), m_margins.top() - (m_height ? 0 : used.y())}};
    for (const Item &item : m_items)
        layout.places.append(item.place.translated(layout.origin));
    return layout;
}

QImage Collage::render() const
{
    const Layout layout = layOut();
    const QImage &first = m_items.first().image;
    QImage image(layout.canvas,
                 m_background.alpha() == 255 ? QImage::Format_RGB32 : QImage::Format_ARGB32_Premultiplied);
    image.fill(ui::fromSRgb(first.colorSpace()).map(m_background));
    QPainter painter(&image);
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        const QImage &source = m_items[i].image;
        const QRect &place = layout.places[i];
        painter.drawImage(place.topLeft(),
                          source.size() == place.size()
                              ? source
                              : source.scaled(place.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
    painter.end();
    image.setColorSpace(first.colorSpace());
    image.setDotsPerMeterX(first.dotsPerMeterX());
    image.setDotsPerMeterY(first.dotsPerMeterY());
    return image;
}

} // namespace stasis::collage
