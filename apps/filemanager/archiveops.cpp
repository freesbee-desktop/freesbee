#include "archiveops.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QTemporaryDir>
#include <QThread>

#include <archive.h>
#include <archive_entry.h>

#include <cerrno>
#include <climits>
#include <memory>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr int kMaxEntries = 50000;
constexpr quint64 kMaxExtractedBytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
constexpr int kMaxEntryPathLen = 1024;

using ReadArchive = std::unique_ptr<struct archive, decltype(&archive_read_free)>;
using WriteArchive = std::unique_ptr<struct archive, decltype(&archive_write_free)>;

bool cancelled(const std::atomic_bool *cancel)
{
    return cancel && cancel->load(std::memory_order_relaxed);
}

QStringList compoundArchiveSuffixes()
{
    return {
        QStringLiteral(".tar.gz"),
        QStringLiteral(".tar.xz"),
        QStringLiteral(".tar.zst"),
        QStringLiteral(".tar.bz2"),
        QStringLiteral(".tgz"),
        QStringLiteral(".txz"),
        QStringLiteral(".tzst"),
        QStringLiteral(".tbz2"),
        QStringLiteral(".tbz"),
        QStringLiteral(".zip"),
        QStringLiteral(".tar"),
        QStringLiteral(".7z"),
    };
}

QString formatSuffix(const QString &format)
{
    const QString f = format.toLower().trimmed();
    if (f == QStringLiteral("tar.gz") || f == QStringLiteral("tgz"))
        return QStringLiteral(".tar.gz");
    if (f == QStringLiteral("tar.zst") || f == QStringLiteral("tzst"))
        return QStringLiteral(".tar.zst");
    if (f == QStringLiteral("tar.xz") || f == QStringLiteral("txz"))
        return QStringLiteral(".tar.xz");
    return QStringLiteral(".zip");
}

QString parentOf(const QString &relPath)
{
    const qsizetype slash = relPath.lastIndexOf(QLatin1Char('/'));
    return slash < 0 ? QString() : relPath.left(slash);
}

bool isInside(const QString &path, const QString &root)
{
    return path == root || path.startsWith(root + QLatin1Char('/'));
}

enum class PathResult { Ok, Unsafe, Failed };

// Creates root/relDir one level at a time. A component that already exists
// must be a real directory: a symbolic link is refused, so nothing is ever
// created or written through one, wherever it points.
PathResult makeDirsInside(const QString &root, const QString &relDir)
{
    QString path = root;
    for (const QString &part : relDir.split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
        path += QLatin1Char('/') + part;
        const QByteArray native = QFile::encodeName(path);
        struct stat st {};
        if (::lstat(native.constData(), &st) == 0) {
            if (!S_ISDIR(st.st_mode))
                return PathResult::Unsafe;
            continue;
        }
        if (errno != ENOENT || ::mkdir(native.constData(), 0755) != 0)
            return PathResult::Failed;
    }
    return PathResult::Ok;
}

// Removes what an earlier entry left at path (a file or a link) so the new
// entry replaces it instead of writing through it. A directory stays.
PathResult clearEntryPath(const QString &path)
{
    const QByteArray native = QFile::encodeName(path);
    struct stat st {};
    if (::lstat(native.constData(), &st) != 0)
        return errno == ENOENT ? PathResult::Ok : PathResult::Failed;
    if (S_ISDIR(st.st_mode))
        return PathResult::Unsafe;
    return ::unlink(native.constData()) == 0 ? PathResult::Ok : PathResult::Failed;
}

// Where a link really ends up, following every link on the way (so "s/.."
// with s -> . is the folder above, not the one that holds s). For a target
// that does not exist, the deepest part that does, plus the rest.
QString resolvedLinkTarget(const QString &linkPath)
{
    char buf[PATH_MAX];
    const ssize_t n = ::readlink(QFile::encodeName(linkPath).constData(), buf, sizeof(buf) - 1);
    if (n < 0)
        return {};
    const QString target = QFile::decodeName(QByteArray(buf, static_cast<int>(n)));

    QString path = target.startsWith(QLatin1Char('/'))
        ? target
        : QFileInfo(linkPath).absolutePath() + QLatin1Char('/') + target;
    QString rest;
    for (;;) {
        const QString real = QFileInfo(path).canonicalFilePath();
        if (!real.isEmpty())
            return QDir::cleanPath(rest.isEmpty() ? real : real + QLatin1Char('/') + rest);
        const qsizetype slash = path.lastIndexOf(QLatin1Char('/'));
        if (slash <= 0)
            return {};
        const QString last = path.mid(slash + 1);
        rest = rest.isEmpty() ? last : last + QLatin1Char('/') + rest;
        path = path.left(slash);
    }
}

// Every link under root must point inside root. Checked once the whole
// archive is out, because a later entry can change where an earlier link
// leads.
bool linksStayInside(const QString &root)
{
    const QString canonicalRoot = QDir(root).canonicalPath();
    QDirIterator it(canonicalRoot, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo fi(it.next());
        if (fi.isSymLink() && !isInside(resolvedLinkTarget(fi.absoluteFilePath()), canonicalRoot))
            return false;
    }
    return true;
}

// The folder the user gets: the archive's single top-level folder when it has
// one, otherwise the staging folder itself (renamed after the archive).
QString resultRoot(const QString &stagingPath)
{
    const QFileInfoList top = QDir(stagingPath).entryInfoList(
        QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    if (top.size() == 1 && top.first().isDir() && !top.first().isSymLink())
        return top.first().absoluteFilePath();
    return stagingPath;
}

// Moves extracted contents from stagingDir into parentDir cleanly:
// - If stagingDir contains a single top-level directory, unwrap it directly
//   into parentDir (choosing a free name if one already exists).
// - Otherwise (multiple loose files / tarbomb), move stagingDir itself to
//   parentDir/<archiveBaseName> (with numeric suffix if needed).
ArchiveOps::Result finalizeExtractedStaging(const QString &stagingPath,
                                            const QString &parentDir,
                                            const QString &archiveName)
{
    QDir staging(stagingPath);
    if (staging.isEmpty(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        return {false, {}, QCoreApplication::translate("ArchiveOps", "“%1” is empty.").arg(archiveName)};

    const QString root = resultRoot(stagingPath);
    QString destPath;
    if (root != stagingPath) {
        destPath = ArchiveOps::uniqueDestination(parentDir, QFileInfo(root).fileName());
        if (!QDir().rename(root, destPath)) {
            return {false, {}, QCoreApplication::translate("ArchiveOps", "Could not move extracted folder into %1.")
                                   .arg(QFileInfo(parentDir).fileName())};
        }
        staging.removeRecursively();
    } else {
        destPath = ArchiveOps::uniqueDestination(parentDir, ArchiveOps::archiveBaseName(archiveName));
        if (!QDir().rename(stagingPath, destPath)) {
            return {false, {}, QCoreApplication::translate("ArchiveOps", "Could not create folder for “%1”.")
                                   .arg(archiveName)};
        }
    }

    const QString destName = QFileInfo(destPath).fileName();
    return {true, destPath,
            QCoreApplication::translate("ArchiveOps", "Extracted “%1” to “%2”").arg(archiveName, destName)};
}

ArchiveOps::Result extractWithLibArchive(const QString &archivePath,
                                         const QString &stagingPath,
                                         const QString &archiveName,
                                         const std::atomic_bool *cancel)
{
    const auto fail = [](const QString &message) { return ArchiveOps::Result{false, {}, message}; };
    const auto unsafePath = [&] {
        return fail(QCoreApplication::translate("ArchiveOps", "Blocked unsafe path inside “%1”.").arg(archiveName));
    };
    const auto noDirectory = [&] {
        return fail(QCoreApplication::translate("ArchiveOps", "Could not create directory while extracting “%1”.").arg(archiveName));
    };
    const auto noWrite = [&](const QString &name) {
        return fail(QCoreApplication::translate("ArchiveOps", "Could not write “%1” while extracting.").arg(name));
    };
    const auto pathError = [&](PathResult r) { return r == PathResult::Unsafe ? unsafePath() : noDirectory(); };

    ReadArchive a(archive_read_new(), &archive_read_free);
    if (!a)
        return fail(QCoreApplication::translate("ArchiveOps", "Could not initialize archive reader."));

    archive_read_support_filter_all(a.get());
    archive_read_support_format_all(a.get());

    const QByteArray nativePath = QFile::encodeName(archivePath);
    if (archive_read_open_filename(a.get(), nativePath.constData(), 65536) != ARCHIVE_OK) {
        return fail(QCoreApplication::translate("ArchiveOps", "Could not open “%1”: %2")
                        .arg(archiveName, QString::fromLocal8Bit(archive_error_string(a.get()))));
    }

    const QString root = QDir(stagingPath).canonicalPath();
    int entryCount = 0;
    quint64 totalBytes = 0;

    struct archive_entry *entry = nullptr;
    int r = ARCHIVE_OK;
    while ((r = archive_read_next_header(a.get(), &entry)) == ARCHIVE_OK) {
        if (cancelled(cancel))
            return fail(QCoreApplication::translate("ArchiveOps", "Cancelled."));
        if (++entryCount > kMaxEntries)
            return fail(QCoreApplication::translate("ArchiveOps", "“%1” exceeds the maximum entry limit.").arg(archiveName));

        const char *rawName = archive_entry_pathname_utf8(entry);
        if (!rawName)
            rawName = archive_entry_pathname(entry);
        const QString relPath = ArchiveOps::validateEntryPath(QString::fromUtf8(rawName ? rawName : ""));
        if (relPath.isEmpty())
            return unsafePath();

        if (archive_entry_hardlink(entry) != nullptr)
            return fail(QCoreApplication::translate("ArchiveOps", "Blocked unsafe hardlink inside “%1”.").arg(archiveName));

        const mode_t fileType = archive_entry_filetype(entry);
        const QString fullPath = root + QLatin1Char('/') + relPath;

        if (fileType == AE_IFDIR) {
            if (const PathResult pr = makeDirsInside(root, relPath); pr != PathResult::Ok)
                return pathError(pr);
            continue;
        }

        if (fileType != AE_IFLNK && fileType != AE_IFREG) {
            // Skip block/char devices, FIFOs, sockets for safety.
            archive_read_data_skip(a.get());
            continue;
        }

        if (const PathResult pr = makeDirsInside(root, parentOf(relPath)); pr != PathResult::Ok)
            return pathError(pr);
        if (const PathResult pr = clearEntryPath(fullPath); pr != PathResult::Ok)
            return pr == PathResult::Unsafe ? unsafePath() : noWrite(QFileInfo(fullPath).fileName());

        const QByteArray nativeOut = QFile::encodeName(fullPath);

        if (fileType == AE_IFLNK) {
            const char *rawTarget = archive_entry_symlink_utf8(entry);
            if (!rawTarget)
                rawTarget = archive_entry_symlink(entry);
            const QString target = QString::fromUtf8(rawTarget ? rawTarget : "");
            // A first, textual check; linksStayInside() decides once all is out.
            if (!ArchiveOps::isSymlinkTargetSafe(relPath, target))
                return fail(QCoreApplication::translate("ArchiveOps", "Blocked unsafe symbolic link inside “%1”.").arg(archiveName));
            if (::symlink(QFile::encodeName(target).constData(), nativeOut.constData()) != 0)
                return noWrite(QFileInfo(fullPath).fileName());
            continue;
        }

        // O_EXCL | O_NOFOLLOW: a new file, never one reached through a link.
        const int fd = ::open(nativeOut.constData(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (fd < 0)
            return noWrite(QFileInfo(fullPath).fileName());

        char buf[65536];
        for (;;) {
            if (cancelled(cancel)) {
                ::close(fd);
                return fail(QCoreApplication::translate("ArchiveOps", "Cancelled."));
            }
            const la_ssize_t n = archive_read_data(a.get(), buf, sizeof(buf));
            if (n < 0) {
                ::close(fd);
                return fail(QCoreApplication::translate("ArchiveOps", "Corrupt data while extracting “%1”.").arg(archiveName));
            }
            if (n == 0)
                break;
            totalBytes += static_cast<quint64>(n);
            if (totalBytes > kMaxExtractedBytes) {
                ::close(fd);
                return fail(QCoreApplication::translate("ArchiveOps", "“%1” exceeds the 4 GiB extraction safety limit.").arg(archiveName));
            }
            for (la_ssize_t done = 0; done < n;) {
                const ssize_t w = ::write(fd, buf + done, static_cast<size_t>(n - done));
                if (w < 0 && errno == EINTR)
                    continue;
                if (w <= 0) {
                    ::close(fd);
                    return fail(QCoreApplication::translate("ArchiveOps", "Disk write failed while extracting “%1”.").arg(archiveName));
                }
                done += w;
            }
        }

        // Keep the execute bit; never set setuid/setgid/sticky bits.
        const bool executable = (archive_entry_perm(entry) & 0100) != 0;
        ::fchmod(fd, executable ? 0755 : 0644);
        ::close(fd);
    }

    if (r != ARCHIVE_EOF) {
        return fail(QCoreApplication::translate("ArchiveOps", "Extraction failed for “%1”: %2")
                        .arg(archiveName, QString::fromLocal8Bit(archive_error_string(a.get()))));
    }
    return {true, stagingPath, {}};
}

bool addPathToLibArchive(struct archive *a,
                         const QString &fullPath,
                         const QString &relPath,
                         const QString &skipAbsolutePath,
                         int &entryCount,
                         const std::atomic_bool *cancel,
                         QString &errorOut)
{
    if (QFileInfo(fullPath).absoluteFilePath() == skipAbsolutePath)
        return true;

    if (cancelled(cancel)) {
        errorOut = QCoreApplication::translate("ArchiveOps", "Cancelled.");
        return false;
    }
    if (++entryCount > kMaxEntries) {
        errorOut = QCoreApplication::translate("ArchiveOps", "Too many files selected to compress.");
        return false;
    }

    const QFileInfo fi(fullPath);
    if (fi.isSymLink())
        return true; // Skip symlinks when creating archives to avoid leaking outside targets.

    using Entry = std::unique_ptr<struct archive_entry, decltype(&archive_entry_free)>;

    if (fi.isDir()) {
        Entry entry(archive_entry_new(), &archive_entry_free);
        archive_entry_set_pathname(entry.get(), (relPath + QLatin1Char('/')).toUtf8().constData());
        archive_entry_set_filetype(entry.get(), AE_IFDIR);
        archive_entry_set_perm(entry.get(), 0755);
        archive_entry_set_mtime(entry.get(), fi.lastModified().toSecsSinceEpoch(), 0);
        if (archive_write_header(a, entry.get()) != ARCHIVE_OK) {
            errorOut = QString::fromLocal8Bit(archive_error_string(a));
            return false;
        }

        const QFileInfoList children = QDir(fullPath).entryInfoList(
            QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo &child : children) {
            if (!addPathToLibArchive(a, child.absoluteFilePath(), relPath + QLatin1Char('/') + child.fileName(),
                                     skipAbsolutePath, entryCount, cancel, errorOut)) {
                return false;
            }
        }
        return true;
    }

    if (!fi.isFile())
        return true;

    QFile in(fullPath);
    if (!in.open(QIODevice::ReadOnly)) {
        errorOut = QCoreApplication::translate("ArchiveOps", "Could not read “%1”.").arg(fi.fileName());
        return false;
    }

    Entry entry(archive_entry_new(), &archive_entry_free);
    archive_entry_set_pathname(entry.get(), relPath.toUtf8().constData());
    archive_entry_set_size(entry.get(), fi.size());
    archive_entry_set_filetype(entry.get(), AE_IFREG);
    archive_entry_set_perm(entry.get(), fi.isExecutable() ? 0755 : 0644);
    archive_entry_set_mtime(entry.get(), fi.lastModified().toSecsSinceEpoch(), 0);
    if (archive_write_header(a, entry.get()) != ARCHIVE_OK) {
        errorOut = QString::fromLocal8Bit(archive_error_string(a));
        return false;
    }

    char buf[65536];
    while (!in.atEnd()) {
        if (cancelled(cancel)) {
            errorOut = QCoreApplication::translate("ArchiveOps", "Cancelled.");
            return false;
        }
        const qint64 n = in.read(buf, sizeof(buf));
        if (n < 0) {
            errorOut = QCoreApplication::translate("ArchiveOps", "Read error on “%1”.").arg(fi.fileName());
            return false;
        }
        if (n > 0 && archive_write_data(a, buf, static_cast<size_t>(n)) < 0) {
            errorOut = QString::fromLocal8Bit(archive_error_string(a));
            return false;
        }
    }
    return true;
}

ArchiveOps::Result compressWithLibArchive(const QString &parentDir,
                                          const QStringList &itemNames,
                                          const QString &destPath,
                                          const QString &format,
                                          const std::atomic_bool *cancel)
{
    WriteArchive a(archive_write_new(), &archive_write_free);
    if (!a)
        return {false, {}, QCoreApplication::translate("ArchiveOps", "Could not initialize archive writer.")};

    const QString fmt = format.toLower().trimmed();
    int setupRc = ARCHIVE_OK;
    if (fmt == QStringLiteral("tar.gz") || fmt == QStringLiteral("tgz")) {
        setupRc = archive_write_add_filter_gzip(a.get());
        if (setupRc == ARCHIVE_OK)
            setupRc = archive_write_set_format_pax_restricted(a.get());
    } else if (fmt == QStringLiteral("tar.zst") || fmt == QStringLiteral("tzst")) {
        setupRc = archive_write_add_filter_zstd(a.get());
        if (setupRc == ARCHIVE_OK)
            setupRc = archive_write_set_format_pax_restricted(a.get());
    } else if (fmt == QStringLiteral("tar.xz") || fmt == QStringLiteral("txz")) {
        setupRc = archive_write_add_filter_xz(a.get());
        if (setupRc == ARCHIVE_OK)
            setupRc = archive_write_set_format_pax_restricted(a.get());
    } else {
        setupRc = archive_write_set_format_zip(a.get());
    }
    if (setupRc != ARCHIVE_OK)
        return {false, {}, QString::fromLocal8Bit(archive_error_string(a.get()))};

    const QString tmpOut = destPath + QStringLiteral(".part");
    if (archive_write_open_filename(a.get(), QFile::encodeName(tmpOut).constData()) != ARCHIVE_OK)
        return {false, {}, QString::fromLocal8Bit(archive_error_string(a.get()))};

    const QString skipAbs = QFileInfo(tmpOut).absoluteFilePath();
    int entryCount = 0;
    QString err;
    for (const QString &name : itemNames) {
        if (name.isEmpty() || name.contains(QLatin1Char('/')) || name == QStringLiteral(".") || name == QStringLiteral(".."))
            continue;
        if (!addPathToLibArchive(a.get(), QDir(parentDir).filePath(name), name, skipAbs, entryCount, cancel, err)) {
            archive_write_close(a.get());
            QFile::remove(tmpOut);
            return {false, {}, err};
        }
    }

    if (archive_write_close(a.get()) != ARCHIVE_OK) {
        err = QString::fromLocal8Bit(archive_error_string(a.get()));
        QFile::remove(tmpOut);
        return {false, {}, err};
    }

    if (!QFile::rename(tmpOut, destPath)) {
        QFile::remove(tmpOut);
        return {false, {}, QCoreApplication::translate("ArchiveOps", "Could not save archive to disk.")};
    }

    const QString destName = QFileInfo(destPath).fileName();
    return {true, destPath, QCoreApplication::translate("ArchiveOps", "Created “%1”").arg(destName)};
}

} // namespace

ArchiveOps::ArchiveOps(QObject *parent)
    : QObject(parent)
{
}

// Closing the window or quitting stops the work, which then removes what it
// had written, so no hidden .freesbee-extract-XXXXXX folder stays behind.
ArchiveOps::~ArchiveOps()
{
    m_cancel->store(true);
    if (m_worker)
        m_worker->wait();
}

bool ArchiveOps::isArchive(const QString &fileName) const
{
    return isArchiveName(fileName);
}

QString ArchiveOps::baseNameFor(const QString &fileName) const
{
    return archiveBaseName(fileName);
}

bool ArchiveOps::isArchiveName(const QString &fileName)
{
    const QString lower = QFileInfo(fileName).fileName().toLower();
    if (lower.isEmpty())
        return false;
    const QStringList suffixes = compoundArchiveSuffixes();
    for (const QString &sfx : suffixes) {
        if (lower.endsWith(sfx) && lower.size() > sfx.size())
            return true;
    }
    return false;
}

QString ArchiveOps::archiveBaseName(const QString &fileName)
{
    const QString name = QFileInfo(fileName).fileName();
    const QString lower = name.toLower();
    const QStringList suffixes = compoundArchiveSuffixes();
    for (const QString &sfx : suffixes) {
        if (lower.endsWith(sfx) && name.size() > sfx.size())
            return name.left(name.size() - sfx.size());
    }
    const QString base = QFileInfo(name).completeBaseName();
    return base.isEmpty() ? QStringLiteral("Archive") : base;
}

QString ArchiveOps::validateEntryPath(const QString &rawPath)
{
    if (rawPath.isEmpty() || rawPath.size() > kMaxEntryPathLen)
        return {};

    for (const QChar ch : rawPath) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F)
            return {};
    }

    // Reject backslashes (Windows-style traversal) and leading slashes (absolute paths).
    if (rawPath.contains(QLatin1Char('\\')) || rawPath.startsWith(QLatin1Char('/')))
        return {};

    // Reject Windows drive letter prefixes such as "C:foo".
    if (rawPath.size() >= 2 && rawPath[0].isLetter() && rawPath[1] == QLatin1Char(':'))
        return {};

    const QStringList rawParts = rawPath.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    QStringList cleanParts;
    cleanParts.reserve(rawParts.size());
    for (const QString &part : rawParts) {
        if (part == QStringLiteral("."))
            continue;
        if (part == QStringLiteral(".."))
            return {};
        cleanParts.append(part);
    }

    if (cleanParts.isEmpty())
        return {};

    return cleanParts.join(QLatin1Char('/'));
}

bool ArchiveOps::isSymlinkTargetSafe(const QString &entryRelPath, const QString &linkTarget)
{
    if (linkTarget.isEmpty() || linkTarget.size() > kMaxEntryPathLen)
        return false;
    for (const QChar ch : linkTarget) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    if (linkTarget.startsWith(QLatin1Char('/')) || linkTarget.contains(QLatin1Char('\\')))
        return false;

    const QStringList entryParts = entryRelPath.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    int depth = qMax(0, static_cast<int>(entryParts.size()) - 1);

    const QStringList targetParts = linkTarget.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &part : targetParts) {
        if (part == QStringLiteral("."))
            continue;
        if (part == QStringLiteral("..")) {
            --depth;
            if (depth < 0)
                return false;
        } else {
            ++depth;
        }
    }
    return true;
}

QString ArchiveOps::sanitizeArchiveFileName(const QString &name)
{
    QString clean;
    clean.reserve(name.size());
    for (const QChar ch : name.trimmed()) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F)
            continue;
        if (ch == QLatin1Char('/') || ch == QLatin1Char('\\'))
            continue;
        clean.append(ch);
    }
    while (clean.startsWith(QLatin1Char('.')))
        clean.remove(0, 1);
    clean = clean.trimmed();
    if (clean.isEmpty() || clean == QStringLiteral(".") || clean == QStringLiteral(".."))
        return QStringLiteral("Archive");
    return clean.left(120);
}

QString ArchiveOps::uniqueDestination(const QString &dir, const QString &baseName, const QString &suffix)
{
    const QDir d(dir);
    QString candidate = d.filePath(baseName + suffix);
    if (!QFileInfo::exists(candidate) && !QFileInfo(candidate).isSymLink())
        return candidate;

    for (int n = 2; n < 10000; ++n) {
        candidate = d.filePath(QStringLiteral("%1 (%2)%3").arg(baseName).arg(n).arg(suffix));
        if (!QFileInfo::exists(candidate) && !QFileInfo(candidate).isSymLink())
            return candidate;
    }
    return d.filePath(baseName + QStringLiteral("-extract") + suffix);
}

ArchiveOps::Result ArchiveOps::extractSync(const QString &archivePath, const QString &parentDir,
                                           const std::atomic_bool *cancel)
{
    const QFileInfo fi(archivePath);
    if (!fi.exists() || !fi.isFile())
        return {false, {}, QCoreApplication::translate("ArchiveOps", "Archive file not found.")};

    const QString targetParent = parentDir.isEmpty() ? fi.absolutePath() : parentDir;
    QDir parent(targetParent);
    if (!parent.exists())
        return {false, {}, QCoreApplication::translate("ArchiveOps", "Destination folder does not exist.")};

    // Create a hidden temporary staging directory inside the same parent directory
    // (same filesystem so rename is atomic and never leaves half-extracted clutter).
    QTemporaryDir staging(parent.filePath(QStringLiteral(".freesbee-extract-XXXXXX")));
    if (!staging.isValid())
        return {false, {}, QCoreApplication::translate("ArchiveOps", "Could not create temporary extraction folder.")};
    staging.setAutoRemove(false);

    const QString archiveName = fi.fileName();
    Result res = extractWithLibArchive(fi.absoluteFilePath(), staging.path(), archiveName, cancel);
    if (res.ok && !linksStayInside(resultRoot(staging.path()))) {
        res = {false, {}, QCoreApplication::translate("ArchiveOps", "Blocked unsafe symbolic link inside “%1”.")
                              .arg(archiveName)};
    }
    if (res.ok)
        res = finalizeExtractedStaging(staging.path(), targetParent, archiveName);
    if (!res.ok)
        QDir(staging.path()).removeRecursively();
    return res;
}

ArchiveOps::Result ArchiveOps::compressSync(const QString &parentDir,
                                            const QStringList &itemNames,
                                            const QString &archiveName,
                                            const QString &format,
                                            const std::atomic_bool *cancel)
{
    if (itemNames.isEmpty())
        return {false, {}, QCoreApplication::translate("ArchiveOps", "Nothing selected to compress.")};

    const QString suffix = formatSuffix(format);
    QString cleanBase = sanitizeArchiveFileName(archiveName);
    if (cleanBase.toLower().endsWith(suffix))
        cleanBase = cleanBase.left(cleanBase.size() - suffix.size());
    if (cleanBase.isEmpty())
        cleanBase = QStringLiteral("Archive");

    const QString destPath = uniqueDestination(parentDir, cleanBase, suffix);
    return compressWithLibArchive(parentDir, itemNames, destPath, format, cancel);
}

void ArchiveOps::setBusy(bool busy, const QString &status)
{
    if (m_busy == busy && m_statusText == status)
        return;
    m_busy = busy;
    m_statusText = status;
    emit busyChanged();
}

void ArchiveOps::startWorker(QThread *worker)
{
    m_worker = worker;
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}

void ArchiveOps::extractHere(const QString &archivePath)
{
    if (m_busy)
        return;

    const QString archiveName = QFileInfo(archivePath).fileName();
    setBusy(true, tr("Extracting “%1”…").arg(archiveName));

    const QString parentDir = QFileInfo(archivePath).absolutePath();
    QPointer<ArchiveOps> self(this);
    std::shared_ptr<std::atomic_bool> cancel = m_cancel;
    startWorker(QThread::create([self, cancel, archivePath, parentDir]() {
        const Result res = ArchiveOps::extractSync(archivePath, parentDir, cancel.get());
        if (!self)
            return;
        QMetaObject::invokeMethod(self, [self, res]() {
            if (!self)
                return;
            self->setBusy(false);
            emit self->finished(res.ok, res.message, res.outputPath);
        }, Qt::QueuedConnection);
    }));
}

void ArchiveOps::compress(const QString &folderPath,
                          const QStringList &itemNames,
                          const QString &archiveName,
                          const QString &format)
{
    if (m_busy || itemNames.isEmpty())
        return;

    const QString label = itemNames.size() == 1
        ? tr("Compressing “%1”…").arg(itemNames.first())
        : tr("Compressing %1 items…").arg(itemNames.size());
    setBusy(true, label);

    QPointer<ArchiveOps> self(this);
    std::shared_ptr<std::atomic_bool> cancel = m_cancel;
    startWorker(QThread::create([self, cancel, folderPath, itemNames, archiveName, format]() {
        const Result res = ArchiveOps::compressSync(folderPath, itemNames, archiveName, format, cancel.get());
        if (!self)
            return;
        QMetaObject::invokeMethod(self, [self, res]() {
            if (!self)
                return;
            self->setBusy(false);
            emit self->finished(res.ok, res.message, res.outputPath);
        }, Qt::QueuedConnection);
    }));
}
