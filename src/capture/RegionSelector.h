#pragma once

#include <QList>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <Qt>

#include <array>

namespace stasis {

// pos 离 screen 多远，在里面或者边上时是 0。
qreal distanceTo(const QRectF &screen, const QPointF &pos);

// 逻辑像素的 area 占缩放比例是 scale 的画面里的哪些物理像素。
QRect toPixels(const QRectF &area, qreal scale);

// 选区及其鼠标交互：拖出新选区、拖动选区、拖动边和角调整大小。选区可以从一块屏幕拖到另一块，至少铺到其中一块。
// 坐标是逻辑像素，几块屏幕共用一个坐标系，与界面控件无关。
// 鼠标每次移动整数个逻辑像素，输入的尺寸单位是物理像素，选区的边因此可能在一个逻辑像素的中间。
class RegionSelector {
public:
    struct Screen {
        // 画面在桌面上的范围。
        QRectF area;
        // 一个逻辑像素对应几个物理像素。
        qreal scale;

        // 桌面上的 rect 和从这块屏幕左上角算起的物理像素互相换算，可以超出这块屏幕。
        QRect toPixels(const QRectF &rect) const { return stasis::toPixels(rect.translated(-area.topLeft()), scale); }
        QRectF fromPixels(const QRectF &pixels) const
        {
            return {pixels.topLeft() / scale + area.topLeft(), pixels.size() / scale};
        }
    };

    enum class Handle {
        None,
        Move,
        TopLeft,
        Top,
        TopRight,
        Right,
        BottomRight,
        Bottom,
        BottomLeft,
        Left,
    };

    explicit RegionSelector(const QList<Screen> &screens);

    QRectF rect() const { return m_rect; }
    void setRect(const QRectF &rect) { m_rect = rect; }
    bool hasSelection() const { return !m_rect.isEmpty(); }
    bool isDragging() const { return m_drag != Drag::None; }
    // 正在拖出新选区，或者拖动选区的边或角。
    bool isResizing() const { return isDragging() && m_handle != Handle::Move; }

    // pos 处的可操作部位，用来决定鼠标指针形状。
    Handle handleAt(const QPoint &pos) const;
    static Qt::CursorShape cursorFor(Handle handle);
    // 能拖动的四条边，包括四个角。只在有选区时调用。
    std::array<QRect, 4> edgeAreas() const;

    // 选区截出来有多少物理像素。铺到几块屏幕时按其中最大的缩放比例算。下面几个函数都只在有选区时调用。
    QSize pixelSize() const;
    // 宽和高分别最多能改成多少。限制了宽高比时，另一边也要放得下。
    QSize maxPixelSize() const;
    // 把宽或高改成 pixels 个物理像素，不超过 maxPixelSize()。左上角不动，放不下时往回挪。
    // 限制了宽高比时另一边跟着变，否则不变。
    void setPixelWidth(int pixels);
    void setPixelHeight(int pixels);

    // 以后调整和拖出选区时保持的宽高比，为空时不限制。现在的选区不变。
    void setRatio(const QSize &ratio) { m_ratio = ratio; }
    // 现在的选区改成这个宽高比：宽不变，放不下时先往回挪，再按比例缩小。
    void applyRatio();

    // 点在已有选区的边、角或内部时调整这个选区，否则开始拖一个新选区。
    void press(const QPoint &pos);
    // 只在 isDragging() 时调用。
    void move(const QPoint &pos);
    void release();
    // 把选区延长到包含 pos，只在有选区时调用。
    void extendTo(const QPoint &pos);
    void clear();

private:
    enum class Drag { None, Create, Adjust };

    // 屏幕上离 pos 最近的点。
    QPointF clamped(const QPointF &pos) const;
    // rect 铺到的屏幕合起来的范围，一块也没有铺到时为空。
    QRectF screensUnder(const QRectF &rect) const;
    // rect 铺到的屏幕里缩放比例最大的，至少要铺到一块。
    const Screen &finestUnder(const QRectF &rect) const;
    // 按宽高比算出的另一边，单位是物理像素。
    int heightFor(int width) const { return qRound(qreal(width) * m_ratio.height() / m_ratio.width()); }
    int widthFor(int height) const { return qRound(qreal(height) * m_ratio.width() / m_ratio.height()); }
    void resize(const QSize &pixels);
    // 从 before 拖动 edges 得到了 rect，改成限制的宽高比。对面的边或角不动，只拖一条边时另一个方向可以往回挪。
    QRectF withRatio(const QRectF &rect, const QRectF &before, Qt::Edges edges) const;

    QList<Screen> m_screens;
    // 全部屏幕合起来的范围。
    QRectF m_bounds;
    QRectF m_rect;
    QSize m_ratio;
    Drag m_drag = Drag::None;
    Handle m_handle = Handle::None;
    QPointF m_pressPos;
    QRectF m_pressRect;
};

} // namespace stasis
