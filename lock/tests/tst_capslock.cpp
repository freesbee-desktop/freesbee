#include "capslock.h"

#include <QKeyEvent>
#include <QSignalSpy>
#include <QTest>
#include <QWindow>

class TestCapsLock : public QObject
{
    Q_OBJECT

    // What fromKey() says of a key press.
    static int caps(bool native, int k, const QString &text, Qt::KeyboardModifiers mods, quint32 nativeMods = 0)
    {
        const QKeyEvent press(QEvent::KeyPress, k, mods, 0, 0, nativeMods, text);
        return CapsLock::fromKey(&press, native);
    }

private slots:
    // Wayland: the Lock bit (0x2) of the compositor's modifiers, for any key.
    void nativeModifiers()
    {
        QCOMPARE(caps(true, Qt::Key_Shift, QString(), Qt::ShiftModifier, 0x1 | 0x2), 1);
        QCOMPARE(caps(true, Qt::Key_A, QStringLiteral("a"), Qt::NoModifier, 0x0), 0);
        QCOMPARE(caps(true, Qt::Key_CapsLock, QString(), Qt::NoModifier, 0x2), 1);
    }

    // Elsewhere: a letter's case against Shift; other keys say nothing.
    void lettersCase()
    {
        QCOMPARE(caps(false, Qt::Key_A, QStringLiteral("A"), Qt::NoModifier), 1);
        QCOMPARE(caps(false, Qt::Key_A, QStringLiteral("a"), Qt::ShiftModifier), 1);
        QCOMPARE(caps(false, Qt::Key_A, QStringLiteral("A"), Qt::ShiftModifier), 0);
        QCOMPARE(caps(false, Qt::Key_Ccedilla, QStringLiteral("ç"), Qt::NoModifier), 0);
        QCOMPARE(caps(false, Qt::Key_1, QStringLiteral("1"), Qt::NoModifier), -1);
        QCOMPARE(caps(false, Qt::Key_Shift, QString(), Qt::ShiftModifier), -1);
    }

    // Caps Lock's own key on Wayland, as the compositor orders it: turning
    // on, the press says unlocked and the release locked; turning off, both
    // say locked (the unlock comes after the release).
    void capsLockKey()
    {
        CapsLock caps;
        caps.setNativeModifiers(true);
        const auto send = [&caps](QEvent::Type type, quint32 native) {
            const QKeyEvent event(type, Qt::Key_CapsLock, Qt::NoModifier, 58, 0xffe5, native);
            caps.feed(&event);
        };
        send(QEvent::KeyPress, 0x0);
        send(QEvent::KeyRelease, 0x2);
        QVERIFY(caps.on());
        send(QEvent::KeyPress, 0x2);
        QVERIFY(caps.on());
        send(QEvent::KeyRelease, 0x2);
        QVERIFY(!caps.on());
        // And typing after it agrees.
        const QKeyEvent a(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, 38, 0x61, 0x0, QStringLiteral("a"));
        caps.feed(&a);
        QVERIFY(!caps.on());
    }

    // Outside Wayland, Caps Lock's key flips what is known.
    void capsLockKeyElsewhere()
    {
        CapsLock caps;
        caps.setNativeModifiers(false);
        const QKeyEvent press(QEvent::KeyPress, Qt::Key_CapsLock, Qt::NoModifier);
        const QKeyEvent release(QEvent::KeyRelease, Qt::Key_CapsLock, Qt::NoModifier);
        caps.feed(&press);
        caps.feed(&release);
        QVERIFY(caps.on());
        caps.feed(&press);
        caps.feed(&release);
        QVERIFY(!caps.on());
    }

    // Key events to a window change `on`, once per change.
    void followsKeys()
    {
        CapsLock caps;
        QWindow window;
        QSignalSpy changed(&caps, &CapsLock::changed);
        QVERIFY(!caps.on());
        QTest::sendKeyEvent(QTest::Press, &window, Qt::Key_A, QStringLiteral("A"), Qt::NoModifier);
        QVERIFY(caps.on());
        QTest::sendKeyEvent(QTest::Press, &window, Qt::Key_B, QStringLiteral("B"), Qt::NoModifier);
        QCOMPARE(changed.count(), 1);
        QTest::sendKeyEvent(QTest::Press, &window, Qt::Key_A, QStringLiteral("a"), Qt::NoModifier);
        QVERIFY(!caps.on());
        caps.setSample(true);
        QVERIFY(caps.on());
    }
};

QTEST_MAIN(TestCapsLock)
#include "tst_capslock.moc"
