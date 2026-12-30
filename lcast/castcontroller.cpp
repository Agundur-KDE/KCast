#include "castcontroller.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QUrl>
#include <utility>

namespace {
QString cattExecutable()
{
    const auto program = QStringLiteral("catt");
    const auto onPath = QStandardPaths::findExecutable(program);
    if (!onPath.isEmpty())
        return onPath;

    // A desktop launcher may not inherit the PATH set by pipx in shell startup files.
    const auto userBin = QDir::home().filePath(QStringLiteral(".local/bin"));
    const auto pipxBin = qEnvironmentVariable("PIPX_BIN_DIR", userBin);
    return QStandardPaths::findExecutable(program, {QDir::isAbsolutePath(pipxBin) ? pipxBin : userBin});
}

QString localPath(const QString &source)
{
    const QUrl url(source);
    return url.isLocalFile() ? url.toLocalFile() : source;
}

bool isWebUrl(const QString &source)
{
    const QUrl url(source);
    return url.isValid() && !url.host().isEmpty()
        && (url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https"));
}
}

CastController::CastController(QObject *parent)
    : QObject(parent)
{
    m_pollTimer.setInterval(2000);
    connect(&m_pollTimer, &QTimer::timeout, this, &CastController::poll);
    m_pollTimer.start();
    m_startTimer.setSingleShot(true);
    m_startTimer.setInterval(30000);
    connect(&m_startTimer, &QTimer::timeout, this, [this] {
        closeServer();
        m_message = tr("The receiver did not confirm playback in time.");
        emit playbackChanged();
    });
}

CastController::~CastController()
{
    const auto processes = findChildren<QProcess *>();
    for (auto *process : processes) {
        process->disconnect(this);
        if (process->state() != QProcess::NotRunning) {
            process->kill();
            process->waitForFinished(1000);
        }
    }
}

void CastController::run(const QStringList &args, Completion done)
{
    auto *process = new QProcess(this);
    auto *timeout = new QTimer(process);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, process, [process] {
        process->setProperty("timedOut", true);
        process->kill();
    });
    connect(process, &QProcess::errorOccurred, this, [process, timeout, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        timeout->stop();
        done(false, {}, process->errorString());
        process->deleteLater();
    });
    connect(process, &QProcess::finished, this, [process, timeout, done](int code, QProcess::ExitStatus exit) {
        timeout->stop();
        const auto error = process->property("timedOut").toBool()
            ? tr("The command timed out.") : QString::fromUtf8(process->readAllStandardError()).trimmed();
        done(code == 0 && exit == QProcess::NormalExit, process->readAllStandardOutput(), error);
        process->deleteLater();
    });
    timeout->start(12000);
    process->start(cattExecutable(), args);
}

QString CastController::receiver() const
{
    const auto host = m_devices.value(m_device).toObject().value(QStringLiteral("host")).toString();
    return host.isEmpty() ? m_device : host;
}

void CastController::setDevice(const QString &name)
{
    if (m_device == name || !m_devices.contains(name) || busy())
        return;
    m_device = name;
    m_settings.setValue(QStringLiteral("receiver"), name);
    clearPlayback();
    emit deviceChanged();
    poll();
}

void CastController::scan(bool diagnose)
{
    if (m_scanning || busy())
        return;
    m_diagnostic.clear();
    if (cattExecutable().isEmpty()) {
        m_discovery = tr("catt is missing. Install catt, then scan again.");
        m_diagnostic = m_discovery;
        emit discoveryChanged();
        return;
    }

    m_scanning = true;
    m_discovery = tr("Looking for Chromecasts…");
    m_diagnostic = tr("catt found. Checking local network discovery…");
    emit discoveryChanged();
    run({QStringLiteral("scan"), QStringLiteral("-j")}, [this, diagnose](bool ok, const QByteArray &output, const QString &error) {
        m_scanning = false;
        const auto document = QJsonDocument::fromJson(output);
        if (!ok || !document.isObject()) {
            m_discovery = tr("Device discovery failed.");
            const auto details = error.isEmpty() ? tr("catt did not return a valid device list.") : error.left(1800);
            m_diagnostic = tr("catt found. Discovery failed.\n%1").arg(details);
            emit discoveryChanged();
            return;
        }

        const QString previous = receiver();
        m_devices = document.object();
        const auto names = devices();
        const auto saved = m_settings.value(QStringLiteral("receiver")).toString();
        const auto name = names.contains(m_device) ? m_device
            : (names.contains(saved) ? saved : names.value(0));
        if (m_device != name || receiver() != previous) {
            m_device = name;
            clearPlayback();
            emit deviceChanged();
        }
        if (names.isEmpty())
            m_discovery = tr("No Chromecast responded.");
        else if (names.size() == 1)
            m_discovery = tr("1 Chromecast found.");
        else
            m_discovery = tr("%1 Chromecasts found.").arg(names.size());
        m_diagnostic = tr("catt found. %1").arg(m_discovery);
        if (names.isEmpty())
            m_diagnostic += tr("\nCheck that the Chromecast is awake and on the same local network. Guest Wi-Fi or multicast filtering can prevent discovery.");
        emit discoveryChanged();
        if (diagnose && !names.isEmpty())
            probeDevice();
        poll();
    });
}

void CastController::probeDevice()
{
    const auto deviceInfo = m_devices.value(m_device).toObject();
    const auto host = deviceInfo.value(QStringLiteral("host")).toString();
    if (host.isEmpty())
        return;
    const auto port = deviceInfo.value(QStringLiteral("port")).toInt(8009);
    const auto name = m_device;
    auto *socket = new QTcpSocket(this);
    auto *timeout = new QTimer(socket);
    timeout->setSingleShot(true);
    const auto report = [this, socket, timeout, name, port](bool reachable) {
        if (socket->property("reported").toBool())
            return;
        socket->setProperty("reported", true);
        timeout->stop();
        m_diagnostic += reachable
            ? tr("\n%1 accepted a connection on TCP port %2.").arg(name).arg(port)
            : tr("\nCould not reach %1 on TCP port %2.").arg(name).arg(port);
        emit discoveryChanged();
        socket->deleteLater();
    };
    connect(socket, &QTcpSocket::connected, this, [report] { report(true); });
    connect(socket, &QTcpSocket::errorOccurred, this, [report](QAbstractSocket::SocketError) { report(false); });
    connect(timeout, &QTimer::timeout, this, [report] { report(false); });
    timeout->start(3000);
    socket->connectToHost(host, port);
}

bool CastController::cast(const QString &source)
{
    if (busy() || m_scanning || receiver().isEmpty())
        return false;
    const bool remote = isWebUrl(source);
    const QFileInfo file(localPath(source));
    if (!remote && (!file.isFile() || !file.isReadable())) {
        m_message = tr("Choose a readable file or an HTTP(S) link.");
        emit playbackChanged();
        return false;
    }

    const auto target = receiver();
    const auto input = remote ? source : file.absoluteFilePath();
    m_busy = true;
    m_message = tr("Starting playback…");
    emit playbackChanged();
    if (m_activeReceiver.isEmpty()) {
        startCast(target, input);
    } else {
        run({QStringLiteral("-d"), m_activeReceiver, QStringLiteral("stop")}, [this, target, input](bool ok, const QByteArray &, const QString &) {
            if (!ok) {
                m_busy = false;
                m_message = tr("Could not stop the previous cast. Check the receiver and try again.");
                emit playbackChanged();
                return;
            }
            m_activeReceiver.clear();
            closeServer();
            QTimer::singleShot(750, this, [this, target, input] { startCast(target, input); });
        });
    }
    return true;
}

void CastController::startCast(const QString &target, const QString &source)
{
    clearPlayback();
    m_activeReceiver = target;
    auto *process = new QProcess(this);
    m_server = process;
    // catt may keep serving a local file until we stop or replace the cast.
    // Discard its output, which can include a signed media URL.
    process->setStandardOutputFile(QProcess::nullDevice());
    process->setStandardErrorFile(QProcess::nullDevice());
    const auto finished = [this, process](bool ok) {
        if (m_server == process) {
            m_server = nullptr;
            if (!ok) {
                m_startTimer.stop();
                m_activeReceiver.clear();
                clearPlayback();
                m_message = tr("catt could not start or continue playback. Check the media and the receiver.");
            }
            emit playbackChanged();
            poll();
        }
        process->deleteLater();
    };
    connect(process, &QProcess::finished, this, [finished](int code, QProcess::ExitStatus exit) {
        finished(code == 0 && exit == QProcess::NormalExit);
    });
    connect(process, &QProcess::errorOccurred, this, [finished](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            finished(false);
    });
    // The local HTTP server stays open. Poll receiver status while catt runs.
    m_busy = false;
    m_startTimer.start();
    const QUrl url(source);
    const auto path = url.path();
    const bool hls = isWebUrl(source)
        && (path.endsWith(QStringLiteral(".m3u8"), Qt::CaseInsensitive)
            || path.endsWith(QStringLiteral(".m3u"), Qt::CaseInsensitive));
    const auto catt = cattExecutable();
    if (hls) {
        QFile helper(QStringLiteral(":/cast_hls.py"));
        const auto python = QStandardPaths::findExecutable(QStringLiteral("python3"));
        if (!helper.open(QIODevice::ReadOnly) || python.isEmpty() || catt.isEmpty()) {
            finished(false);
            return;
        }
        process->start(python, {QStringLiteral("-c"), QString::fromUtf8(helper.readAll()),
                                QStringLiteral("--catt"), catt, QStringLiteral("--"), target, source});
    } else {
        process->start(catt, {QStringLiteral("-d"), target, QStringLiteral("cast"), QStringLiteral("--"), source});
    }
    emit playbackChanged();
    poll();
}

void CastController::closeServer()
{
    if (auto *server = std::exchange(m_server, nullptr))
        server->kill();
}

void CastController::clearPlayback()
{
    ++m_revision;
    m_state.clear();
    m_position = 0;
    m_duration = 0;
    m_volume = -1;
    m_seenPlayback = false;
    emit playbackChanged();
}

void CastController::stop()
{
    control({QStringLiteral("stop")});
}

void CastController::togglePause()
{
    control({m_state == QStringLiteral("PAUSED") ? QStringLiteral("play") : QStringLiteral("pause")});
}

void CastController::seek(double seconds)
{
    control({QStringLiteral("seek"), QString::number(qRound(qBound(0., seconds, m_duration)))});
}

void CastController::setVolume(int percent)
{
    control({QStringLiteral("volume"), QString::number(qBound(0, percent, 100))});
}

void CastController::control(const QStringList &args)
{
    const auto target = receiver();
    if (busy() || m_scanning || target.isEmpty())
        return;
    m_busy = true;
    ++m_revision;
    emit playbackChanged();
    run(QStringList{QStringLiteral("-d"), target} + args, [this, target, args](bool ok, const QByteArray &, const QString &) {
        m_busy = false;
        if (!ok) {
            m_message = tr("The receiver did not complete the command.");
        } else {
            m_message.clear();
            if (args.first() == QStringLiteral("stop") && target == m_activeReceiver) {
                m_activeReceiver.clear();
                closeServer();
                clearPlayback();
            }
        }
        emit playbackChanged();
        poll();
    });
}

void CastController::poll()
{
    const auto target = receiver();
    if (target.isEmpty() || m_polling || m_busy)
        return;
    m_polling = true;
    const auto revision = m_revision;
    run({QStringLiteral("-d"), target, QStringLiteral("info"), QStringLiteral("-j")},
        [this, target, revision](bool ok, const QByteArray &output, const QString &) {
        m_polling = false;
        if (!ok || m_busy || revision != m_revision || receiver() != target)
            return;
        const auto info = QJsonDocument::fromJson(output).object();
        if (info.isEmpty())
            return;
        const auto state = info.value(QStringLiteral("player_state")).toString();
        const bool active = state == QStringLiteral("PLAYING") || state == QStringLiteral("PAUSED")
            || state == QStringLiteral("BUFFERING");
        m_position = info.value(QStringLiteral("current_time")).toDouble();
        m_duration = info.value(QStringLiteral("duration")).toDouble();
        m_volume = info.value(QStringLiteral("volume_level")).isDouble()
            ? qRound(info.value(QStringLiteral("volume_level")).toDouble() * 100) : -1;
        m_state = state;
        if (target == m_activeReceiver && active) {
            m_startTimer.stop();
            m_seenPlayback = true;
            if (m_message == tr("Starting playback…"))
                m_message.clear();
        }
        if (target == m_activeReceiver && m_seenPlayback && state == QStringLiteral("IDLE")) {
            const bool finished = info.value(QStringLiteral("idle_reason")).toString() == QStringLiteral("FINISHED");
            m_activeReceiver.clear();
            closeServer();
            m_seenPlayback = false;
            if (finished)
                emit trackFinished();
        }
        emit playbackChanged();
    });
}

QVariantList CastController::inputs(const QString &source) const
{
    if (isWebUrl(source))
        return {source};

    const QFileInfo item(localPath(source));
    QVariantList result;
    if (item.isDir()) {
        static const QStringList extensions = {QStringLiteral("*.mp4"), QStringLiteral("*.mkv"),
            QStringLiteral("*.webm"), QStringLiteral("*.avi"), QStringLiteral("*.m4v"), QStringLiteral("*.mp3"),
            QStringLiteral("*.flac"), QStringLiteral("*.wav"), QStringLiteral("*.ogg"), QStringLiteral("*.m4a"),
            QStringLiteral("*.mov")};
        const auto entries = QDir(item.absoluteFilePath()).entryInfoList(
            extensions, QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
        for (const auto &entry : entries)
            result.append(QUrl::fromLocalFile(entry.absoluteFilePath()).toString());
    } else if (item.isFile() && item.isReadable()) {
        result.append(QUrl::fromLocalFile(item.absoluteFilePath()).toString());
    }
    return result;
}

QString CastController::playlistText(const QString &source) const
{
    QFile file(localPath(source));
    if (!file.open(QIODevice::ReadOnly) || file.size() > 2 * 1024 * 1024)
        return {};
    auto body = QString::fromUtf8(file.readAll());
    if (body.startsWith(QChar::ByteOrderMark))
        body.remove(0, 1);
    return body;
}

QString CastController::playlistEntry(const QString &source, const QString &entry) const
{
    const QUrl url(entry);
    if (url.isLocalFile() || isWebUrl(entry))
        return entry;
    if (!url.scheme().isEmpty())
        return {};
    return QUrl::fromLocalFile(QFileInfo(localPath(source)).dir().absoluteFilePath(entry)).toString();
}
