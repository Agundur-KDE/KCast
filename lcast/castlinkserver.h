// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QLocalServer>
#include <QLockFile>
#include <memory>

class CastLinkServer : public QObject
{
public:
    explicit CastLinkServer(QObject *window);

private:
    void acceptConnection();
    std::unique_ptr<QLockFile> m_lock;
    QLocalServer m_server;
    QObject *m_window;
};
