#include "platform/FileManager.h"

#include <QString>

#import <AppKit/AppKit.h>

namespace stasis::platform {

void showInFolder(const QString &path)
{
    [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ [NSURL fileURLWithPath:path.toNSString()] ]];
}

} // namespace stasis::platform
