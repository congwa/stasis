#include "platform/Glass.h"

#include "platform/Windowing.h"

#include <QWidget>

#import <AppKit/AppKit.h>

namespace stasis::platform {

namespace {

// 液态玻璃的外缘光学描边会超出自身边界约 1pt。玻璃贴满窗口时，四条直边上的描边会被窗口裁掉，
// 只剩四个向内弯的圆角露出来，看起来像圆角下面漏了一丝黑边；四周留出一点透明边距让描边四边完整。
constexpr int kLiquidGlassInset = 2;

// 黑色的圆角矩形，中间可以拉长。毛玻璃只显示在黑色的地方。
NSImage *roundedMask(CGFloat radius)
{
    NSImage *mask = [NSImage imageWithSize:NSMakeSize(2 * radius + 1, 2 * radius + 1)
                                   flipped:NO
                            drawingHandler:^BOOL(NSRect area) {
                                [NSColor.blackColor set];
                                [[NSBezierPath bezierPathWithRoundedRect:area xRadius:radius yRadius:radius] fill];
                                return YES;
                            }];
    mask.capInsets = NSEdgeInsetsMake(radius, radius, radius, radius);
    mask.resizingMode = NSImageResizingModeStretch;
    return mask;
}

NSView *createGlass(NSWindow *window, NSRect frame, CGFloat radius)
{
    if (@available(macOS 26, *)) {
        // 窗口的阴影按整个矩形画，圆角外会看到一圈方形的细线。
        window.hasShadow = NO;
        auto *glass =
            [[NSGlassEffectView alloc] initWithFrame:NSInsetRect(frame, kLiquidGlassInset, kLiquidGlassInset)];
        glass.cornerRadius = radius;
        return glass;
    }
    window.hasShadow = YES;
    auto *glass = [[NSVisualEffectView alloc] initWithFrame:frame];
    glass.material = NSVisualEffectMaterialPopover;
    glass.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    // 本程序不在前台时也不变灰。
    glass.state = NSVisualEffectStateActive;
    glass.maskImage = roundedMask(radius);
    return glass;
}

} // namespace

bool prepareGlassWindow(QWidget *window, int cornerRadius)
{
    if (@available(macOS 26, *)) {
        window->setContentsMargins(kLiquidGlassInset, kLiquidGlassInset, kLiquidGlassInset, kLiquidGlassInset);
        window->setGeometry(
            window->geometry().adjusted(-kLiquidGlassInset, -kLiquidGlassInset, kLiquidGlassInset, kLiquidGlassInset));
    }
    preparePinnedWindow(window);
    NSView *view = (__bridge NSView *)reinterpret_cast<void *>(window->winId());
    // 没有明确设置过时，系统按每个像素透不透明决定点击归谁，点在玻璃空着的地方会落到下面的程序上。
    view.window.ignoresMouseEvents = NO;
    NSView *glass = createGlass(view.window, view.frame, cornerRadius);
    glass.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    // view 是 Qt 画内容的地方，背景透明。
    [view.superview addSubview:glass positioned:NSWindowBelow relativeTo:view];
    return true;
}

} // namespace stasis::platform
