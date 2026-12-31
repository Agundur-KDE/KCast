// SPDX-License-Identifier: GPL-3.0-or-later
#include "castlinkprotocol.h"

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QFile>
#include <QLocalSocket>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QJsonArray>
#include <cstdio>
#ifdef Q_OS_WIN
#include <fcntl.h>
#include <io.h>
#endif

namespace {
QJsonObject forward(const QJsonObject &request)
{
    if (CastLink::streamUrl(request).isEmpty())
        return CastLink::response(false, QStringLiteral("Invalid HTTP(S) stream URL or protocol."));
    QLocalSocket socket;
    socket.connectToServer(CastLink::socketName());
    if (!socket.waitForConnected(200)) {
        QProcess app;
        QString executable = QStringLiteral(CASTLINK_APP);
#ifdef Q_OS_WIN
        executable += QStringLiteral(".exe");
#endif
        app.setProgram(QDir(QCoreApplication::applicationDirPath()).filePath(executable));
        app.setStandardInputFile(QProcess::nullDevice());
        app.setStandardOutputFile(QProcess::nullDevice());
        app.setStandardErrorFile(QProcess::nullDevice());
        if (!app.startDetached())
            return CastLink::response(false, QStringLiteral("The Cast application could not be started."));
        QDeadlineTimer deadline(8000);
        while (!deadline.hasExpired()) {
            socket.abort();
            socket.connectToServer(CastLink::socketName());
            if (socket.waitForConnected(200))
                break;
            QThread::msleep(100);
        }
        if (socket.state() != QLocalSocket::ConnectedState)
            return CastLink::response(false, QStringLiteral("The Cast application did not become ready."));
    }
    const auto message = CastLink::frame(request);
    if (socket.write(message) != message.size())
        return CastLink::response(false, QStringLiteral("The Cast application could not receive the request."));
    // On Windows a fast response can close the pipe before waitForBytesWritten
    // reports completion. The application's framed response is the acknowledgement.
    socket.flush();
    QDeadlineTimer deadline(8000);
    QByteArray data;
    while (!deadline.hasExpired()) {
        data += socket.readAll();
        if (data.size() >= 4) {
            const auto size = CastLink::frameSize(data);
            if (!size || size > CastLink::MaxMessage)
                break;
            if (data.size() >= size + 4)
                return CastLink::parse(data.mid(4, size));
        }
        if (socket.state() == QLocalSocket::UnconnectedState)
            break;
        socket.waitForReadyRead(int(deadline.remainingTime()));
    }
    return CastLink::response(false, QStringLiteral("The Cast application did not acknowledge the stream."));
}

bool registerHost(const QString &browser, const QString &extensionId)
{
    static const QRegularExpression idPattern(QStringLiteral("^[a-p]{32}$"));
    if (!idPattern.match(extensionId).hasMatch())
        return false;
#ifdef Q_OS_WIN
    QString registry;
    if (browser == QStringLiteral("chrome"))
        registry = QStringLiteral("HKCU\\Software\\Google\\Chrome\\NativeMessagingHosts\\");
    else if (browser == QStringLiteral("edge"))
        registry = QStringLiteral("HKCU\\Software\\Microsoft\\Edge\\NativeMessagingHosts\\");
    else if (browser == QStringLiteral("chromium"))
        registry = QStringLiteral("HKCU\\Software\\Chromium\\NativeMessagingHosts\\");
    else
        return false;
    const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
#else
    QString browserDirectory;
    if (browser == QStringLiteral("chrome"))
        browserDirectory = QStringLiteral("google-chrome");
    else if (browser == QStringLiteral("chromium"))
        browserDirectory = QStringLiteral("chromium");
    else
        return false;
    const auto directory = QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
        .filePath(browserDirectory + QStringLiteral("/NativeMessagingHosts"));
#endif
    if (directory.isEmpty() || !QDir().mkpath(directory))
        return false;
    const auto path = QDir(directory).filePath(CastLink::hostName() + QStringLiteral(".json"));
    QJsonArray origins;
    QFile old(path);
    if (old.open(QIODevice::ReadOnly)) {
        origins = CastLink::parse(old.readAll()).value(QStringLiteral("allowed_origins")).toArray();
        old.close();
    }
    const auto origin = QStringLiteral("chrome-extension://") + extensionId + QLatin1Char('/');
    if (!origins.contains(origin))
        origins.append(origin);
    const QJsonObject manifest{
        {QStringLiteral("name"), CastLink::hostName()},
        {QStringLiteral("description"), QStringLiteral("CastLink native messaging host")},
        {QStringLiteral("path"), QDir::toNativeSeparators(QCoreApplication::applicationFilePath())},
        {QStringLiteral("type"), QStringLiteral("stdio")},
        {QStringLiteral("allowed_origins"), origins}};
    QSaveFile file(path);
    const auto json = QJsonDocument(manifest).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(json) != json.size() || !file.commit())
        return false;
#ifdef Q_OS_WIN
    if (QProcess::execute(QStringLiteral("reg.exe"), {QStringLiteral("add"), registry + CastLink::hostName(),
        QStringLiteral("/ve"), QStringLiteral("/t"), QStringLiteral("REG_SZ"), QStringLiteral("/d"),
        QDir::toNativeSeparators(path), QStringLiteral("/f")}) != 0)
        return false;
#endif
    return true;
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Agundur"));
    app.setApplicationName(QStringLiteral(CASTLINK_APP_TITLE));
    const auto args = app.arguments();
    if (args.size() == 4 && args.at(1) == QStringLiteral("--register")) {
        const bool ok = registerHost(args.at(2), args.at(3));
        if (!ok)
            std::fputs("Native host registration failed. Check the browser and extension ID.\n", stderr);
        return ok ? 0 : 1;
    }
#ifdef Q_OS_WIN
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    quint32 size = 0;
    auto response = CastLink::response(false, QStringLiteral("Invalid native message."));
    if (std::fread(&size, 1, sizeof(size), stdin) == sizeof(size) && size && size <= CastLink::MaxMessage) {
        QByteArray data(size, Qt::Uninitialized);
        if (std::fread(data.data(), 1, size, stdin) == size)
            response = forward(CastLink::parse(data));
    }
    const auto frame = CastLink::frame(response);
    std::fwrite(frame.constData(), 1, size_t(frame.size()), stdout);
    std::fflush(stdout);
    return 0;
}
