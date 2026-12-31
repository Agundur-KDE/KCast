// SPDX-License-Identifier: GPL-3.0-or-later
#include "castlinkserver.h"
#include "castlinkprotocol.h"

#include <QLocalSocket>
#include <QStandardPaths>
#include <QTimer>
#include <QVariant>

CastLinkServer::CastLinkServer(QObject *window)
    : m_window(window)
{
    const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory))
        return;
    m_lock = std::make_unique<QLockFile>(QDir(directory).filePath(QStringLiteral("castlink.lock")));
    m_lock->setStaleLockTime(0);
    if (!m_lock->tryLock())
        return;

    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(CastLink::socketName());
    if (!m_server.listen(CastLink::socketName()))
        return;
    connect(&m_server, &QLocalServer::newConnection, this, &CastLinkServer::acceptConnection);
}

void CastLinkServer::acceptConnection()
{
    while (auto *socket = m_server.nextPendingConnection()) {
        socket->setReadBufferSize(CastLink::MaxMessage + 4);
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        QTimer::singleShot(10000, socket, [socket] { socket->disconnectFromServer(); });
        const auto receive = [this, socket] {
            if (socket->bytesAvailable() < 4)
                return;
            const auto size = CastLink::frameSize(socket->peek(4));
            if (!size || size > CastLink::MaxMessage) {
                socket->write(CastLink::frame(CastLink::response(false, QStringLiteral("Invalid request size."))));
                socket->disconnectFromServer();
                return;
            }
            if (socket->bytesAvailable() < size + 4)
                return;
            socket->read(4);
            const auto url = CastLink::streamUrl(CastLink::parse(socket->read(size)));
            QVariant accepted;
            if (!url.isEmpty())
                QMetaObject::invokeMethod(m_window, "acceptBrowserStream", Q_RETURN_ARG(QVariant, accepted), Q_ARG(QVariant, QVariant(url)));
            const auto ok = accepted.toBool();
            socket->write(CastLink::frame(CastLink::response(ok, QStringLiteral("The application could not accept the stream."))));
            socket->disconnectFromServer();
        };
        connect(socket, &QLocalSocket::readyRead, socket, receive);
        receive();
    }
}
