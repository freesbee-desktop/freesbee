#include "workspaces.h"

#ifdef FREESBEE_HAVE_WAYLAND
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

#include <algorithm>
#include <functional>
#include <vector>

#include "qwayland-ext-workspace-v1.h"

namespace {

class Workspace : public QtWayland::ext_workspace_handle_v1
{
public:
    explicit Workspace(::ext_workspace_handle_v1 *handle) : ext_workspace_handle_v1(handle) {}
    ~Workspace() override { destroy(); }

    QString name;
    uint32_t state = 0;
    bool removed = false;

protected:
    void ext_workspace_handle_v1_name(const QString &value) override { name = value; }
    void ext_workspace_handle_v1_state(uint32_t value) override { state = value; }
    void ext_workspace_handle_v1_removed() override { removed = true; }
};

// Groups (one per set of outputs) are not used yet, but their events must
// have a listener, and they must be destroyed when removed.
class Group : public QtWayland::ext_workspace_group_handle_v1
{
public:
    explicit Group(::ext_workspace_group_handle_v1 *handle) : ext_workspace_group_handle_v1(handle) {}
    ~Group() override { destroy(); }
    bool removed = false;

protected:
    void ext_workspace_group_handle_v1_removed() override { removed = true; }
};

class Manager : public QWaylandClientExtensionTemplate<Manager>,
                public QtWayland::ext_workspace_manager_v1
{
public:
    Manager() : QWaylandClientExtensionTemplate(1) {}
    using QWaylandClientExtension::initialize;  // protected in Qt
    ~Manager() override
    {
        if (isActive() && !m_finished)
            stop();
    }

    std::function<void(::ext_workspace_group_handle_v1 *)> onGroup;
    std::function<void(::ext_workspace_handle_v1 *)> onWorkspace;
    std::function<void()> onDone;

protected:
    void ext_workspace_manager_v1_workspace_group(::ext_workspace_group_handle_v1 *group) override
    {
        if (onGroup)
            onGroup(group);
    }
    void ext_workspace_manager_v1_workspace(::ext_workspace_handle_v1 *workspace) override
    {
        if (onWorkspace)
            onWorkspace(workspace);
    }
    void ext_workspace_manager_v1_done() override
    {
        if (onDone)
            onDone();
    }
    void ext_workspace_manager_v1_finished() override { m_finished = true; }

private:
    bool m_finished = false;
};

} // namespace

struct Workspaces::Private
{
    Manager manager;
    std::vector<std::unique_ptr<Group>> groups;
    std::vector<std::unique_ptr<Workspace>> all;   // in the order announced
    QStringList names;
    int current = -1;
    std::vector<Workspace *> shown;                 // not hidden, by index
};

Workspaces::Workspaces(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    connect(&d->manager, &QWaylandClientExtension::activeChanged, this, &Workspaces::availableChanged);
    d->manager.onGroup = [this](::ext_workspace_group_handle_v1 *g) {
        d->groups.push_back(std::make_unique<Group>(g));
    };
    d->manager.onWorkspace = [this](::ext_workspace_handle_v1 *w) {
        d->all.push_back(std::make_unique<Workspace>(w));
    };
    // State is atomic: apply it all on done.
    d->manager.onDone = [this] {
        auto gone = [](const auto &p) { return p->removed; };
        d->all.erase(std::remove_if(d->all.begin(), d->all.end(), gone), d->all.end());
        d->groups.erase(std::remove_if(d->groups.begin(), d->groups.end(), gone), d->groups.end());

        QStringList names;
        int current = -1;
        d->shown.clear();
        for (const auto &w : d->all) {
            if (w->state & QtWayland::ext_workspace_handle_v1::state_hidden)
                continue;
            if (w->state & QtWayland::ext_workspace_handle_v1::state_active)
                current = int(d->shown.size());
            d->shown.push_back(w.get());
            names << w->name;
        }
        if (names != d->names || current != d->current) {
            const bool wasAvailable = available();
            d->names = names;
            d->current = current;
            emit changed();
            if (available() != wasAvailable)
                emit availableChanged();
        }
    };
    d->manager.initialize();
}

Workspaces::~Workspaces() = default;

bool Workspaces::available() const { return d->manager.isActive() && !d->names.isEmpty(); }
QStringList Workspaces::names() const { return d->names; }
int Workspaces::current() const { return d->current; }

void Workspaces::activate(int index)
{
    if (index < 0 || index >= int(d->shown.size()))
        return;
    d->shown[index]->activate();
    d->manager.commit();
}

#else // no Qt Wayland client

struct Workspaces::Private {};

Workspaces::Workspaces(QObject *parent) : QObject(parent), d(std::make_unique<Private>()) {}
Workspaces::~Workspaces() = default;
bool Workspaces::available() const { return false; }
QStringList Workspaces::names() const { return {}; }
int Workspaces::current() const { return -1; }
void Workspaces::activate(int) {}

#endif
