#include "app/Application.h"

#include "capture/CaptureSession.h"
#include "capture/CopiedScreenshot.h"
#include "capture/GlobalShortcuts.h"
#include "capture/ScreenRecorder.h"
#include "capture/Shortcuts.h"
#include "collage/CollageWindow.h"
#include "output/ImageOutput.h"
#include "platform/GlobalHotkey.h"
#include "platform/ScreenCapture.h"
#include "platform/TrayIcon.h"
#include "platform/WindowDetection.h"
#include "platform/Windowing.h"
#include "settings/SettingsWindow.h"
#include "ui/Alerts.h"
#include "ui/Appearance.h"
#include "ui/ShortcutField.h"
#include "update/Updater.h"

#include <QAction>
#include <QApplication>
#include <QColorSpace>
#include <QEvent>
#include <QGuiApplication>
#include <QImage>
#include <QScopedValueRollback>

namespace stasis {

Application::Application(QObject *parent)
    : QObject(parent)
    , m_globalShortcuts(new GlobalShortcuts(this))
    , m_updater(new update::Updater(this))
{
    ui::applySavedColorScheme();
    const platform::GlobalHotkey *captureHotkey = m_globalShortcuts->hotkey(captureCommand());
    const auto startRegion = [this] { startCapture(&CaptureSession::start); };
    connect(captureHotkey, &platform::GlobalHotkey::activated, this, startRegion);
    connect(m_globalShortcuts->hotkey(fullScreenCommand()), &platform::GlobalHotkey::activated, this,
            [this] { startCapture(&CaptureSession::startFullScreen); });
    connect(m_globalShortcuts->hotkey(pinCopiedCommand()), &platform::GlobalHotkey::activated, this,
            &Application::pinCopied);
    connect(m_updater, &update::Updater::restartRequested, this, [this] {
        if (collage::closeCollage())
            restart();
        else
            // 新版本已经装好了，用户还想接着拼，等关上拼图窗口再重新启动。
            connect(collage::collageWindow(), &QObject::destroyed, this, &Application::restart);
    });

    QAction *captureAction = m_menu.addAction(captureCommand().name, this, startRegion);
    connect(&m_menu, &QMenu::aboutToShow, captureAction, [captureAction, captureHotkey] {
        const QString shortcut = ui::shortcutText(captureHotkey->shortcut());
#ifdef Q_OS_WIN
        // 菜单按快捷键自己写的文字里，Windows 徽标键是 Meta。制表符后面的文字显示在快捷键的位置。
        captureAction->setText(captureCommand().name + u'\t' + shortcut);
#else
        // macOS 的菜单只会用符号显示快捷键，所以写在名称后面。
        captureAction->setText(shortcut.isEmpty() ? captureCommand().name
                                                  : tr("%1（%2）").arg(captureCommand().name, shortcut));
#endif
    });
    m_menu.addAction(tr("图片拼接…"), qApp, [] { collage::showCollage(); });
    m_menu.addSeparator();
    // 有新版本时才显示。
    QAction *updateAction = m_menu.addAction({}, this, [this] {
        openSettings();
        m_settings->showUpdates();
    });
    connect(&m_menu, &QMenu::aboutToShow, updateAction, [this, updateAction] {
        updateAction->setText(tr("更新到 %1…").arg(m_updater->newVersion()));
        updateAction->setVisible(!m_updater->newVersion().isEmpty());
    });
    m_menu.addAction(tr("设置…"), this, &Application::openSettings);
    // 已经有权限时不显示。
    QAction *elementAccessAction =
        m_menu.addAction(tr("允许识别窗口里的按钮和图片…"), qApp, [] { platform::requestElementAccess(); });
    connect(&m_menu, &QMenu::aboutToShow, elementAccessAction,
            [elementAccessAction] { elementAccessAction->setVisible(!platform::hasElementAccess()); });
    m_menu.addSeparator();
    m_menu.addAction(tr("重启 Stasis"), this, [this] {
        if (collage::closeCollage())
            restart();
    });
    m_menu.addAction(tr("退出 Stasis"), qApp, &QApplication::quit);
    qApp->installEventFilter(this);

    showRecording(RecordingState::Stopped);
    m_trayIcon.setContextMenu(&m_menu);
#ifdef Q_OS_WIN
    // Windows 上只有右键打开菜单。
    connect(&m_trayIcon, &QSystemTrayIcon::activated, this, [startRegion](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            startRegion();
    });
#endif
    m_trayIcon.show();

    QStringList problems;
    for (const Command &command : m_globalShortcuts->registerAll()) {
        problems.append(
            tr("“%1”的快捷键 %2").arg(command.name, ui::shortcutText(Shortcuts::shared()->shortcut(command))));
    }
    // 事件循环开始以后再提示，提示框开着时才能退出和重启。
    if (!problems.isEmpty())
        QMetaObject::invokeMethod(this, [this, problems] { showShortcutProblems(problems); }, Qt::QueuedConnection);
    QMetaObject::invokeMethod(this, &Application::prepareCapture, Qt::QueuedConnection);
}

Application::~Application()
{
    delete m_settings;
}

bool Application::eventFilter(QObject *, QEvent *event)
{
    // 菜单里的“退出”、⌘Q 和注销电脑都会发出这个事件。
    if (event->type() != QEvent::Quit || (collage::closeCollage() && !exitAfterRecording(0)))
        return false;
    event->ignore();
    return true;
}

void Application::restart()
{
    if (!exitAfterRecording(kRestartExitCode))
        QApplication::exit(kRestartExitCode);
}

bool Application::exitAfterRecording(int exitCode)
{
    if (!m_session || !m_session->keepRecording())
        return false;
    connect(m_session, &CaptureSession::finished, qApp, [exitCode] { QApplication::exit(exitCode); });
    return true;
}

void Application::pinCopied()
{
    if (m_capturing || m_prompting)
        return;
    if (!pinCopiedImage())
        showWarning(tr("没有可以固定的图片"), tr("先截图并复制，或者在其他程序里复制一张图片。"));
}

void Application::openSettings()
{
    if (!m_settings)
        m_settings = new settings::SettingsWindow(m_globalShortcuts, m_history, m_updater);
    platform::showInFront(m_settings);
}

void Application::prepareCapture()
{
    // 没有权限时，查询屏幕内容会让系统弹出申请权限的提示。
    if (platform::hasScreenCaptureAccess())
        platform::prepareScreenCapture();
    // 第一次创建截图界面时要加载字体和图标，用一块很小的画面先创建一次。
    QImage image(1, 1, QImage::Format_RGB32);
    image.fill(Qt::black);
    image.setColorSpace(QColorSpace::SRgb);
    CaptureSession({{.geometry = image.rect(), .image = image}}, {}, m_history);
}

void Application::setCapturing(bool capturing)
{
    m_capturing = capturing;
    m_updater->setCapturing(capturing);
    output::setCapturing(capturing);
}

void Application::showRecording(RecordingState state)
{
    switch (state) {
    case RecordingState::Stopped:
        platform::setTrayIcon(&m_trayIcon, QStringLiteral(":/icons/tray.svg"), true);
        break;
    case RecordingState::Recording:
        platform::setTrayIcon(&m_trayIcon, QStringLiteral(":/icons/tray-recording.svg"), false);
        break;
    case RecordingState::Paused:
        platform::setTrayIcon(&m_trayIcon, QStringLiteral(":/icons/tray-paused.svg"), false);
        break;
    }
    m_trayIcon.setToolTip(state == RecordingState::Recording ? tr("Stasis 正在录屏") : QStringLiteral("Stasis"));
}

void Application::startCapture(const std::function<void(CaptureSession *)> &start)
{
    // 拼图窗口等的对话框开着时，其他窗口收不到鼠标和键盘，截图界面会盖住整个屏幕又没法操作。
    if (m_capturing || m_prompting || output::isAskingAboutUnsaved() || QGuiApplication::modalWindow())
        return;
    if (!platform::hasScreenCaptureAccess()) {
        showPermissionHelp();
        return;
    }

    setCapturing(true);
    captureScreens(start);
}

void Application::captureScreens(const std::function<void(CaptureSession *)> &start)
{
    platform::captureScreens(QGuiApplication::screens(), [this, start](platform::ScreenCaptureResult result) {
        if (!result.error.isEmpty()) {
            setCapturing(false);
            showWarning(tr("截图失败"), result.error);
            return;
        }
        m_session = new CaptureSession(result.frames, result.windows, m_history, this);
        connect(m_session, &CaptureSession::finished, this, [this] {
            m_session = nullptr;
            setCapturing(false);
        });
        connect(m_session, &CaptureSession::closed, m_session, &QObject::deleteLater);
        connect(m_session, &CaptureSession::delayEnded, this, [this](const QRect &screen, const QRect &selection) {
            std::exchange(m_session, nullptr)->deleteLater();
            captureScreens([screen, selection](CaptureSession *session) { session->startWith(screen, selection); });
        });
        connect(m_session, &CaptureSession::recordingChanged, this, &Application::showRecording);
        start(m_session);
    });
}

void Application::showPermissionHelp()
{
    if (confirm(tr("截图需要录屏权限"),
                tr("点“打开系统设置”，找到“录屏与系统录音”，打开 Stasis 的开关，再按提示重新打开 Stasis。"),
                tr("打开系统设置")))
        platform::requestScreenCaptureAccess();
}

void Application::showShortcutProblems(const QStringList &problems)
{
#ifdef Q_OS_MACOS
    const QString hint = tr("%1 可能被其他程序占用了，请到设置里换一个。截图也可以从菜单栏里的 Stasis 图标开始。");
#else
    const QString hint = tr("%1 可能被其他程序占用了，请到设置里换一个。截图也可以点任务栏右边的 Stasis 图标。");
#endif
    if (confirm(tr("快捷键没有生效"), hint.arg(problems.join(tr("、"))), tr("打开设置")))
        openSettings();
}

bool Application::confirm(const QString &title, const QString &text, const QString &action)
{
    const QScopedValueRollback prompting(m_prompting, true);
    platform::activateApp();
    const bool confirmed = ui::confirm(title, text, action);
    if (!confirmed)
        platform::restorePreviousApp();
    return confirmed;
}

void Application::showWarning(const QString &title, const QString &text)
{
    const QScopedValueRollback prompting(m_prompting, true);
    platform::activateApp();
    ui::showWarning(title, text);
    platform::restorePreviousApp();
}

} // namespace stasis
