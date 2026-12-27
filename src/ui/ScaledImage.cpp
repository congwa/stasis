#include "ui/ScaledImage.h"

#include <QPainter>
#include <QRectF>
#include <QTransform>

#include <cstdlib>

namespace stasis::ui {

void ScaledImage::paint(QPainter &painter, const QRectF &target)
{
    // 按屏幕的物理像素缩放。
    const qreal scale = painter.deviceTransform().m11();
    QSize size = (target.size() * scale).toSize();
    // 显示比例带小数时，窗口的大小取整后可能比图片多或少一个像素。为一个像素缩放会让整张图片发虚。
    const QSize change = size - m_source.size();
    if (std::abs(change.width()) <= 1 && std::abs(change.height()) <= 1)
        size = m_source.size();
    painter.drawImage(QRectF(target.topLeft(), QSizeF(size) / scale), scaledTo(size));
}

const QImage &ScaledImage::scaledTo(const QSize &size)
{
    if (m_scaled.size() != size)
        m_scaled = m_source.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return m_scaled;
}

} // namespace stasis::ui
