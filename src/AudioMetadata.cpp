#include "AudioMetadata.h"
#include <QUrl>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QImage>
#include <QStandardPaths>
#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/audioproperties.h>
#include <taglib/tvariant.h>

QVariantMap AudioMetadata::read(const QString &path, const QString &trackId)
{
    QVariantMap result{{"title", QFileInfo(path).completeBaseName()},
                       {"artist", "Artista desconocido"}, {"album", "Álbum desconocido"},
                       {"length", 0}, {"cover", "qrc:/ui/assets/obsidian.png"}};
#ifdef Q_OS_WIN
    const auto native = path.toStdWString();
    TagLib::FileRef file(native.c_str());
#else
    const auto native = QFile::encodeName(path);
    TagLib::FileRef file(native.constData());
#endif
    if (file.isNull()) return result;
    if (const auto tag = file.tag()) {
        const auto assign = [&result](const char *key, const TagLib::String &value) {
            if (!value.isEmpty()) result[key] = QString::fromUtf8(value.to8Bit(true).c_str());
        };
        assign("title", tag->title()); assign("artist", tag->artist()); assign("album", tag->album());
    }
    if (const auto audio = file.audioProperties()) result["length"] = audio->lengthInMilliseconds();
    const auto pictures = file.complexProperties("PICTURE");
    if (!pictures.isEmpty()) {
        const auto bytes = pictures.front()["data"].value<TagLib::ByteVector>();
        if (!bytes.isEmpty() && bytes.size() <= 20 * 1024 * 1024) {
            QImage image = QImage::fromData(reinterpret_cast<const uchar *>(bytes.data()), int(bytes.size()));
            if (!image.isNull()) {
                const auto dir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("covers");
                if (QDir().mkpath(dir)) {
                    const auto dest = QDir(dir).filePath(trackId + ".png");
                    if (image.scaled(640, 640, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(dest, "PNG"))
                        result["cover"] = QUrl::fromLocalFile(dest).toString();
                }
            }
        }
    }
    return result;
}
