#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "helplibrary.h"

class TestHelp : public QObject
{
    Q_OBJECT

    QTemporaryDir m_root;

    void write(const QString &file, const QByteArray &text)
    {
        const QString path = m_root.filePath(file);
        QDir().mkpath(QFileInfo(path).path());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }

private slots:
    void initTestCase()
    {
        write(QStringLiteral("en/index.md"),
              "# Welcome\n\nIntro.\n\n## Apps\n\n- [Calculator](calculator.md)\n- [Missing](missing.md)\n"
              "- [Web](https://www.freebsd.org)\n\n## The system\n\n- [Updates](topics/updates.md)\n");
        write(QStringLiteral("en/calculator.md"), "# Calculator\n\nAdd and subtract. See [updates](topics/updates.md).\n");
        write(QStringLiteral("en/topics/updates.md"), "# Updates and boot environments\n\nUpdates keep FreeBSD safe.\n"
                                                      "Back to [the calculator](../calculator.md).\n");
        write(QStringLiteral("en/foot.md"), "# Foot terminal\n\nA page another app installed.\n");
        // A partial translation: its own home page, the rest in English.
        write(QStringLiteral("pt/index.md"), "# Bem-vindo\n\n## Apps\n\n- [Calculadora](calculator.md)\n");
    }

    void sidebar()
    {
        HelpLibrary help({m_root.path()}, QStringLiteral("en_US"));
        QVERIFY(help.found());
        const QVariantList sections = help.sections();
        QCOMPARE(sections.size(), 3);
        QCOMPARE(sections.at(0).toMap().value("title").toString(), QStringLiteral("Apps"));
        // The missing page and the web link are left out.
        QCOMPARE(sections.at(0).toMap().value("pages").toList().size(), 1);
        QCOMPARE(sections.at(1).toMap().value("pages").toList().at(0).toMap().value("page").toString(),
                 QStringLiteral("topics/updates.md"));
        // Pages not on the home page: other apps'.
        const QVariantList more = sections.at(2).toMap().value("pages").toList();
        QCOMPARE(more.size(), 1);
        QCOMPARE(more.at(0).toMap().value("title").toString(), QStringLiteral("Foot terminal"));
    }

    void languages()
    {
        HelpLibrary help({m_root.path()}, QStringLiteral("pt_BR"));
        QCOMPARE(help.title(QStringLiteral("index.md")), QStringLiteral("Bem-vindo"));
        // Not translated yet: the English page.
        QCOMPARE(help.title(QStringLiteral("calculator.md")), QStringLiteral("Calculator"));
    }

    void startPages()
    {
        HelpLibrary help({m_root.path()}, QStringLiteral("en"));
        QCOMPARE(help.pageFor(QString()), QStringLiteral("index.md"));
        QCOMPARE(help.pageFor(QStringLiteral("calculator")), QStringLiteral("calculator.md"));
        QCOMPARE(help.pageFor(QStringLiteral("freesbee-calculator")), QStringLiteral("calculator.md"));
        QCOMPARE(help.pageFor(QStringLiteral("freesbee-calculator.desktop")), QStringLiteral("calculator.md"));
        QCOMPARE(help.pageFor(QStringLiteral("topics/updates.md")), QStringLiteral("topics/updates.md"));
        QCOMPARE(help.pageFor(QStringLiteral("unknown-app")), QStringLiteral("index.md"));
        // Nothing outside the help folder.
        QCOMPARE(help.pageFor(QStringLiteral("../en/calculator.md")), QStringLiteral("index.md"));
        QCOMPARE(help.pageFor(QStringLiteral("/etc/passwd")), QStringLiteral("index.md"));
        QCOMPARE(help.title(QStringLiteral("../../etc/hosts.md")), QStringLiteral("hosts"));
    }

    void links()
    {
        HelpLibrary help({m_root.path()}, QStringLiteral("en"));
        auto kind = [&help](const QString &from, const QString &link) {
            return help.resolveLink(from, link).value("kind").toString();
        };
        QCOMPARE(help.resolveLink("calculator.md", "topics/updates.md").value("page").toString(),
                 QStringLiteral("topics/updates.md"));
        QCOMPARE(help.resolveLink("topics/updates.md", "../calculator.md").value("page").toString(),
                 QStringLiteral("calculator.md"));
        QCOMPARE(help.resolveLink("calculator.md", "topics/updates.md#rollback").value("page").toString(),
                 QStringLiteral("topics/updates.md"));
        QCOMPARE(kind("index.md", "https://docs.freebsd.org/en/books/handbook/"), QStringLiteral("external"));
        QCOMPARE(kind("index.md", "mailto:someone@example.org"), QStringLiteral("external"));
        QCOMPARE(kind("index.md", "file:///etc/passwd"), QStringLiteral("none"));
        QCOMPARE(kind("index.md", "javascript:alert(1)"), QStringLiteral("none"));
        QCOMPARE(kind("index.md", "/etc/passwd"), QStringLiteral("none"));
        QCOMPARE(kind("index.md", "missing.md"), QStringLiteral("none"));
        QVERIFY(!help.openExternal(QStringLiteral("file:///etc/passwd")));
    }

    void search()
    {
        HelpLibrary help({m_root.path()}, QStringLiteral("en"));
        const QVariantList hits = help.search(QStringLiteral("updates"));
        QCOMPARE(hits.size(), 2);   // not index.md, which only lists pages
        // The page with the word in its title first.
        QCOMPARE(hits.at(0).toMap().value("page").toString(), QStringLiteral("topics/updates.md"));
        QCOMPARE(help.search(QStringLiteral("add subtract")).size(), 1);
        QVERIFY(help.search(QStringLiteral("nothing-like-this")).isEmpty());
        QVERIFY(help.search(QStringLiteral("   ")).isEmpty());
    }

    void sanitize()
    {
        QCOMPARE(HelpLibrary::sanitize(QStringLiteral("a ![tracker](https://example.org/p.png) b")),
                 QStringLiteral("a tracker b"));
        QCOMPARE(HelpLibrary::sanitize(QStringLiteral("![shot](images/files.png)")),
                 QStringLiteral("![shot](images/files.png)"));
        QCOMPARE(HelpLibrary::sanitize(QStringLiteral("[a link](https://example.org)")),
                 QStringLiteral("[a link](https://example.org)"));
    }
};

QTEST_MAIN(TestHelp)
#include "tst_help.moc"
