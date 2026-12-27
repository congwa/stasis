#pragma once

#include <QImage>

class QPainter;
class QRectF;
class QSize;

namespace stasis::ui {

// 缩放到显示大小的图片。缩小很多倍时画面仍然平滑，大小不变时不重新计算。
class ScaledImage {
public:
    explicit ScaledImage(const QImage &source)
        : m_source(source)
    {
    }

    // 铺满 target。
    void paint(QPainter &painter, const QRectF &target);
    // 正好缩放到 size 的图片，单位是物理像素。
    const QImage &scaledTo(const QSize &size);

private:
    QImage m_source;
    QImage m_scaled;
};

} // namespace stasis::ui
