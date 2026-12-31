#pragma once

#include <QColor>

class QPainter;
class QPalette;
class QRectF;

namespace stasis::ui {

// 换成 Stasis 自己的配色和控件，两个系统上样子一样。没有自己画的控件仍然由系统的样式画。程序启动时调用一次。
//
// 配色放在 QPalette 里：Window 是窗口，AlternateBase 是侧栏，Base 是底板，Light 是底槽里的滑块，
// PlaceholderText 是次要的文字，Accent 是用户在系统里选的强调色。
void installStyle();

// 按钮、输入框和底槽的底色。半透明，放在窗口和底板上都看得清。
QColor controlColor(const QPalette &palette);
// 分隔线，和底板的边框。
QColor lineColor(const QPalette &palette);
// 写在强调色上面的文字。系统的强调色可能很浅，这时用黑色。
QColor accentTextColor(const QPalette &palette);

// 放一组内容的圆角底板。
void drawCard(QPainter *painter, const QRectF &area, const QPalette &palette);
// 滑块下面的一层软阴影。
void drawShadow(QPainter *painter, const QRectF &area, qreal radius);
// 用键盘移到控件上时，沿着 area 里侧画的框。
void drawFocus(QPainter *painter, const QRectF &area, qreal radius, const QPalette &palette);

} // namespace stasis::ui
