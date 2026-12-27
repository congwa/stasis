#include "capture/CopiedScreenshot.h"

#include "capture/PinnedImage.h"
#include "output/ImageOutput.h"
#include "platform/ScreenCapture.h"

#include <QColorSpace>
#include <QCursor>
#include <QGuiApplication>
#include <QImage>
#include <QPointer>
#include <QRect>
#include <QScreen>

namespace stasis {

namespace {

struct Copied {
    QImage image;
    QRect place;
    // 正显示着它的贴图，没有时为空。
    QPointer<PinnedImage> pin;
};

// 上次复制的截图。
Copied screenshot;
// 上次固定的其他程序的图片，用来判断剪贴板里的是不是同一张。没有原来的位置，place 为空。
Copied outside;

QScreen *screenAt(const QPoint &pos)
{
    QScreen *screen = QGuiApplication::screenAt(pos);
    return screen ? screen : QGuiApplication::primaryScreen();
}

PinnedImage *createPin(const Copied &copied)
{
    if (!copied.place.isNull()) {
        // 原来的屏幕可能已经断开。
        const QRect screen = screenAt(copied.place.center())->geometry();
        return new PinnedImage(copied.image, copied.place.topLeft(), screen);
    }
    const QPoint mouse = QCursor::pos();
    QScreen *screen = screenAt(mouse);
    // 标注和显示都按截图那样的图片处理，一个像素对应一个物理像素。
    QImage image = output::toScreenshotPixels(copied.image, platform::screenColorSpace(screen));
    image.setDevicePixelRatio(screen->devicePixelRatio());
    // 比屏幕大时，贴图会缩小到放得下。
    const QSizeF size = image.deviceIndependentSize();
    const QSizeF shown = size.scaled(size.boundedTo(screen->size()), Qt::KeepAspectRatio);
    const QPointF topLeft = mouse - QPointF(shown.width(), shown.height()) / 2;
    return new PinnedImage(image, topLeft.toPoint(), screen->geometry());
}

} // namespace

void copyScreenshot(const QImage &image, const QRect &place, PinnedImage *pin)
{
    output::copyImage(image);
    screenshot = {image, place, pin};
}

bool pinCopiedImage()
{
    // 剪贴板里可能就是上次复制的截图。
    const QImage image = output::copiedImage();
    const bool isOutside = !image.isNull() && image != screenshot.image;
    if (isOutside && image != outside.image)
        outside = {image, {}, nullptr};
    Copied &copied = isOutside ? outside : screenshot;
    if (copied.image.isNull())
        return false;
    if (copied.pin) {
        copied.pin->raise();
        return true;
    }
    copied.pin = createPin(copied);
    copied.pin->showPinned();
    return true;
}

} // namespace stasis
