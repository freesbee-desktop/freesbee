#include <freesbee/application.h>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>

// Reveal shows a panel at once and fades it in, keeps it (and `busy`) while
// it fades out, then hides it; with no duration (Reduce motion) it shows and
// hides at once.
class TestReveal : public QObject
{
    Q_OBJECT

    QQuickWindow *load(QQmlApplicationEngine &engine, int duration)
    {
        Freesbee::prepareEngine(engine);
        engine.loadData(QStringLiteral(R"(
            import QtQuick
            import Freesbee.Shell
            Window {
                width: 200; height: 200; visible: true
                property alias shown: reveal.shown
                property alias busy: reveal.busy
                Rectangle { objectName: "panel"; id: panel; width: 100; height: 100 }
                Reveal {
                    id: reveal
                    target: panel
                    durationIn: %1
                    durationOut: %1
                }
            }
        )").arg(duration).toUtf8());
        return qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    }

private slots:
    void fadesInAndOut()
    {
        QQmlApplicationEngine engine;
        QQuickWindow *window = load(engine, 150);
        QVERIFY(window);
        auto *panel = window->findChild<QQuickItem *>("panel");
        QVERIFY(panel);
        QVERIFY(!panel->isVisible());

        window->setProperty("shown", true);
        QVERIFY(panel->isVisible());
        QVERIFY(panel->opacity() < 1);
        QTRY_COMPARE(panel->opacity(), 1.0);
        QCOMPARE(panel->scale(), 1.0);

        window->setProperty("shown", false);
        QVERIFY(panel->isVisible());
        QVERIFY(window->property("busy").toBool());
        QTRY_VERIFY(!panel->isVisible());
        QVERIFY(!window->property("busy").toBool());

        // Opened again halfway through closing: it comes back, from there.
        window->setProperty("shown", true);
        QTRY_COMPARE(panel->opacity(), 1.0);
        window->setProperty("shown", false);
        QTest::qWait(60);
        window->setProperty("shown", true);
        QVERIFY(panel->isVisible());
        QTRY_COMPARE(panel->opacity(), 1.0);
        QVERIFY(panel->isVisible());
    }

    void reducedMotionIsImmediate()
    {
        QQmlApplicationEngine engine;
        QQuickWindow *window = load(engine, 0);
        QVERIFY(window);
        auto *panel = window->findChild<QQuickItem *>("panel");
        QVERIFY(panel);

        window->setProperty("shown", true);
        QVERIFY(panel->isVisible());
        QCOMPARE(panel->opacity(), 1.0);

        window->setProperty("shown", false);
        QVERIFY(!panel->isVisible());
        QVERIFY(!window->property("busy").toBool());
    }
};

QTEST_MAIN(TestReveal)

#include "tst_reveal.moc"
