#include "chatcontroller.hpp"

#include <QGuiApplication>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>
#include <cstdlib>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
QFile startupLog;

void logQtMessage(QtMsgType type, const QMessageLogContext&, const QString& message) {
    if (startupLog.isOpen()) {
        QTextStream stream(&startupLog);
        stream << QDateTime::currentDateTime().toString(Qt::ISODateWithMs)
               << " [" << static_cast<int>(type) << "] " << message << '\n';
        stream.flush();
    }
    if (type == QtFatalMsg) std::abort();
}
} // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("GRUG Chat");
    QGuiApplication::setApplicationDisplayName("GRUG Chat");
    QGuiApplication::setOrganizationName("GRUG");

    const auto dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDirectory);
    startupLog.setFileName(QDir(dataDirectory).filePath("startup.log"));
    startupLog.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text);
    qInstallMessageHandler(logQtMessage);
    qInfo("GRUG Chat startup; Qt %s", qVersion());
    QQuickStyle::setStyle("Basic");

    ChatController chat;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("chat", &chat);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [dataDirectory] {
        const auto message = QStringLiteral("GRUG Chat could not load its interface.\n\nStartup details: %1")
                                 .arg(QDir(dataDirectory).filePath("startup.log"));
#ifdef Q_OS_WIN
        const auto wideMessage = message.toStdWString();
        MessageBoxW(nullptr, wideMessage.c_str(), L"GRUG Chat startup error", MB_OK | MB_ICONERROR);
#endif
        QCoreApplication::exit(EXIT_FAILURE);
    }, Qt::QueuedConnection);
    engine.loadFromModule("Grug.Desktop", "Main");
    return app.exec();
}
