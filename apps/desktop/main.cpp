#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include "PlayerController.h"
#include "MediaImporter.h"
#include "DiscordPresence.h"
#include <QFileInfo>
#include <QIcon>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Lou");
    QCoreApplication::setApplicationName("Lou");
    QGuiApplication::setDesktopFileName("lou");
    QGuiApplication::setWindowIcon(QIcon(":/packaging/lou.png"));
    QQuickStyle::setStyle("Basic");
    PlayerController player;
    const auto arguments = app.arguments();
    if (arguments.size() == 3 && arguments[1] == "--import") {
        const QFileInfo input(arguments[2]);
        if (!input.isFile()) {
            QTextStream(stderr) << "Archivo no encontrado.\n";
            return 1;
        }
        player.importFiles({QUrl::fromLocalFile(input.absoluteFilePath())});
        const auto url = QUrl::fromLocalFile(input.canonicalFilePath()).toString();
        for (const auto &item : player.tracks()) {
            if (item.toMap().value("url").toString() == url) {
                QTextStream(stdout) << "Archivo registrado en la biblioteca de Lou.\n";
                return 0;
            }
        }
        QTextStream(stderr) << "No se pudo registrar el archivo.\n";
        return 1;
    }
    MediaImporter importer;
    DiscordPresence discord(&player);
    QObject::connect(&importer, &MediaImporter::finished, &player, [&player](const QUrl &file) {
        if (QStringList{"mp3","flac","wav","ogg","aac","m4a"}.contains(QFileInfo(file.toLocalFile()).suffix().toLower()))
            player.importFiles({file});
    });
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("player", &player);
    engine.rootContext()->setContextProperty("mediaImporter", &importer);
    engine.rootContext()->setContextProperty("discord", &discord);
    engine.load(QUrl("qrc:/ui/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 1;
    return app.exec();
}
