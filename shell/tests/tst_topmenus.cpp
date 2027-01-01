#include <freesbee/application.h>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>

// A click on an item of an app menu's dropdown reaches the item, with the
// bar laid out as in TopMenus: TopPanel over a backdrop that closes menus on
// a press. The dropdown hangs below the bar, and Qt Quick hands a press to it
// only when the MenuBar's parent holds the point (TopPanel sizes that parent
// for it); otherwise the press falls through and the menu just closes.
// A visible Text with this label, in the visual tree (a Repeater's items need
// not be QObject children of anything found by findChildren).
static QQuickItem *findLabel(QQuickItem *item, const QString &label)
{
    if (item->isVisible() && item->property("text").toString() == label)
        return item;
    for (QQuickItem *child : item->childItems()) {
        if (QQuickItem *found = findLabel(child, label))
            return found;
    }
    return nullptr;
}

class TestTopMenus : public QObject
{
    Q_OBJECT

private slots:
    void dropdownItemsTakeClicks()
    {
        QQmlApplicationEngine engine;
        Freesbee::prepareEngine(engine);
        engine.loadData(R"(
            import QtQuick
            import Freesbee.Shell
            Window {
                width: 800; height: 400; visible: true
                property string log: ""
                MouseArea { anchors.fill: parent; onPressed: parent.log += "backdrop;" }
                TopPanel {
                    objectName: "panel"
                    width: parent.width
                    appName: "Settings"
                    live: false
                    menus: [{ label: "Window", items: [
                        { label: "Minimize", action: function() { log += "minimize;" } },
                        { label: "Close", action: function() { log += "close;" } } ] }]
                    activeMenu: 0
                }
            }
        )");
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));

        // The dropdown's items, found by their labels.
        auto itemAt = [&](const QString &label) -> QPoint {
            QQuickItem *item = findLabel(window->contentItem(), label);
            return item ? item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint() : QPoint();
        };
        const QPoint minimize = itemAt(QStringLiteral("Minimize"));
        QVERIFY(!minimize.isNull());
        QTest::mouseClick(window, Qt::LeftButton, {}, minimize);
        QTRY_COMPARE(window->property("log").toString(), QStringLiteral("minimize;"));

        window->findChild<QObject *>(QStringLiteral("panel"))->setProperty("activeMenu", 0);
        const QPoint close = itemAt(QStringLiteral("Close"));
        QVERIFY(!close.isNull());
        QTest::mouseClick(window, Qt::LeftButton, {}, close);
        QTRY_COMPARE(window->property("log").toString(), QStringLiteral("minimize;close;"));
    }
};

QTEST_MAIN(TestTopMenus)
#include "tst_topmenus.moc"
