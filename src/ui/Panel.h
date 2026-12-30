#pragma once

#include <QColor>
#include <QSize>

class QRect;
class QToolButton;
class QWidget;

namespace stasis::ui {

// 面板的颜色，浅色和深色外观各有一套。
struct PanelColors {
    QColor background;
    // 输入框的底色。
    QColor field;
    // 文字的颜色。边框和鼠标停留时的底色也用它，只是更透明。
    QColor text;
};

// 现在的外观用的颜色。
PanelColors panelColors();

// 截图界面里浮在画面上的面板（工具栏、二级菜单、选色面板、提示）的统一外观：圆角背景，
// 以及面板里文字、工具按钮、输入框和滑杆的样式。换外观时跟着变。
void applyPanelStyle(QWidget *panel);

// 同上，不画底色和边框，它们由 widget 自己决定。
void applyPanelControlStyle(QWidget *widget);

// widget 所在的面板，不在面板里时是 widget 自己。
const QWidget *enclosingPanel(const QWidget *widget);

// area 会不会挡住 window 里显示着的面板。area 是屏幕上的位置。
bool coversPanel(const QRect &area, const QWidget *window);

// 面板里图标的大小。
inline constexpr QSize kPanelIconSize(20, 20);

// 面板里的图标按钮。按钮不接收键盘焦点，截图窗口的快捷键始终可用。
QToolButton *createPanelButton(QWidget *parent);

// 写着 text 的按钮或勾选框。macOS 的控件四周有空白，算进大小里才能和其他内容对齐。
template <typename Button> Button *createAlignedButton(const QString &text, QWidget *parent)
{
    auto *button = new Button(text, parent);
    button->setAttribute(Qt::WA_LayoutUsesWidgetRect);
    return button;
}

// 面板里分隔两组控件的竖线。
QWidget *createPanelSeparator(QWidget *parent);

// 面板里放一段内容的底板，底色和输入框一样。
QWidget *createPanelField(QWidget *parent);

} // namespace stasis::ui
