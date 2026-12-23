#pragma once
#include <QVariantMap>
#include <QString>

class AudioMetadata final {
public:
    static QVariantMap read(const QString &path, const QString &trackId);
};
