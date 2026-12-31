#include <freesbee/application.h>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// An update's end with Settings closed meanwhile: the window hides instead of
// quitting, and when the install ends (the helper's finished, played here)
// Settings tells it (a notification, to the session bus if there is one) and
// quits.
class TestInstalls : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

private slots:
    void initTestCase()
    {
        qputenv("XDG_CONFIG_HOME", m_dir.path().toLocal8Bit());
    }

    void closedDuringAnInstall()
    {
        QQmlApplicationEngine engine;
        Freesbee::prepareEngine(engine);
        engine.loadFromModule("Freesbee.Settings", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QObject *installs = engine.singletonInstance<QObject *>("Freesbee.Settings", "Installs");
        QObject *helper = engine.singletonInstance<QObject *>("Freesbee.Helper", "SystemHelper");
        QVERIFY(installs && helper);
        QSignalSpy quit(&engine, &QQmlApplicationEngine::quit);

        installs->setProperty("installing", true);
        window->close();
        QVERIFY(!window->isVisible());
        QCOMPARE(installs->property("windowShown").toBool(), false);
        QCOMPARE(quit.size(), 0);

        // Another install's end (Packages) is not this one.
        QMetaObject::invokeMethod(helper, "finished", Q_ARG(QString, QStringLiteral("pkg.install")), Q_ARG(bool, true),
                                  Q_ARG(QString, QString()), Q_ARG(QVariantMap, {}));
        QCOMPARE(quit.size(), 0);

        const QVariantMap data{{QStringLiteral("bootEnvironment"), QStringLiteral("freesbee-2026-12-31-1500")},
                               {QStringLiteral("restart"), true}};
        QMetaObject::invokeMethod(helper, "finished", Q_ARG(QString, QStringLiteral("updates.install")), Q_ARG(bool, true),
                                  Q_ARG(QString, QString()), Q_ARG(QVariantMap, data));
        QCOMPARE(installs->property("installing").toBool(), false);
        QTRY_COMPARE(quit.size(), 1);
    }
};

int main(int argc, char *argv[])
{
    QList<char *> args(argv, argv + argc);
    char page[] = "updates";
    args.insert(1, page);
    int count = int(args.size());
    QGuiApplication app(count, args.data());
    app.setApplicationName(QStringLiteral("freesbee-settings"));
    TestInstalls test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_installs.moc"
