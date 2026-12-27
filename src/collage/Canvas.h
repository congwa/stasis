#pragma once

#include "collage/Collage.h"
#include "ui/ScaledImage.h"

#include <QAbstractScrollArea>
#include <QHash>
#include <QPointF>
#include <QRectF>
#include <QTimer>

#include <optional>

class QLabel;
class QPainter;

namespace stasis::collage {

class Document;

// 拼图的画布，显示拼好的样子。纵向和横向排列时拖动图片换顺序，拖动缝隙调间距；自由排列时移动图片、拖四个角改大小。
class Canvas : public QAbstractScrollArea {
    Q_OBJECT

public:
    Canvas(Document *document, QWidget *parent);

    // 自动吸附，默认打开。
    void setSnapping(bool snapping) { m_snapping = snapping; }

    // 显示的比例，1 是图片的一个像素对应屏幕的一个物理像素。
    qreal zoom() const { return m_zoom; }
    // 看到的画面的正中不动。
    void setZoom(qreal zoom);
    void zoomIn();
    void zoomOut();
    // 看得见整张拼图。之后拼图或窗口的大小变了也跟着变，直到用户自己缩放。
    void zoomToFit();

signals:
    void zoomChanged();

protected:
    bool viewportEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private:
    // 拼图或者窗口的大小变了以后，用什么比例显示。
    enum class Fit {
        // 看得见整张。很长的拼图不缩成一条细线，其余的部分滚动查看。
        Readable,
        // 用户点了“看全图”，再长也看得见整张。
        Whole,
        // 用户自己缩放过，比例不变。
        Chosen,
    };
    // 鼠标能拖动的东西。
    struct Grip {
        enum class Kind {
            // 纵向或横向排列的图片，拖动换顺序。
            Order,
            // 自由排列的图片，拖动移动它。
            Place,
            // 自由排列时选中的图片的一个角。
            Corner,
            // 第 index 张和下一张之间的缝隙。
            Gap,
        };

        Kind kind;
        int index;
        // 角是相邻的两条边。
        Qt::Edges corner = {};

        bool operator==(const Grip &) const = default;
    };
    // 正在进行的拖动。
    struct Drag {
        Grip grip;
        // 按下鼠标的位置，坐标和 Item::place 一样。
        QPointF press;
        // 按下时和现在，鼠标在视口里的位置。
        QPointF start;
        QPointF mouse;
        // 图片要拖得够远才开始动，点一下时手抖不算。
        bool moving;
        // 按着 Shift，改大小时宽和高分开变。
        bool stretching = false;
        // 对齐了的竖线和横线。
        std::optional<double> x = {};
        std::optional<double> y = {};
    };

    bool isVertical() const;
    // 画布的一个像素是多少逻辑像素。
    qreal scale() const { return m_zoom / devicePixelRatioF(); }
    // 吸附的距离，单位是画布的像素。放大以后变小，可以留很小的缝。关闭时是负数。
    double snapReach() const;

    // 下面的 pos 都是在视口里的位置，area 和 place 的坐标和 Item::place 一样。
    QPointF toPlace(const QPointF &pos) const { return (pos - m_origin) / scale(); }
    // area 显示在视口的哪里。边和屏幕的物理像素对齐，相邻的图片之间才没有缝。
    QRectF shown(const QRectF &area) const;
    QRect placeOf(int index) const { return m_layout.places[index].translated(-m_layout.origin); }
    QRectF shownCanvas() const { return shown(QRect(-m_layout.origin, m_layout.canvas)); }
    // 能拖动第 index 张和下一张之间的缝隙的范围。
    QRectF gapArea(int index) const;
    QRectF gapHandle(int index) const;
    std::optional<Grip> gripAt(const QPointF &pos) const;
    // 正在拖动的，或者鼠标下面的。
    std::optional<Grip> activeGrip() const;

    void refresh();
    // 画布的左上角在视口里的位置。
    QPointF topLeft() const { return m_origin - QPointF(m_layout.origin) * scale(); }
    // 按视口的大小摆放画布。放得下时居中，放不下时左上角尽量放在 topLeft，可以滚动。
    void arrange(const QPointF &topLeft);
    // 视口里的 pos 不动。
    void zoomAt(const QPointF &pos, qreal zoom);
    qreal zoomThatFits() const;
    void changeZoom(qreal zoom);

    // 鼠标移到了 pos，离开时为空。
    void setMouse(const std::optional<QPointF> &pos);
    void updateCursor();
    // 拖动时鼠标移动了多远，坐标和 Item::place 一样。
    QPointF dragOffset() const { return toPlace(m_drag->mouse) - m_drag->press; }
    // 鼠标移动、画面滚动，或者按下、松开了 Shift。
    void updateDrag();
    void setStretching(bool stretching);
    // 拖到视口的边缘附近时滚动画布。
    void scrollAtEdge();
    void dragOrder();
    void dragPlace();
    void dragGap();
    void showGapLabel();

    // 没有图片时，告诉用户怎么添加。
    void paintHint(QPainter &painter) const;
    // 把画布上大小是 size 的图片画在 target。
    void paintImage(QPainter &painter, const QImage &image, const QSize &size, const QRectF &target);

    Document *m_document = nullptr;
    // 现在的拼图的排版。
    Layout m_layout;
    // 每张图片按显示的大小缩放好的样子，用 QImage::cacheKey() 查找。
    QHash<qint64, ui::ScaledImage> m_images;
    // Item::place 的原点在视口里的位置。
    QPointF m_origin;
    qreal m_zoom = 1;
    Fit m_fit = Fit::Readable;
    bool m_snapping = true;
    // 鼠标在视口里的位置，不在里面时为空。
    std::optional<QPointF> m_mouse;
    std::optional<Drag> m_drag;
    // 按住鼠标时一直在计时。
    QTimer m_scrollTimer;
    // 拖动缝隙时显示现在的间距。
    QLabel *m_gapLabel = nullptr;
};

} // namespace stasis::collage
