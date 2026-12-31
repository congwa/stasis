#include "capture/Shortcuts.h"

#include "capture/CaptureToolbar.h"
#include "capture/MouseKeys.h"
#include "capture/Tools.h"
#include "platform/Translation.h"
#include "ui/Icon.h"
#include "ui/ShortcutField.h"

#include <QAction>
#include <QCoreApplication>
#include <QPointer>
#include <QSettings>

#include <algorithm>
#include <utility>

namespace stasis {

namespace {

constexpr auto kGroup = "shortcuts";

// 默认的全局快捷键都要按住 Control 和 Option，Windows 上是 Ctrl 和 Alt。macOS 上 Qt 的 MetaModifier 对应 Control 键。
#ifdef Q_OS_MACOS
constexpr auto kGlobalModifiers = Qt::MetaModifier | Qt::AltModifier;
#else
constexpr auto kGlobalModifiers = Qt::ControlModifier | Qt::AltModifier;
#endif

QString settingsKeyOf(const Command &command)
{
    return QStringLiteral("%1/%2").arg(QLatin1StringView(kGroup), command.settingsKey);
}

// key 按不按 Shift 的两种组合键。
QList<QKeySequence> withAnyShift(Qt::Key key)
{
    return {key, Qt::ShiftModifier | key};
}

// command 的快捷键是 shortcut 时，按下哪些键会触发它。
QList<QKeySequence> triggersOf(const Command &command, const QKeySequence &shortcut)
{
    if (shortcut.isEmpty())
        return {};
    if (command.ignoresShift && !(shortcut[0].keyboardModifiers() & ~Qt::ShiftModifier))
        return withAnyShift(shortcut[0].key());
    return {shortcut};
}

using platform::tr;

} // namespace

Command captureCommand()
{
    return {
        .settingsKey = QStringLiteral("capture"),
        .name = tr("command.capture"),
        .icon = QStringLiteral(":/icons/tray.svg"),
        .defaultShortcut = kGlobalModifiers | Qt::Key_A,
        .detail = {},
        .isGlobal = true,
    };
}

Command fullScreenCommand()
{
    return {
        .settingsKey = QStringLiteral("fullScreen"),
        .name = tr("command.fullScreen"),
        .icon = QStringLiteral(":/icons/full-screen.svg"),
        .defaultShortcut = {},
        .detail = {},
        .isGlobal = true,
    };
}

Command pinCopiedCommand()
{
    return {
        .settingsKey = QStringLiteral("pinCopied"),
        .name = tr("command.pinCopied"),
        .icon = QStringLiteral(":/icons/pin.svg"),
        .defaultShortcut = kGlobalModifiers | Qt::Key_V,
        .detail = {},
        .isGlobal = true,
    };
}

Command historyCommand()
{
    return {
        .settingsKey = QStringLiteral("history"),
        .name = tr("command.history"),
        .icon = QStringLiteral(":/icons/history.svg"),
        .defaultShortcut = kGlobalModifiers | Qt::Key_H,
        .detail = {},
        .isGlobal = true,
    };
}

Command restoreSelectionCommand()
{
    return {
        .settingsKey = QStringLiteral("restoreSelection"),
        .name = tr("command.restoreSelection"),
        .icon = QStringLiteral(":/icons/restore-selection.svg"),
        .defaultShortcut = Qt::Key_Space,
        .detail = {},
        .worksBeforeSelection = true,
    };
}

Command windowsOnlyCommand()
{
    return {
        .settingsKey = QStringLiteral("windowsOnly"),
        .name = tr("command.windowsOnly"),
        .icon = QStringLiteral(":/icons/window.svg"),
        .defaultShortcut = Qt::Key_Tab,
        .detail = {},
        .availability = tr("command.windowsOnly.when"),
        .worksBeforeSelection = true,
    };
}

Command longCaptureCommand()
{
    return {
        .settingsKey = QStringLiteral("longCapture"),
        .name = tr("command.longCapture"),
        .icon = QStringLiteral(":/icons/scroll-capture.svg"),
        .defaultShortcut = Qt::Key_L,
        .detail = tr("command.longCapture.detail"),
    };
}

Command recordCommand()
{
    return {
        .settingsKey = QStringLiteral("record"),
        .name = tr("command.record"),
        .icon = QStringLiteral(":/icons/record.svg"),
        .defaultShortcut = Qt::Key_R,
        .detail = tr("command.record.detail"),
    };
}

Command delayedCaptureCommand()
{
    return {
        .settingsKey = QStringLiteral("delayedCapture"),
        .name = tr("command.delayedCapture"),
        .icon = QStringLiteral(":/icons/timer.svg"),
        .defaultShortcut = Qt::Key_T,
        .detail = tr("command.delayedCapture.detail"),
    };
}

Command pinCommand()
{
    return {
        .settingsKey = QStringLiteral("pin"),
        .name = tr("command.pin"),
        .icon = QStringLiteral(":/icons/pin.svg"),
        .defaultShortcut = Qt::Key_F,
        .detail = tr("command.pin.detail"),
        .worksBeforeSelection = true,
    };
}

Command extractTextCommand()
{
    return {
        .settingsKey = QStringLiteral("extractText"),
        .name = tr("command.extractText"),
        .icon = QStringLiteral(":/icons/copy-text.svg"),
        .defaultShortcut = Qt::Key_O,
        .detail = {},
        .worksBeforeSelection = true,
    };
}

Command saveCommand()
{
    return {
        .settingsKey = QStringLiteral("save"),
        .name = tr("command.save"),
        .icon = QStringLiteral(":/icons/save.svg"),
        .defaultShortcut = QKeySequence::Save,
        .detail = {},
        .worksBeforeSelection = true,
    };
}

Command copyCommand()
{
    return {
        .settingsKey = QStringLiteral("copy"),
        .name = tr("command.copy"),
        .icon = QStringLiteral(":/icons/copy.svg"),
        .defaultShortcut = QKeySequence::Copy,
        .detail = {},
        .worksBeforeSelection = true,
    };
}

Command pointerCommand()
{
    return {
        .settingsKey = QStringLiteral("pointer"),
        .name = tr("command.pointer"),
        .icon = QStringLiteral(":/icons/pointer.svg"),
        .defaultShortcut = Qt::Key_QuoteLeft,
        .detail = {},
        .worksBeforeSelection = true,
    };
}

Command earlierCaptureCommand()
{
    return {
        .settingsKey = QStringLiteral("earlierCapture"),
        .name = tr("command.earlierCapture"),
        .icon = QStringLiteral(":/icons/earlier-capture.svg"),
        .defaultShortcut = Qt::Key_Comma,
        .detail = {},
        .worksBeforeSelection = true,
        .ignoresShift = true,
    };
}

Command laterCaptureCommand()
{
    return {
        .settingsKey = QStringLiteral("laterCapture"),
        .name = tr("command.laterCapture"),
        .icon = QStringLiteral(":/icons/later-capture.svg"),
        .defaultShortcut = Qt::Key_Period,
        .detail = {},
        .worksBeforeSelection = true,
        .ignoresShift = true,
    };
}

Command toolCommand(const ToolSpec &spec)
{
    return {
        .settingsKey = spec.settingsKey,
        .name = spec.name(),
        .icon = spec.icon,
        .defaultShortcut = spec.defaultShortcut,
        .detail = {},
    };
}

QList<Command> globalCommands()
{
    return {captureCommand(), fullScreenCommand(), pinCopiedCommand(), historyCommand()};
}

QList<Command> beforeSelectionCommands()
{
    return {restoreSelectionCommand(), windowsOnlyCommand(), pointerCommand(), earlierCaptureCommand(),
            laterCaptureCommand()};
}

QList<Command> toolCommands()
{
    QList<Command> commands;
    for (const ToolSpec &spec : toolSpecs())
        commands.append(toolCommand(spec));
    return commands;
}

QList<Command> outputCommands()
{
    return {longCaptureCommand(), recordCommand(), delayedCaptureCommand(), pinCommand(), extractTextCommand(),
            saveCommand(),        copyCommand()};
}

QString shortcutText(const Command &command, const QKeySequence &shortcut)
{
    if (command.ignoresShift) {
        for (const auto &[key, text] :
             {std::pair(Qt::Key_Comma, QStringLiteral("<")), std::pair(Qt::Key_Period, QStringLiteral(">"))}) {
            if (withAnyShift(key).contains(shortcut))
                return text;
        }
    }
    return ui::shortcutText(shortcut);
}

Shortcuts *Shortcuts::shared()
{
    static const QPointer<Shortcuts> shortcuts = new Shortcuts(qApp);
    return shortcuts;
}

QKeySequence Shortcuts::shortcut(const Command &command) const
{
    const QVariant saved = QSettings().value(settingsKeyOf(command));
    return saved.isValid() ? QKeySequence(saved.toString(), QKeySequence::PortableText) : command.defaultShortcut;
}

void Shortcuts::setShortcut(const Command &command, const QKeySequence &shortcut)
{
    // 和默认的相同时不保存，以后改了默认值，没有改过的用户跟着变。
    if (triggersOf(command, shortcut) == triggersOf(command, command.defaultShortcut))
        QSettings().remove(settingsKeyOf(command));
    else
        QSettings().setValue(settingsKeyOf(command), shortcut.toString(QKeySequence::PortableText));
    emit changed();
}

void Shortcuts::restoreDefaults()
{
    QSettings().remove(QLatin1StringView(kGroup));
    emit changed();
}

QString Shortcuts::useOf(const QKeySequence &shortcut, const Command &command) const
{
    if (MouseKeys::movesMouse(shortcut[0]))
        return tr("command.moveMouse");
    const auto triggeredBy = [triggers = triggersOf(command, shortcut)](const QList<QKeySequence> &keys) {
        return std::ranges::any_of(keys, [&](const QKeySequence &key) { return triggers.contains(key); });
    };
    for (const auto &[keys, use] : {
             std::pair(kConfirmKeys, copyCommand().name),
             std::pair(kDeleteKeys, tr("command.deleteAnnotation")),
             std::pair(QKeySequence::keyBindings(QKeySequence::Undo), tr("command.undo")),
             std::pair(QKeySequence::keyBindings(QKeySequence::Redo), tr("command.redo")),
         }) {
        if (triggeredBy(keys))
            return use;
    }
    // 框选前也能用的功能不能占用放大镜的按键。其他功能选好区域以后才有效，不冲突。
    if (command.worksBeforeSelection) {
        for (const auto &[key, use] : {
                 std::pair(Qt::Key_C, tr("command.copyColor")),
                 std::pair(Qt::Key_P, tr("command.switchOrigin")),
             }) {
            if (triggeredBy(withAnyShift(key)))
                return use;
        }
    }
    for (const Command &other : globalCommands() + beforeSelectionCommands() + toolCommands() + outputCommands()) {
        if (other.settingsKey != command.settingsKey && triggeredBy(triggersOf(other, this->shortcut(other))))
            return other.name;
    }
    return {};
}

QAction *Shortcuts::createAction(const Command &command, QObject *parent, const QList<QKeySequence> &fixed) const
{
    auto *action = new QAction(ui::createIcon(command.icon), command.name, parent);
    action->setObjectName(command.settingsKey);
    // 一直按着时只执行一次，否则工具会反复打开又收起。
    action->setAutoRepeat(false);
    const auto update = [this, action, command, fixed] {
        action->setShortcuts(triggersOf(command, shortcut(command)) + fixed);
        showShortcutInToolTip(action, command.detail);
    };
    update();
    connect(this, &Shortcuts::changed, action, update);
    return action;
}

} // namespace stasis
