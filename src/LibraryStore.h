#pragma once
#include <QSqlDatabase>
#include <QVariantList>
#include <QHash>
#include <QStringList>

class LibraryStore final {
public:
    explicit LibraryStore(const QString &databasePath = {});
    ~LibraryStore();
    bool ready() const;
    bool initialized() const;
    void markInitialized();
    QVariantList tracks() const;
    bool saveTrack(const QVariantMap &track);
    bool deleteTrack(const QString &id);
    QVariantList playlists() const;
    QHash<QString, QStringList> memberships() const;
    bool savePlaylist(const QVariantMap &playlist);
    bool deletePlaylist(const QString &id);
    bool setMembers(const QString &id, const QStringList &tracks);
    void recordPlay(const QString &id);
    QStringList recentIds() const;
    QHash<QString, int> playCounts() const;
private:
    bool execute(const QString &sql) const;
    bool m_ready = false;
    QString m_connection;
    QSqlDatabase m_db;
};
