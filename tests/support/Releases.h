#pragma once

#include "support/Fakes.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

inline const QByteArray kPackage = "新版本的安装包";

// 安装包的文件名在版本号后面的部分，这个系统的和另一个系统的。
#ifdef Q_OS_WIN
inline const QString kPackageEnding = "-Setup.exe";
inline const QString kForeignPackageEnding = ".dmg";
#else
inline const QString kPackageEnding = ".dmg";
inline const QString kForeignPackageEnding = "-Setup.exe";
#endif

// GitHub 对“最新的 Release”的回答，只留下用到的内容。
inline platform::HttpResponse latestRelease(const QString &tag, const QString &notes = {},
                                            const QString &packageState = "uploaded",
                                            const QStringList &endings = {kForeignPackageEnding, kPackageEnding})
{
    const QString version = tag.mid(1);
    const QByteArray hash = QCryptographicHash::hash(kPackage, QCryptographicHash::Sha256).toHex();
    const auto asset = [&](const QString &name) {
        return QJsonObject{
            {"name", name},
            {"state", packageState},
            {"size", 200},
            {"digest", "sha256:" + QString::fromLatin1(hash)},
            {"browser_download_url", "https://github.com/lainbo/stasis/releases/download/" + tag + "/" + name},
        };
    };
    QJsonArray assets{asset("Source.zip")};
    for (const QString &ending : endings)
        assets.append(asset("Stasis-" + version + ending));
    const QJsonObject release{{"tag_name", tag}, {"body", notes}, {"assets", assets}};
    return {.status = 200, .body = QJsonDocument(release).toJson()};
}
