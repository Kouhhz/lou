#pragma once
#include <QObject>
#include <QLocalSocket>
#include <QTimer>
#include <QJsonObject>
class PlayerController;

class DiscordPresence final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString applicationId READ applicationId NOTIFY changed)
    Q_PROPERTY(QString assetKey READ assetKey NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    explicit DiscordPresence(PlayerController *player, QObject *parent = nullptr);
    ~DiscordPresence() override;
    QString applicationId() const { return m_id; }
    QString assetKey() const { return m_asset; }
    bool enabled() const { return m_enabled; }
    QString status() const { return m_status; }
    Q_INVOKABLE void configure(const QString &id, bool enabled, const QString &assetKey);
signals:
    void changed();
private:
    void connectClient();
    void tryNextClient();
    void readFrames();
    void sendFrame(quint32 op, const QJsonObject &body);
    void update();
    void clear();
    PlayerController *m_player;
    QLocalSocket m_socket;
    QTimer m_retry, m_refresh;
    QByteArray m_buffer;
    QStringList m_candidates;
    int m_candidateIndex = 0;
    QString m_id, m_asset, m_status = "Desactivado";
    bool m_enabled = false, m_ready = false;
};
