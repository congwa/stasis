#pragma once

class QString;

namespace stasis::platform {

// 在访达或资源管理器里打开 path 所在的文件夹，选中它，并切换到那个窗口。
void showInFolder(const QString &path);

} // namespace stasis::platform
