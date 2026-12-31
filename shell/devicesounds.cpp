#include "devicesounds.h"
#include "sounds.h"

#include <QElapsedTimer>
#include <QSocketNotifier>

#ifdef __FreeBSD__
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#endif

namespace {

// A field's value in a devd event ("!system=USB subsystem=DEVICE ..."):
// "name=value", the value up to a space.
QByteArray field(const QByteArray &event, const QByteArray &name)
{
    const QByteArray text = ' ' + event.mid(1);
    const QByteArray key = ' ' + name + '=';
    const int at = text.indexOf(key);
    if (at < 0)
        return {};
    const int start = at + key.size();
    const int end = text.indexOf(' ', start);
    return text.mid(start, end < 0 ? -1 : end - start);
}

qint64 now()
{
    static QElapsedTimer clock;
    if (!clock.isValid())
        clock.start();
    return clock.elapsed();
}

} // namespace

DeviceSounds::DeviceSounds(QObject *parent)
    : QObject(parent)
{
    m_retry.setInterval(5000);
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &DeviceSounds::connectToDevd);
}

DeviceSounds::~DeviceSounds()
{
    disconnect();
}

void DeviceSounds::start()
{
    connectToDevd();
}

QString DeviceSounds::handle(const QByteArray &event, qint64 nowMs)
{
    if (!event.startsWith('!'))
        return {};
    const QByteArray system = field(event, "system");
    const QByteArray subsystem = field(event, "subsystem");

    if (system == "ACPI") {
        if (subsystem == "Suspend") {
            m_asleep = true;
        } else if (subsystem == "Resume") {
            m_asleep = false;
            m_quietUntil = nowMs + resumeQuietMs;
        }
        return {};
    }
    if (system != "USB" || subsystem != "DEVICE")
        return {};
    if (m_asleep || nowMs < m_quietUntil)
        return {};
    if (field(event, "devclass") == "0x09")   // a hub
        return {};
    const QByteArray type = field(event, "type");
    if (type == "ATTACH")
        return QStringLiteral("device-added");
    if (type == "DETACH")
        return QStringLiteral("device-removed");
    return {};
}

void DeviceSounds::connectToDevd()
{
#ifdef __FreeBSD__
    const int fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0)
        return;
    sockaddr_un address {};
    address.sun_family = AF_UNIX;
    std::strncpy(address.sun_path, "/var/run/devd.seqpacket.pipe", sizeof(address.sun_path) - 1);
    if (::connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0) {
        ::close(fd);
        m_retry.start();
        return;
    }
    m_fd = fd;
    m_notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &DeviceSounds::read);
#endif
}

void DeviceSounds::read()
{
#ifdef __FreeBSD__
    char buffer[8192];
    for (;;) {
        const ssize_t n = recv(m_fd, buffer, sizeof(buffer), 0);
        if (n > 0) {
            const QString name = handle(QByteArray(buffer, int(n)).trimmed(), now());
            if (!name.isEmpty())
                Sounds::instance()->play(name);
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
            return;
        // devd went away (0) or failed: try again in a while.
        disconnect();
        m_retry.start();
        return;
    }
#endif
}

void DeviceSounds::disconnect()
{
    delete m_notifier;
    m_notifier = nullptr;
#ifdef __FreeBSD__
    if (m_fd >= 0)
        ::close(m_fd);
#endif
    m_fd = -1;
}
