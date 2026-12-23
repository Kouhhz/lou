#include "PlayerController.h"
#include "LibraryStore.h"
#include "AudioMetadata.h"
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QCryptographicHash>
#include <QDate>
#include <QDirIterator>
#include <QFileInfo>
#include <QFile>
#include <QDirIterator>
#include <QMediaMetaData>
#include <QRandomGenerator>
#include <QSettings>
#include <QUuid>
#include <algorithm>

namespace {
QString cover(const QString &name) { return "qrc:/ui/assets/" + name + ".png"; }
QVariantMap demo(const QString &id, const QString &title, const QString &artist,
                 const QString &art, int seconds, const QString &groups)
{
    return {{"id", id}, {"title", title}, {"artist", artist}, {"album", "Colección Lou"},
            {"cover", cover(art)}, {"length", seconds * 1000}, {"demo", true},
            {"groups", groups.split(',')}};
}
QVariantMap makePlaylist(const QString &id, const QString &title, const QString &art)
{
    return {{"id", id}, {"title", title}, {"cover", cover(art)}};
}
}

PlayerController::PlayerController(QObject *parent, const QString &databasePath) : QObject(parent), m_store(std::make_unique<LibraryStore>(databasePath))
{
    m_tracks = {
        demo("after", "After Dark", "Lou", "after-dark", 232, "chill,mejores"),
        demo("moon", "Crimson Moon", "Lou", "eclipse", 204, "favoritas,chill"),
        demo("night", "Night Drive", "Lunar Static", "obsidian", 186, "gaming,rap"),
        demo("fall", "Falling Stars", "Lou", "star", 218, "favoritas,mejores"),
        demo("silver", "Silver Haze", "Noir Echo", "silver", 201, "chill"),
        demo("pulse", "Red Pulse", "Lou", "lines", 194, "rap,gaming"),
        demo("cross", "Crossfade", "Velvet Signal", "cross", 225, "gaming,mejores"),
        demo("crown", "Crown City", "Lou", "rap", 176, "rap,favoritas"),
        demo("cloud", "Crimson Clouds", "Noir Echo", "chill", 212, "chill,favoritas")
    };
    QSettings settings;
    m_audio.setVolume(settings.value("volume", 0.7).toDouble());
    if (m_store->ready() && !m_store->initialized()) {
        for (auto &item : m_tracks) {
            auto map = item.toMap();
            map["favorite"] = QStringList{"moon", "fall"}.contains(map["id"].toString());
            m_store->saveTrack(map);
        }
        const QVariantList seeds{
            makePlaylist("favoritas", "Favoritas", "favoritas"), makePlaylist("rap", "Rap / Trap", "rap"),
            makePlaylist("chill", "Chill Vibes", "chill"), makePlaylist("gaming", "Gaming Music", "gaming"),
            makePlaylist("mejores", "Mejores Temas", "mejores")};
        for (auto item : seeds) {
            auto playlist = item.toMap();
            playlist["favorite"] = false;
            m_store->savePlaylist(playlist);
            QStringList ids;
            for (const auto &track : m_tracks)
                if (track.toMap().value("groups").toStringList().contains(playlist["id"].toString()))
                    ids.append(track.toMap().value("id").toString());
            m_store->setMembers(playlist["id"].toString(), ids);
        }
        m_store->markInitialized();
        // Migración de los archivos guardados por la versión inicial.
        QList<QUrl> saved;
        for (const auto &path : settings.value("files").toStringList())
            if (QFileInfo::exists(path)) saved.append(QUrl::fromLocalFile(path));
        if (!saved.isEmpty()) {
            importFiles(saved);
            const auto favorites = settings.value("favorites").toStringList();
            for (auto &item : m_tracks) {
                auto map = item.toMap();
                if (favorites.contains(map["id"].toString())) {
                    map["favorite"] = true; item = map; m_store->saveTrack(map);
                }
            }
        }
    }
    if (m_store->ready()) {
        m_tracks = m_store->tracks();
        m_history = m_store->recentIds();
        m_plays = m_store->playCounts();
    }
    reloadPlaylists();
    for (auto &item : m_tracks) {
        auto map = item.toMap();
        QStringList groups;
        for (auto it = m_members.cbegin(); it != m_members.cend(); ++it)
            if (it.value().contains(map["id"].toString())) groups.append(it.key());
        map["groups"] = groups; item = map;
    }
    if (m_tracks.isEmpty()) return;
    m_current = m_tracks.first().toMap();
    m_context = m_tracks;
    m_media.setAudioOutput(&m_audio);
    connect(&m_media, &QMediaPlayer::playbackStateChanged, this, &PlayerController::playbackChanged);
    connect(&m_media, &QMediaPlayer::positionChanged, this, [this](qint64 position) {
        emit positionChanged();
        if (m_lastSaved < 0 || qAbs(position - m_lastSaved) >= 5000) saveResume();
    });
    connect(&m_devices, &QMediaDevices::audioOutputsChanged, this, &PlayerController::audioDevicesChanged);
    const auto deviceId = settings.value("outputDevice").toByteArray();
    for (const auto &device : QMediaDevices::audioOutputs())
        if (device.id() == deviceId) m_audio.setDevice(device);
    connect(&m_media, &QMediaPlayer::durationChanged, this, &PlayerController::positionChanged);
    connect(&m_media, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::LoadedMedia && m_resumePosition >= 0) {
            m_media.setPosition(m_resumePosition);
            m_resumePosition = -1;
        }
        if (status == QMediaPlayer::EndOfMedia) {
            if (m_repeat == 1) { m_media.setPosition(0); m_media.play(); }
            else advance(1, true);
        }
    });
    connect(&m_media, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error error, const QString &message) {
        if (error != QMediaPlayer::NoError) emit notice("No se pudo reproducir el archivo: " + message);
    });
    connect(&m_media, &QMediaPlayer::metaDataChanged, this, [this] {
        if (m_current.isEmpty() || m_current.value("demo").toBool()) return;
        const auto metadata = m_media.metaData();
        auto updated = m_current;
        for (const auto &pair : {qMakePair(QMediaMetaData::Title, QString("title")),
                                 qMakePair(QMediaMetaData::ContributingArtist, QString("artist")),
                                 qMakePair(QMediaMetaData::AlbumTitle, QString("album"))}) {
            const auto value = metadata.value(pair.first).toString();
            if (!value.isEmpty()) updated[pair.second] = value;
        }
        if (updated != m_current) {
            m_current = updated;
            m_store->saveTrack(updated);
            for (auto &item : m_tracks)
                if (item.toMap().value("id") == updated.value("id")) item = updated;
            emit currentChanged(); emit libraryChanged();
        }
    });
    const auto lastId = settings.value("lastTrack").toString();
    for (const auto &item : m_tracks) {
        const auto track = item.toMap();
        if (!track.value("demo").toBool() && track.value("id").toString() == lastId) {
            m_current = track;
            m_resumePosition = settings.value("lastPosition", 0).toLongLong();
            m_media.setSource(QUrl(track.value("url").toString()));
            break;
        }
    }
}

PlayerController::~PlayerController() { saveResume(); }

void PlayerController::reloadPlaylists()
{
    m_playlists = m_store->playlists();
    m_members = m_store->memberships();
    emit playlistsChanged();
}
void PlayerController::deleteTrackFromDevice(const QString &id)
{
    auto it = std::find_if(m_tracks.begin(), m_tracks.end(), [&](const QVariant &item) {
        return item.toMap().value("id").toString() == id;
    });
    if (it == m_tracks.end()) return;
    const auto track = it->toMap();
    const bool demo = track.value("demo").toBool();
    bool trashed = false;
    if (!demo) {
        const QUrl url(track.value("url").toString());
        if (!url.isLocalFile()) {
            emit notice("No se pudo identificar el archivo local.");
            return;
        }
        const QString path = url.toLocalFile();
        const QFileInfo info(path);
        if (info.exists() || info.isSymLink()) {
            if ((!info.isFile() && !info.isSymLink()) || !QFile::moveToTrash(path)) {
                emit notice("No se pudo mover el archivo a la papelera. Se conservó en la biblioteca.");
                return;
            }
            trashed = true;
        }
    }
    if (m_current.value("id").toString() == id) {
        m_activePlaylistId.clear();
        emit modesChanged();
        m_media.stop();
        m_media.setSource(QUrl());
        m_current.clear();
        m_resumePosition = -1;
        QSettings().remove("lastTrack");
        QSettings().remove("lastPosition");
        emit currentChanged(); emit positionChanged();
    }
    if (!m_store->deleteTrack(id)) {
        emit notice(trashed ? "El archivo está en la papelera, pero no se pudo actualizar la biblioteca."
                            : "No se pudo actualizar la biblioteca.");
        return;
    }
    m_tracks.erase(it);
    auto removeId = [&](QVariantList &list) {
        list.erase(std::remove_if(list.begin(), list.end(), [&](const QVariant &item) {
            return item.toMap().value("id").toString() == id;
        }), list.end());
    };
    removeId(m_queue);
    removeId(m_context);
    m_history.removeAll(id);
    m_plays.remove(id);
    reloadPlaylists();
    emit libraryChanged(); emit queueChanged(); emit historyChanged();
    emit notice(trashed ? "Archivo movido a la papelera y eliminado de Lou."
                        : "Canción eliminada de la biblioteca.");
}
QVariantList PlayerController::playlistTracks(const QString &id) const
{
    QVariantList result;
    for (const auto &trackId : m_members.value(id))
        for (const auto &item : m_tracks)
            if (item.toMap().value("id").toString() == trackId) { result.append(item); break; }
    return result;
}
void PlayerController::createPlaylist(const QString &name)
{
    if (name.trimmed().isEmpty()) return;
    QVariantMap p{{"id",QUuid::createUuid().toString()}, {"title",name.trimmed()},
                  {"cover",cover("favoritas")}, {"favorite",false}};
    if (m_store->savePlaylist(p)) reloadPlaylists();
}
void PlayerController::renamePlaylist(const QString &id, const QString &name)
{
    if (name.trimmed().isEmpty()) return;
    for (auto item : m_playlists) {
        auto p = item.toMap();
        if (p["id"] != id) continue;
        p["title"] = name.trimmed();
        if (m_store->savePlaylist(p)) reloadPlaylists();
        return;
    }
}
void PlayerController::deletePlaylist(const QString &id)
{
    if (m_store->deletePlaylist(id)) {
        if (m_activePlaylistId == id) { m_activePlaylistId.clear(); emit modesChanged(); }
        reloadPlaylists();
    }
}
void PlayerController::favoritePlaylist(const QString &id)
{
    for (auto item : m_playlists) {
        auto p = item.toMap();
        if (p["id"] != id) continue;
        p["favorite"] = !p["favorite"].toBool();
        if (m_store->savePlaylist(p)) reloadPlaylists();
        return;
    }
}
void PlayerController::updateMembers(const QString &id, const QStringList &members)
{
    if (m_store->setMembers(id, members)) reloadPlaylists();
}
void PlayerController::addToPlaylist(const QString &playlistId, const QString &trackId)
{
    auto ids = m_members.value(playlistId);
    if (!ids.contains(trackId)) { ids.append(trackId); updateMembers(playlistId, ids); }
}
void PlayerController::removeFromPlaylist(const QString &playlistId, const QString &trackId)
{
    auto ids = m_members.value(playlistId);
    ids.removeAll(trackId); updateMembers(playlistId, ids);
}
void PlayerController::moveInPlaylist(const QString &playlistId, const QString &trackId, int offset)
{
    auto ids = m_members.value(playlistId);
    int from = ids.indexOf(trackId), to = from + offset;
    if (from < 0 || to < 0 || to >= ids.size()) return;
    ids.move(from, to); updateMembers(playlistId, ids);
}

QVariantList PlayerController::audioDevices() const
{
    QVariantList result;
    for (const auto &device : QMediaDevices::audioOutputs())
        result.append(QVariantMap{{"name",device.description()}, {"id",device.id()}});
    return result;
}
int PlayerController::outputDevice() const
{
    const auto devices = QMediaDevices::audioOutputs();
    for (int i = 0; i < devices.size(); ++i) if (devices[i].id() == m_audio.device().id()) return i;
    return -1;
}
void PlayerController::selectOutputDevice(int index)
{
    const auto devices = QMediaDevices::audioOutputs();
    if (index < 0 || index >= devices.size()) return;
    m_audio.setDevice(devices[index]);
    QSettings().setValue("outputDevice", devices[index].id());
    emit audioDevicesChanged();
}
void PlayerController::saveResume()
{
    if (m_current.isEmpty() || m_current.value("demo").toBool() || m_media.source().isEmpty()) return;
    if (m_resumePosition >= 0) return;
    m_lastSaved = m_media.position();
    QSettings settings;
    settings.setValue("lastTrack", m_current.value("id"));
    settings.setValue("lastPosition", m_lastSaved);
}
QVariantList PlayerController::recent() const
{
    QVariantList result;
    for (const auto &id : m_history)
        for (const auto &item : m_tracks)
            if (item.toMap().value("id").toString() == id) { result.append(item); break; }
    return result;
}

QVariantList PlayerController::popular() const
{
    auto result = m_tracks;
    std::stable_sort(result.begin(), result.end(), [this](const QVariant &a, const QVariant &b) {
        return m_plays.value(a.toMap().value("id").toString()) > m_plays.value(b.toMap().value("id").toString());
    });
    return result;
}

QVariantList PlayerController::recommended() const
{
    QVariantList local;
    for (const auto &item : m_tracks)
        if (!item.toMap().value("demo").toBool()) local.append(item);
    if (local.isEmpty()) return local;
    const auto offset = QDate::currentDate().toJulianDay() % local.size();
    std::rotate(local.begin(), local.begin() + offset, local.end());
    return local;
}

bool PlayerController::playing() const { return m_media.playbackState() == QMediaPlayer::PlayingState; }
qint64 PlayerController::position() const { return m_media.position(); }
qint64 PlayerController::duration() const { return m_current.value("demo").toBool() ? m_current.value("length").toLongLong() : m_media.duration(); }
void PlayerController::setVolume(double value)
{
    m_audio.setVolume(std::clamp(value, 0.0, 1.0));
    QSettings().setValue("volume", m_audio.volume());
    emit volumeChanged();
}
void PlayerController::setShuffled(bool value)
{
    if (m_shuffle == value) return;
    m_shuffle = value;
    m_shuffledContext = false;
    emit modesChanged();
}
void PlayerController::setRepeatMode(int value) { m_repeat = std::clamp(value, 0, 2); emit modesChanged(); }

void PlayerController::start(const QVariantMap &track)
{
    if (track.isEmpty()) return;
    if (track.value("demo").toBool()) {
        emit notice("Esta canción es una muestra visual. Importa un archivo de audio para reproducir música.");
        return;
    }
    m_resumePosition = -1;
    m_lastSaved = -1;
    m_current = track;
    m_media.setSource(QUrl(track.value("url").toString()));
    m_media.play();
    const auto id = track.value("id").toString();
    m_history.removeAll(id);
    m_history.prepend(id);
    m_plays[id]++;
    m_store->recordPlay(id);
    emit currentChanged(); emit positionChanged(); emit historyChanged();
}

void PlayerController::playTrack(const QVariantMap &track, const QVariantList &list)
{
    if (!track.value("demo").toBool() && !m_activePlaylistId.isEmpty()) {
        m_activePlaylistId.clear();
        emit modesChanged();
    }
    if (!track.value("demo").toBool()) { m_context = list; m_shuffledContext = false; }
    start(track);
}
void PlayerController::playPlaylistShuffled(const QString &id)
{
    QVariantList tracks;
    for (const auto &item : playlistTracks(id))
        if (!item.toMap().value("demo").toBool()) tracks.append(item);
    if (tracks.isEmpty()) {
        emit notice("Esta playlist no tiene archivos de audio reproducibles.");
        return;
    }
    for (int i = int(tracks.size()) - 1; i > 0; --i)
        tracks.swapItemsAt(i, QRandomGenerator::global()->bounded(i + 1));
    m_context = tracks;
    m_shuffle = true;
    m_shuffledContext = true;
    m_activePlaylistId = id;
    emit modesChanged();
    start(tracks.first().toMap());
}
void PlayerController::togglePlaylistPlayback(const QString &id)
{
    if (m_activePlaylistId == id && !id.isEmpty() && !m_current.isEmpty()) {
        toggle();
        return;
    }
    playPlaylistShuffled(id);
}
void PlayerController::toggle()
{
    if (m_current.isEmpty()) { emit notice("Selecciona una canción para reproducir."); return; }
    if (m_current.value("demo").toBool()) { start(m_current); return; }
    if (playing()) m_media.pause();
    else {
        if (m_media.mediaStatus() == QMediaPlayer::EndOfMedia) m_media.setPosition(0);
        m_media.play();
    }
}
void PlayerController::seek(qint64 ms)
{
    if (!m_current.value("demo").toBool()) m_media.setPosition(std::clamp(ms, qint64(0), duration()));
}
void PlayerController::advance(int direction, bool automatic)
{
    if (direction > 0 && !m_queue.isEmpty()) {
        const auto item = m_queue.takeFirst().toMap();
        if (!m_activePlaylistId.isEmpty()) { m_activePlaylistId.clear(); emit modesChanged(); }
        emit queueChanged(); start(item); return;
    }
    QVariantList playable;
    for (const auto &item : m_context)
        if (!item.toMap().value("demo").toBool()) playable.append(item);
    if (playable.isEmpty()) {
        emit notice("Importa archivos de audio para iniciar la reproducción."); return;
    }
    int index = -1;
    for (int i = 0; i < playable.size(); ++i)
        if (playable[i].toMap().value("id") == m_current.value("id")) { index = i; break; }
    if (automatic && direction > 0 && index == playable.size() - 1 && m_repeat != 2 && (!m_shuffle || m_shuffledContext)) {
        m_media.stop(); return;
    }
    int nextIndex = (index + direction + playable.size()) % playable.size();
    if (m_shuffle && !m_shuffledContext && playable.size() > 1) {
        do { nextIndex = QRandomGenerator::global()->bounded(int(playable.size())); } while (nextIndex == index);
    }
    start(playable[nextIndex].toMap());
}
void PlayerController::next() { advance(1); }
void PlayerController::previous() { if (position() > 3000) seek(0); else advance(-1); }

namespace {
QVariantMap localTrack(const QString &path)
{
    const auto id = QUuid::createUuidV5(QUuid("{c8511789-e830-4b07-a05b-bc90459c7a16}"), path.toUtf8()).toString();
    auto track = AudioMetadata::read(path, id);
    track["id"] = id;
    track["url"] = QUrl::fromLocalFile(path).toString();
    track["demo"] = false;
    track["favorite"] = false;
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (file.open(QIODevice::ReadOnly) && hash.addData(&file))
        track["fingerprint"] = QString::fromLatin1(hash.result().toHex());
    return track;
}
bool supportedFile(const QFileInfo &info)
{
    return info.isFile() && QStringList{"mp3","flac","wav","ogg","aac","m4a"}.contains(info.suffix().toLower());
}
}
void PlayerController::acceptTracks(const QVariantList &tracks)
{
    bool changed = false;
    for (const auto &item : tracks) {
        const auto track = item.toMap();
        bool exists = false;
        for (const auto &old : m_tracks) {
            const auto previous = old.toMap();
            const auto fingerprint = track.value("fingerprint").toString();
            if (previous.value("id") == track.value("id") ||
                (!fingerprint.isEmpty() && previous.value("fingerprint").toString() == fingerprint)) {
                exists = true; break;
            }
        }
        if (!exists && m_store->saveTrack(track)) { m_tracks.append(track); changed = true; }
    }
    if (changed) { emit libraryChanged(); emit notice("Archivos añadidos a la biblioteca."); }
}
void PlayerController::importFiles(const QList<QUrl> &urls)
{
    QVariantList tracks;
    for (const auto &url : urls) {
        if (!url.isLocalFile()) continue;
        const QFileInfo info(url.toLocalFile());
        if (supportedFile(info) && !info.canonicalFilePath().isEmpty())
            tracks.append(localTrack(info.canonicalFilePath()));
    }
    acceptTracks(tracks);
}
void PlayerController::importFolder(const QUrl &folder)
{
    if (!folder.isLocalFile()) return;
    auto watcher = new QFutureWatcher<QVariantList>(this);
    connect(watcher, &QFutureWatcher<QVariantList>::finished, this, [this, watcher] {
        acceptTracks(watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([path = folder.toLocalFile()] {
        QVariantList tracks;
        QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo info(it.next());
            if (supportedFile(info) && !info.canonicalFilePath().isEmpty())
                tracks.append(localTrack(info.canonicalFilePath()));
        }
        return tracks;
    }));
    emit notice("Escaneando carpeta musical…");
}
void PlayerController::toggleFavorite(const QString &id)
{
    QStringList favorites;
    for (auto &item : m_tracks) {
        auto track = item.toMap();
        if (track.value("id").toString() == id) track["favorite"] = !track.value("favorite").toBool();
        if (track.value("favorite").toBool()) favorites.append(track.value("id").toString());
        item = track;
        if (track.value("id").toString() == id) m_store->saveTrack(track);
        if (track.value("id") == m_current.value("id")) m_current = track;
    }

    emit libraryChanged(); emit currentChanged();
}
void PlayerController::enqueue(const QVariantMap &track)
{
    if (track.value("demo").toBool()) { emit notice("Las muestras no contienen audio."); return; }
    m_queue.append(track); emit queueChanged();
}
void PlayerController::clearQueue() { m_queue.clear(); emit queueChanged(); }
