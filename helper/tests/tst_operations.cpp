#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "operations.h"

using namespace Freesbee::Helper;

class TestOperations : public QObject
{
    Q_OBJECT

private slots:
    void zones()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("America/Argentina")));
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("Etc")));
        for (const char *name : {"UTC", "America/Sao_Paulo", "America/Argentina/Cordoba", "Etc/GMT+3"}) {
            QFile f(dir.filePath(QString::fromLatin1(name)));
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        QVERIFY(validZone(QStringLiteral("UTC"), dir.path()));
        QVERIFY(validZone(QStringLiteral("America/Sao_Paulo"), dir.path()));
        QVERIFY(validZone(QStringLiteral("America/Argentina/Cordoba"), dir.path()));
        QVERIFY(validZone(QStringLiteral("Etc/GMT+3"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("America/Nowhere"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("America"), dir.path()));          // a folder
        QVERIFY(!validZone(QStringLiteral("../etc/passwd"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("/etc/passwd"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("America/../UTC"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("-x"), dir.path()));
        QVERIFY(!validZone(QString(), dir.path()));
    }

    void hostNames()
    {
        QVERIFY(validHostName(QStringLiteral("laptop")));
        QVERIFY(validHostName(QStringLiteral("my-laptop.home.arpa")));
        QVERIFY(validHostName(QStringLiteral("x1")));
        QVERIFY(!validHostName(QString()));
        QVERIFY(!validHostName(QStringLiteral("-laptop")));
        QVERIFY(!validHostName(QStringLiteral("laptop-")));
        QVERIFY(!validHostName(QStringLiteral("lap top")));
        QVERIFY(!validHostName(QStringLiteral("a..b")));
        QVERIFY(!validHostName(QStringLiteral("laptop;reboot")));
        QVERIFY(!validHostName(QStringLiteral("x").repeated(64)));
    }

    void plans()
    {
        QVERIFY(!plan(QStringLiteral("shell.run"), {}).error.isEmpty());
        QVERIFY(!known(QStringLiteral("auth")));

        Plan p = plan(QStringLiteral("ntp.set"), {{QStringLiteral("enabled"), QStringLiteral("yes")}});
        QVERIFY(!p.error.isEmpty());
        p = plan(QStringLiteral("ntp.set"), {{QStringLiteral("enabled"), true}});
        QVERIFY(p.error.isEmpty());
        QCOMPARE(p.commands.size(), 2);
        for (const QStringList &command : std::as_const(p.commands))
            QVERIFY(command.first().startsWith(u'/'));

        p = plan(QStringLiteral("hostname.set"), {{QStringLiteral("name"), QStringLiteral("box")}});
        QCOMPARE(p.commands.value(0), (QStringList{QStringLiteral("/usr/sbin/sysrc"), QStringLiteral("hostname=box")}));
        QVERIFY(!plan(QStringLiteral("hostname.set"), {{QStringLiteral("name"), QStringLiteral("a=b")}}).error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestOperations)
#include "tst_operations.moc"
