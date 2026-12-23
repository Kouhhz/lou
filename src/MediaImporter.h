#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QProcess>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QNetworkReply>
#include <memory>

class MediaImporter final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QUrl defaultFolder READ defaultFolder CONSTANT)
    Q_PROPERTY(bool youtubeAvailable READ youtubeAvailable CONSTANT)
    Q_PROPERTY(QStringList links READ links NOTIFY linksChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
public:
    explicit MediaImporter(QObject *parent = nullptr);
    QUrl defaultFolder() const;
    bool youtubeAvailable() const;
    QStringList links() const { return m_links; }
    Q_INVOKABLE void rememberLink(const QUrl &url);
    Q_INVOKABLE void removeLink(const QString &url);
    bool busy() const { return m_busy; }
    double progress() const { return m_progress; }
    QString status() const { return m_status; }
    Q_INVOKABLE void start(const QUrl &source, const QUrl &folder, const QString &format, bool authorized);
    Q_INVOKABLE void convertLocal(const QUrl &source, const QUrl &folder, const QString &format, bool authorized);
    Q_INVOKABLE void cancel();
signals:
    void stateChanged();
    void linksChanged();
    void finished(const QUrl &file);
private:
    void finish(const QString &message);
    void convert(const QString &path, const QString &output);
    void downloadYoutube(const QUrl &source, const QUrl &folder, const QString &format);
    void resolveSpotify(const QUrl &source, const QUrl &folder, const QString &format);
    void searchYoutube(const QString &title, const QString &artist, const QUrl &folder, const QString &format);
    QString downloaderPath() const;
    void readDownloadOutput();
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QPointer<QProcess> m_process;
    std::unique_ptr<QSaveFile> m_file;
    std::unique_ptr<QTemporaryDir> m_conversionDir;
    std::unique_ptr<QTemporaryDir> m_downloadDir;
    QByteArray m_downloadBuffer, m_downloadErrors;
    QString m_downloadFile;
    QStringList m_links;
    QString m_status;
    double m_progress = 0;
    bool m_busy = false;
    bool m_cancelled = false;
};
