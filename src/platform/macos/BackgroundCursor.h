#pragma once

#include <functional>

namespace stasis::platform {

// 在 change 里换鼠标指针或让它显示出来，本程序在后台时也有效。
void changeCursorInBackground(const std::function<void()> &change);

} // namespace stasis::platform
