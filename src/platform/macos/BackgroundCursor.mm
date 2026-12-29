#include "platform/macos/BackgroundCursor.h"

#import <CoreGraphics/CoreGraphics.h>

// CoreGraphics 里没有公开的函数，很多程序用它在后台显示自己的指针。
extern "C" int CGSMainConnectionID();
extern "C" CGError CGSSetConnectionProperty(int connection, int target, CFStringRef key, CFTypeRef value);

namespace stasis::platform {

void changeCursorInBackground(const std::function<void()> &change)
{
    const auto allow = [](CFBooleanRef allowed) {
        CGSSetConnectionProperty(CGSMainConnectionID(), CGSMainConnectionID(), CFSTR("SetsCursorInBackground"),
                                 allowed);
    };
    allow(kCFBooleanTrue);
    change();
    // 鼠标移出窗口时，AppKit 会在本程序里设一次箭头。一直允许的话，它可能盖掉下面程序刚设好的指针。
    allow(kCFBooleanFalse);
}

} // namespace stasis::platform
