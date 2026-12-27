#include "platform/Clipboard.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QVariant>
#include <QWindowsMimeConverter>

#include <qt_windows.h>

#include <ole2.h>

namespace stasis::platform {

namespace {

// Qt 除了位图，还把图片登记成它能写的每一种格式，名字是 image/ 开头的，有十几种。退出时每种都要编码一遍，
// 整个 5K 屏幕的截图要 15 秒。其他程序粘贴时用的是位图，有透明的地方时用名字是 PNG 的那一种，所以这些都不写。
class SkippedFormats : public QWindowsMimeConverter {
public:
    bool canConvertFromMime(const FORMATETC &format, const QMimeData *) const override
    {
        wchar_t name[64];
        const int length = GetClipboardFormatNameW(format.cfFormat, name, int(std::size(name)));
        return QStringView(name, length).startsWith(u"image/");
    }
    bool convertFromMime(const FORMATETC &, const QMimeData *, STGMEDIUM *) const override { return false; }
    QList<FORMATETC> formatsForMime(const QString &, const QMimeData *) const override { return {}; }
    bool canConvertToMime(const QString &, IDataObject *) const override { return false; }
    QVariant convertToMime(const QString &, IDataObject *, QMetaType) const override { return {}; }
    QString mimeForFormat(const FORMATETC &) const override { return {}; }
};

} // namespace

void handOverClipboard()
{
    if (!QGuiApplication::clipboard()->ownsClipboard())
        return;
    const SkippedFormats skipped;
    OleFlushClipboard();
}

} // namespace stasis::platform
