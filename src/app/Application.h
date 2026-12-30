#pragma once

#include "capture/CaptureHistory.h"
#include "capture/ScreenshotArchive.h"
#include "ui/ToolTip.h"

#include <QMenu>
#include <QObject>
#include <QPointer>
#include <QSystemTrayIcon>

#include <functional>

namespace stasis {

class CaptureSession;
class GlobalShortcuts;
enum class RecordingState;

namespace settings {
class SettingsWindow;
}

namespace update {
class Updater;
}

// 常驻后台的程序本体：菜单栏图标、全局快捷键，以及发起每一次截图。
class Application : public QObject {
    Q_OBJECT

public:
    // 事件循环以这个值结束时，要重新启动 Stasis。
    static constexpr int kRestartExitCode = 1;

    explicit Application(QObject *parent = nullptr);
    ~Application() override;

    // 截下屏幕，再用 start 打开截图界面。
    void startCapture(const std::function<void(CaptureSession *)> &start);
    // 退出时先存好正在录的内容。换了界面语言时重新建立菜单。
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void createMenu();
    // 正在录屏时，录好存下来以后再重新启动。
    void restart();
    // 关闭所有窗口，以 exitCode 结束程序。
    static void closeAndExit(int exitCode);
    // 正在录屏时停下来保存，存好以后以 exitCode 结束程序。没有在录时什么也不做，返回 false。
    bool exitAfterRecording(int exitCode);
    // 不检查现在能不能截图。
    void captureScreens(const std::function<void(CaptureSession *)> &start);
    void pinCopied();
    // 打开或收起历史横条。
    void toggleHistory();
    void openSettings();
    // 启动以后先完成第一次截图才需要的初始化，不显示任何窗口。
    void prepareCapture();
    void setCapturing(bool capturing);
    // 换菜单栏图标，看得出是正在录屏、暂停了，还是没有在录。
    void showRecording(RecordingState state);
    void showPermissionHelp();
    // problems 是没能注册的快捷键。
    void showShortcutProblems(const QStringList &problems);
    // 到前台显示提示框，用法和 ui 里的一样。没有选 action 时回到用户上一个使用的程序。
    bool confirm(const QString &title, const QString &text, const QString &action);
    void showWarning(const QString &title, const QString &text);

    ui::ToolTip m_toolTip;
    QMenu m_menu;
    QSystemTrayIcon m_trayIcon;
    GlobalShortcuts *m_globalShortcuts = nullptr;
    update::Updater *m_updater = nullptr;
    CaptureHistory m_history;
    ScreenshotArchive m_archive;
    CaptureSession *m_session = nullptr;
    // 没有打开时为空。
    QPointer<settings::SettingsWindow> m_settings;
    // 从开始截屏到截图界面关闭的整个过程中为 true，期间不再发起新的截图。
    bool m_capturing = false;
    // 正在显示提示框，这时按全局快捷键没有反应。
    bool m_prompting = false;
};

} // namespace stasis
