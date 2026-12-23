#pragma once
#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QMediaDevices>
#include <QAudioDevice>
#include <QVariantList>
#include <QUrl>
#include <memory>
class LibraryStore;

class PlayerController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY libraryChanged)
    Q_PROPERTY(QVariantList playlists READ playlists NOTIFY playlistsChanged)
    Q_PROPERTY(QVariantList recent READ recent NOTIFY historyChanged)
    Q_PROPERTY(QVariantList popular READ popular NOTIFY historyChanged)
    Q_PROPERTY(QVariantList recommended READ recommended NOTIFY libraryChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playbackChanged)
    Q_PROPERTY(QString activePlaylistId READ activePlaylistId NOTIFY modesChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY positionChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool shuffled READ shuffled WRITE setShuffled NOTIFY modesChanged)
    Q_PROPERTY(int repeatMode READ repeatMode WRITE setRepeatMode NOTIFY modesChanged)
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(QVariantList audioDevices READ audioDevices NOTIFY audioDevicesChanged)
    Q_PROPERTY(int outputDevice READ outputDevice NOTIFY audioDevicesChanged)
public:
    explicit PlayerController(QObject *parent = nullptr, const QString &databasePath = {});
    ~PlayerController() override;
    QVariantMap current() const { return m_current; }
    QVariantList tracks() const { return m_tracks; }
    QVariantList playlists() const { return m_playlists; }
    QVariantList recent() const;
    QVariantList popular() const;
    QVariantList recommended() const;
    QVariantList queue() const { return m_queue; }
    QVariantList audioDevices() const;
    int outputDevice() const;
    Q_INVOKABLE void selectOutputDevice(int index);
    bool playing() const;
    QString activePlaylistId() const { return m_activePlaylistId; }
    qint64 position() const;
    qint64 duration() const;
    double volume() const { return m_audio.volume(); }
    bool shuffled() const { return m_shuffle; }
    int repeatMode() const { return m_repeat; }
    void setVolume(double value);
    void setShuffled(bool value);
    void setRepeatMode(int value);
    Q_INVOKABLE void playTrack(const QVariantMap &track, const QVariantList &list);
    Q_INVOKABLE void playPlaylistShuffled(const QString &id);
    Q_INVOKABLE void togglePlaylistPlayback(const QString &id);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 ms);
    Q_INVOKABLE void importFiles(const QList<QUrl> &urls);
    Q_INVOKABLE void deleteTrackFromDevice(const QString &id);
    Q_INVOKABLE void toggleFavorite(const QString &id);
    Q_INVOKABLE void enqueue(const QVariantMap &track);
    Q_INVOKABLE void clearQueue();
    Q_INVOKABLE void importFolder(const QUrl &folder);
    Q_INVOKABLE QVariantList playlistTracks(const QString &id) const;
    Q_INVOKABLE void createPlaylist(const QString &name);
    Q_INVOKABLE void renamePlaylist(const QString &id, const QString &name);
    Q_INVOKABLE void deletePlaylist(const QString &id);
    Q_INVOKABLE void favoritePlaylist(const QString &id);
    Q_INVOKABLE void addToPlaylist(const QString &playlistId, const QString &trackId);
    Q_INVOKABLE void removeFromPlaylist(const QString &playlistId, const QString &trackId);
    Q_INVOKABLE void moveInPlaylist(const QString &playlistId, const QString &trackId, int offset);
signals:
    void currentChanged();
    void libraryChanged();
    void historyChanged();
    void playbackChanged();
    void positionChanged();
    void volumeChanged();
    void modesChanged();
    void queueChanged();
    void playlistsChanged();
    void audioDevicesChanged();
    void notice(const QString &message);
private:
    void advance(int direction, bool automatic = false);
    void start(const QVariantMap &track);
    void reloadPlaylists();
    void updateMembers(const QString &id, const QStringList &members);
    void acceptTracks(const QVariantList &tracks);
    std::unique_ptr<LibraryStore> m_store;
    QVariantList m_playlists;
    QHash<QString, QStringList> m_members;
    void saveResume();
    QMediaDevices m_devices;
    qint64 m_resumePosition = -1;
    qint64 m_lastSaved = -1;
    QMediaPlayer m_media;
    QAudioOutput m_audio;
    QVariantList m_tracks, m_queue, m_context;
    QVariantMap m_current;
    QHash<QString, int> m_plays;
    QStringList m_history;
    bool m_shuffle = false;
    bool m_shuffledContext = false;
    QString m_activePlaylistId;
    int m_repeat = 0;
};
