#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QScreen>

#include <freesbee/application.h>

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
// windows do not go underneath; -1 covers the whole screen, even the space
// reserved by others. Must happen before the window is shown.
void pin(QQuickWindow *window, Layer::Layer layer, Layer::Anchors edges, int exclusiveZone,
         const QString &scope)
{
    auto *surface = Layer::get(window);
    surface->setLayer(layer);
    surface->setAnchors(edges);
    surface->setExclusiveZone(exclusiveZone);
    surface->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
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

    QQuickWindow *topBar = load(engine, "TopBar");
    QQuickWindow *bottomBar = load(engine, "BottomBar");
    if (!topBar || !bottomBar)
        return 1;

    const QRect screen = app.primaryScreen()->geometry();
    topBar->setWidth(screen.width());
    bottomBar->setWidth(screen.width());

#ifdef FREESBEE_HAVE_LAYERSHELL
    const auto top = Layer::Anchors(Layer::AnchorTop | Layer::AnchorLeft | Layer::AnchorRight);
    const auto bottom = Layer::Anchors(Layer::AnchorBottom | Layer::AnchorLeft | Layer::AnchorRight);
    pin(topBar, Layer::LayerTop, top, topBar->height(), QStringLiteral("freesbee-top-bar"));
    pin(bottomBar, Layer::LayerTop, bottom, bottomBar->height(), QStringLiteral("freesbee-bottom-bar"));

    // The desktop (wallpaper and shortcuts) behind every window. Only with
    // layer-shell: inside another desktop it would cover everything.
    QQuickWindow *desktop = load(engine, "Desktop");
    if (!desktop)
        return 1;
    desktop->setGeometry(screen);
    desktop->setProperty("topInset", topBar->height());
    pin(desktop, Layer::LayerBackground, Layer::Anchors(top | Layer::AnchorBottom), -1,
        QStringLiteral("freesbee-desktop"));
    desktop->show();
#else
    // Development mode: plain windows, placed by hand.
    topBar->setPosition(screen.topLeft());
    bottomBar->setPosition(screen.left(), screen.bottom() - bottomBar->height() + 1);
#endif

    topBar->show();
    bottomBar->show();

    return app.exec();
}
