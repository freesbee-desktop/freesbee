#include <freesbee/application.h>
#include <sound.h>

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// Settings › Sound, as a person uses it: the window open at the page, a click
// on Test's Play, and the player starting desktop-login. Needs a mixer (the
// row shows only with one): FreeBSD with a sound device.
// An item by objectName in the visual tree (items a Loader or Component
// makes need not be QObject children).
static QQuickItem *find(QQuickItem *item, const QString &name)
{
    if (item->objectName() == name)
        return item;
    for (QQuickItem *child : item->childItems()) {
        if (QQuickItem *found = find(child, name))
            return found;
    }
    return nullptr;
}

class TestSoundPage : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

private slots:
    void initTestCase()
    {
        qputenv("XDG_CONFIG_HOME", m_dir.filePath(QStringLiteral("config")).toLocal8Bit());
        qputenv("XDG_DATA_HOME", m_dir.filePath(QStringLiteral("data")).toLocal8Bit());
        // A theme with the one sound, empty; no device, so nothing is heard.
        qputenv("FREESBEE_SOUND_DEVICE", m_dir.filePath(QStringLiteral("no-dsp")).toLocal8Bit());
        const QString theme = m_dir.filePath(QStringLiteral("data/sounds/nectar"));
        QVERIFY(QDir().mkpath(theme + QStringLiteral("/stereo")));
        QFile index(theme + QStringLiteral("/index.theme"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Sound Theme]\nName=Nectar\nDirectories=stereo\n\n[stereo]\nOutputProfile=stereo\n");
        QFile sound(theme + QStringLiteral("/stereo/desktop-login.oga"));
        QVERIFY(sound.open(QIODevice::WriteOnly));
    }

    void clickPlays()
    {
        QQmlApplicationEngine engine;
        Freesbee::prepareEngine(engine);
        engine.loadFromModule("Freesbee.Settings", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QQuickItem *button = nullptr;
        QTRY_VERIFY((button = find(window->contentItem(), QStringLiteral("soundTest"))));
        if (!button->isVisible())
            QSKIP("No mixer here: the Test row is hidden.");
        QTRY_VERIFY(button->width() > 0 && button->height() > 0);

        QSignalSpy started(Freesbee::Sound::Player::instance(), &Freesbee::Sound::Player::started);
        const QPoint centre = button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centre);
        QTRY_COMPARE(started.size(), 1);
        QCOMPARE(started.at(0).at(0).toString(), QStringLiteral("desktop-login"));
    }
};

int main(int argc, char *argv[])
{
    // Settings opens the page named on its command line.
    QList<char *> args(argv, argv + argc);
    char page[] = "sound";
    args.insert(1, page);
    int count = int(args.size());
    QGuiApplication app(count, args.data());
    app.setApplicationName(QStringLiteral("freesbee-settings"));
    TestSoundPage test;
    // QTest gets its own arguments, without the page.
    return QTest::qExec(&test, argc, argv);
}

#include "tst_sound.moc"
