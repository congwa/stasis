#include "platform/FileManager.h"

#include <QFile>
#include <QString>

#import <AppKit/AppKit.h>

namespace stasis::platform {

void showInFolder(const QString &path)
{
    [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ [NSURL fileURLWithPath:path.toNSString()] ]];
}

bool moveToTrash(const QString &path)
{
    return QFile::moveToTrash(path);
}

} // namespace stasis::platform
