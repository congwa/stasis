#include "output/RecordingOutput.h"

#include "output/SaveDialog.h"
#include "platform/FileManager.h"
#include "platform/Translation.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

namespace stasis::output {

namespace {

constexpr auto kDirectoryKey = "recording/directory";
constexpr auto kLastKey = "recording/last";
constexpr auto kShowsInFolderKey = "recording/showsInFolder";
// 系统只能打开这种格式的录屏。
constexpr QLatin1StringView kTrimmableSuffix("mp4");

using platform::tr;

} // namespace

QString newRecordingPath(const QString &suffix)
{
    const QDir directory(QDir::temp().filePath(QStringLiteral("Stasis")));
    directory.mkpath(QStringLiteral("."));
    const QString name =
        tr("save.recording.name").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH.mm.ss")));
    return directory.filePath(QStringLiteral("%1.%2").arg(name, suffix));
}

void copyFile(const QString &path)
{
    auto *data = new QMimeData;
    data->setUrls({QUrl::fromLocalFile(path)});
    QGuiApplication::clipboard()->setMimeData(data);
}

QString recordingDirectory()
{
    return QSettings()
        .value(kDirectoryKey, QStandardPaths::writableLocation(QStandardPaths::MoviesLocation))
        .toString();
}

void setRecordingDirectory(const QString &directory)
{
    QSettings().setValue(kDirectoryKey, directory);
}

bool opensRecordingFolder()
{
    return QSettings().value(kShowsInFolderKey, true).toBool();
}

void setOpensRecordingFolder(bool on)
{
    QSettings().setValue(kShowsInFolderKey, on);
}

void revealRecording(const QString &path)
{
    if (opensRecordingFolder())
        platform::showInFolder(path);
}

QString saveRecording(const QString &path)
{
    const QFileInfo recording(path);
    QString target = QDir(recordingDirectory()).filePath(recording.fileName());
    while (!QFile::rename(path, target)) {
        showSaveError(tr("save.recording.failed"), target);
        target = askSavePath(tr("save.recording"), recording.fileName(),
                             QStringLiteral("%1 (*.%2)").arg(recording.suffix().toUpper(), recording.suffix()));
        if (target.isEmpty())
            break;
        // 对话框里已经问过用户要不要替换。
        QFile::remove(target);
    }
    if (recording.suffix() == kTrimmableSuffix && !target.isEmpty())
        QSettings().setValue(kLastKey, target);
    return target;
}

QString lastRecording()
{
    const QString path = QSettings().value(kLastKey).toString();
    return QFile::exists(path) ? path : QString();
}

QString replaceRecording(const QString &path, const QString &trimmed)
{
    const QFileInfo original(path);
    const QString name = tr("save.recording.trimmed").arg(original.completeBaseName());
    QString target;
    for (int number = 1; target.isEmpty() || QFile::exists(target); ++number) {
        const QString suffix = number == 1 ? QString() : QStringLiteral(" %1").arg(number);
        target = original.dir().filePath(name + suffix + u'.' + original.suffix());
    }
    // 先放到同一个文件夹里，写不进去时原来的还在。之后只是改名，不会再因为磁盘满了而失败。
    if (!QFile::rename(trimmed, target)) {
        QFile::remove(trimmed);
        return {};
    }
    if (platform::moveToTrash(path) && QFile::rename(target, path))
        target = path;
    QSettings().setValue(kLastKey, target);
    return target;
}

} // namespace stasis::output
