#include <QGuiApplication>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <QScreen>
#include <QTimer>

#include <freesbee/application.h>
#include <freesbee/freesbeesettings.h>

#include "desktopentries.h"
#include "displays.h"
#include "labwcconfig.h"
#include "desktopfolder.h"
#include "idle.h"
#include "notifications.h"
#include "devicesounds.h"
#include "shellsounds.h"
#include "sounds.h"
#include "tray.h"
#include "mediaplayers.h"
#include "updatechecker.h"
#include "system.h"
#include "windows.h"
#include "workspaces.h"

#ifdef FREESBEE_HAVE_LAYERSHELL
#include <LayerShellQt/Window>
#endif

namespace {

QQuickWindow *load(QQmlApplicationEngine &engine, const char *component)
{
    const auto before = engine.rootObjects().size();
    engine.loadFromModule("Freesbee.Shell", component);
    if (engine.rootObjects().size() == before)
        return nullptr;
    return qobject_cast<QQuickWindow *>(engine.rootObjects().constLast());
}

#ifdef FREESBEE_HAVE_LAYERSHELL
using Layer = LayerShellQt::Window;

// Puts the window on a layer-shell layer, attached to the given screen edges.
// A positive exclusive zone reserves that much space at the edge, so other
// windows do not go underneath; 0 keeps the window out of the space others
// reserved; -1 covers the whole screen, even that space.
// Must happen before the window is shown.
void pin(QQuickWindow *window, Layer::Layer layer, Layer::Anchors edges, int exclusiveZone,
         const QString &scope,
         Layer::KeyboardInteractivity keyboard = Layer::KeyboardInteractivityNone)
{
    auto *surface = Layer::get(window);
    surface->setLayer(layer);
    surface->setAnchors(edges);
    surface->setExclusiveZone(exclusiveZone);
    surface->setKeyboardInteractivity(keyboard);
    surface->setScope(scope);
}
#endif

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-shell"));
    app.setOrganizationName(QStringLiteral("freesbee"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    // The tray's icons, which apps send as names or pixels (Tray).
    engine.addImageProvider(QStringLiteral("tray"), Tray::imageProvider());

    // The installed apps, before any window reads them (Apps.qml).
    engine.singletonInstance<DesktopEntries *>("Freesbee.Shell", "DesktopEntries")->scan();
    // And what the desktop shows (the desktop folder, Home, Trash).
    engine.singletonInstance<DesktopFolder *>("Freesbee.Shell", "DesktopFolder")->scan();

    // Windows keeps track of which workspace each window is on.
    auto *windows = engine.singletonInstance<Windows *>("Freesbee.Shell", "Windows");
    auto *workspaces = engine.singletonInstance<Workspaces *>("Freesbee.Shell", "Workspaces");
    QObject::connect(workspaces, &Workspaces::changed, windows,
                     [windows, workspaces] { windows->setCurrentWorkspace(workspaces->current()); });

    QQuickWindow *topBar = load(engine, "TopBar");
    QQuickWindow *bottomBar = load(engine, "BottomBar");
    // Hidden until the Apps button opens it (ShellState.appGridOpen).
    QQuickWindow *appGrid = load(engine, "AppGridWindow");
    // Hidden until a top bar menu or panel opens (ShellState.topExpanded).
    QQuickWindow *topMenus = load(engine, "TopMenus");
    // Hidden until a notification comes or the battery runs low.
    QQuickWindow *banners = load(engine, "NotificationBanners");
    // Hidden until the workspace changes.
    QQuickWindow *workspacePopup = load(engine, "WorkspacePopup");
    if (!topBar || !bottomBar || !appGrid || !topMenus || !banners || !workspacePopup)
        return 1;

    const QRect screen = app.primaryScreen()->geometry();
    topBar->setWidth(screen.width());
    bottomBar->setWidth(screen.width());

#ifdef FREESBEE_HAVE_LAYERSHELL
    const auto top = Layer::Anchors(Layer::AnchorTop | Layer::AnchorLeft | Layer::AnchorRight);
    const auto bottom = Layer::Anchors(Layer::AnchorBottom | Layer::AnchorLeft | Layer::AnchorRight);
    pin(topBar, Layer::LayerTop, top, topBar->height(), QStringLiteral("freesbee-top-bar"));
    pin(bottomBar, Layer::LayerTop, bottom, bottomBar->height(), QStringLiteral("freesbee-bottom-bar"));
    // Between the bars, with the keyboard while open.
    appGrid->setGeometry(screen);
    pin(appGrid, Layer::LayerTop, Layer::Anchors(top | Layer::AnchorBottom), 0,
        QStringLiteral("freesbee-app-grid"), Layer::KeyboardInteractivityExclusive);
    // Over everything, bars included, without the keyboard: taking it would
    // take focus from the app whose menus are open.
    topMenus->setGeometry(screen);
    pin(topMenus, Layer::LayerOverlay, Layer::Anchors(top | Layer::AnchorBottom), -1,
        QStringLiteral("freesbee-top-menus"));
    // In the top right corner under the top bar, over windows, no keyboard.
    pin(banners, Layer::LayerOverlay, Layer::Anchors(Layer::AnchorTop | Layer::AnchorRight), 0,
        QStringLiteral("freesbee-notifications"));
    Layer::get(banners)->setMargins(QMargins(0, 8, 12, 0));
    // In the middle of the screen (no edges), over windows, no keyboard.
    pin(workspacePopup, Layer::LayerOverlay, Layer::Anchors(), 0,
        QStringLiteral("freesbee-workspace-popup"));

    // The desktop (wallpaper and shortcuts) behind every window. Only with
    // layer-shell: inside another desktop it would cover everything.
    QQuickWindow *desktop = load(engine, "Desktop");
    if (!desktop)
        return 1;
    desktop->setGeometry(screen);
    desktop->setProperty("topInset", topBar->height());
    desktop->setProperty("bottomInset", bottomBar->height());
    pin(desktop, Layer::LayerBackground, Layer::Anchors(top | Layer::AnchorBottom), -1,
        QStringLiteral("freesbee-desktop"));
    desktop->show();
#else
    // Development mode: plain windows, placed by hand.
    topBar->setPosition(screen.topLeft());
    bottomBar->setPosition(screen.left(), screen.bottom() - bottomBar->height() + 1);
    appGrid->setGeometry(screen.left(), screen.top() + topBar->height(), screen.width(),
                         screen.height() - topBar->height() - bottomBar->height());
    topMenus->setGeometry(screen);
    banners->setPosition(screen.right() - banners->width() - 12,
                                screen.top() + topBar->height() + 8);
    workspacePopup->setPosition(screen.center() - QPoint(workspacePopup->width() / 2,
                                                         workspacePopup->height() / 2));
#endif

    topBar->show();
    bottomBar->show();

    // For screenshots and the smoke test: --app-grid opens the app grid at
    // start, --quick-settings and --calendar the top bar's panels,
    // --workspace-popup keeps the workspace popup on screen (on workspace 2).
    const QStringList args = app.arguments();
    QObject *state = engine.singletonInstance<QObject *>("Freesbee.Shell", "ShellState");
    if (args.contains(QStringLiteral("--app-grid")))
        state->setProperty("appGridOpen", true);
    if (args.contains(QStringLiteral("--quick-settings")))
        QMetaObject::invokeMethod(state, "togglePanel", QVariant(QStringLiteral("quickSettings")));
    else if (args.contains(QStringLiteral("--calendar")))
        QMetaObject::invokeMethod(state, "togglePanel", QVariant(QStringLiteral("calendar")));
    if (args.contains(QStringLiteral("--workspace-popup"))) {
        workspacePopup->setProperty("held", true);
        QMetaObject::invokeMethod(workspacePopup, "flash", QVariant(1));
    }

    // Under labwc: when settings change (Settings → Keyboard, say), write
    // labwc's configuration again and have labwc reload it. Settings changes
    // come in bursts (a slider), so wait for them to settle.
    QTimer labwcConfig;
    if (!qEnvironmentVariableIsEmpty("LABWC_PID")) {
        labwcConfig.setSingleShot(true);
        labwcConfig.setInterval(300);
        QObject::connect(&labwcConfig, &QTimer::timeout, [] {
            QString error;
            switch (Freesbee::LabwcConfig::write(Freesbee::LabwcConfig::templateDir(),
                                                 Freesbee::LabwcConfig::outputDir(), &error)) {
            case Freesbee::LabwcConfig::Result::Written:
                Freesbee::LabwcConfig::reconfigure();
                break;
            case Freesbee::LabwcConfig::Result::Failed:
                qWarning("freesbee: labwc configuration: %s", qPrintable(error));
                break;
            case Freesbee::LabwcConfig::Result::Unchanged:
                break;
            }
        });
        QObject::connect(Freesbee::Settings::instance(), &Freesbee::Settings::changed, &labwcConfig,
                         qOverload<>(&QTimer::start));

        // Apps that are not Freesbee's take light or dark, the icon theme and
        // the font from GSettings (freesbee-gtk-settings): set at login, and
        // again when dark mode changes. Detached: it runs gsettings a few times.
        const auto gtkSettings = [] {
            QProcess::startDetached(QStringLiteral("freesbee-gtk-settings"),
                                    {Freesbee::Settings::instance()->darkMode() ? QStringLiteral("dark")
                                                                                : QStringLiteral("light")});
        };
        gtkSettings();
        QObject::connect(Freesbee::Settings::instance(), &Freesbee::Settings::darkModeChanged, &labwcConfig,
                         gtkSettings);
    }

    // Screens: apply the setup saved in Settings → Displays for the screens
    // connected now, at login and whenever one is plugged in or out.
    Freesbee::Displays displays;
    QObject::connect(&displays, &Freesbee::Displays::screensChanged, &displays, [&displays] {
        displays.restore();
    });

    // org.freedesktop.Notifications on the session bus: apps' notifications
    // show as banners (NotificationBanners) and in the center under the clock.
    auto *notifications = engine.singletonInstance<Notifications *>("Freesbee.Shell", "Notifications");
    notifications->start();
    // Sounds: notifications, the volume, the charger, the low battery, USB
    // devices (Nectar, share/sounds/nectar). Previews stay silent.
    Sounds::instance()->start();
    DeviceSounds deviceSounds;
    deviceSounds.start();
    // Apps' sounds, by name over D-Bus (Freesbee::playSound).
    ShellSounds shellSounds;
    shellSounds.start();

    // The system tray: apps' icons in the top bar (StatusNotifierItem).
    engine.singletonInstance<Tray *>("Freesbee.Shell", "Tray")->start();
    // What is playing, for quick settings (MPRIS).
    engine.singletonInstance<MediaPlayers *>("Freesbee.Shell", "MediaPlayers")->start();

    // Screens off, lock and suspend after a while without input (Settings → Energy).
    Idle idle(engine.singletonInstance<System *>("Freesbee.Shell", "System"));
    // A look for updates a day, and which boot environment is running.
    auto *updates = engine.singletonInstance<UpdateChecker *>("Freesbee.Shell", "Updates");
    QObject::connect(updates, &UpdateChecker::found, notifications, [notifications](int count) {
        notifications->post(QObject::tr("Updates"),
                            count == 1 ? QObject::tr("1 update available") : QObject::tr("%1 updates available").arg(count),
                            QObject::tr("Open Settings to see and install them."), QStringLiteral("freesbee-settings"),
                            {QStringLiteral("freesbee-settings"), QStringLiteral("updates")});
    });
    updates->start();

    return app.exec();
}
