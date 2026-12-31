#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTimer>

class QSocketNotifier;

// Sounds for USB devices plugged in and taken out (device-added,
// device-removed), from devd(8): its socket, /var/run/devd.seqpacket.pipe,
// open to every user, gives one event a message. Hubs are left out (a dock is
// a hub and what is in it), and so is the moment after the computer wakes,
// when every device attaches again. If devd restarts, this connects again.
class DeviceSounds : public QObject
{
    Q_OBJECT

public:
    explicit DeviceSounds(QObject *parent = nullptr);
    ~DeviceSounds() override;

    void start();

    // The sound for one devd event at `nowMs` (any steady clock), or "":
    //   !system=USB subsystem=DEVICE type=ATTACH ... devclass=0x00 ...
    // ACPI's Suspend and Resume events quiet it, until resumeQuietMs after
    // the resume.
    QString handle(const QByteArray &event, qint64 nowMs);

    static constexpr int resumeQuietMs = 5000;

private:
    void connectToDevd();
    void read();
    void disconnect();

    int m_fd = -1;
    QSocketNotifier *m_notifier = nullptr;
    QTimer m_retry;
    bool m_asleep = false;
    qint64 m_quietUntil = 0;
};
