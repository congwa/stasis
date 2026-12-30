#include "capture/FloatingWindow.h"

#include "platform/Windowing.h"

#include <QGuiApplication>
#include <QWidget>

namespace stasis {

void makeFloating(QWidget *window, Qt::WindowFlags flags)
{
    window->setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::NoDropShadowWindowHint
                           | flags);
    window->setAttribute(Qt::WA_TranslucentBackground);
}

std::unique_ptr<QWidget> createPanelWindow(const QString &name, Qt::WindowFlags flags)
{
    auto window = std::make_unique<QWidget>();
    makeFloating(window.get(), flags);
    window->setObjectName(name);
    return window;
}

void showFloating(QWidget *window)
{
    platform::prepareOverlayWindow(window);
    window->show();
}

QScreen *screenAt(const QPoint &pos)
{
    QScreen *screen = QGuiApplication::screenAt(pos);
    return screen ? screen : QGuiApplication::primaryScreen();
}

} // namespace stasis
