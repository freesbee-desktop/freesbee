#include "archiveops.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

namespace {

// Builds a minimal valid POSIX ustar archive containing one regular file with
// the given raw entry path (used to test real Zip Slip rejection end-to-end).
QByteArray makeRawTarWithEntry(const QByteArray &entryName, const QByteArray &payload)
{
    QByteArray header(512, '\0');
    const qsizetype nameLen = qMin<qsizetype>(entryName.size(), 99);
    header.replace(qsizetype(0), nameLen, entryName.constData(), nameLen);
    header.replace(100, 7, "0000644");
    header.replace(108, 7, "0000000");
    header.replace(116, 7, "0000000");

    const QByteArray sizeOctal = QByteArray::number(payload.size(), 8).rightJustified(11, '0');
    header.replace(124, 11, sizeOctal);
    header.replace(136, 11, "14500000000");
    header.replace(148, 8, "        ");
    header[156] = '0'; // regular file
    header.replace(257, 6, "ustar\0", 6);
    header.replace(263, 2, "00");

    unsigned int chksum = 0;
    for (int i = 0; i < 512; ++i)
        chksum += static_cast<unsigned char>(header[i]);
    const QByteArray chk = QByteArray::number(chksum, 8).rightJustified(6, '0');
    header.replace(148, 6, chk);
    header[154] = '\0';
    header[155] = ' ';

    QByteArray tar = header;
    tar.append(payload);
    const int rem = payload.size() % 512;
    if (rem != 0)
        tar.append(QByteArray(512 - rem, '\0'));
    tar.append(QByteArray(1024, '\0')); // EOF trailer
    return tar;
}

struct TarEntry {
    QByteArray name;
    char type = '0'; // '0' file, '2' symbolic link, '5' directory
    QByteArray linkTarget;
    QByteArray payload;
};

// A ustar archive with any mix of files, links and directories, written by
// hand so a test can build exactly the hostile layout it needs.
QByteArray makeRawTar(const QList<TarEntry> &entries)
{
    QByteArray tar;
    for (const TarEntry &e : entries) {
        QByteArray header(512, '\0');
        header.replace(0, qMin<qsizetype>(e.name.size(), 99), e.name.left(99));
        header.replace(100, 7, e.type == '5' ? "0000755" : "0000644");
        header.replace(108, 7, "0000000");
        header.replace(116, 7, "0000000");
        const QByteArray size = e.type == '0' ? e.payload : QByteArray();
        header.replace(124, 11, QByteArray::number(size.size(), 8).rightJustified(11, '0'));
        header.replace(136, 11, "14500000000");
        header.replace(148, 8, "        ");
        header[156] = e.type;
        header.replace(157, qMin<qsizetype>(e.linkTarget.size(), 99), e.linkTarget.left(99));
        header.replace(257, 6, "ustar\0", 6);
        header.replace(263, 2, "00");
        unsigned int sum = 0;
        for (int i = 0; i < 512; ++i)
            sum += static_cast<unsigned char>(header[i]);
        header.replace(148, 6, QByteArray::number(sum, 8).rightJustified(6, '0'));
        header[154] = '\0';
        header[155] = ' ';
        tar += header + size;
        if (const qsizetype rem = size.size() % 512)
            tar.append(QByteArray(512 - rem, '\0'));
    }
    tar.append(QByteArray(1024, '\0'));
    return tar;
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
}

QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// Nothing but the archive itself may be left in dir: no result, no hidden
// .freesbee-extract-XXXXXX folder.
bool onlyArchiveLeft(const QString &dir)
{
    const QStringList left = QDir(dir).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    return left == QStringList{QStringLiteral("evil.tar")} || left == QStringList{QStringLiteral("good.tar")};
}

} // namespace

class tst_Archives : public QObject
{
    Q_OBJECT

private slots:
    void archiveNames()
    {
        QVERIFY(ArchiveOps::isArchiveName(QStringLiteral("photos.zip")));
        QVERIFY(ArchiveOps::isArchiveName(QStringLiteral("backup.tar.gz")));
        QVERIFY(ArchiveOps::isArchiveName(QStringLiteral("release.TXZ")));
        QVERIFY(ArchiveOps::isArchiveName(QStringLiteral("data.tar.zst")));
        QVERIFY(ArchiveOps::isArchiveName(QStringLiteral("bundle.7z")));
        QVERIFY(!ArchiveOps::isArchiveName(QStringLiteral("notes.txt")));
        QVERIFY(!ArchiveOps::isArchiveName(QStringLiteral(".zip")));

        QCOMPARE(ArchiveOps::archiveBaseName(QStringLiteral("backup.tar.gz")), QStringLiteral("backup"));
        QCOMPARE(ArchiveOps::archiveBaseName(QStringLiteral("release.txz")), QStringLiteral("release"));
        QCOMPARE(ArchiveOps::archiveBaseName(QStringLiteral("photos.zip")), QStringLiteral("photos"));
    }

    void entryPathValidation()
    {
        QCOMPARE(ArchiveOps::validateEntryPath(QStringLiteral("a/b/c.txt")), QStringLiteral("a/b/c.txt"));
        QCOMPARE(ArchiveOps::validateEntryPath(QStringLiteral("./a/b.txt")), QStringLiteral("a/b.txt"));

        // Zip Slip & unsafe paths must be rejected
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral("../evil.txt")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral("a/../../etc/passwd")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral("/etc/passwd")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral("a\\..\\evil.txt")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral("C:evil.txt")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral("bad\nname.txt")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QStringLiteral(".")).isEmpty());
        QVERIFY(ArchiveOps::validateEntryPath(QString()).isEmpty());
    }

    void symlinkTargetValidation()
    {
        QVERIFY(ArchiveOps::isSymlinkTargetSafe(QStringLiteral("sub/link"), QStringLiteral("../file.txt")));
        QVERIFY(ArchiveOps::isSymlinkTargetSafe(QStringLiteral("link"), QStringLiteral("dir/file.txt")));

        QVERIFY(!ArchiveOps::isSymlinkTargetSafe(QStringLiteral("link"), QStringLiteral("/etc/passwd")));
        QVERIFY(!ArchiveOps::isSymlinkTargetSafe(QStringLiteral("link"), QStringLiteral("../outside.txt")));
        QVERIFY(!ArchiveOps::isSymlinkTargetSafe(QStringLiteral("sub/link"), QStringLiteral("../../outside.txt")));
        QVERIFY(!ArchiveOps::isSymlinkTargetSafe(QStringLiteral("sub/link"), QStringLiteral("..\\..\\outside.txt")));
    }

    void sanitizeAndUniqueNames()
    {
        QCOMPARE(ArchiveOps::sanitizeArchiveFileName(QStringLiteral("../secret/out")), QStringLiteral("secretout"));
        QCOMPARE(ArchiveOps::sanitizeArchiveFileName(QStringLiteral("...")), QStringLiteral("Archive"));

        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString first = ArchiveOps::uniqueDestination(tmp.path(), QStringLiteral("demo"), QStringLiteral(".zip"));
        QCOMPARE(QFileInfo(first).fileName(), QStringLiteral("demo.zip"));

        QFile f(first);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();

        const QString second = ArchiveOps::uniqueDestination(tmp.path(), QStringLiteral("demo"), QStringLiteral(".zip"));
        QCOMPARE(QFileInfo(second).fileName(), QStringLiteral("demo (2).zip"));
    }

    void zipAndTarGzRoundTrip()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());

        const QString srcDir = tmp.path() + QStringLiteral("/src");
        QVERIFY(QDir().mkpath(srcDir + QStringLiteral("/nested")));

        auto writeText = [](const QString &p, const QByteArray &data) {
            QFile f(p);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(data), data.size());
        };

        writeText(srcDir + QStringLiteral("/hello.txt"), "hello freesbee\n");
        writeText(srcDir + QStringLiteral("/nested/info.txt"), "nested content\n");

        // 1. Compress multiple items -> .zip (tests loose-items tarbomb wrapping into subfolder)
        const auto zipRes = ArchiveOps::compressSync(
            srcDir,
            {QStringLiteral("hello.txt"), QStringLiteral("nested")},
            QStringLiteral("bundle"),
            QStringLiteral("zip"));
        QVERIFY2(zipRes.ok, qPrintable(zipRes.message));
        QVERIFY(QFileInfo::exists(zipRes.outputPath));

        const QString outDir = tmp.path() + QStringLiteral("/out_zip");
        QVERIFY(QDir().mkpath(outDir));
        const auto extZip = ArchiveOps::extractSync(zipRes.outputPath, outDir);
        QVERIFY2(extZip.ok, qPrintable(extZip.message));
        QCOMPARE(QFileInfo(extZip.outputPath).fileName(), QStringLiteral("bundle"));

        QFile check1(extZip.outputPath + QStringLiteral("/hello.txt"));
        QVERIFY(check1.open(QIODevice::ReadOnly));
        QCOMPARE(check1.readAll(), QByteArray("hello freesbee\n"));

        QFile check2(extZip.outputPath + QStringLiteral("/nested/info.txt"));
        QVERIFY(check2.open(QIODevice::ReadOnly));
        QCOMPARE(check2.readAll(), QByteArray("nested content\n"));

        // 2. Compress single folder -> .tar.gz (tests single-folder smart unwrap)
        const auto tgzRes = ArchiveOps::compressSync(
            srcDir,
            {QStringLiteral("nested")},
            QStringLiteral("nested_pkg"),
            QStringLiteral("tar.gz"));
        QVERIFY2(tgzRes.ok, qPrintable(tgzRes.message));
        QVERIFY(tgzRes.outputPath.endsWith(QStringLiteral(".tar.gz")));

        const QString outTgz = tmp.path() + QStringLiteral("/out_tgz");
        QVERIFY(QDir().mkpath(outTgz));
        const auto extTgz = ArchiveOps::extractSync(tgzRes.outputPath, outTgz);
        QVERIFY2(extTgz.ok, qPrintable(extTgz.message));
        QCOMPARE(QFileInfo(extTgz.outputPath).fileName(), QStringLiteral("nested"));

        QFile check3(extTgz.outputPath + QStringLiteral("/info.txt"));
        QVERIFY(check3.open(QIODevice::ReadOnly));
        QCOMPARE(check3.readAll(), QByteArray("nested content\n"));
    }

    void blocksRealZipSlipTar()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());

        const QString workDir = tmp.path() + QStringLiteral("/work");
        QVERIFY(QDir().mkpath(workDir));

        const QString evilTar = workDir + QStringLiteral("/evil.tar");
        QFile f(evilTar);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(makeRawTarWithEntry("../escaped.txt", "pwned"));
        f.close();

        const auto res = ArchiveOps::extractSync(evilTar, workDir);
        QVERIFY2(!res.ok, "Zip Slip tar archive must be rejected");
        QVERIFY2(!QFileInfo::exists(tmp.path() + QStringLiteral("/escaped.txt")),
                 "No file may be written outside destination directory");
    }

    // Each link looks like it stays inside, but s -> . makes "s/.." the folder
    // above: f ends at ../victim.txt, and the file entry f must not write there.
    void blocksWriteThroughChainedLinks()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString work = tmp.path() + QStringLiteral("/work");
        QVERIFY(QDir().mkpath(work));
        const QString victim = tmp.path() + QStringLiteral("/victim.txt");
        QVERIFY(writeFile(victim, "original\n"));
        QVERIFY(writeFile(work + QStringLiteral("/evil.tar"), makeRawTar({
            {"s", '2', ".", {}},
            {"t", '2', "s/..", {}},
            {"f", '2', "t/../victim.txt", {}},
            {"f", '0', {}, "PWNED\n"},
        })));

        const auto res = ArchiveOps::extractSync(work + QStringLiteral("/evil.tar"), work);
        QVERIFY2(!res.ok, "chained links must be rejected");
        QCOMPARE(readFile(victim), QByteArray("original\n"));
        QVERIFY(onlyArchiveLeft(work));
    }

    // A directory entry under a link must not be created where the link leads.
    void blocksDirectoryThroughLink()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString work = tmp.path() + QStringLiteral("/work");
        QVERIFY(QDir().mkpath(work));
        QVERIFY(writeFile(work + QStringLiteral("/evil.tar"), makeRawTar({
            {"s", '2', ".", {}},
            {"t", '2', "s/..", {}},
            {"t/planted/", '5', {}, {}},
        })));

        const auto res = ArchiveOps::extractSync(work + QStringLiteral("/evil.tar"), work);
        QVERIFY(!res.ok);
        QVERIFY(!QFileInfo::exists(tmp.path() + QStringLiteral("/planted")));
        QVERIFY(onlyArchiveLeft(work));
    }

    // With a single top-level folder the result moves up one level, so a link
    // that only leaves that folder would point into the user's own.
    void blocksLinkOutOfTopFolder()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(tmp.path() + QStringLiteral("/evil.tar"), makeRawTar({
            {"top/", '5', {}, {}},
            {"top/keys", '2', "../.ssh", {}},
        })));

        const auto res = ArchiveOps::extractSync(tmp.path() + QStringLiteral("/evil.tar"), tmp.path());
        QVERIFY(!res.ok);
        QVERIFY(onlyArchiveLeft(tmp.path()));
    }

    // Links that stay inside, and a file listed twice, still extract.
    void keepsLinksInside()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(tmp.path() + QStringLiteral("/good.tar"), makeRawTar({
            {"top/", '5', {}, {}},
            {"top/lib/", '5', {}, {}},
            {"top/lib/libfoo.so.1", '0', {}, "elf"},
            {"top/lib/libfoo.so", '2', "libfoo.so.1", {}},
            {"top/README", '0', {}, "old"},
            {"top/README", '0', {}, "new"},
            {"top/docs", '2', "lib/../README", {}},
        })));

        const auto res = ArchiveOps::extractSync(tmp.path() + QStringLiteral("/good.tar"), tmp.path());
        QVERIFY2(res.ok, qPrintable(res.message));
        QCOMPARE(res.outputPath, tmp.path() + QStringLiteral("/top"));
        QCOMPARE(readFile(res.outputPath + QStringLiteral("/lib/libfoo.so")), QByteArray("elf"));
        QCOMPARE(readFile(res.outputPath + QStringLiteral("/README")), QByteArray("new"));
        QCOMPARE(readFile(res.outputPath + QStringLiteral("/docs")), QByteArray("new"));
    }

    // Closing Files mid-way stops the work and leaves nothing behind.
    void cancelLeavesNothing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(tmp.path() + QStringLiteral("/good.tar"), makeRawTar({
            {"top/", '5', {}, {}},
            {"top/a.txt", '0', {}, "a"},
        })));

        const std::atomic_bool cancel{true};
        const auto res = ArchiveOps::extractSync(tmp.path() + QStringLiteral("/good.tar"), tmp.path(), &cancel);
        QVERIFY(!res.ok);
        QVERIFY(onlyArchiveLeft(tmp.path()));

        const auto zip = ArchiveOps::compressSync(tmp.path(), {QStringLiteral("good.tar")},
                                                  QStringLiteral("out"), QStringLiteral("zip"), &cancel);
        QVERIFY(!zip.ok);
        QVERIFY(onlyArchiveLeft(tmp.path()));
    }
};

QTEST_GUILESS_MAIN(tst_Archives)
#include "tst_archives.moc"
