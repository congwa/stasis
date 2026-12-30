#include "capture/RegionSelector.h"

#include <QtMath>

#include <algorithm>
#include <cmath>

namespace stasis {

namespace {

// 鼠标离选区的边或角多近时算作按在边或角上。
constexpr int kHandleTolerance = 6;

// 拖动 handle 时跟着鼠标移动的边。
Qt::Edges edgesOf(RegionSelector::Handle handle)
{
    using Handle = RegionSelector::Handle;
    Qt::Edges edges;
    edges.setFlag(Qt::LeftEdge, handle == Handle::Left || handle == Handle::TopLeft || handle == Handle::BottomLeft);
    edges.setFlag(Qt::RightEdge,
                  handle == Handle::Right || handle == Handle::TopRight || handle == Handle::BottomRight);
    edges.setFlag(Qt::TopEdge, handle == Handle::Top || handle == Handle::TopLeft || handle == Handle::TopRight);
    edges.setFlag(Qt::BottomEdge,
                  handle == Handle::Bottom || handle == Handle::BottomLeft || handle == Handle::BottomRight);
    return edges;
}

// screen 里离 pos 最近的点。右边和下边也算在里面，框选时才能选到最后一列和最后一行。
QPointF nearestPoint(const QRectF &screen, const QPointF &pos)
{
    return {std::clamp(pos.x(), screen.left(), screen.right()), std::clamp(pos.y(), screen.top(), screen.bottom())};
}

// 把 rect 移进 area，大小不变。放不下时和 area 的左上角对齐。
QRectF movedInto(QRectF rect, const QRectF &area)
{
    const auto nearest = [](qreal wanted, qreal low, qreal high) { return std::max(low, std::min(wanted, high)); };
    rect.moveTo(nearest(rect.x(), area.x(), area.right() - rect.width()),
                nearest(rect.y(), area.y(), area.bottom() - rect.height()));
    return rect;
}

// 移动 rect，盖住 area 里尽量多的地方，移动得尽量少。
QRectF movedOver(QRectF rect, const QRectF &area)
{
    const auto nearest = [](qreal wanted, qreal first, qreal second) {
        return std::clamp(wanted, std::min(first, second), std::max(first, second));
    };
    rect.moveTo(nearest(rect.x(), area.x(), area.right() - rect.width()),
                nearest(rect.y(), area.y(), area.bottom() - rect.height()));
    return rect;
}

} // namespace

qreal distanceTo(const QRectF &screen, const QPointF &pos)
{
    return (nearestPoint(screen, pos) - pos).manhattanLength();
}

QRect toPixels(const QRectF &area, qreal scale)
{
    // 缩放是 150% 时，边可能正好在一个物理像素的中间。多加一点，浮点数的误差才不会让两条边往不同的方向取整，
    // 移动选区时它的大小就不变。
    const auto toPixel = [scale](qreal edge) { return qFloor(edge * scale + 0.5 + 1e-6); };
    const QPoint topLeft(toPixel(area.left()), toPixel(area.top()));
    return {topLeft, QSize(toPixel(area.right()) - topLeft.x(), toPixel(area.bottom()) - topLeft.y())};
}

RegionSelector::RegionSelector(const QList<Screen> &screens)
    : m_screens(screens)
{
    for (const Screen &screen : screens)
        m_bounds |= screen.area;
}

RegionSelector::Handle RegionSelector::handleAt(const QPoint &pos) const
{
    if (!hasSelection())
        return Handle::None;

    const auto near = [](int a, qreal b) { return std::abs(a - b) <= kHandleTolerance; };
    const bool nearLeft = near(pos.x(), m_rect.left());
    const bool nearRight = near(pos.x(), m_rect.right());
    const bool nearTop = near(pos.y(), m_rect.top());
    const bool nearBottom = near(pos.y(), m_rect.bottom());
    const bool withinX = pos.x() >= m_rect.left() - kHandleTolerance && pos.x() <= m_rect.right() + kHandleTolerance;
    const bool withinY = pos.y() >= m_rect.top() - kHandleTolerance && pos.y() <= m_rect.bottom() + kHandleTolerance;

    if (nearTop && nearLeft)
        return Handle::TopLeft;
    if (nearTop && nearRight)
        return Handle::TopRight;
    if (nearBottom && nearLeft)
        return Handle::BottomLeft;
    if (nearBottom && nearRight)
        return Handle::BottomRight;
    if (nearLeft && withinY)
        return Handle::Left;
    if (nearRight && withinY)
        return Handle::Right;
    if (nearTop && withinX)
        return Handle::Top;
    if (nearBottom && withinX)
        return Handle::Bottom;
    if (m_rect.contains(pos))
        return Handle::Move;
    return Handle::None;
}

Qt::CursorShape RegionSelector::cursorFor(Handle handle)
{
    switch (handle) {
    case Handle::None:
        return Qt::CrossCursor;
    case Handle::Move:
        return Qt::SizeAllCursor;
    case Handle::TopLeft:
    case Handle::BottomRight:
        return Qt::SizeFDiagCursor;
    case Handle::TopRight:
    case Handle::BottomLeft:
        return Qt::SizeBDiagCursor;
    case Handle::Top:
    case Handle::Bottom:
        return Qt::SizeVerCursor;
    case Handle::Left:
    case Handle::Right:
        return Qt::SizeHorCursor;
    }
    Q_UNREACHABLE_RETURN(Qt::CrossCursor);
}

std::array<QRect, 4> RegionSelector::edgeAreas() const
{
    constexpr int thickness = 2 * kHandleTolerance + 1;
    const QRect outer = m_rect.toAlignedRect().adjusted(-kHandleTolerance, -kHandleTolerance, kHandleTolerance + 1,
                                                        kHandleTolerance + 1);
    std::array areas{outer, outer, outer, outer};
    areas[0].setWidth(thickness);
    areas[1].setHeight(thickness);
    areas[2].setLeft(outer.right() + 1 - thickness);
    areas[3].setTop(outer.bottom() + 1 - thickness);
    for (QRect &area : areas)
        area &= m_bounds.toAlignedRect();
    return areas;
}

void RegionSelector::press(const QPoint &pos)
{
    m_handle = handleAt(pos);
    if (m_handle == Handle::None) {
        m_drag = Drag::Create;
        m_pressPos = clamped(pos);
        m_rect = {};
    } else {
        m_drag = Drag::Adjust;
        m_pressPos = pos;
        m_pressRect = m_rect;
    }
}

void RegionSelector::move(const QPoint &pos)
{
    if (m_drag == Drag::Create) {
        const QRectF drawn = QRectF(m_pressPos, clamped(pos)).normalized();
        // 两块屏幕只有一个角挨着时，中间可能一块也没有铺到。
        m_rect = withRatio(drawn & screensUnder(drawn), {m_pressPos, QSizeF()}, Qt::RightEdge | Qt::BottomEdge);
        return;
    }

    QRectF adjusted = m_pressRect;
    if (m_handle == Handle::Move) {
        // 鼠标在屏幕上时，选区一定铺到那块屏幕。
        adjusted.translate(clamped(pos) - m_pressPos);
        // 比铺到的屏幕还大的，留在全部屏幕的范围里。
        adjusted = movedInto(movedInto(adjusted, screensUnder(adjusted)), m_bounds);
    } else {
        const QPointF delta = pos - m_pressPos;
        const Qt::Edges edges = edgesOf(m_handle);
        const auto moveX = [&](qreal edge) { return std::clamp(edge + delta.x(), m_bounds.left(), m_bounds.right()); };
        const auto moveY = [&](qreal edge) { return std::clamp(edge + delta.y(), m_bounds.top(), m_bounds.bottom()); };
        if (edges & Qt::LeftEdge)
            adjusted.setLeft(moveX(adjusted.left()));
        if (edges & Qt::RightEdge)
            adjusted.setRight(moveX(adjusted.right()));
        if (edges & Qt::TopEdge)
            adjusted.setTop(moveY(adjusted.top()));
        if (edges & Qt::BottomEdge)
            adjusted.setBottom(moveY(adjusted.bottom()));
        adjusted = adjusted.normalized();
        adjusted = withRatio(adjusted & screensUnder(adjusted), m_pressRect, edges);
    }
    // 拖到和对边重合、不到一个物理像素，或者一块屏幕也没有铺到时，保留上一个位置，调整选区不会让它消失。
    if (!finestUnder(adjusted).toPixels(adjusted).isEmpty())
        m_rect = adjusted;
}

void RegionSelector::release()
{
    m_drag = Drag::None;
    m_handle = Handle::None;
}

void RegionSelector::extendTo(const QPoint &pos)
{
    const QRectF extended = m_rect | QRectF(pos, QSizeF(1, 1));
    Qt::Edges edges;
    edges.setFlag(Qt::LeftEdge, extended.left() < m_rect.left());
    edges.setFlag(Qt::RightEdge, extended.right() > m_rect.right());
    edges.setFlag(Qt::TopEdge, extended.top() < m_rect.top());
    edges.setFlag(Qt::BottomEdge, extended.bottom() > m_rect.bottom());
    m_rect = withRatio(extended & screensUnder(extended), m_rect, edges);
}

void RegionSelector::clear()
{
    m_rect = {};
    release();
}

QSize RegionSelector::pixelSize() const
{
    return finestUnder(m_rect).toPixels(m_rect).size();
}

QSize RegionSelector::maxPixelSize() const
{
    const QSize all = finestUnder(m_rect).toPixels(screensUnder(m_rect)).size();
    if (m_ratio.isEmpty())
        return all;
    // 最大的整数，按比例算出的另一边四舍五入以后不超过 otherLimit。
    const auto longest = [](int limit, int part, int otherLimit, int otherPart) {
        return std::min(limit, ((2 * otherLimit + 1) * part - 1) / (2 * otherPart));
    };
    return {longest(all.width(), m_ratio.width(), all.height(), m_ratio.height()),
            longest(all.height(), m_ratio.height(), all.width(), m_ratio.width())};
}

void RegionSelector::setPixelWidth(int pixels)
{
    resize({pixels, m_ratio.isEmpty() ? pixelSize().height() : heightFor(pixels)});
}

void RegionSelector::setPixelHeight(int pixels)
{
    resize({m_ratio.isEmpty() ? pixelSize().width() : widthFor(pixels), pixels});
}

void RegionSelector::applyRatio()
{
    if (!m_ratio.isEmpty())
        m_rect = withRatio(m_rect & screensUnder(m_rect), m_rect, Qt::RightEdge);
}

void RegionSelector::resize(const QSize &pixels)
{
    const auto placed = [&](const Screen &screen, const QRectF &area) {
        const QRectF wanted(screen.toPixels(m_rect).topLeft(), pixels);
        return screen.fromPixels(movedInto(wanted, screen.toPixels(area)));
    };
    const Screen &finest = finestUnder(m_rect);
    QRectF rect = placed(finest, screensUnder(m_rect));
    // 改了大小以后可能只铺到缩放比例不同的屏幕，或者落在没有屏幕的地方，截出来的就不是输入的那么多像素。
    // 那块屏幕放得下时按它的像素算，放不下时挪到仍然铺着原来那块的地方。
    if (const Screen &other = finestUnder(rect); !rect.intersects(other.area) || other.scale != finest.scale) {
        const QSize room = other.toPixels(other.area).size();
        const bool fits =
            rect.intersects(other.area) && pixels.width() <= room.width() && pixels.height() <= room.height();
        rect = fits ? placed(other, other.area) : movedOver(rect, m_rect & finest.area);
    }
    // 仍然铺到更清晰的屏幕时，改按它的像素算，并且留在它上面。
    if (const Screen &sharpest = finestUnder(rect); sharpest.scale > finest.scale)
        rect = movedOver(sharpest.fromPixels({sharpest.toPixels(rect).topLeft(), pixels}), sharpest.area);
    m_rect = rect;
}

QRectF RegionSelector::withRatio(const QRectF &rect, const QRectF &before, Qt::Edges edges) const
{
    if (m_ratio.isEmpty() || rect.isEmpty())
        return rect;
    const Screen &screen = finestUnder(rect);
    const QRectF bounds = screensUnder(rect);
    const QRect area = screen.toPixels(bounds);
    // 不动的角。
    const QPointF anchor = nearestPoint(
        bounds,
        {edges & Qt::LeftEdge ? before.right() : before.left(), edges & Qt::TopEdge ? before.bottom() : before.top()});
    const QPoint fixed = screen.toPixels({anchor, QSizeF()}).topLeft();
    // 可能拖过了对面的边，翻到另一侧。
    const bool toRight = rect.center().x() > anchor.x();
    const bool toBottom = rect.center().y() > anchor.y();
    // 没有拖的方向可以往回挪，能用整块屏幕。
    const bool dragsX = edges & (Qt::LeftEdge | Qt::RightEdge);
    const bool dragsY = edges & (Qt::TopEdge | Qt::BottomEdge);
    const int roomX = !dragsX ? area.width() : toRight ? area.right() + 1 - fixed.x() : fixed.x() - area.x();
    const int roomY = !dragsY ? area.height() : toBottom ? area.bottom() + 1 - fixed.y() : fixed.y() - area.y();
    // 按宽或高中较大的一边算，鼠标不会跑到选区外面。
    QSize size = screen.toPixels(rect).size();
    const bool followsWidth = dragsX && (!dragsY || size.width() >= widthFor(size.height()));
    size = followsWidth ? QSize(size.width(), heightFor(size.width())) : QSize(widthFor(size.height()), size.height());
    if (size.width() > roomX)
        size = {roomX, heightFor(roomX)};
    if (size.height() > roomY)
        size = {widthFor(roomY), roomY};
    const QPoint topLeft(toRight ? fixed.x() : fixed.x() - size.width(),
                         toBottom ? fixed.y() : fixed.y() - size.height());
    const QRectF result = screen.fromPixels(movedInto(QRectF(topLeft, size), area));
    // 缩小以后可能少铺到一块屏幕，剩下的不一定还放得下，按剩下的再算一次。
    const QRectF covered = screensUnder(result);
    return covered == bounds ? result : withRatio(result & covered, before, edges);
}

QPointF RegionSelector::clamped(const QPointF &pos) const
{
    const auto distance = [&pos](const Screen &screen) { return distanceTo(screen.area, pos); };
    return nearestPoint(std::ranges::min_element(m_screens, {}, distance)->area, pos);
}

QRectF RegionSelector::screensUnder(const QRectF &rect) const
{
    QRectF area;
    for (const Screen &screen : m_screens) {
        if (screen.area.intersects(rect))
            area |= screen.area;
    }
    return area;
}

const RegionSelector::Screen &RegionSelector::finestUnder(const QRectF &rect) const
{
    // 没有铺到的排在最后。
    const auto scale = [&rect](const Screen &screen) { return screen.area.intersects(rect) ? screen.scale : 0; };
    return *std::ranges::max_element(m_screens, {}, scale);
}

} // namespace stasis
