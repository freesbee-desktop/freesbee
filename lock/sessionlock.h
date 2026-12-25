#pragma once

#include <QObject>
#include <QPointer>
#include <QSize>

#include <QtWaylandClient/private/qwaylandshellintegration_p.h>
#include <QtWaylandClient/private/qwaylandshellsurface_p.h>

#include "qwayland-ext-session-lock-v1.h"

class QWindow;

namespace Freesbee::Lock {

class SessionLock;

// ext-session-lock-v1 as a Qt shell integration: a window given to
// SessionLock::attach() becomes a lock surface on its screen instead of an
// ordinary toplevel, so the lock screen is plain QML.
//
// While locked, the compositor shows nothing but lock surfaces and sends input
// only to them. If this process dies before unlocking, the session stays
// locked (the protocol requires it): a new freesbee-lock can take over.
class LockManager : public QtWaylandClient::QWaylandShellIntegrationTemplate<LockManager>,
                    public QtWayland::ext_session_lock_manager_v1
{
public:
    LockManager();
    ~LockManager() override;

    QtWaylandClient::QWaylandShellSurface *createShellSurface(QtWaylandClient::QWaylandWindow *window) override;

    void setLock(SessionLock *lock) { m_lock = lock; }

private:
    QPointer<SessionLock> m_lock;
};

// The lock itself. lock() asks the compositor; locked() says the screens are
// covered (only then is it safe to suspend); finished() says the compositor
// refused, or ended the lock. unlock() ends it.
class SessionLock : public QObject, public QtWayland::ext_session_lock_v1
{
    Q_OBJECT

public:
    explicit SessionLock(QObject *parent = nullptr);
    ~SessionLock() override;

    // False when the compositor has no ext-session-lock (not Wayland, or a
    // compositor without it): nothing can be locked.
    bool available() const;

    bool lock();
    void unlock();
    bool isLocked() const { return m_locked; }

    // Makes a (not yet shown) window this lock's surface on its screen.
    void attach(QWindow *window);

    LockManager *manager() const { return m_manager.get(); }

signals:
    void locked();
    void finished();

protected:
    void ext_session_lock_v1_locked() override;
    void ext_session_lock_v1_finished() override;

private:
    std::unique_ptr<LockManager> m_manager;
    bool m_locked = false;
};

// One screen's lock surface: sized by the compositor (the whole output).
class LockSurface : public QtWaylandClient::QWaylandShellSurface,
                    public QtWayland::ext_session_lock_surface_v1
{
public:
    LockSurface(SessionLock *lock, QtWaylandClient::QWaylandWindow *window);
    ~LockSurface() override;

    bool isExposed() const override { return m_configured; }
    // No empty commit when the role is given (xdg and layer surfaces want
    // one; a lock surface must not be committed without a buffer).
    bool commitSurfaceRole() const override { return false; }
    void applyConfigure() override;
    void setWindowGeometry(const QRect &) override {}

protected:
    void ext_session_lock_surface_v1_configure(uint32_t serial, uint32_t width, uint32_t height) override;

private:
    QSize m_pending;
    bool m_configured = false;
};

} // namespace Freesbee::Lock
