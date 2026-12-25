#include "sessionlock.h"

#include <QGuiApplication>
#include <QScreen>
#include <QWindow>

#include <QtWaylandClient/private/qwaylandscreen_p.h>
#include <QtWaylandClient/private/qwaylandwindow_p.h>

#include <wayland-client.h>

namespace Freesbee::Lock {

using QtWaylandClient::QWaylandShellSurface;
using QtWaylandClient::QWaylandWindow;

static void roundtrip()
{
    if (auto *app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>())
        wl_display_roundtrip(app->display());
}

// ------------------------------------------------------------ LockManager

LockManager::LockManager()
    : QWaylandShellIntegrationTemplate<LockManager>(1)
{
    // The compositor's globals are already known: this binds at once when
    // it offers ext_session_lock_manager_v1.
    QWaylandClientExtension::initialize();
}

LockManager::~LockManager()
{
    if (isInitialized())
        destroy();
}

QWaylandShellSurface *LockManager::createShellSurface(QWaylandWindow *window)
{
    if (!m_lock)
        return nullptr;
    return new LockSurface(m_lock, window);
}

// ------------------------------------------------------------ SessionLock

SessionLock::SessionLock(QObject *parent)
    : QObject(parent)
    , m_manager(std::make_unique<LockManager>())
{
    m_manager->setLock(this);
}

SessionLock::~SessionLock()
{
    // Not unlocked on purpose (a crash, a kill): the session stays locked.
    // Destroying the lock object without unlock_and_destroy is a protocol
    // error while locked, so only tidy up when it never locked.
    if (isInitialized() && !m_locked)
        destroy();
}

bool SessionLock::available() const
{
    return m_manager->isActive();
}

bool SessionLock::lock()
{
    if (!available() || isInitialized())
        return false;
    init(m_manager->lock());
    return true;
}

void SessionLock::unlock()
{
    if (!isInitialized())
        return;
    if (m_locked)
        unlock_and_destroy();
    else
        destroy();
    m_locked = false;
    roundtrip();
}

void SessionLock::attach(QWindow *window)
{
    // Qt moves a window to the screen under its geometry when it is created:
    // put it on its own screen first, or every window ends up on the first
    // one (and a second lock surface for one output is a protocol error).
    if (QScreen *screen = window->screen())
        window->setGeometry(screen->geometry());
    window->create();
    auto *waylandWindow = dynamic_cast<QWaylandWindow *>(window->handle());
    if (waylandWindow)
        waylandWindow->setShellIntegration(m_manager.get());
}

void SessionLock::ext_session_lock_v1_locked()
{
    m_locked = true;
    emit locked();
}

void SessionLock::ext_session_lock_v1_finished()
{
    // Refused (another client holds the lock) or ended by the compositor.
    m_locked = false;
    destroy();
    emit finished();
}

// ------------------------------------------------------------ LockSurface

// The output of the screen the window was put on (setScreen). Not
// waylandScreen(), which follows the outputs the surface entered: none yet.
static ::wl_output *outputOf(QWaylandWindow *window)
{
    QScreen *screen = window->window()->screen();
    if (auto *waylandScreen = screen ? dynamic_cast<QtWaylandClient::QWaylandScreen *>(screen->handle()) : nullptr)
        return waylandScreen->output();
    return window->waylandScreen()->output();
}

LockSurface::LockSurface(SessionLock *lock, QWaylandWindow *window)
    : QWaylandShellSurface(window)
    , QtWayland::ext_session_lock_surface_v1(lock->get_lock_surface(window->wlSurface(), outputOf(window)))
{
}

LockSurface::~LockSurface()
{
    destroy();
}

void LockSurface::ext_session_lock_surface_v1_configure(uint32_t serial, uint32_t width, uint32_t height)
{
    ack_configure(serial);
    m_pending = QSize(int(width), int(height));
    if (!m_configured) {
        m_configured = true;
        window()->resizeFromApplyConfigure(m_pending);
        window()->updateExposure();
    } else {
        window()->applyConfigureWhenPossible();
    }
}

void LockSurface::applyConfigure()
{
    window()->resizeFromApplyConfigure(m_pending);
}

} // namespace Freesbee::Lock
