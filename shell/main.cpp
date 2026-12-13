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
// Pins the window to a screen edge and reserves its space so other windows
// do not go underneath. Must happen before the window is shown.
void pin(QQuickWindow *window, LayerShellQt::Window::Anchors edges, const QString &scope)
{
    auto *layer = LayerShellQt::Window::get(window);
    layer->setLayer(LayerShellQt::Window::LayerTop);
    layer->setAnchors(edges);
    layer->setExclusiveZone(window->height());
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layer->setScope(scope);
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
    using W = LayerShellQt::Window;
    pin(topBar, W::Anchors(W::AnchorTop | W::AnchorLeft | W::AnchorRight), QStringLiteral("freesbee-top-bar"));
    pin(bottomBar, W::Anchors(W::AnchorBottom | W::AnchorLeft | W::AnchorRight), QStringLiteral("freesbee-bottom-bar"));
#else
    // Development mode: plain windows, placed by hand.
    topBar->setPosition(screen.topLeft());
    bottomBar->setPosition(screen.left(), screen.bottom() - bottomBar->height() + 1);
#endif

    topBar->show();
    bottomBar->show();

    return app.exec();
}
