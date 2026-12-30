#include "platform/TrayIcon.h"

#include <QIcon>
#include <QResource>
#include <QSystemTrayIcon>

#import <AppKit/AppKit.h>

namespace stasis::platform {

namespace {

NSStatusBarButton *findButton(NSView *view)
{
    if ([view isKindOfClass:NSStatusBarButton.class])
        return static_cast<NSStatusBarButton *>(view);
    for (NSView *child in view.subviews) {
        if (NSStatusBarButton *button = findButton(child))
            return button;
    }
    return nil;
}

// 每次画的时候才把 SVG 转成像素，屏幕的缩放倍率变了也清晰。
NSImage *menuBarImage(const QString &path, bool isMask)
{
    const QByteArray source = QResource(path).uncompressedData();
    NSImage *image =
        [NSImage imageWithSize:NSMakeSize(18, 18)
                       flipped:NO
                drawingHandler:^BOOL(NSRect rect) {
                    QByteArray svg = source;
                    if (!isMask) {
                        // 菜单栏的深浅变化时系统会重新画，每次画的时候再选颜色。
                        const bool isDark = [[NSAppearance.currentDrawingAppearance
                            bestMatchFromAppearancesWithNames:@[ NSAppearanceNameAqua, NSAppearanceNameDarkAqua ]]
                            isEqualToString:NSAppearanceNameDarkAqua];
                        // 不透明度和系统给单色图标着色时用的一样，开始和停止录屏时外圈的深浅不变。
                        svg.replace("\"black\"", isDark ? "\"white\" opacity=\"0.9\"" : "\"black\" opacity=\"0.85\"");
                    }
                    [[[NSImage alloc] initWithData:svg.toNSData()] drawInRect:rect];
                    return YES;
                }];
    // 只有黑色的图由系统着色，菜单打开时也由系统换颜色。
    [image setTemplate:isMask];
    return image;
}

} // namespace

void setTrayIcon(QSystemTrayIcon *tray, const QString &path, bool isMask)
{
    // QSystemTrayIcon 只在设置图标时按当时的屏幕画一张位图，屏幕从 1 倍换到 2 倍以后会一直是糊的，
    // 也不能只让图里的一部分跟着菜单栏变色，所以直接换掉它的按钮上的图片。
    const auto show = [path, isMask] {
        for (NSWindow *window in NSApp.windows)
            findButton(window.contentView).image = menuBarImage(path, isMask);
    };
    if (tray->isVisible()) {
        show();
        return;
    }
    // 显示出来以后才有按钮，在那之前先用 QSystemTrayIcon 自己的图标。
    QIcon icon(path);
    icon.setIsMask(isMask);
    tray->setIcon(icon);
    QMetaObject::invokeMethod(tray, show, Qt::QueuedConnection);
}

} // namespace stasis::platform
