#include <QCommandLineParser>
#include <QGuiApplication>
#include <QHash>
#include <QProcess>
#include <QQmlEngine>
#include <QQuickView>
#include <QScreen>

#include <memory>

#include <freesbee/application.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/wait.h>
#include <unistd.h>

#include "authenticator.h"
#include "sessionlock.h"

using Freesbee::Lock::SessionLock;

// freesbee-lock: locks the screen until the user types their password.
//
// It covers every screen with LockScreen.qml as ext-session-lock-v1 lock
// surfaces: while locked, labwc shows and sends input to nothing else. It
// exits once unlocked. If it dies while locked the session stays locked, and
// running it again takes over.
//
//   freesbee-lock            lock
//   freesbee-lock --suspend  lock, then suspend once the screens are covered
//   freesbee-lock --preview  an ordinary window, any password unlocks
//
// Exit status: 0 unlocked, 1 the compositor refused (already locked), 2 no
// session lock here (not Wayland, or the compositor lacks the protocol), 3 it
// kept crashing.

static bool hasArgument(int argc, char *argv[], const char *name)
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], name) == 0)
            return true;
    }
    return false;
}

// The locker runs in a child process; this one, with no Wayland connection,
// waits for it. A locker that dies of a signal (a crash, a kill) leaves the
// session locked with nothing on screen to unlock it, so another one starts
// and takes over. Returns in the child (true when it is a restart), or exits
// with the locker's status.
static bool supervise()
{
    int restarts = 0;
    std::time_t since = std::time(nullptr);
    bool restarted = false;
    for (;;) {
        const pid_t pid = fork();
        if (pid <= 0)
            return restarted;   // the child, or no fork: lock without a watcher
        int status = 0;
        while (waitpid(pid, &status, 0) < 0) {
            if (errno != EINTR)
                std::exit(3);
        }
        if (WIFEXITED(status))
            std::exit(WEXITSTATUS(status));
        if (std::time(nullptr) - since > 60) {
            since = std::time(nullptr);
            restarts = 0;
        }
        if (++restarts > 10) {
            std::fprintf(stderr, "freesbee-lock: the locker keeps crashing; giving up "
                                 "(the session stays locked: run freesbee-lock again from a console)\n");
            std::exit(3);
        }
        std::fprintf(stderr, "freesbee-lock: the locker died (signal %d), starting it again\n", WTERMSIG(status));
        restarted = true;
    }
}

int main(int argc, char *argv[])
{
    // Before Qt: fork() and threads do not mix.
    bool restarted = false;
    if (!hasArgument(argc, argv, "--preview") && !hasArgument(argc, argv, "--help")
        && !hasArgument(argc, argv, "-h"))
        restarted = supervise();

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-lock"));
    app.setDesktopFileName(QStringLiteral("freesbee-lock"));
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Locks the screen."));
    parser.addHelpOption();
    const QCommandLineOption suspend(QStringLiteral("suspend"), QStringLiteral("Suspend once locked."));
    const QCommandLineOption preview(QStringLiteral("preview"),
                                     QStringLiteral("Show the lock screen in a window; any password unlocks."));
    parser.addOption(suspend);
    parser.addOption(preview);
    parser.process(app);

    const bool previewMode = parser.isSet(preview);

    QQmlEngine engine;
    Freesbee::prepareEngine(engine);

    Authenticator auth;
    auth.setFake(previewMode);

    SessionLock lock;
    if (!previewMode) {
        if (!lock.available()) {
            std::fprintf(stderr, "freesbee-lock: the compositor offers no session lock (ext-session-lock-v1)\n");
            return 2;
        }
        lock.lock();
    }

    QHash<QScreen *, QQuickView *> views;
    auto cover = [&](QScreen *screen) {
        auto *view = new QQuickView(&engine, nullptr);
        view->setScreen(screen);
        view->setColor(QColor(0x0E, 0x1A, 0x27));
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setTitle(QObject::tr("Screen locked"));
        view->setInitialProperties({{QStringLiteral("auth"), QVariant::fromValue(&auth)}});
        view->loadFromModule("Freesbee.Lock", "LockScreen");
        if (previewMode) {
            view->resize(1280, 800);
        } else {
            lock.attach(view);
        }
        view->show();
        views.insert(screen, view);
    };

    QObject::connect(&auth, &Authenticator::succeeded, &app, [&] {
        lock.unlock();
        app.exit(0);
    });

    if (previewMode) {
        cover(QGuiApplication::primaryScreen());
    } else {
        for (QScreen *screen : QGuiApplication::screens())
            cover(screen);
        QObject::connect(&app, &QGuiApplication::screenAdded, &app, cover);
        QObject::connect(&app, &QGuiApplication::screenRemoved, &app, [&](QScreen *screen) {
            if (QQuickView *view = views.take(screen))
                view->deleteLater();
        });
        // Suspend once, and not again when a restarted locker takes over.
        const bool suspendOnce = parser.isSet(suspend) && !restarted;
        auto suspendNow = [] {
            QProcess::startDetached(QStringLiteral("/usr/sbin/acpiconf"), {QStringLiteral("-s"), QStringLiteral("3")});
        };
        auto everLocked = std::make_shared<bool>(false);
        QObject::connect(&lock, &SessionLock::finished, &app, [&app, suspendOnce, suspendNow, everLocked] {
            std::fprintf(stderr, "freesbee-lock: the compositor refused or ended the lock (already locked?)\n");
            // Refused at once because another locker holds the screen: it is
            // locked, so suspending is safe.
            if (suspendOnce && !*everLocked)
                suspendNow();
            app.exit(1);
        });
        QObject::connect(&lock, &SessionLock::locked, &app, [suspendOnce, suspendNow, everLocked] {
            *everLocked = true;
            if (suspendOnce)
                suspendNow();
        });
    }

    const int status = app.exec();
    qDeleteAll(views);
    return status;
}
