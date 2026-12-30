#pragma once

#include "capture/PanelLayout.h"

#include <QColor>
#include <QRect>
#include <QRectF>
#include <QWidget>

namespace stasis {

// 截图窗口收起以后，在真实的画面上标出一块范围的边框，窗口和整块屏幕一样大。边框画在范围外面，
// 范围贴着屏幕边缘的那一边画在里面，否则看不见。鼠标的操作都交给下面的程序。
class AreaFrame : public QWidget {
public:
    // screen 是显示器在全局坐标系里的位置。
    explicit AreaFrame(const QRect &screen);

    // area 从屏幕的左上角算起，可以有一部分在屏幕外面。canAdjust 是要不要画调整大小的方块。
    void setArea(const QRectF &area, bool canAdjust);
    void setColor(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QRectF m_area;
    bool m_canAdjust = false;
    QColor m_color = kAccent;
};

} // namespace stasis
