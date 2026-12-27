#include "capture/AreaFrame.h"

#include "capture/FloatingWindow.h"

#include <QPainter>
#include <QRegion>

namespace stasis {

namespace {

constexpr int kFrameWidth = 3;

} // namespace

AreaFrame::AreaFrame(const QRect &screen)
{
    makeFloating(this, Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
    setGeometry(screen);
}

void AreaFrame::setArea(const QRect &area, bool canAdjust)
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
    constexpr QMargins margins(kFrameWidth, kFrameWidth, kFrameWidth, kFrameWidth);
    const QRect outer = m_area.marginsAdded(margins) & rect();
    // 伸到屏幕外面的那一边在另一块屏幕上，这里不画。
    const auto widthOf = [](bool isOutside) { return isOutside ? 0 : kFrameWidth; };
    const QMargins drawn(widthOf(m_area.left() < 0), widthOf(m_area.top() < 0),
                         widthOf(m_area.right() > rect().right()), widthOf(m_area.bottom() > rect().bottom()));
    QPainter painter(this);
    painter.setClipRegion(QRegion(outer) - outer.marginsRemoved(drawn));
    painter.fillRect(outer, m_color);
    painter.setClipping(false);
    if (m_canAdjust)
        paintResizeHandles(painter, m_area);
}

} // namespace stasis
