#include <freesbee/desktopfile.h>

#include <QDir>
#include <QFile>
#include <QMimeDatabase>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using namespace Freesbee::DesktopFile;

// Opening a file in its default app, as the desktop and Files do: the type by
// name and content, the default from mimeapps.list, a parent type's default
// when the type has none, and Exec's field codes.
class TestDesktopFile : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString path(const QString &name) const { return m_dir.filePath(name); }

    void write(const QString &name, const QByteArray &text) const
    {
        QDir().mkpath(QFileInfo(path(name)).absolutePath());
        QFile file(path(name));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(text);
    }

    void app(const QString &id, const QByteArray &mimeTypes, const QByteArray &exec = "sh %F") const
    {
        write(QStringLiteral("data/applications/") + id + QStringLiteral(".desktop"),
              "[Desktop Entry]\nType=Application\nName=" + id.toUtf8() + "\nExec=" + exec
              + "\nMimeType=" + mimeTypes + "\n");
    }

private slots:
    void initTestCase()
    {
        qputenv("XDG_CONFIG_HOME", path(QStringLiteral("config")).toLocal8Bit());
        qputenv("XDG_CONFIG_DIRS", path(QStringLiteral("etc")).toLocal8Bit());
        qputenv("XDG_DATA_HOME", path(QStringLiteral("home-data")).toLocal8Bit());
        qputenv("XDG_DATA_DIRS", path(QStringLiteral("data")).toLocal8Bit());
        qputenv("XDG_CURRENT_DESKTOP", "freesbee:wlroots");

        app(QStringLiteral("editor"), "text/plain;text/x-csrc;");
        app(QStringLiteral("browser"), "text/html;text/plain;", "sh %u");
        app(QStringLiteral("files"), "inode/directory;", "sh %U");
        // Freesbee's own defaults, as the port installs them.
        write(QStringLiteral("data/applications/freesbee-mimeapps.list"),
              "[Default Applications]\ntext/plain=editor.desktop;\ninode/directory=files.desktop;\n");
    }

    void init() { QFile::remove(path(QStringLiteral("config/mimeapps.list"))); }

    // The types the desktop shows by name: what file(1) would call an
    // empty file or text/x-c.
    void typeFromName()
    {
        write(QStringLiteral("desk/notes.txt"), "");
        write(QStringLiteral("desk/main.c"), "int main(void) { return 0; }\n");
        QMimeDatabase db;
        QCOMPARE(db.mimeTypeForFile(path(QStringLiteral("desk/notes.txt"))).name(), QStringLiteral("text/plain"));
        QCOMPARE(db.mimeTypeForFile(path(QStringLiteral("desk/main.c"))).name(), QStringLiteral("text/x-csrc"));
        QCOMPARE(db.mimeTypeForFile(path(QStringLiteral("desk"))).name(), QStringLiteral("inode/directory"));
    }

    void defaults()
    {
        const QList<Entry> apps = installed(true);
        // Set for the type, though the browser opens it too.
        QCOMPARE(defaultApp(QStringLiteral("text/plain"), apps), QStringLiteral("editor"));
        QCOMPARE(defaultApp(QStringLiteral("inode/directory"), apps), QStringLiteral("files"));
        // None set: the app that lists the type.
        QCOMPARE(defaultApp(QStringLiteral("text/html"), apps), QStringLiteral("browser"));
        QCOMPARE(defaultApp(QStringLiteral("text/x-csrc"), apps), QStringLiteral("editor"));
        // No app lists it: plain text's default, as Python source is text.
        QCOMPARE(defaultApp(QStringLiteral("text/x-python"), apps), QStringLiteral("editor"));
        // Nothing opens it, and octet-stream does not count.
        QCOMPARE(defaultApp(QStringLiteral("application/x-sqlite3"), apps), QString());
    }

    void userChoiceWins()
    {
        write(QStringLiteral("config/mimeapps.list"), "[Default Applications]\ntext/plain=browser.desktop\n");
        const QList<Entry> apps = installed(true);
        QCOMPARE(defaultApp(QStringLiteral("text/plain"), apps), QStringLiteral("browser"));
        QCOMPARE(defaultApp(QStringLiteral("text/x-python"), apps), QStringLiteral("browser"));
        // An app gone from the system is passed over.
        write(QStringLiteral("config/mimeapps.list"), "[Default Applications]\ntext/plain=gone.desktop;\n");
        QCOMPARE(defaultApp(QStringLiteral("text/plain"), installed(true)), QStringLiteral("editor"));
    }

    void fieldCodes()
    {
        const QString file = QStringLiteral("/home/a b/notes.txt");
        const QString url = QUrl::fromLocalFile(file).toString();
        QCOMPARE(execForFile(QStringLiteral("edit --open %f --x"), file),
                 (QStringList{QStringLiteral("edit"), QStringLiteral("--open"), file, QStringLiteral("--x")}));
        QCOMPARE(execForFile(QStringLiteral("edit %U"), file), (QStringList{QStringLiteral("edit"), url}));
        QCOMPARE(execForFile(QStringLiteral("edit %i %k %F"), file), (QStringList{QStringLiteral("edit"), file}));
        QCOMPARE(execForFile(QStringLiteral("edit --file=%f"), file),
                 (QStringList{QStringLiteral("edit"), QStringLiteral("--file=") + file}));
        QCOMPARE(execForFile(QStringLiteral("\"my edit\" 100%%"), file),
                 (QStringList{QStringLiteral("my edit"), QStringLiteral("100%"), file}));
    }

    // The whole way: an empty .txt opens in the default app, which here
    // copies it beside itself.
    void openEmptyText()
    {
        app(QStringLiteral("editor"), "text/plain;text/x-csrc;",
            "sh -c \"cp \\\"$1\\\" \\\"$1.opened\\\"\" sh %f");
        write(QStringLiteral("desk/empty.txt"), "");
        QVERIFY(openFile(path(QStringLiteral("desk/empty.txt"))));
        QTRY_VERIFY(QFile::exists(path(QStringLiteral("desk/empty.txt.opened"))));
        QVERIFY(!openFile(path(QStringLiteral("desk/missing.txt"))));
        app(QStringLiteral("editor"), "text/plain;text/x-csrc;");
    }
};

QTEST_GUILESS_MAIN(TestDesktopFile)
#include "tst_desktopfile.moc"
