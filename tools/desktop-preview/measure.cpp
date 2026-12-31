#include "measure.h"

#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>
#include <QSysInfo>
#include <QTimer>

#include <sys/resource.h>
#include <unistd.h>

#if defined(__FreeBSD__)
#include <sys/sysctl.h>
#include <sys/user.h>
#endif

namespace Measure {

namespace {

QElapsedTimer clock;
QJsonObject startup;

// How long the desktop runs after its first frame before memory is read, so
// delayed work (asynchronous images, timers) is included.
constexpr int settleMs = 1000;

// Resident memory right now, in KiB.
qint64 residentKiB()
{
#if defined(__FreeBSD__)
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid()};
    struct kinfo_proc info;
    size_t size = sizeof(info);
    if (sysctl(mib, 4, &info, &size, nullptr, 0) == 0)
        return qint64(info.ki_rssize) * getpagesize() / 1024;
    return -1;
#else
    // Linux, for development machines: the second field of statm, in pages.
    QFile statm(QStringLiteral("/proc/self/statm"));
    if (!statm.open(QIODevice::ReadOnly))
        return -1;
    const QList<QByteArray> fields = statm.readAll().split(' ');
    return fields.size() > 1 ? fields[1].toLongLong() * getpagesize() / 1024 : -1;
#endif
}

// Peak resident memory, in KiB (ru_maxrss is in KiB on FreeBSD and Linux).
qint64 peakResidentKiB()
{
    struct rusage usage;
    return getrusage(RUSAGE_SELF, &usage) == 0 ? qint64(usage.ru_maxrss) : -1;
}

void countItems(QQuickItem *item, int &items)
{
    ++items;
    for (QQuickItem *child : item->childItems())
        countItems(child, items);
}

void countObjects(QObject *object, QSet<QObject *> &seen)
{
    if (seen.contains(object))
        return;
    seen.insert(object);
    for (QObject *child : object->children())
        countObjects(child, seen);
    if (auto *item = qobject_cast<QQuickItem *>(object)) {
        for (QQuickItem *child : item->childItems())
            countObjects(child, seen);
    }
}

void writeReport(QQmlApplicationEngine &engine, const QString &file)
{
    int items = 0;
    QSet<QObject *> objects;
    for (QObject *root : engine.rootObjects())
        countObjects(root, objects);
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        if (auto *quickWindow = qobject_cast<QQuickWindow *>(window))
            countItems(quickWindow->contentItem(), items);
    }

    QJsonObject report{
        {QStringLiteral("schema"), 1},
        {QStringLiteral("qt"), QString::fromLatin1(qVersion())},
        {QStringLiteral("os"), QSysInfo::prettyProductName()},
        {QStringLiteral("kernel"), QSysInfo::kernelType() + QLatin1Char(' ') + QSysInfo::kernelVersion()},
        {QStringLiteral("arch"), QSysInfo::currentCpuArchitecture()},
        {QStringLiteral("platform"), QGuiApplication::platformName()},
        {QStringLiteral("graphics"), QQuickWindow::sceneGraphBackend().isEmpty()
                                         ? QStringLiteral("default")
                                         : QQuickWindow::sceneGraphBackend()},
        {QStringLiteral("startup_ms"), startup},
        {QStringLiteral("memory_kib"), QJsonObject{
            {QStringLiteral("resident"), residentKiB()},
            {QStringLiteral("peak"), peakResidentKiB()},
        }},
        {QStringLiteral("objects"), QJsonObject{
            {QStringLiteral("qobjects"), int(objects.size())},
            {QStringLiteral("items"), items},
        }},
    };

    QFile out(file);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCritical("freesbee-desktop-preview: cannot write %s", qPrintable(file));
        QCoreApplication::exit(1);
        return;
    }
    out.write(QJsonDocument(report).toJson());
    qInfo("freesbee-desktop-preview: measurements written to %s", qPrintable(file));
    QCoreApplication::quit();
}

} // namespace

void start()
{
    clock.start();
}

void mark(const char *phase)
{
    startup.insert(QLatin1String(phase), double(clock.nsecsElapsed()) / 1e6);
}

void finish(QQmlApplicationEngine &engine, const QString &file)
{
    QQuickWindow *window = nullptr;
    for (QObject *root : engine.rootObjects()) {
        if ((window = qobject_cast<QQuickWindow *>(root)))
            break;
    }
    if (!window) {
        qCritical("freesbee-desktop-preview: --measure needs a window");
        QCoreApplication::exit(1);
        return;
    }

    // The first frame is the end of startup.
    auto *connection = new QMetaObject::Connection;
    *connection = QObject::connect(window, &QQuickWindow::frameSwapped, window,
                                   [connection, &engine, file] {
        QObject::disconnect(*connection);
        delete connection;
        mark("first_frame");
        QTimer::singleShot(settleMs, qGuiApp, [&engine, file] { writeReport(engine, file); });
    });
}

} // namespace Measure
