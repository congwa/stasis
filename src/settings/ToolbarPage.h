#pragma once

#include <QStringList>
#include <QWidget>

#include <optional>

class QLabel;
class QPushButton;

namespace stasis {
struct ToolbarButton;
}

namespace stasis::settings {

// 设置里的“工具栏”：上面是截图时的工具栏，下面是还可以放进去的按钮。点一下按钮就移到另一边，也可以拖到想放的位置。
class ToolbarPage : public QWidget {
    Q_OBJECT

public:
    ToolbarPage();

private:
    class Cell;
    class Area;

    // 工具栏改成 items，格式见 savedToolbar()，下次截图时生效。
    void changeItems(const QStringList &items);
    void showItems(const QStringList &items);
    // 显示 button 的按钮。index 是它在工具栏里的位置，还没有放进去时为空。
    Cell *createCell(const ToolbarButton &button, std::optional<qsizetype> index);
    // 把 button 从工具栏的第 from 个挪到第 to 个前面。from 为空时是新放进去的，to 为空时移除，不能移除时说明原因。
    void moveItem(const ToolbarButton &button, std::optional<qsizetype> from, std::optional<qsizetype> to);

    QStringList m_items;
    QPushButton *m_restoreButton = nullptr;
    Area *m_toolbar = nullptr;
    Area *m_available = nullptr;
    QLabel *m_problem = nullptr;
    // 拖动时跟着鼠标的图片。
    QLabel *m_dragged = nullptr;
};

} // namespace stasis::settings
