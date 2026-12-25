#include "idle.h"

#include "system.h"

#include <freesbee/freesbeesettings.h>
#include <power.h>

#include <QGuiApplication>
#include <QScreen>

#include <vector>

#ifdef FREESBEE_HAVE_WAYLAND
#include <QtGui/qguiapplication_platform.h>
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
#include <QtGui/qscreen_platform.h>  // QNativeInterface::QWaylandScreen (checked in 6.9)
#define FREESBEE_HAVE_SCREEN_OUTPUT
#endif
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

#include <functional>

#include "qwayland-ext-idle-notify-v1.h"
#include "qwayland-wlr-output-power-management-unstable-v1.h"

namespace {

wl_seat *seat()
{
    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    return wayland ? wayland->seat() : nullptr;
}

class Notifier : public QWaylandClientExtensionTemplate<Notifier>, public QtWayland::ext_idle_notifier_v1
{
public:
    Notifier() : QWaylandClientExtensionTemplate(1) {}
    using QWaylandClientExtension::initialize;
    ~Notifier() override
    {
        if (isActive())
            destroy();
    }
};

// Idle after `timeout` ms without input, then active again.
class Notification : public QtWayland::ext_idle_notification_v1
{
public:
    Notification(::ext_idle_notification_v1 *object, std::function<void()> idled, std::function<void()> resumed)
        : ext_idle_notification_v1(object), m_idled(std::move(idled)), m_resumed(std::move(resumed)) {}
    ~Notification() override { destroy(); }

protected:
    void ext_idle_notification_v1_idled() override { m_idled(); }
    void ext_idle_notification_v1_resumed() override { m_resumed(); }

private:
    std::function<void()> m_idled, m_resumed;
};

class PowerManager : public QWaylandClientExtensionTemplate<PowerManager>,
                     public QtWayland::zwlr_output_power_manager_v1
{
public:
    PowerManager() : QWaylandClientExtensionTemplate(1) {}
    using QWaylandClientExtension::initialize;
    ~PowerManager() override
    {
        if (isActive())
            destroy();
    }
};

class OutputPower : public QtWayland::zwlr_output_power_v1
{
public:
    explicit OutputPower(::zwlr_output_power_v1 *object) : zwlr_output_power_v1(object) {}
    ~OutputPower() override
    {
        if (!m_failed)
            destroy();
    }

protected:
    // The output went away, or the compositor will not: nothing to undo.
    void zwlr_output_power_v1_failed() override
    {
        m_failed = true;
        destroy();
    }

private:
    bool m_failed = false;
};

} // namespace

struct Idle::Private
{
    Notifier notifier;
    PowerManager power;
    std::unique_ptr<Notification> displays, suspend;
    std::vector<std::unique_ptr<OutputPower>> off;  // screens turned off by us
    int displaysAfter = -1, suspendAfter = -1;      // minutes, as applied
};

#else

struct Idle::Private
{
};

#endif

namespace {

namespace Defaults = Freesbee::Power::Idle;

int minutes(const char *key, int fallback)
{
    return qMax(0, Freesbee::Settings::instance()->value(QString::fromLatin1(key), fallback).toInt());
}

} // namespace

Idle::Idle(System *system, QObject *parent)
    : QObject(parent)
    , m_system(system)
    , d(std::make_unique<Private>())
{
#ifdef FREESBEE_HAVE_WAYLAND
    d->notifier.initialize();
    d->power.initialize();
    connect(&d->notifier, &QWaylandClientExtension::activeChanged, this, &Idle::apply);
    connect(Freesbee::Settings::instance(), &Freesbee::Settings::changed, this, &Idle::apply);
    // Plugging in or out changes the times.
    connect(system, &System::changed, this, &Idle::apply);
    apply();
#endif
}

Idle::~Idle() = default;

void Idle::apply()
{
#ifdef FREESBEE_HAVE_WAYLAND
    const bool onAC = m_system->onAC() || m_system->battery() < 0;  // no battery: a desktop, always plugged in
    const int displaysAfter = onAC ? minutes(Defaults::displayOffACKey, Defaults::displayOffAC)
                                   : minutes(Defaults::displayOffBatteryKey, Defaults::displayOffBattery);
    const int suspendAfter = !m_system->canSuspend() ? 0
                           : onAC ? minutes(Defaults::suspendACKey, Defaults::suspendAC)
                                  : minutes(Defaults::suspendBatteryKey, Defaults::suspendBattery);
    if (!d->notifier.isActive() || !seat())
        return;
    // Asking again restarts the count, so only when the times change.
    if (displaysAfter != d->displaysAfter) {
        d->displaysAfter = displaysAfter;
        // The old notification takes its "resumed" with it: screens it turned
        // off (the charger plugged in meanwhile) come back on now.
        active();
        d->displays.reset();
        if (displaysAfter > 0)
            d->displays = std::make_unique<Notification>(
                d->notifier.get_idle_notification(uint32_t(displaysAfter) * 60 * 1000, seat()),
                [this] { displaysIdle(); }, [this] { active(); });
    }
    if (suspendAfter != d->suspendAfter) {
        d->suspendAfter = suspendAfter;
        d->suspend.reset();
        if (suspendAfter > 0)
            d->suspend = std::make_unique<Notification>(
                d->notifier.get_idle_notification(uint32_t(suspendAfter) * 60 * 1000, seat()),
                [this] { suspendIdle(); }, [this] { active(); });
    }
#endif
}

void Idle::displaysIdle()
{
#ifdef FREESBEE_HAVE_WAYLAND
    if (Freesbee::Settings::instance()
            ->value(QString::fromLatin1(Defaults::lockOnDisplayOffKey), Defaults::lockOnDisplayOff)
            .toBool())
        m_system->lock();
#ifdef FREESBEE_HAVE_SCREEN_OUTPUT
    if (!d->power.isActive() || !d->off.empty())
        return;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        auto *wayland = screen->nativeInterface<QNativeInterface::QWaylandScreen>();
        if (!wayland || !wayland->output())
            continue;
        auto power = std::make_unique<OutputPower>(d->power.get_output_power(wayland->output()));
        power->set_mode(QtWayland::zwlr_output_power_v1::mode_off);
        d->off.push_back(std::move(power));
    }
#endif
#endif
}

void Idle::suspendIdle()
{
    // Locks first (freesbee-lock --suspend).
    m_system->suspend();
}

void Idle::active()
{
#ifdef FREESBEE_HAVE_WAYLAND
    for (const auto &power : d->off) {
        if (power->isInitialized())
            power->set_mode(QtWayland::zwlr_output_power_v1::mode_on);
    }
    d->off.clear();
#endif
}
