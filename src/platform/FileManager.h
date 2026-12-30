#pragma once

class QString;

namespace stasis::platform {

// 在访达或资源管理器里打开 path 所在的文件夹，选中它，并切换到那个窗口。
void showInFolder(const QString &path);

// 移到废纸篓，Windows 上是回收站。没有移成时返回 false，文件还在原来的位置，比如网络磁盘没有废纸篓。
bool moveToTrash(const QString &path);

} // namespace stasis::platform
