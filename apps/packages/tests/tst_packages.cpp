#include <QSignalSpy>
#include <QTest>

#include "packagecatalog.h"

class TestPackages : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        qputenv("FREESBEE_PKG", QByteArray(FAKE_PKG));
        // No .desktop files from this machine.
        qputenv("XDG_DATA_HOME", "/nonexistent");
        qputenv("XDG_DATA_DIRS", "/nonexistent");
    }

    void parse()
    {
        const auto packages = PackageCatalog::parsePackages(
            QStringLiteral("vlc\t3.0.21_6,4\t72.3 MiB\tmultimedia/vlc\tQt based player\nbroken line\n"));
        QCOMPARE(packages.size(), 1);
        QCOMPARE(packages.at(0).version, QStringLiteral("3.0.21_6,4"));

        QHash<QString, PackageCatalog::Package> installed;
        installed.insert(QStringLiteral("py311-foo-bar"), {.name = QStringLiteral("py311-foo-bar"), .version = QStringLiteral("1.2_1")});
        installed.insert(QStringLiteral("py311-foo"), {.name = QStringLiteral("py311-foo"), .version = QStringLiteral("9")});
        const auto owners = PackageCatalog::parseWhich(QStringLiteral(
            "/usr/local/share/applications/a.desktop was installed by package py311-foo-bar-1.2_1\n"
            "/usr/local/share/applications/b.desktop was not found in the database\n"), installed);
        QCOMPARE(owners.size(), 1);
        QCOMPARE(owners.value(QStringLiteral("/usr/local/share/applications/a.desktop")), QStringLiteral("py311-foo-bar"));

        QCOMPARE(PackageCatalog::reflow(QStringLiteral("VLC is a free\nplayer.\n\nFeatures:\n- one\n- two\n")),
                 QStringLiteral("VLC is a free player.\n\nFeatures:\n- one\n- two"));
    }

    void catalog()
    {
        PackageCatalog catalog;
        QSignalSpy loaded(&catalog, &PackageCatalog::loaded);
        QVERIFY(loaded.wait(5000));
        QVERIFY(!catalog.catalogMissing());

        // Best first: exact name, then names starting with it, then descriptions.
        QVariantList hits = catalog.search(QStringLiteral("vlc"));
        QCOMPARE(hits.first().toMap().value("name").toString(), QStringLiteral("vlc"));
        hits = catalog.search(QStringLiteral("terminal"));
        QCOMPARE(hits.size(), 2);
        hits = catalog.search(QStringLiteral("web browser"));
        QCOMPARE(hits.size(), 2);
        QVERIFY(catalog.search(QStringLiteral("  ")).isEmpty());

        // Featured: the file's titles; ones the repository lacks left out.
        const QVariantList featured = catalog.featured();
        QVERIFY(!featured.isEmpty());
        QCOMPARE(featured.first().toMap().value("title").toString(), QStringLiteral("Internet"));
        const QVariantMap firefox = featured.first().toMap().value("apps").toList().first().toMap();
        QCOMPARE(firefox.value("title").toString(), QStringLiteral("Firefox"));
        QVERIFY(!firefox.value("installed").toBool());
        for (const QVariant &section : featured)
            for (const QVariant &app : section.toMap().value("apps").toList())
                QVERIFY(app.toMap().value("name") != QStringLiteral("obs-studio"));
        // Freesbee's own apps come first, but only once their ports exist:
        // this repository has none, so their section is left out.
        for (const QVariant &section : featured)
            QVERIFY(section.toMap().value("title") != QStringLiteral("Freesbee Apps"));

        // Installed on purpose (libxkbcommon came as a dependency).
        const QVariantList all = catalog.installed(false);
        QCOMPARE(all.size(), 2);
        QVERIFY(catalog.isInstalled(QStringLiteral("htop")));
        QVERIFY(catalog.installed(true).isEmpty());   // no .desktop files here

        const QVariantMap vlc = catalog.details(QStringLiteral("vlc"));
        QCOMPARE(vlc.value("website").toString(), QStringLiteral("https://www.videolan.org/vlc/"));
        QCOMPARE(vlc.value("license").toString(), QStringLiteral("GPLv2"));
        QVERIFY(vlc.value("description").toString().contains(QLatin1String("multimedia files")));
        QVERIFY(catalog.details(QStringLiteral("nothing")).isEmpty());
    }

    void noPkg()
    {
        qputenv("FREESBEE_PKG", "/nonexistent/pkg");
        PackageCatalog catalog;
        QSignalSpy loaded(&catalog, &PackageCatalog::loaded);
        QVERIFY(loaded.wait(5000));
        QVERIFY(catalog.catalogMissing());
        QVERIFY(!catalog.error().isEmpty());
        qputenv("FREESBEE_PKG", QByteArray(FAKE_PKG));
    }
};

QTEST_MAIN(TestPackages)
#include "tst_packages.moc"
