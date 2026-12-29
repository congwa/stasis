#include "output/RecordingOutput.h"

#include "output/SaveDialog.h"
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
    return target;
}

} // namespace stasis::output
