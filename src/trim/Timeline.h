#pragma once

#include "trim/Cuts.h"

#include <QImage>
#include <QList>
#include <QVariantAnimation>
#include <QWidget>

#include <optional>

namespace stasis::trim {

// 剪辑窗口下方的时间轴，从左到右是整段视频。拖两端的把手剪掉开头和结尾，在中间拖过哪一段，松手就剪掉哪一段。
// 剪掉的留在原处变淡，中间的可以点一下恢复，也可以拖它的两边微调。
// 播放头的大头放在最下面、越过声音波形，拖动进度不会和剪裁框打架，针的部分同时对齐画面和声音。
class Timeline : public QWidget {
    Q_OBJECT

public:
    // 缩略图有几张。
    static constexpr int kThumbnailCount = 14;
    // 声音的波形有几条竖线。
    static constexpr int kLevelCount = 256;
    // 左右两边留给把手的空隙。
    static constexpr int kInset = 12;

    Timeline(Cuts *cuts, QWidget *parent);

    // 换成另一段视频时清空缩略图、波形和进度。
    void reset();

    // 每一张缩略图至少有多大，单位是物理像素。
    QSize thumbnailSize() const;
    void setThumbnails(const QList<QImage> &thumbnails);
    // 没有声音时为空，不显示波形。
    void setSoundLevels(const QList<float> &levels);

    // 播放头的位置。
    qint64 position() const { return m_position; }
    void setPosition(qint64 position);

    // 时间 time 在哪里，从这个控件的左边算起。
    qreal xOf(qint64 time) const;

    QSize sizeHint() const override;

signals:
    // 用户要看 time 时的画面。
    void positionPicked(qint64 time);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    // 能拖动的一条边。拖动时剪掉 others，加上从 anchor 到鼠标的一段。
    struct Edge {
        // 正中的位置。
        qreal x = 0;
        qint64 anchor = 0;
        Ranges others;
        bool isHandle = false;
    };
    struct Drag {
        enum Kind { Head, Edge, Selection } kind = Head;
        qint64 anchor = 0;
        Ranges others;
        // 按下的位置。移动得很少时算点击。
        int pressX = 0;
        bool isMoved = false;
    };

    qint64 timeAt(qreal x) const;
    QRectF track() const;
    // 缩略图和声音波形的最下沿，下面是拖动播放头的轨道。
    qreal contentBottom() const;
    // 播放头大头的中心纵坐标。
    qreal scrubY() const;
    QList<Edge> edges() const;
    // x 处能拖动的边，没有时为空。
    std::optional<Edge> edgeAt(const QPoint &pos) const;
    // pos 处在中间剪掉的第几段里，没有时是 -1。
    int cutAt(const QPoint &pos) const;
    // 把播放头移到留下的范围里离 time 最近的地方。
    void pick(qint64 time);
    // 拖动时显示在时间轴上方的说明。
    QString tip() const;
    // 刚出现拖动提示时淡入。
    void updateTipMotion();
    // 从 range 到剪掉的一段在界面上的位置，高度和缩略图一样。
    QRectF rectOf(const TimeRange &range) const;

    void paintTip(QPainter &painter) const;
    void paintRuler(QPainter &painter) const;
    void paintContent(QPainter &painter) const;
    void paintCuts(QPainter &painter) const;
    void paintHandles(QPainter &painter) const;
    void paintSelection(QPainter &painter) const;
    void paintHead(QPainter &painter) const;

    Cuts *m_cuts = nullptr;
    QList<QImage> m_thumbnails;
    QList<float> m_levels;
    qint64 m_position = 0;
    std::optional<Drag> m_drag;
    // 正在中间拖过的一段，松手时剪掉。
    std::optional<TimeRange> m_selection;
    bool m_hadTip = false;
    qreal m_tipOpacity = 0.0;
    QVariantAnimation m_tipMotion;
};

} // namespace stasis::trim
