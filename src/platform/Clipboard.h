#pragma once

namespace stasis::platform {

// 把复制的内容交给系统，程序退出以后仍然可以粘贴。在本进程即将结束时调用。只有 Windows 版有。
void handOverClipboard();

} // namespace stasis::platform
