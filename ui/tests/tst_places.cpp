#include <freesbee/places.h>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// The names the interface gives folders: the standard ones by what they are
// (user-dirs.dirs), not by their name on disk; any other by its own name.
class TestPlaces : public QObject
{
    Q_OBJECT

    QTemporaryDir m_home;

private slots:
    void initTestCase()
    {
        qputenv("HOME", m_home.path().toLocal8Bit());
        qputenv("XDG_CONFIG_HOME", m_home.filePath(QStringLiteral(".config")).toLocal8Bit());
        QDir(m_home.path()).mkpath(QStringLiteral(".config"));
        QFile dirs(m_home.filePath(QStringLiteral(".config/user-dirs.dirs")));
        QVERIFY(dirs.open(QIODevice::WriteOnly));
        // Documents set up in Portuguese by an earlier session; Pictures
        // pointing at home itself, as a user may set it.
        dirs.write("XDG_DESKTOP_DIR=\"$HOME/Desktop\"\n"
                   "XDG_DOWNLOAD_DIR=\"$HOME/Downloads\"\n"
                   "XDG_DOCUMENTS_DIR=\"$HOME/Documentos\"\n"
                   "XDG_PICTURES_DIR=\"$HOME/\"\n");
    }

    void names()
    {
        const QString home = m_home.path();
        using Freesbee::Places::displayName;
        QCOMPARE(displayName(home), QStringLiteral("Home"));
        QCOMPARE(displayName(home + QStringLiteral("/")), QStringLiteral("Home"));
        QCOMPARE(displayName(home + QStringLiteral("/Desktop")), QStringLiteral("Desktop"));
        QCOMPARE(displayName(home + QStringLiteral("/Downloads/")), QStringLiteral("Downloads"));
        QCOMPARE(displayName(home + QStringLiteral("/Documentos")), QStringLiteral("Documents"));
        // Not the standard one: its own name, even when it looks like one.
        QCOMPARE(displayName(home + QStringLiteral("/Documents")), QStringLiteral("Documents"));
        QCOMPARE(displayName(home + QStringLiteral("/Projects")), QStringLiteral("Projects"));
        QCOMPARE(displayName(home + QStringLiteral("/old/Downloads")), QStringLiteral("Downloads"));
        QCOMPARE(displayName(QStringLiteral("/usr/local")), QStringLiteral("local"));
    }
};

QTEST_GUILESS_MAIN(TestPlaces)
#include "tst_places.moc"
