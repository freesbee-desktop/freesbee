#include "system.h"

#include <QDir>
#include <QProcess>

#ifdef __FreeBSD__
#include <sys/types.h>
#include <sys/sysctl.h>
#endif

System::System(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(30 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &System::refresh);
    m_timer.start();
    refresh();
}

void System::refresh()
{
    int value = -1;
#ifdef __FreeBSD__
    // acpi_battery(4): -1 when there is no battery.
    int life = -1;
    size_t size = sizeof(life);
    if (sysctlbyname("hw.acpi.battery.life", &life, &size, nullptr, 0) == 0)
        value = life;
#endif
    if (value != m_battery) {
        m_battery = value;
        emit batteryChanged();
    }
}

bool System::launch(const QString &command)
{
    return run(QProcess::splitCommand(command));
}

bool System::run(const QStringList &argv)
{
    if (argv.isEmpty())
        return false;
    // Apps start in the home directory, not wherever the shell was started.
    return QProcess::startDetached(argv.first(), argv.mid(1), QDir::homePath());
}
