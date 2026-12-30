#pragma once

class QWidget;

namespace stasis::platform {

// 让 window 像贴图一样显示，见 preparePinnedWindow()，窗口底下再垫一层系统的玻璃。返回系统支不支持玻璃，
// 不支持时窗口自己画底色和圆角。cornerRadius 是玻璃的圆角，Windows 上由系统决定。
// window 是透明背景的无边框窗口，还没有显示过。调用以后马上显示它，之后不能再改窗口标志。
bool prepareGlassWindow(QWidget *window, int cornerRadius);

} // namespace stasis::platform
