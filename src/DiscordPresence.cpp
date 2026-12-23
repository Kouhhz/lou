#include "DiscordPresence.h"
#include "PlayerController.h"
#include <QSettings>
#include <QJsonDocument>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QStandardPaths>
#include <QUuid>
#include <QtEndian>

DiscordPresence::DiscordPresence(PlayerController *player, QObject *parent)
    : QObject(parent), m_player(player)
{
    QSettings settings;
    m_id = settings.value("discord/applicationId").toString();
    m_enabled = settings.value("discord/enabled", false).toBool();
    m_asset = settings.value("discord/asset").toString();
    m_retry.setInterval(15000);
    m_refresh.setInterval(15000);
    connect(&m_retry, &QTimer::timeout, this, &DiscordPresence::connectClient);
    connect(&m_refresh, &QTimer::timeout, this, &DiscordPresence::update);
    connect(&m_socket, &QLocalSocket::connected, this, [this] {
        m_buffer.clear();
        sendFrame(0, {{"v",1},{"client_id",m_id}});
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &DiscordPresence::readFrames);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        m_ready = false;
        m_status = m_enabled ? "Discord no conectado" : "Desactivado"; emit changed();
    });
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        m_ready = false;
        m_status = m_enabled ? "Discord no conectado" : "Desactivado"; emit changed();
        QTimer::singleShot(0, this, &DiscordPresence::tryNextClient);
    });
    connect(player, &PlayerController::currentChanged, this, &DiscordPresence::update);
    connect(player, &PlayerController::playbackChanged, this, &DiscordPresence::update);
    if (m_enabled) { m_retry.start(); m_refresh.start(); connectClient(); }
}
DiscordPresence::~DiscordPresence() { clear(); m_socket.flush(); }
void DiscordPresence::configure(const QString &id, bool enabled, const QString &assetKey)
{
    clear();
    m_socket.flush(); m_socket.abort(); m_ready = false;
    m_id = id.trimmed();
    m_asset = assetKey.trimmed();
    bool valid = false; m_id.toULongLong(&valid);
    m_enabled = enabled && valid && !m_id.isEmpty();
    QSettings settings;
    settings.setValue("discord/applicationId", m_id);
    settings.setValue("discord/asset", m_asset);
    settings.setValue("discord/enabled", m_enabled);
    m_retry.stop(); m_refresh.stop();
    m_status = m_enabled ? "Conectando…" : "Desactivado";
    emit changed();
    if (m_enabled) { m_retry.start(); m_refresh.start(); connectClient(); }
}
void DiscordPresence::connectClient()
{
    if (!m_enabled || m_socket.state() != QLocalSocket::UnconnectedState) return;
    m_candidates.clear(); m_candidateIndex = 0;
#ifdef Q_OS_WIN
    for (int i = 0; i < 10; ++i) m_candidates.append(QString("discord-ipc-%1").arg(i));
#else
    QStringList directories;
    for (const auto &env : {"XDG_RUNTIME_DIR","TMPDIR","TMP","TEMP"}) {
        const auto value = qEnvironmentVariable(env);
        if (!value.isEmpty()) directories.append(value);
    }
    const auto runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (!runtime.isEmpty()) directories.append(runtime);
    directories.append("/tmp");
    const auto roots = directories;
    for (const auto &root : roots) {
        directories.append(QDir(root).filePath("app/com.discordapp.Discord"));
        directories.append(QDir(root).filePath("snap.discord"));
    }
    directories.removeDuplicates();
    for (const auto &dir : directories)
        for (int i = 0; i < 10; ++i) {
            const auto path = QDir(dir).filePath(QString("discord-ipc-%1").arg(i));
            if (QFileInfo::exists(path)) m_candidates.append(path);
        }
#endif
    tryNextClient();
}
void DiscordPresence::tryNextClient()
{
    if (!m_enabled || m_socket.state() != QLocalSocket::UnconnectedState) return;
    if (m_candidateIndex < m_candidates.size()) {
        m_status = "Conectando…"; emit changed();
        m_socket.connectToServer(m_candidates.at(m_candidateIndex++));
    } else {
        m_status = "Discord no conectado"; emit changed();
    }
}
void DiscordPresence::sendFrame(quint32 op, const QJsonObject &body)
{
    if (m_socket.state() != QLocalSocket::ConnectedState) return;
    const auto data = QJsonDocument(body).toJson(QJsonDocument::Compact);
    QByteArray frame(8, '\0');
    qToLittleEndian(op, reinterpret_cast<uchar *>(frame.data()));
    qToLittleEndian(quint32(data.size()), reinterpret_cast<uchar *>(frame.data()+4));
    m_socket.write(frame + data);
}
void DiscordPresence::readFrames()
{
    m_buffer += m_socket.readAll();
    while (m_buffer.size() >= 8) {
        const auto ptr = reinterpret_cast<const uchar *>(m_buffer.constData());
        const auto op = qFromLittleEndian<quint32>(ptr);
        const auto size = qFromLittleEndian<quint32>(ptr+4);
        if (size > 1024*1024) { m_socket.abort(); m_buffer.clear(); return; }
        if (m_buffer.size() < 8 + qsizetype(size)) return;
        const auto data = m_buffer.mid(8, size);
        m_buffer.remove(0, 8 + size);
        const auto obj = QJsonDocument::fromJson(data).object();
        if (op == 3) sendFrame(4, obj);
        else if (op == 2) { m_socket.abort(); return; }
        else if (op == 1 && obj.value("evt").toString() == "READY") {
            m_ready = true; m_status = "Conectado"; emit changed(); update();
        } else if (op == 1 && obj.value("evt").toString() == "ERROR") {
            m_status = "Discord rechazó la actividad"; emit changed();
        }
    }
}
void DiscordPresence::update()
{
    if (!m_ready) return;
    const auto track = m_player->current();
    if (track.isEmpty() || track.value("demo").toBool()) { clear(); return; }
    QJsonObject activity{{"type",2},{"details",track.value("title").toString().left(128)},
                         {"state",m_player->playing() ? track.value("artist").toString().left(128) : "En pausa"}};
    if (!m_asset.isEmpty())
        activity["assets"] = QJsonObject{{"large_image",m_asset},{"large_text",track.value("album").toString().left(128)}};
    if (m_player->playing()) {
        const auto start = QDateTime::currentSecsSinceEpoch() - m_player->position()/1000;
        activity["timestamps"] = QJsonObject{{"start",start}};
    }
    sendFrame(1, {{"cmd","SET_ACTIVITY"},{"nonce",QUuid::createUuid().toString()},
                  {"args",QJsonObject{{"pid",int(QCoreApplication::applicationPid())},{"activity",activity}}}});
}
void DiscordPresence::clear()
{
    if (!m_ready) return;
    sendFrame(1, {{"cmd","SET_ACTIVITY"},{"nonce",QUuid::createUuid().toString()},
                  {"args",QJsonObject{{"pid",int(QCoreApplication::applicationPid())},{"activity",QJsonValue::Null}}}});
}
