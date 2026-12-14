#include "freesbee/probes.h"
#include "probes_qml.h"
#include "sites.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QQuickWindow>

#include <memory>

namespace Freesbee::Probe {

namespace {

// Only called once a probe is enabled, so a disabled probe never pays for it.
QByteArray appName()
{
    return QCoreApplication::applicationName().toUtf8();
}

} // namespace

void startup(const char *phase)
{
    if (ProbeSites::startupEnabled())
        ProbeSites::startup(appName().constData(), phase);
}

void event(const char *name)
{
    if (ProbeSites::eventEnabled())
        ProbeSites::event(appName().constData(), name);
}

void watchFrames(QQuickWindow *window)
{
    if (!window || window->property("_freesbeeFramesWatched").toBool())
        return;
    window->setProperty("_freesbeeFramesWatched", true);

    // frameSwapped comes from the render thread with the threaded render
    // loop: a direct connection keeps it there, instead of posting an event to
    // the GUI thread for every frame. Only this handler touches its state.
    auto clock = std::make_shared<QElapsedTimer>();
    auto first = std::make_shared<bool>(true);
    QObject::connect(window, &QQuickWindow::frameSwapped, window, [window, clock, first] {
        const qint64 interval = clock->isValid() ? clock->nsecsElapsed() : 0;
        clock->start();
        if (*first) {
            *first = false;
            startup("first-frame");
        }
        if (ProbeSites::frameEnabled())
            ProbeSites::frame(appName().constData(), window->title().toUtf8().constData(), quint64(interval));
    }, Qt::DirectConnection);
}

} // namespace Freesbee::Probe

namespace Freesbee {

void Probes::event(const QString &name)
{
    if (ProbeSites::eventEnabled())
        ProbeSites::event(QCoreApplication::applicationName().toUtf8().constData(), name.toUtf8().constData());
}

void Probes::watch(QQuickWindow *window)
{
    Probe::watchFrames(window);
}

} // namespace Freesbee
