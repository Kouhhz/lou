#include "MediaImporter.h"
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QNetworkRequest>
#include <QSettings>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTextDocumentFragment>

MediaImporter::MediaImporter(QObject *parent) : QObject(parent)
{
    m_links = QSettings().value("media/links").toStringList();
}
QUrl MediaImporter::defaultFolder() const
{
    QDir music(QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
    const auto folder = music.exists("musica") ? music.filePath("musica") : music.absolutePath();
    return QUrl::fromLocalFile(folder);
}
QString MediaImporter::downloaderPath() const
{
#ifdef Q_OS_WIN
    const auto local = QDir(QCoreApplication::applicationDirPath()).filePath("yt-dlp-env/Scripts/yt-dlp.exe");
#else
    const auto local = QDir(QCoreApplication::applicationDirPath()).filePath("yt-dlp-env/bin/yt-dlp");
#endif
    if (QFileInfo(local).isExecutable()) return local;
    return QStandardPaths::findExecutable("yt-dlp");
}
bool MediaImporter::youtubeAvailable() const { return !downloaderPath().isEmpty(); }

void MediaImporter::rememberLink(const QUrl &url)
{
    if (!url.isValid() || !QStringList{"http","https"}.contains(url.scheme()) || url.host().isEmpty()) {
        finish("Introduce un enlace válido."); return;
    }
    if (!m_links.contains(url.toString())) {
        m_links.append(url.toString());
        QSettings().setValue("media/links", m_links); emit linksChanged();
    }
    finish("Enlace guardado.");
}
void MediaImporter::removeLink(const QString &url)
{
    m_links.removeAll(url);
    QSettings().setValue("media/links", m_links); emit linksChanged();
}
void MediaImporter::finish(const QString &message)
{
    m_busy = false; m_status = message;
    emit stateChanged();
}
void MediaImporter::start(const QUrl &source, const QUrl &folder, const QString &format, bool authorized)
{
    if (m_busy) return;
    if (!authorized) { finish("Confirma la descarga para continuar."); return; }
    if (!source.isValid() || !QStringList{"http","https"}.contains(source.scheme()) || !folder.isLocalFile()) {
        finish("Selecciona un enlace directo y una carpeta local."); return;
    }
    const auto host = source.host().toLower();
    if (host == "open.spotify.com") { resolveSpotify(source, folder, format); return; }
    if (host == "youtube.com" || host.endsWith(".youtube.com") || host == "youtu.be") {
        downloadYoutube(source, folder, format); return;
    }
    const QStringList formats{"mp3","flac","wav","ogg","aac","m4a","mp4","webm"};
    const QFileInfo sourceInfo(source.path());
    const auto ext = sourceInfo.suffix().toLower();
    if (!formats.contains(ext)) { finish("Se requiere un enlace directo a un archivo multimedia compatible."); return; }
    if (!QDir(folder.toLocalFile()).exists()) { finish("La carpeta de destino no existe."); return; }
    if (format != "original" && !formats.contains(format)) { finish("Formato de salida no disponible."); return; }
    if (format != "original" && format != ext && QStandardPaths::findExecutable("ffmpeg").isEmpty()) {
        finish("FFmpeg no está disponible para convertir el archivo."); return;
    }
    QString name = sourceInfo.completeBaseName();
    if (name.isEmpty()) name = "medio";
    const QDir dir(folder.toLocalFile());
    QString path = dir.filePath(name + "." + ext);
    if (QFileInfo::exists(path) || (format != "original" && format != ext && QFileInfo::exists(dir.filePath(name + "." + format)))) {
        finish("Ya existe un archivo con ese nombre en el destino."); return;
    }
    m_file = std::make_unique<QSaveFile>(path);
    if (!m_file->open(QIODevice::WriteOnly)) { m_file.reset(); finish("No se pudo abrir el destino."); return; }
    m_busy = true; m_cancelled = false; m_progress = 0; m_status = "Descargando…"; emit stateChanged();
    QNetworkRequest request(source);
    auto reply = m_network.get(request);
    m_reply = reply;
    connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
        if (m_file) m_file->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        m_progress = total > 0 ? double(received) / double(total) : 0; emit stateChanged();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, path, format, ext] {
        const auto error = reply->error();
        const auto message = reply->errorString();
        const auto type = reply->header(QNetworkRequest::ContentTypeHeader).toString().toLower();
        if (m_file && reply->bytesAvailable()) m_file->write(reply->readAll());
        reply->deleteLater(); m_reply = nullptr;
        if (m_cancelled || error != QNetworkReply::NoError ||
            type.startsWith("text/") || !m_file || !m_file->commit()) {
            m_file.reset(); finish(m_cancelled ? "Operación cancelada." : "No se pudo guardar el medio: " + message); return;
        }
        m_file.reset();
        if (format != "original" && format != ext)
            convert(path, QFileInfo(path).dir().filePath(QFileInfo(path).completeBaseName() + "." + format));
        else { m_progress = 1; finish("Archivo guardado."); emit finished(QUrl::fromLocalFile(path)); }
    });
}
void MediaImporter::resolveSpotify(const QUrl &source, const QUrl &folder, const QString &format)
{
    const auto parts = source.path().split('/', Qt::SkipEmptyParts);
    const auto index = parts.indexOf("track");
    if (index < 0 || index + 1 >= parts.size() ||
        !QRegularExpression("^[A-Za-z0-9]{22}$").match(parts[index+1]).hasMatch()) {
        finish("Introduce un enlace a una canción de Spotify."); return;
    }
    if (!youtubeAvailable() || QStandardPaths::findExecutable("ffmpeg").isEmpty()) {
        finish("Se necesitan yt-dlp y FFmpeg para buscar la versión en YouTube."); return;
    }
    if (!QDir(folder.toLocalFile()).exists()) { finish("La carpeta de destino no existe."); return; }
    const QUrl page("https://open.spotify.com/track/" + parts[index+1]);
    QNetworkRequest request(page);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 Lou/0.1");
    m_busy = true; m_cancelled = false; m_progress = 0;
    m_status = "Consultando los datos de Spotify…"; emit stateChanged();
    auto reply = m_network.get(request); m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, folder, format] {
        const auto error = reply->error();
        const auto html = QString::fromUtf8(reply->readAll());
        reply->deleteLater(); m_reply = nullptr;
        if (m_cancelled || error != QNetworkReply::NoError) {
            finish(m_cancelled ? "Operación cancelada." : "No se pudieron consultar los datos de Spotify."); return;
        }
        const auto meta = [&html](const QString &property) {
            const QRegularExpression expression(QString::fromLatin1(R"rx(<meta\s+property=["'])rx") +
                QRegularExpression::escape(property) +
                QString::fromLatin1(R"rx(["']\s+content=["']([^"']*)["'])rx"),
                QRegularExpression::CaseInsensitiveOption);
            const auto match = expression.match(html);
            return QTextDocumentFragment::fromHtml(match.captured(1)).toPlainText().trimmed();
        };
        const auto title = meta("og:title");
        const auto description = meta("og:description").split(" · ");
        if (title.isEmpty() || description.size() < 2) {
            finish("Spotify no proporcionó el título y artista de la canción."); return;
        }
        searchYoutube(title, description.first().trimmed(), folder, format);
    });
}
void MediaImporter::searchYoutube(const QString &title, const QString &artist, const QUrl &folder, const QString &format)
{
    const auto program = downloaderPath();
    if (program.isEmpty()) { finish("yt-dlp no está disponible."); return; }
    m_status = "Buscando en YouTube una versión de " + artist + " — " + title + "…"; emit stateChanged();
    auto process = new QProcess(this); m_process = process;
    process->setProgram(program);
    process->setArguments({"--ignore-config","--no-playlist","--js-runtimes","node",
        "--flat-playlist","--dump-single-json","--no-warnings","--",
        "ytsearch5:" + artist + " " + title});
    connect(process, &QProcess::finished, this, [this, process, title, artist, folder, format](int code, QProcess::ExitStatus status) {
        const auto data = process->readAllStandardOutput();
        const auto errors = QString::fromUtf8(process->readAllStandardError()).trimmed().right(400);
        m_process = nullptr; process->deleteLater();
        if (m_cancelled || code != 0 || status != QProcess::NormalExit) {
            finish(m_cancelled ? "Operación cancelada." : "Falló la búsqueda en YouTube. " + errors); return;
        }
        const auto normalize = [](QString text) {
            return text.toCaseFolded().replace(QRegularExpression(R"([^\p{L}\p{N}]+)"), " ").simplified();
        };
        const auto wantedTitle = normalize(title), wantedArtist = normalize(artist);
        QString bestId; int bestScore = -1;
        const auto entries = QJsonDocument::fromJson(data).object().value("entries").toArray();
        for (const auto &entry : entries) {
            const auto item = entry.toObject();
            const auto name = normalize(item.value("title").toString());
            const auto channel = normalize(item.value("channel").toString() + " " + item.value("uploader").toString());
            const auto id = item.value("id").toString();
            if (!name.contains(wantedTitle) || !(channel.contains(wantedArtist) || name.contains(wantedArtist)) ||
                !QRegularExpression("^[A-Za-z0-9_-]{11}$").match(id).hasMatch()) continue;
            int score = 1;
            if (name == wantedTitle) score += 3;
            if (channel.contains("topic")) score += 5;
            if (name.contains("live") || name.contains("remix") || name.contains("cover")) score -= 3;
            if (score > bestScore) { bestScore = score; bestId = id; }
        }
        if (bestId.isEmpty()) { finish("No se encontró una versión coincidente. Pega un enlace de YouTube directamente."); return; }
        m_busy = false;
        downloadYoutube(QUrl("https://www.youtube.com/watch?v=" + bestId), folder, format);
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_process = nullptr; process->deleteLater(); finish("No se pudo iniciar yt-dlp.");
        }
    });
    process->start();
}
void MediaImporter::readDownloadOutput()
{
    if (!m_process) return;
    m_downloadBuffer += m_process->readAllStandardOutput();
    while (true) {
        const auto newline = m_downloadBuffer.indexOf('\n');
        if (newline < 0) break;
        const auto line = m_downloadBuffer.left(newline).trimmed();
        m_downloadBuffer.remove(0, newline + 1);
        if (line.startsWith("LOU_FILE:")) m_downloadFile = QString::fromUtf8(line.mid(9));
        else if (line.startsWith("LOU_PROGRESS:")) {
            auto value = QString::fromUtf8(line.mid(13)).trimmed();
            value.remove('%');
            bool ok = false;
            const double percent = value.toDouble(&ok);
            if (ok) { m_progress = qBound(0.0, percent / 100.0, 1.0); emit stateChanged(); }
        }
    }
}
void MediaImporter::downloadYoutube(const QUrl &source, const QUrl &folder, const QString &format)
{
    const auto program = downloaderPath();
    if (program.isEmpty()) { finish("yt-dlp no está disponible."); return; }
    if (QStandardPaths::findExecutable("ffmpeg").isEmpty()) { finish("FFmpeg no está disponible."); return; }
    const QStringList audio{"mp3","flac","wav","ogg","aac","m4a"};
    const QStringList video{"mp4","webm"};
    if (!audio.contains(format) && !video.contains(format) && format != "original") {
        finish("Formato de salida no disponible."); return;
    }
    const auto host = source.host().toLower();
    const auto parts = source.path().split('/', Qt::SkipEmptyParts);
    QString id;
    if (host == "youtu.be" && !parts.isEmpty()) id = parts.first();
    else if (source.path() == "/watch") id = QUrlQuery(source).queryItemValue("v");
    else if (parts.size() == 2 && (parts[0] == "shorts" || parts[0] == "live" || parts[0] == "embed")) id = parts[1];
    if (!QRegularExpression("^[A-Za-z0-9_-]{11}$").match(id).hasMatch()) {
        finish("El enlace de YouTube no identifica un vídeo válido."); return;
    }
    const QDir destination(folder.toLocalFile());
    if (!destination.exists()) { finish("La carpeta de destino no existe."); return; }
    m_downloadDir = std::make_unique<QTemporaryDir>(destination.filePath(".lou-XXXXXX"));
    if (!m_downloadDir->isValid()) { m_downloadDir.reset(); finish("No se pudo abrir el destino."); return; }
    m_downloadBuffer.clear(); m_downloadErrors.clear(); m_downloadFile.clear();
    QStringList args{"--ignore-config","--no-playlist","--newline","--progress",
                     "--js-runtimes","node","--progress-template","download:LOU_PROGRESS:%(progress._percent_str)s",
                     "--print","after_move:LOU_FILE:%(filepath)s",
                     "-o",QDir(m_downloadDir->path()).filePath("%(title).180B [%(id)s].%(ext)s")};
    if (audio.contains(format)) {
        args << "-x" << "--audio-format" << (format == "ogg" ? QString("vorbis") : format)
             << "--audio-quality" << "0" << "--embed-metadata";
    } else if (format == "mp4") {
        args << "-f" << "bv*[ext=mp4]+ba[ext=m4a]/b[ext=mp4]" << "--merge-output-format" << "mp4";
    } else if (format == "webm") {
        args << "-f" << "bv*[ext=webm]+ba[ext=webm]/b[ext=webm]" << "--merge-output-format" << "webm";
    }
    args << "--" << ("https://www.youtube.com/watch?v=" + id);
    m_busy = true; m_cancelled = false; m_progress = 0; m_status = "Conectando con YouTube…"; emit stateChanged();
    auto process = new QProcess(this); m_process = process;
    process->setProgram(program); process->setArguments(args);
    connect(process, &QProcess::readyReadStandardOutput, this, &MediaImporter::readDownloadOutput);
    connect(process, &QProcess::readyReadStandardError, this, [this, process] {
        m_downloadErrors += process->readAllStandardError();
        if (m_downloadErrors.size() > 8192) m_downloadErrors = m_downloadErrors.right(8192);
    });
    connect(process, &QProcess::finished, this, [this, process, destination](int code, QProcess::ExitStatus status) {
        readDownloadOutput();
        m_downloadErrors += process->readAllStandardError();
        m_process = nullptr; process->deleteLater();
        if (m_cancelled || code != 0 || status != QProcess::NormalExit || m_downloadFile.isEmpty()) {
            const auto detail = QString::fromUtf8(m_downloadErrors).trimmed().right(600);
            m_downloadDir.reset();
            finish(m_cancelled ? "Descarga cancelada." : "No se pudo descargar de YouTube. " + detail);
            return;
        }
        const QFileInfo file(m_downloadFile);
        const auto target = destination.filePath(file.fileName());
        if (!file.isFile() || file.size() == 0 || QFileInfo::exists(target) ||
            !QFile::rename(file.absoluteFilePath(), target)) {
            m_downloadDir.reset(); finish("No se pudo guardar el archivo o ya existe en el destino."); return;
        }
        m_downloadDir.reset(); m_progress = 1; finish("Descarga terminada.");
        emit finished(QUrl::fromLocalFile(target));
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_process = nullptr; process->deleteLater(); m_downloadDir.reset(); finish("No se pudo iniciar yt-dlp.");
        }
    });
    process->start();
}
void MediaImporter::convertLocal(const QUrl &source, const QUrl &folder, const QString &format, bool authorized)
{
    if (m_busy) return;
    if (!authorized) { finish("Confirma que tienes autorización para convertir este archivo."); return; }
    if (!source.isLocalFile() || !folder.isLocalFile() || !QFileInfo(source.toLocalFile()).isFile()
        || !QDir(folder.toLocalFile()).exists()) {
        finish("Selecciona un archivo y una carpeta local."); return;
    }
    if (!QStringList{"mp3","flac","wav","ogg","aac","m4a","mp4","webm"}.contains(format)) {
        finish("Formato de salida no disponible."); return;
    }
    if (QStandardPaths::findExecutable("ffmpeg").isEmpty()) {
        finish("FFmpeg no está disponible."); return;
    }
    const QFileInfo input(source.toLocalFile());
    const auto output = QDir(folder.toLocalFile()).filePath(input.completeBaseName() + "." + format);
    if (QFileInfo::exists(output)) { finish("Ya existe un archivo con ese nombre en el destino."); return; }
    m_busy = true; m_cancelled = false;
    convert(input.absoluteFilePath(), output);
}
void MediaImporter::convert(const QString &path, const QString &output)
{
    const QFileInfo destination(output);
    m_conversionDir = std::make_unique<QTemporaryDir>(destination.dir().filePath(".lou-XXXXXX"));
    if (!m_conversionDir->isValid()) {
        m_conversionDir.reset(); finish("No se pudo preparar la carpeta de destino."); return;
    }
    const auto temporary = QDir(m_conversionDir->path()).filePath(destination.fileName());
    m_status = "Convirtiendo con FFmpeg…"; m_progress = 0; emit stateChanged();
    auto process = new QProcess(this); m_process = process;
    process->setProgram(QStandardPaths::findExecutable("ffmpeg"));
    QStringList args{"-nostdin","-n","-i",path};
    if (QStringList{"mp3","flac","wav","ogg","aac","m4a"}.contains(destination.suffix().toLower()))
        args << "-vn" << "-map" << "0:a:0";
    args << temporary;
    process->setArguments(args);
    connect(process, &QProcess::readyReadStandardError, this, [process] { process->readAllStandardError(); });
    connect(process, &QProcess::finished, this, [this, process, output, temporary](int code, QProcess::ExitStatus status) {
        m_process = nullptr; process->deleteLater();
        if (m_cancelled || code != 0 || status != QProcess::NormalExit) {
            m_conversionDir.reset();
            finish(m_cancelled ? "Conversión cancelada." : "Conversión fallida. Comprueba que el archivo contiene el medio seleccionado.");
            return;
        }
        const bool saved = QFile::rename(temporary, output);
        m_conversionDir.reset();
        if (!saved) { finish("No se pudo guardar la conversión en el destino."); return; }
        m_progress = 1; finish("Conversión terminada.");
        emit finished(QUrl::fromLocalFile(output));
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_process = nullptr; process->deleteLater(); m_conversionDir.reset(); finish("No se pudo iniciar FFmpeg.");
        }
    });
    process->start();
}
void MediaImporter::cancel()
{
    if (!m_busy) return;
    m_cancelled = true;
    if (m_reply) m_reply->abort();
    if (m_process) m_process->kill();
}
