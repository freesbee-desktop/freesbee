#include "windows.h"

#include <QGuiApplication>
#include <QTimer>
#include <QVariantMap>

#include <algorithm>
#include <functional>

#ifdef FREESBEE_HAVE_WAYLAND
#include <QtGui/qguiapplication_platform.h>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

#include "qwayland-wlr-foreign-toplevel-management-unstable-v1.h"

namespace {

wl_seat *seat()
{
    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    return wayland ? wayland->seat() : nullptr;
}

// One window. State arrives in several events and is applied on done.
class Toplevel : public QtWayland::zwlr_foreign_toplevel_handle_v1
{
public:
    explicit Toplevel(::zwlr_foreign_toplevel_handle_v1 *handle)
        : zwlr_foreign_toplevel_handle_v1(handle) {}
    ~Toplevel() override { destroy(); }

    QString title, appId;
    bool activated = false, minimized = false, maximized = false;
    bool gainedFocus = false;  // activated in the last done, not before
    int workspace = -1;
    std::function<void()> onDone, onClosed;

protected:
    void zwlr_foreign_toplevel_handle_v1_title(const QString &value) override { m_title = value; }
    void zwlr_foreign_toplevel_handle_v1_app_id(const QString &value) override { m_appId = value; }
    void zwlr_foreign_toplevel_handle_v1_state(wl_array *state) override
    {
        m_activated = m_minimized = m_maximized = false;
        const auto *values = static_cast<const uint32_t *>(state->data);
        for (size_t i = 0; i < state->size / sizeof(uint32_t); ++i) {
            switch (values[i]) {
            case state_activated: m_activated = true; break;
            case state_minimized: m_minimized = true; break;
            case state_maximized: m_maximized = true; break;
            default: break;
            }
        }
    }
    void zwlr_foreign_toplevel_handle_v1_done() override
    {
        title = m_title;
        appId = m_appId;
        gainedFocus = m_activated && !activated;
        activated = m_activated;
        minimized = m_minimized;
        maximized = m_maximized;
        if (onDone)
            onDone();
    }
    void zwlr_foreign_toplevel_handle_v1_closed() override
    {
        if (onClosed)
            onClosed();
    }

private:
    QString m_title, m_appId;
    bool m_activated = false, m_minimized = false, m_maximized = false;
};

class Manager : public QWaylandClientExtensionTemplate<Manager>,
                public QtWayland::zwlr_foreign_toplevel_manager_v1
{
public:
    Manager() : QWaylandClientExtensionTemplate(3) {}
    using QWaylandClientExtension::initialize;  // protected in Qt
    ~Manager() override
    {
        if (isActive() && !m_finished)
            stop();
    }

    std::function<void(::zwlr_foreign_toplevel_handle_v1 *)> onToplevel;

protected:
    void zwlr_foreign_toplevel_manager_v1_toplevel(::zwlr_foreign_toplevel_handle_v1 *handle) override
    {
        if (onToplevel)
            onToplevel(handle);
    }
    void zwlr_foreign_toplevel_manager_v1_finished() override { m_finished = true; }

private:
    bool m_finished = false;
};

} // namespace

struct Windows::Private
{
    struct Window
    {
        int id;
        std::unique_ptr<Toplevel> handle;
    };

    Manager manager;
    std::vector<Window> windows;  // in the order they opened
    QList<int> recent;            // ids, most recently focused last
    QList<int> confirmed;         // hidden by Show Desktop and seen minimized
    int nextId = 1;

    Toplevel *find(int id) const
    {
        for (const auto &w : windows) {
            if (w.id == id)
                return w.handle.get();
        }
        return nullptr;
    }
};

Windows::Windows(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    connect(&d->manager, &QWaylandClientExtension::activeChanged, this, &Windows::availableChanged);
    d->manager.onToplevel = [this](::zwlr_foreign_toplevel_handle_v1 *handle) {
        const int id = d->nextId++;
        auto toplevel = std::make_unique<Toplevel>(handle);
        toplevel->workspace = m_workspace;  // windows open on the current workspace
        toplevel->onDone = [this, id] {
            Toplevel *t = d->find(id);
            if (t && t->activated) {
                d->recent.removeAll(id);
                d->recent.append(id);
            }
            // The workspace may change in the same burst of events, after
            // this one: decide once they are all in.
            if (t && t->gainedFocus)
                QTimer::singleShot(0, this, &Windows::assignFocusedToCurrent);
            update();
        };
        toplevel->onClosed = [this, id] {
            auto &list = d->windows;
            list.erase(std::remove_if(list.begin(), list.end(),
                                      [id](const Private::Window &w) { return w.id == id; }),
                       list.end());
            d->recent.removeAll(id);
            d->confirmed.removeAll(id);
            m_hidden.removeAll(id);
            update();
        };
        d->windows.push_back({id, std::move(toplevel)});
    };
    d->manager.initialize();
}

Windows::~Windows() = default;

bool Windows::available() const { return d->manager.isActive(); }

QVariantList Windows::windows() const
{
    QVariantList list;
    for (const auto &w : d->windows) {
        list << QVariantMap{
            {QStringLiteral("id"), w.id},
            {QStringLiteral("appId"), w.handle->appId},
            {QStringLiteral("title"), w.handle->title},
            {QStringLiteral("activated"), w.handle->activated},
            {QStringLiteral("minimized"), w.handle->minimized},
            {QStringLiteral("maximized"), w.handle->maximized},
            {QStringLiteral("workspace"), w.handle->workspace},
        };
    }
    return list;
}

QStringList Windows::appIds() const
{
    QStringList ids;
    for (const auto &w : d->windows) {
        if (onCurrent(w.handle->workspace) && !w.handle->appId.isEmpty() && !ids.contains(w.handle->appId))
            ids << w.handle->appId;
    }
    return ids;
}

int Windows::activeId() const
{
    for (const auto &w : d->windows) {
        if (w.handle->activated && !w.handle->minimized)
            return w.id;
    }
    return -1;
}

QString Windows::activeAppId() const
{
    const Toplevel *t = d->find(activeId());
    return t ? t->appId : QString();
}

QString Windows::activeTitle() const
{
    const Toplevel *t = d->find(activeId());
    return t ? t->title : QString();
}

bool Windows::activeMaximized() const
{
    const Toplevel *t = d->find(activeId());
    return t && t->maximized;
}

void Windows::activate(int id)
{
    Toplevel *t = d->find(id);
    if (!t)
        return;
    if (t->minimized)
        t->unset_minimized();
    if (wl_seat *s = seat())
        t->activate(s);
}

void Windows::minimize(int id)
{
    if (Toplevel *t = d->find(id))
        t->set_minimized();
}

void Windows::toggleMaximize(int id)
{
    if (Toplevel *t = d->find(id)) {
        if (t->maximized)
            t->unset_maximized();
        else
            t->set_maximized();
    }
}

void Windows::close(int id)
{
    if (Toplevel *t = d->find(id))
        t->close();
}

bool Windows::activateApp(const QString &appId)
{
    QList<int> ids;
    for (const auto &w : d->windows) {
        if (w.handle->appId == appId && onCurrent(w.handle->workspace))
            ids << w.id;
    }
    if (ids.isEmpty())
        return false;

    const int active = activeId();
    if (ids.contains(active)) {
        for (int id : std::as_const(ids))
            minimize(id);
        return true;
    }
    // The most recently focused of the app's windows, or its first one.
    int target = ids.first();
    for (int id : std::as_const(d->recent)) {
        if (ids.contains(id))
            target = id;
    }
    activate(target);
    return true;
}

bool Windows::focusApp(const QString &appId)
{
    int target = -1;
    for (const auto &w : d->windows) {
        if (w.handle->appId == appId && target < 0)
            target = w.id;
    }
    if (target < 0)
        return false;
    for (int id : std::as_const(d->recent)) {
        const Toplevel *t = d->find(id);
        if (t && t->appId == appId)
            target = id;
    }
    activate(target);
    return true;
}

void Windows::toggleShowDesktop()
{
    if (m_desktopShown) {
        const QList<int> hidden = m_hidden;
        m_hidden.clear();
        setDesktopShown(false);
        // In the order they were focused, so the last one ends up on top.
        QList<int> order = hidden;
        std::sort(order.begin(), order.end(), [this](int a, int b) {
            return d->recent.indexOf(a) < d->recent.indexOf(b);
        });
        for (int id : std::as_const(order)) {
            if (Toplevel *t = d->find(id))
                t->unset_minimized();
        }
        if (!order.isEmpty())
            activate(order.last());
        return;
    }
    m_hidden.clear();
    d->confirmed.clear();
    for (const auto &w : d->windows) {
        if (!w.handle->minimized && onCurrent(w.handle->workspace)) {
            m_hidden << w.id;
            w.handle->set_minimized();
        }
    }
    setDesktopShown(true);
}

void Windows::update()
{
    // A window that comes back (focused, opened, restored from the bottom
    // bar) ends Show Desktop; the others stay minimized.
    // Windows it minimized count only once the compositor confirmed it, or
    // the first one confirmed would end it while the others are on the way.
    if (m_desktopShown) {
        bool back = false;
        for (const auto &w : d->windows) {
            if (!onCurrent(w.handle->workspace))
                continue;
            const bool hidden = m_hidden.contains(w.id);
            if (w.handle->minimized) {
                if (hidden && !d->confirmed.contains(w.id))
                    d->confirmed << w.id;
            } else if (!hidden || d->confirmed.contains(w.id)) {
                back = true;
            }
        }
        if (back) {
            m_hidden.clear();
            d->confirmed.clear();
            setDesktopShown(false);
        }
    }
    emit windowsChanged();
}

void Windows::setCurrentWorkspace(int index)
{
    if (index == m_workspace)
        return;
    m_workspace = index;
    // labwc ends Show Desktop on a switch too.
    m_hidden.clear();
    d->confirmed.clear();
    setDesktopShown(false);
    // labwc focuses the topmost window of the new workspace (or nothing) as
    // it switches, possibly before telling us about the switch.
    QTimer::singleShot(0, this, &Windows::assignFocusedToCurrent);
    emit windowsChanged();
}

void Windows::assignFocusedToCurrent()
{
    if (m_workspace < 0)
        return;
    for (const auto &w : d->windows) {
        if (w.handle->activated && !w.handle->minimized && w.handle->workspace != m_workspace) {
            w.handle->workspace = m_workspace;
            emit windowsChanged();
        }
    }
}

#else // no Qt Wayland client: an empty list

struct Windows::Private {};

Windows::Windows(QObject *parent) : QObject(parent), d(std::make_unique<Private>()) {}
Windows::~Windows() = default;
bool Windows::available() const { return false; }
QVariantList Windows::windows() const { return {}; }
QStringList Windows::appIds() const { return {}; }
int Windows::activeId() const { return -1; }
QString Windows::activeAppId() const { return {}; }
QString Windows::activeTitle() const { return {}; }
bool Windows::activeMaximized() const { return false; }
void Windows::activate(int) {}
void Windows::minimize(int) {}
void Windows::toggleMaximize(int) {}
void Windows::close(int) {}
bool Windows::activateApp(const QString &) { return false; }
bool Windows::focusApp(const QString &) { return false; }
void Windows::toggleShowDesktop() {}
void Windows::update() {}
void Windows::setCurrentWorkspace(int index) { m_workspace = index; }
void Windows::assignFocusedToCurrent() {}

#endif

void Windows::setDesktopShown(bool shown)
{
    if (shown == m_desktopShown)
        return;
    m_desktopShown = shown;
    emit desktopShownChanged();
}
