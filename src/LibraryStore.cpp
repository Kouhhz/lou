#include "LibraryStore.h"
#include <QDir>
#include <QStandardPaths>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QDebug>

namespace {
bool run(QSqlQuery &q) {
    if (q.exec()) return true;
    qWarning() << "Lou database:" << q.lastError().text();
    return false;
}
}
LibraryStore::LibraryStore(const QString &databasePath)
{
    QString path = databasePath;
    if (path.isEmpty()) {
        const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        path = QDir(dir).filePath("library.sqlite");
    }
    m_connection = QUuid::createUuid().toString();
    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connection);
    m_db.setDatabaseName(path);
    if (!m_db.open()) { qWarning() << m_db.lastError().text(); return; }
    execute("PRAGMA foreign_keys = ON");
    if (!m_db.transaction()) return;
    const QStringList schema{
        "CREATE TABLE IF NOT EXISTS app_meta (key TEXT PRIMARY KEY, value TEXT NOT NULL)",
        "CREATE TABLE IF NOT EXISTS tracks (id TEXT PRIMARY KEY, path TEXT UNIQUE, title TEXT NOT NULL, artist TEXT, album TEXT, cover TEXT, length INTEGER NOT NULL DEFAULT 0, favorite INTEGER NOT NULL DEFAULT 0, demo INTEGER NOT NULL DEFAULT 0, fingerprint TEXT, added_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)",
        "CREATE TABLE IF NOT EXISTS playlists (id TEXT PRIMARY KEY, title TEXT NOT NULL, cover TEXT, favorite INTEGER NOT NULL DEFAULT 0)",
        "CREATE TABLE IF NOT EXISTS playlist_tracks (playlist_id TEXT NOT NULL REFERENCES playlists(id) ON DELETE CASCADE, track_id TEXT NOT NULL REFERENCES tracks(id) ON DELETE CASCADE, position INTEGER NOT NULL, PRIMARY KEY(playlist_id, track_id))",
        "CREATE TABLE IF NOT EXISTS history (id INTEGER PRIMARY KEY AUTOINCREMENT, track_id TEXT NOT NULL REFERENCES tracks(id) ON DELETE CASCADE, played_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)",
        "CREATE INDEX IF NOT EXISTS history_track_idx ON history(track_id)",
        "CREATE INDEX IF NOT EXISTS playlist_order_idx ON playlist_tracks(playlist_id, position)"
    };
    for (const auto &sql : schema) if (!execute(sql)) { m_db.rollback(); return; }
    bool hasFingerprint = false;
    {
        QSqlQuery columns(m_db);
        if (columns.exec("PRAGMA table_info(tracks)"))
            while (columns.next()) if (columns.value(1).toString() == "fingerprint") hasFingerprint = true;
    }
    if (!hasFingerprint && !execute("ALTER TABLE tracks ADD COLUMN fingerprint TEXT")) { m_db.rollback(); return; }
    if (!execute("CREATE INDEX IF NOT EXISTS tracks_fingerprint_idx ON tracks(fingerprint)")) { m_db.rollback(); return; }
    if (!execute("PRAGMA user_version = 2")) { m_db.rollback(); return; }
    m_ready = m_db.commit();
}
LibraryStore::~LibraryStore()
{
    m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connection);
}
bool LibraryStore::ready() const { return m_ready; }
bool LibraryStore::execute(const QString &sql) const {
    QSqlQuery q(m_db);
    if (q.exec(sql)) return true;
    qWarning() << "Lou database:" << q.lastError().text();
    return false;
}
bool LibraryStore::initialized() const {
    QSqlQuery q(m_db);
    return q.exec("SELECT 1 FROM app_meta WHERE key='seeded'") && q.next();
}
void LibraryStore::markInitialized() { execute("INSERT OR IGNORE INTO app_meta VALUES ('seeded','1')"); }
QVariantList LibraryStore::tracks() const {
    QVariantList result;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id,path,title,artist,album,cover,length,favorite,demo,added_at,fingerprint FROM tracks ORDER BY added_at, rowid")) return result;
    while (q.next()) result.append(QVariantMap{
        {"id",q.value(0)}, {"url",q.value(1)}, {"title",q.value(2)}, {"artist",q.value(3)},
        {"album",q.value(4)}, {"cover",q.value(5)}, {"length",q.value(6)},
        {"favorite",q.value(7).toBool()}, {"demo",q.value(8).toBool()}, {"addedAt",q.value(9)}, {"fingerprint",q.value(10)}});
    return result;
}
bool LibraryStore::saveTrack(const QVariantMap &t) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO tracks(id,path,title,artist,album,cover,length,favorite,demo,fingerprint) VALUES(?,?,?,?,?,?,?,?,?,?) "
              "ON CONFLICT(id) DO UPDATE SET path=excluded.path,title=excluded.title,artist=excluded.artist,album=excluded.album,cover=excluded.cover,length=excluded.length,favorite=excluded.favorite,demo=excluded.demo,fingerprint=excluded.fingerprint");
    q.addBindValue(t.value("id")); q.addBindValue(t.value("url"));
    for (const auto &key : {"title","artist","album","cover","length","favorite","demo","fingerprint"}) q.addBindValue(t.value(key));
    return run(q);
}
QVariantList LibraryStore::playlists() const {
    QVariantList result;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id,title,cover,favorite FROM playlists ORDER BY rowid")) return result;
    while (q.next()) result.append(QVariantMap{{"id",q.value(0)},{"title",q.value(1)},{"cover",q.value(2)},{"favorite",q.value(3).toBool()}});
    return result;
}
QHash<QString, QStringList> LibraryStore::memberships() const {
    QHash<QString, QStringList> result;
    QSqlQuery q(m_db);
    if (q.exec("SELECT playlist_id,track_id FROM playlist_tracks ORDER BY playlist_id,position"))
        while (q.next()) result[q.value(0).toString()].append(q.value(1).toString());
    return result;
}
bool LibraryStore::savePlaylist(const QVariantMap &p) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO playlists(id,title,cover,favorite) VALUES(?,?,?,?) ON CONFLICT(id) DO UPDATE SET title=excluded.title,cover=excluded.cover,favorite=excluded.favorite");
    for (const auto &key : {"id","title","cover","favorite"}) q.addBindValue(p.value(key));
    return run(q);
}
bool LibraryStore::deletePlaylist(const QString &id) {
    QSqlQuery q(m_db); q.prepare("DELETE FROM playlists WHERE id=?"); q.addBindValue(id); return run(q);
}
bool LibraryStore::deleteTrack(const QString &id) {
    QSqlQuery q(m_db); q.prepare("DELETE FROM tracks WHERE id=?"); q.addBindValue(id);
    return run(q);
}
bool LibraryStore::setMembers(const QString &id, const QStringList &tracks) {
    if (!m_db.transaction()) return false;
    QSqlQuery del(m_db);
    del.prepare("DELETE FROM playlist_tracks WHERE playlist_id=?"); del.addBindValue(id);
    if (!run(del)) { m_db.rollback(); return false; }
    int position = 0;
    for (const auto &track : tracks) {
        QSqlQuery q(m_db);
        q.prepare("INSERT INTO playlist_tracks VALUES(?,?,?)");
        q.addBindValue(id); q.addBindValue(track); q.addBindValue(position++);
        if (!run(q)) { m_db.rollback(); return false; }
    }
    return m_db.commit();
}
void LibraryStore::recordPlay(const QString &id) {
    QSqlQuery q(m_db); q.prepare("INSERT INTO history(track_id) VALUES(?)"); q.addBindValue(id); run(q);
}
QStringList LibraryStore::recentIds() const {
    QStringList result; QSqlQuery q(m_db);
    if (q.exec("SELECT track_id FROM history GROUP BY track_id ORDER BY MAX(id) DESC"))
        while (q.next()) result.append(q.value(0).toString());
    return result;
}
QHash<QString, int> LibraryStore::playCounts() const {
    QHash<QString,int> result; QSqlQuery q(m_db);
    if (q.exec("SELECT track_id,COUNT(*) FROM history GROUP BY track_id"))
        while (q.next()) result.insert(q.value(0).toString(),q.value(1).toInt());
    return result;
}
