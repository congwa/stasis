#include "platform/Glass.h"

#include "platform/Windowing.h"

#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#include <QOperatingSystemVersion>
#include <QWidget>

#include <dwmapi.h>
#include <windows.h>

namespace stasis::platform {

namespace {

// 去掉系统给 window 画的边框，让它的毛玻璃一直是在前台时的样子。
class GlassFrame : public QObject, public QAbstractNativeEventFilter {
public:
    explicit GlassFrame(QWidget *window)
        : QObject(window)
        , m_window(reinterpret_cast<HWND>(window->winId()))
    {
        qApp->installNativeEventFilter(this);
    }

    bool nativeEventFilter(const QByteArray &, void *message, qintptr *result) override
    {
        const auto *msg = static_cast<const MSG *>(message);
        if (msg->hwnd != m_window)
            return false;
        // 内容占满整个窗口，不给边框留地方。
        if (msg->message == WM_NCCALCSIZE && msg->wParam) {
            *result = 0;
            return true;
        }
        // 这个窗口从不到前台，系统会把不在前台的窗口的毛玻璃画成纯灰色。
        if (msg->message == WM_NCACTIVATE) {
            *result = DefWindowProcW(m_window, WM_NCACTIVATE, TRUE, -1);
            return true;
        }
        return false;
    }

    void activate() const { SendMessageW(m_window, WM_NCACTIVATE, TRUE, -1); }

private:
    const HWND m_window;
};

} // namespace

bool prepareGlassWindow(QWidget *window, int)
{
    if (QOperatingSystemVersion::current() < QOperatingSystemVersion::Windows11_22H2) {
        preparePinnedWindow(window);
        return false;
    }
    // 背景透明又带有 FramelessWindowHint 时，Qt 建的是分层窗口，毛玻璃在里面只是一片灰色。
    // 没有 CustomizeWindowHint 时，系统会在右上角画一个关闭按钮。
    window->setWindowFlags((window->windowFlags() & ~(Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint))
                           | Qt::CustomizeWindowHint);
    preparePinnedWindow(window);
    auto *frame = new GlassFrame(window);
    const auto handle = reinterpret_cast<HWND>(window->winId());
    SetWindowPos(handle, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    const MARGINS wholeWindow{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(handle, &wholeWindow);
    const DWM_WINDOW_CORNER_PREFERENCE corner = DWMWCP_ROUND;
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
    const DWM_SYSTEMBACKDROP_TYPE backdrop = DWMSBT_TRANSIENTWINDOW;
    DwmSetWindowAttribute(handle, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
    // 窗口显示以后再通知一次，毛玻璃才会出现。
    QMetaObject::invokeMethod(frame, &GlassFrame::activate, Qt::QueuedConnection);
    return true;
}

} // namespace stasis::platform
