#include "platform/FileManager.h"

#include <QDir>
#include <QFile>

#include <windows.h>

#include <shlobj.h>

namespace stasis::platform {

void showInFolder(const QString &path)
{
    const QString native = QDir::toNativeSeparators(path);
    if (PIDLIST_ABSOLUTE item = ILCreateFromPathW(reinterpret_cast<const wchar_t *>(native.utf16()))) {
        // 已经开着这个文件夹时，切换到那个窗口。
        SHOpenFolderAndSelectItems(item, 0, nullptr, 0);
        ILFree(item);
    }
}

bool moveToTrash(const QString &path)
{
    return QFile::moveToTrash(path);
}

} // namespace stasis::platform
