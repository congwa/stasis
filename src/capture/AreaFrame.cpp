#include "capture/AreaFrame.h"

#include "capture/FloatingWindow.h"

#include <QPainter>
#include <QPainterPath>

namespace stasis {

namespace {

constexpr int kFrameWidth = 3;

} // namespace

AreaFrame::AreaFrame(const QRect &screen)
{
    makeFloating(this, Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
    setGeometry(screen);
}

void AreaFrame::setArea(const QRectF &area, bool canAdjust)
{
    m_area = area;
    m_canAdjust = canAdjust;
    update();
}

void AreaFrame::setColor(const QColor &color)
{
    m_color = color;
    update();
}

void AreaFrame::paintEvent(QPaintEvent *)
{
    constexpr QMarginsF margins(kFrameWidth, kFrameWidth, kFrameWidth, kFrameWidth);
    const QRectF outer = m_area.marginsAdded(margins) & rect();
    // 伸到屏幕外面的那一边在另一块屏幕上，这里不画。
    const auto widthOf = [](bool isOutside) { return isOutside ? 0 : kFrameWidth; };
    const QMarginsF drawn(widthOf(m_area.left() < 0), widthOf(m_area.top() < 0), widthOf(m_area.right() > width()),
                          widthOf(m_area.bottom() > height()));
    // 两个矩形之间的一圈。
    QPainterPath frame;
    frame.addRect(outer);
    frame.addRect(outer.marginsRemoved(drawn));
    QPainter painter(this);
    painter.fillPath(frame, m_color);
    if (m_canAdjust)
        paintResizeHandles(painter, m_area.toAlignedRect());
}

} // namespace stasis
