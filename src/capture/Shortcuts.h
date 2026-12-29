#pragma once

#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QString>

class QAction;

namespace stasis {

struct ToolSpec;

// 可以在设置里改快捷键的功能。
struct Command {
    // 在 QSettings 里保存快捷键时用的名字，不随界面文字变化。
    QString settingsKey;
    QString name;
    QString icon;
    QKeySequence defaultShortcut;
    // 鼠标停在工具栏的按钮上时，名称下面的说明。
    QString detail;
    // 什么时候可用，在设置里写在名称下面。和同一组的其他功能一样时为空。
    QString availability = {};
    // 快捷键在任何程序里都有效，其余的只在截图界面里有效。
    bool isGlobal = false;
    // 还没有选区时也有效，其余的选好区域以后才有效。
    bool worksBeforeSelection = false;
    // 没有 Ctrl 这类修饰键时，按不按 Shift 都有效。
    bool ignoresShift = false;
};

const Command &captureCommand();
const Command &fullScreenCommand();
const Command &pinCopiedCommand();
// 选区换成上次截图的位置和大小，已经有选区时标注留在原来的内容上。
const Command &restoreSelectionCommand();
// 在识别界面元素和只识别整个窗口之间切换，只在还没有选区时有作用。
const Command &windowsOnlyCommand();
const Command &longCaptureCommand();
const Command &recordCommand();
const Command &delayedCaptureCommand();
const Command &pinCommand();
const Command &extractTextCommand();
const Command &saveCommand();
const Command &copyCommand();
const Command &pointerCommand();
// 翻看历史截图，默认是键盘上印着 < 和 > 的键。
const Command &earlierCaptureCommand();
const Command &laterCaptureCommand();
// 打开标注工具。
Command toolCommand(const ToolSpec &spec);
// 不在工具栏上，用全局快捷键执行的功能。
QList<Command> globalCommands();
// 不在工具栏上，开始截图后就能用、不用先框选的功能。
QList<Command> beforeSelectionCommands();
// 选好区域以后才能用的全部功能，顺序和默认的工具栏一致。
QList<Command> toolCommands();
QList<Command> outputCommands();

// F1 到 F35，不会打出文字。
inline bool isFunctionKey(int key)
{
    return key >= Qt::Key_F1 && key <= Qt::Key_F35;
}

// 截图界面里固定的按键，不能改，也不能留给别的功能用。
inline const QList<QKeySequence> kLeaveKeys{Qt::Key_Escape};
inline const QList<QKeySequence> kConfirmKeys{Qt::Key_Return, Qt::Key_Enter};
// Mac 键盘上的 delete 键在 Qt 里是 Backspace。
inline const QList<QKeySequence> kDeleteKeys{Qt::Key_Backspace, Qt::Key_Delete};

// 在设置里怎样显示 command 的快捷键 shortcut。翻看历史截图的 , 和 . 显示成同一个键上的 < 和 >，更容易看清。
QString shortcutText(const Command &command, const QKeySequence &shortcut);

// 用户设置的快捷键，保存在 QSettings 里。
class Shortcuts : public QObject {
    Q_OBJECT

public:
    // 整个程序共用一份。
    static Shortcuts *shared();

    // 用户清除了快捷键时为空。
    QKeySequence shortcut(const Command &command) const;
    void setShortcut(const Command &command, const QKeySequence &shortcut);
    void restoreDefaults();
    // shortcut 已经用在哪里，command 自己不算。没有用到时为空。
    QString useOf(const QKeySequence &shortcut, const Command &command) const;

    // 新建执行 command 的动作，名称、图标和快捷键都按 command 设置，用户改了快捷键以后跟着变。
    // objectName 是 command 的 settingsKey。fixed 是另外几个固定的快捷键。
    QAction *createAction(const Command &command, QObject *parent, const QList<QKeySequence> &fixed = {}) const;

signals:
    void changed();

private:
    using QObject::QObject;
};

} // namespace stasis
