#pragma once

#include "ui/Motion.h"

#include <QWidget>

class QAbstractButton;

namespace stasis::settings {

inline constexpr int kSegmentHeight = 28;
inline constexpr int kSegmentSlideDuration = 240;

// 画一排选项的底槽，和停在 thumb 处的滑块。
void drawSegments(QPainter *painter, const QRectF &area, const QRectF &thumb, const QPalette &palette);
// 滑块停在 thumb 时，写在 segment 里的文字的颜色，滑块离它越近越清楚。
QColor segmentTextColor(const QRectF &segment, const QRectF &thumb, const QPalette &palette);

// 排成一行的几个选项，只能选一个，切换时滑块滑过去。
class Segments : public QWidget {
    Q_OBJECT

public:
    Segments(const QStringList &names, int chosen, QWidget *parent);

signals:
    // 用户选了第 index 个。
    void chosen(int index);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    class Segment;

    QList<QAbstractButton *> m_segments;
    ui::Motion m_thumb;
};

} // namespace stasis::settings
