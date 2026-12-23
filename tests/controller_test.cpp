#include <gtest/gtest.h>
#include <QGuiApplication>
#include <QSettings>
#include <QTemporaryDir>
#include <QFile>
#include "PlayerController.h"
#include "MediaImporter.h"
#include <QEventLoop>
#include <QElapsedTimer>
#include <QThread>
#include <QLocalServer>
#include <QLocalSocket>
#include <QJsonDocument>
#include <QtEndian>
#include "DiscordPresence.h"
#include <QTimer>
#include <QStandardPaths>
#include <QProcess>
#include <QDir>
#include <QFileInfo>
#include <algorithm>

class ControllerTest : public ::testing::Test {
protected:
    QTemporaryDir directory;
    QString db() const { return directory.filePath("test.sqlite"); }
    void SetUp() override { QSettings().clear(); }
    void TearDown() override { QSettings().clear(); }
};

TEST_F(ControllerTest, DemoLibraryIsClearlyMarked)
{
    PlayerController player(nullptr, db());
    EXPECT_FALSE(player.tracks().isEmpty());
    EXPECT_EQ(player.playlists().size(), 5);
    EXPECT_TRUE(player.current().value("demo").toBool());
    int notices = 0;
    QObject::connect(&player, &PlayerController::notice, &player, [&] { ++notices; });
    player.toggle();
    EXPECT_EQ(notices, 1);
    EXPECT_FALSE(player.playing());
}

TEST_F(ControllerTest, DiscordPresenceConnectsToLocalClient)
{
#if !defined(Q_OS_LINUX) || defined(Q_OS_ANDROID)
    GTEST_SKIP() << "Prueba de IPC de escritorio para Linux";
#else
    struct RuntimeDirectory {
        QByteArray old = qgetenv("XDG_RUNTIME_DIR");
        bool had = qEnvironmentVariableIsSet("XDG_RUNTIME_DIR");
        ~RuntimeDirectory() { if (had) qputenv("XDG_RUNTIME_DIR",old); else qunsetenv("XDG_RUNTIME_DIR"); }
    } runtime;
    qputenv("XDG_RUNTIME_DIR",directory.path().toUtf8());
    QLocalServer server;
    ASSERT_TRUE(server.listen(directory.filePath("discord-ipc-0")));
    PlayerController player(nullptr,db());
    DiscordPresence presence(&player);
    presence.configure("123456789",true,"");
    auto waitUntil = [](const std::function<bool()> &condition) {
        QElapsedTimer timer; timer.start();
        while (!condition() && timer.elapsed()<3000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents,20); QThread::msleep(5);
        }
        return condition();
    };
    ASSERT_TRUE(waitUntil([&]{ return server.hasPendingConnections(); }));
    auto socket=server.nextPendingConnection();
    ASSERT_NE(socket,nullptr);
    ASSERT_TRUE(waitUntil([&]{ return socket->bytesAvailable()>=8; }));
    const auto request=socket->readAll();
    ASSERT_GE(request.size(),8);
    EXPECT_EQ(qFromLittleEndian<quint32>(reinterpret_cast<const uchar*>(request.constData())),0u);
    EXPECT_EQ(QJsonDocument::fromJson(request.mid(8)).object().value("client_id").toString(),QString("123456789"));
    const QByteArray body=R"({"cmd":"DISPATCH","evt":"READY","data":{}})";
    QByteArray frame(8,'\0');
    qToLittleEndian<quint32>(1,reinterpret_cast<uchar*>(frame.data()));
    qToLittleEndian<quint32>(body.size(),reinterpret_cast<uchar*>(frame.data()+4));
    socket->write(frame+body); socket->flush();
    EXPECT_TRUE(waitUntil([&]{ return presence.status()=="Conectado"; }));
    presence.configure("",false,"");
    EXPECT_FALSE(presence.enabled());
#endif
}

TEST_F(ControllerTest, ImportPersistsAndDeduplicates)
{
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath("Local.wav");
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("test file");
    file.close();
    QString id;
    {
        PlayerController player(nullptr, db());
        const auto initial = player.tracks().size();
        player.importFiles({QUrl::fromLocalFile(path), QUrl::fromLocalFile(path)});
        ASSERT_EQ(player.tracks().size(), initial + 1);
        const auto track = player.tracks().last().toMap();
        EXPECT_EQ(track.value("title").toString(), QString("Local"));
        id = track.value("id").toString();
        player.toggleFavorite(id);
    }
    {
        PlayerController restored(nullptr, db());
        const auto track = restored.tracks().last().toMap();
        EXPECT_EQ(track.value("id").toString(), id);
        EXPECT_TRUE(track.value("favorite").toBool());
    }
}

TEST_F(ControllerTest, ModesAndFavorites)
{
    PlayerController player(nullptr, db());
    player.setShuffled(true);
    EXPECT_TRUE(player.shuffled());
    player.setRepeatMode(9);
    EXPECT_EQ(player.repeatMode(), 2);
    const auto id = player.current().value("id").toString();
    const bool before = player.current().value("favorite").toBool();
    player.toggleFavorite(id);
    EXPECT_EQ(player.current().value("favorite").toBool(), !before);
}

TEST_F(ControllerTest, DeleteTrackRemovesLibraryAndPlaylistReferences)
{
    const QString path = directory.filePath("missing.wav");
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("test");
    file.close();
    QString id;
    {
        PlayerController player(nullptr, db());
        player.importFiles({QUrl::fromLocalFile(path)});
        ASSERT_EQ(player.tracks().size(), 10);
        const auto track = player.tracks().last().toMap();
        id = track.value("id").toString();
        player.addToPlaylist("favoritas", id);
        player.enqueue(track);
        ASSERT_TRUE(QFile::remove(path));
        player.deleteTrackFromDevice(id);
        EXPECT_EQ(player.tracks().size(), 9);
        EXPECT_TRUE(player.queue().isEmpty());
        const auto members = player.playlistTracks("favoritas");
        EXPECT_FALSE(std::any_of(members.begin(), members.end(),
                                  [&](const QVariant &item) { return item.toMap().value("id").toString() == id; }));
    }
    PlayerController restored(nullptr, db());
    EXPECT_EQ(restored.tracks().size(), 9);
    restored.deleteTrackFromDevice("after");
    EXPECT_EQ(restored.tracks().size(), 8);
}

TEST_F(ControllerTest, DeleteLocalFileToTrash)
{
    if (!qEnvironmentVariableIsSet("LOU_TEST_TRASH"))
        GTEST_SKIP() << "Requires an isolated desktop trash directory.";
    const QString path = directory.filePath("local.wav");
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("test audio");
    file.close();
    PlayerController player(nullptr, db());
    player.importFiles({QUrl::fromLocalFile(path)});
    ASSERT_EQ(player.tracks().size(), 10);
    player.deleteTrackFromDevice(player.tracks().last().toMap().value("id").toString());
    EXPECT_FALSE(QFile::exists(path));
    EXPECT_EQ(player.tracks().size(), 9);
}

TEST_F(ControllerTest, PlaylistEditsPersist)
{
    QString playlistId;
    {
        PlayerController player(nullptr, db());
        player.createPlaylist("Mi colección");
        const auto playlist = player.playlists().last().toMap();
        playlistId = playlist.value("id").toString();
        player.addToPlaylist(playlistId, "after");
        player.addToPlaylist(playlistId, "moon");
        player.addToPlaylist(playlistId, "after");
        ASSERT_EQ(player.playlistTracks(playlistId).size(), 2);
        player.moveInPlaylist(playlistId, "moon", -1);
        EXPECT_EQ(player.playlistTracks(playlistId).first().toMap().value("id").toString(), "moon");
        player.renamePlaylist(playlistId, "Nueva");
        player.favoritePlaylist(playlistId);
    }
    {
        PlayerController player(nullptr, db());
        const auto playlist = player.playlists().last().toMap();
        EXPECT_EQ(playlist.value("title").toString(), "Nueva");
        EXPECT_TRUE(playlist.value("favorite").toBool());
        EXPECT_EQ(player.playlistTracks(playlistId).first().toMap().value("id").toString(), "moon");
        player.removeFromPlaylist(playlistId, "moon");
        EXPECT_EQ(player.playlistTracks(playlistId).size(), 1);
        player.deletePlaylist(playlistId);
        EXPECT_TRUE(player.playlistTracks(playlistId).isEmpty());
        EXPECT_EQ(player.playlists().size(), 5);
    }
}

TEST_F(ControllerTest, ShufflePlaylistPlaysOnlyItsTracksWithoutImmediateRepeats)
{
    const auto first = directory.filePath("one.wav");
    const auto second = directory.filePath("two.wav");
    ASSERT_TRUE(QFile::copy(QString::fromUtf8(LOU_SAMPLE_PATH), first));
    ASSERT_TRUE(QFile::copy(first, second));
    QFile distinct(second);
    ASSERT_TRUE(distinct.open(QIODevice::Append));
    distinct.write("different");
    distinct.close();
    PlayerController player(nullptr, db());
    player.importFiles({QUrl::fromLocalFile(first), QUrl::fromLocalFile(second)});
    ASSERT_EQ(player.tracks().size(), 11);
    player.createPlaylist("Aleatoria");
    const auto playlistId = player.playlists().last().toMap().value("id").toString();
    const auto a = player.tracks().at(9).toMap().value("id").toString();
    const auto b = player.tracks().at(10).toMap().value("id").toString();
    player.addToPlaylist(playlistId, a);
    player.addToPlaylist(playlistId, b);
    player.playPlaylistShuffled(playlistId);
    auto waitForPlaying = [&](bool expected) {
        QElapsedTimer timer;
        timer.start();
        while (player.playing() != expected && timer.elapsed() < 3000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            QThread::msleep(5);
        }
        return player.playing() == expected;
    };
    EXPECT_TRUE(player.shuffled());
    EXPECT_EQ(player.activePlaylistId(), playlistId);
    const auto firstId = player.current().value("id").toString();
    EXPECT_TRUE(firstId == a || firstId == b);
    EXPECT_TRUE(waitForPlaying(true));
    player.togglePlaylistPlayback(playlistId);
    EXPECT_TRUE(waitForPlaying(false));
    EXPECT_EQ(player.current().value("id").toString(), firstId);
    player.togglePlaylistPlayback(playlistId);
    EXPECT_TRUE(waitForPlaying(true));
    EXPECT_EQ(player.current().value("id").toString(), firstId);
    player.next();
    const auto nextId = player.current().value("id").toString();
    EXPECT_TRUE(nextId == a || nextId == b);
    EXPECT_NE(firstId, nextId);
    player.previous();
    EXPECT_EQ(player.current().value("id").toString(), firstId);
    player.playTrack(player.tracks().at(9).toMap(), player.tracks());
    EXPECT_TRUE(player.activePlaylistId().isEmpty());
}

TEST_F(ControllerTest, ReadsAudioDurationAndDetectsCopiedFiles)
{
    const auto first = directory.filePath("first.wav");
    const auto copy = directory.filePath("copy.wav");
    ASSERT_TRUE(QFile::copy(QString::fromUtf8(LOU_SAMPLE_PATH), first));
    ASSERT_TRUE(QFile::copy(first, copy));
    PlayerController player(nullptr, db());
    const auto initial = player.tracks().size();
    player.importFiles({QUrl::fromLocalFile(first), QUrl::fromLocalFile(copy)});
    ASSERT_EQ(player.tracks().size(), initial + 1);
    EXPECT_NEAR(player.tracks().last().toMap().value("length").toLongLong(), 8000, 100);
}

TEST_F(ControllerTest, ConvertsLocalVideoToAudio)
{
    const auto ffmpeg = QStandardPaths::findExecutable("ffmpeg");
    if (ffmpeg.isEmpty()) GTEST_SKIP() << "FFmpeg no disponible";
    const auto video = directory.filePath("video.mp4");
    QProcess generator;
    generator.start(ffmpeg, {"-loglevel","error","-f","lavfi","-i","color=c=black:s=160x90:r=10",
        "-i",QString::fromUtf8(LOU_SAMPLE_PATH),"-t","1","-c:v","mpeg4","-c:a","aac",video});
    ASSERT_TRUE(generator.waitForFinished(15000));
    ASSERT_EQ(generator.exitCode(), 0) << generator.readAllStandardError().constData();
    MediaImporter importer;
    QEventLoop loop;
    QUrl result;
    QObject::connect(&importer, &MediaImporter::finished, &loop, [&](const QUrl &file) { result = file; });
    QObject::connect(&importer, &MediaImporter::stateChanged, &loop, [&] {
        if (!importer.busy()) loop.quit();
    });
    importer.convertLocal(QUrl::fromLocalFile(video), QUrl::fromLocalFile(directory.path()), "m4a", true);
    if (importer.busy()) {
        QTimer::singleShot(15000, &loop, &QEventLoop::quit);
        loop.exec();
    }
    EXPECT_FALSE(importer.busy());
    EXPECT_TRUE(QFileInfo::exists(directory.filePath("video.m4a"))) << importer.status().toStdString();
    EXPECT_TRUE(result.isLocalFile());
}

TEST_F(ControllerTest, YouTubeDownloadIntegration)
{
    const auto url = qEnvironmentVariable("LOU_TEST_YOUTUBE_URL");
    const auto folder = qEnvironmentVariable("LOU_TEST_YOUTUBE_DIR");
    if (url.isEmpty() || folder.isEmpty()) GTEST_SKIP() << "Prueba externa opcional";
    MediaImporter importer;
    ASSERT_TRUE(importer.youtubeAvailable());
    QEventLoop loop;
    QUrl result;
    QObject::connect(&importer, &MediaImporter::finished, &loop, [&](const QUrl &file) { result = file; });
    QObject::connect(&importer, &MediaImporter::stateChanged, &loop, [&] {
        if (!importer.busy()) loop.quit();
    });
    importer.start(QUrl(url), QUrl::fromLocalFile(folder), "mp3", true);
    if (importer.busy()) {
        QTimer::singleShot(180000, &loop, &QEventLoop::quit);
        loop.exec();
    }
    if (importer.busy()) importer.cancel();
    ASSERT_TRUE(result.isLocalFile()) << importer.status().toStdString();
    QFileInfo output(result.toLocalFile());
    EXPECT_EQ(output.absolutePath(), QDir(folder).absolutePath());
    EXPECT_GT(output.size(), 0);
    QProcess probe;
    probe.start("ffprobe", {"-v","error","-show_entries","stream=codec_name","-of","json",output.absoluteFilePath()});
    ASSERT_TRUE(probe.waitForFinished(15000));
    EXPECT_EQ(probe.exitCode(), 0);
    EXPECT_TRUE(probe.readAllStandardOutput().contains("mp3"));
    PlayerController player(nullptr, db());
    const auto initial = player.tracks().size();
    player.importFiles({result});
    EXPECT_EQ(player.tracks().size(), initial + 1);
    std::cout << "Archivo verificado: " << output.absoluteFilePath().toStdString() << std::endl;
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("LouTests");
    QCoreApplication::setApplicationName("Controller");
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
