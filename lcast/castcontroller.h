#pragma once

#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QSettings>
#include <QTimer>
#include <QVariantList>
#include <functional>

class CastController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList devices READ devices NOTIFY discoveryChanged)
    Q_PROPERTY(QString device READ device WRITE setDevice NOTIFY deviceChanged)
    Q_PROPERTY(QString discovery READ discovery NOTIFY discoveryChanged)
    Q_PROPERTY(QString diagnostic READ diagnostic NOTIFY discoveryChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY discoveryChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY playbackChanged)
    Q_PROPERTY(QString message READ message NOTIFY playbackChanged)
    Q_PROPERTY(QString state READ state NOTIFY playbackChanged)
    Q_PROPERTY(double position READ position NOTIFY playbackChanged)
    Q_PROPERTY(double duration READ duration NOTIFY playbackChanged)
    Q_PROPERTY(int volume READ volume NOTIFY playbackChanged)

public:
    explicit CastController(QObject *parent = nullptr);
    ~CastController() override;

    QStringList devices() const { return m_devices.keys(); }
    QString device() const { return m_device; }
    QString discovery() const { return m_discovery; }
    QString diagnostic() const { return m_diagnostic; }
    bool scanning() const { return m_scanning; }
    bool busy() const { return m_busy || m_startTimer.isActive(); }
    QString message() const { return m_message; }
    QString state() const { return m_state; }
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    int volume() const { return m_volume; }

    void setDevice(const QString &name);
    Q_INVOKABLE void scan(bool diagnose = false);
    Q_INVOKABLE bool cast(const QString &source);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void seek(double seconds);
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE QVariantList inputs(const QString &source) const;
    Q_INVOKABLE QString playlistText(const QString &source) const;
    Q_INVOKABLE QString playlistEntry(const QString &source, const QString &entry) const;

signals:
    void discoveryChanged();
    void deviceChanged();
    void playbackChanged();
    void trackFinished();

private:
    using Completion = std::function<void(bool, const QByteArray &, const QString &)>;
    void run(const QStringList &args, Completion done);
    void probeDevice();
    void startCast(const QString &receiver, const QString &source);
    void closeServer();
    void clearPlayback();
    void control(const QStringList &args);
    void poll();
    QString receiver() const;

    QSettings m_settings;
    QJsonObject m_devices;
    QTimer m_pollTimer;
    QTimer m_startTimer;
    QProcess *m_server = nullptr;
    QString m_device;
    QString m_activeReceiver;
    QString m_discovery;
    QString m_diagnostic;
    QString m_message;
    QString m_state;
    bool m_scanning = false;
    bool m_busy = false;
    bool m_polling = false;
    bool m_seenPlayback = false;
    unsigned m_revision = 0;
    double m_position = 0;
    double m_duration = 0;
    int m_volume = -1;
};
