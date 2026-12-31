#include "trashmodel.h"

#include <freesbee/sound.h>

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>

#include <algorithm>

#include <unistd.h>

namespace {

qint64 sizeOf(const QFileInfo &info)
{
    if (!info.isDir() || info.isSymLink())
        return info.size();
    qint64 total = 0;
    QDirIterator it(info.filePath(), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo f = it.fileInfo();
        if (!f.isDir() || f.isSymLink())
            total += f.size();
    }
    return total;
}

bool removeAll(const QString &path)
{
    const QFileInfo info(path);
    if (info.isDir() && !info.isSymLink())
        return QDir(path).removeRecursively();
    return QFile::remove(path);
}

// "name (2).txt", "name (3).txt"… for a place that is taken.
QString freeName(const QString &path)
{
    const QFileInfo info(path);
    const QString dir = info.absolutePath();
    const QString base = info.isDir() ? info.fileName() : info.completeBaseName();
    const QString suffix = info.isDir() || info.suffix().isEmpty() ? QString() : u'.' + info.suffix();
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1/%2 (%3)%4").arg(dir, base).arg(n).arg(suffix);
        if (!QFileInfo::exists(candidate) && !QFileInfo(candidate).isSymLink())
            return candidate;
    }
}

// A .trashinfo's Path (percent-decoded) and DeletionDate. Read by hand:
// QSettings would split a path with a comma into a list.
std::pair<QString, QString> readInfo(const QString &file)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    QString path, date;
    bool inGroup = false;
    while (!f.atEnd()) {
        const QByteArray line = f.readLine().trimmed();
        if (line.startsWith('[')) {
            inGroup = line == "[Trash Info]";
            continue;
        }
        if (!inGroup)
            continue;
        if (line.startsWith("Path="))
            path = QUrl::fromPercentEncoding(line.mid(5));
        else if (line.startsWith("DeletionDate="))
            date = QString::fromUtf8(line.mid(13));
    }
    return {path, date};
}

} // namespace

TrashModel::TrashModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_reload.setSingleShot(true);
    m_reload.setInterval(150);
    connect(&m_reload, &QTimer::timeout, this, [this] {
        watch();
        apply(list());
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reload, qOverload<>(&QTimer::start));
}

QStringList TrashModel::trashDirs()
{
    QStringList dirs{QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/Trash")};
    const QString uid = QString::number(getuid());
    const QString homeRoot = QStorageInfo(QDir::homePath()).rootPath();
    for (const QStorageInfo &volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isValid() || !volume.isReady() || volume.isReadOnly() || volume.rootPath() == homeRoot)
            continue;
        const QString root = volume.rootPath() == QLatin1String("/") ? QString() : volume.rootPath();
        // $topdir/.Trash/$uid only when .Trash is a sticky directory, as the
        // spec asks; then $topdir/.Trash-$uid.
        const QFileInfo shared(root + QStringLiteral("/.Trash"));
        if (shared.isDir() && !shared.isSymLink())
            dirs << shared.filePath() + u'/' + uid;
        dirs << root + QStringLiteral("/.Trash-") + uid;
    }
    return dirs;
}

void TrashModel::setActive(bool active)
{
    if (active == m_active)
        return;
    m_active = active;
    if (active) {
        watch();
        apply(list());
    } else if (!m_watcher.directories().isEmpty()) {
        m_watcher.removePaths(m_watcher.directories());
    }
    emit activeChanged();
}

void TrashModel::watch()
{
    if (!m_active)
        return;
    QStringList want;
    const QStringList dirs = trashDirs();
    for (const QString &dir : dirs) {
        for (const QString &sub : {QStringLiteral("/files"), QStringLiteral("/info")}) {
            if (QFileInfo(dir + sub).isDir())
                want << dir + sub;
        }
        // Until the home trash (or its files/) exists, watch where it will
        // appear; other file systems' trashes show up on the next refresh.
        if (dir == dirs.first() && !QFileInfo(dir + QStringLiteral("/files")).isDir()) {
            const QString parent = QFileInfo(dir).isDir() ? dir : QFileInfo(dir).absolutePath();
            if (QFileInfo(parent).isDir())
                want << parent;
        }
    }
    const QStringList have = m_watcher.directories();
    for (const QString &dir : have) {
        if (!want.contains(dir))
            m_watcher.removePath(dir);
    }
    for (const QString &dir : want) {
        if (!have.contains(dir))
            m_watcher.addPath(dir);
    }
}

QList<TrashModel::Entry> TrashModel::list() const
{
    QList<Entry> out;
    QSet<QString> names;
    const QStringList dirs = trashDirs();
    for (qsizetype d = 0; d < dirs.size(); ++d) {
        const QString &dir = dirs.at(d);
        // Paths in another file system's trash are relative to its top.
        const QString top = d == 0 ? QString() : QFileInfo(dir).absolutePath().remove(QRegularExpression(QStringLiteral("/\\.Trash$")));
        const QDir files(dir + QStringLiteral("/files"));
        const QFileInfoList items = files.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
        for (const QFileInfo &item : items) {
            Entry e;
            e.file = item.filePath();
            e.info = dir + QStringLiteral("/info/") + item.fileName() + QStringLiteral(".trashinfo");
            e.dir = item.isDir() && !item.isSymLink();
            e.size = sizeOf(item);
            const auto [path, date] = readInfo(e.info);
            if (!path.isEmpty())
                e.origin = QDir::cleanPath(path.startsWith(u'/') ? path : top + u'/' + path);
            e.deleted = QDateTime::fromString(date, Qt::ISODate);
            if (!e.deleted.isValid())
                e.deleted = item.lastModified();
            // The name people know: the original one. Keys must be unique.
            QString name = e.origin.isEmpty() ? item.fileName() : QFileInfo(e.origin).fileName();
            if (names.contains(name))
                name = item.fileName();
            for (int n = 2; names.contains(name); ++n)
                name = item.fileName() + QStringLiteral(" (%1)").arg(n);
            names.insert(name);
            e.name = name;
            out << e;
        }
    }
    sortEntries(out);
    return out;
}

void TrashModel::sortEntries(QList<Entry> &entries) const
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(entries.begin(), entries.end(), [&](const Entry &a, const Entry &b) {
        if (a.dir != b.dir)
            return a.dir;
        int c = 0;
        if (m_sortField == QLatin1String("size"))
            c = a.size < b.size ? -1 : a.size > b.size ? 1 : 0;
        else if (m_sortField == QLatin1String("modified"))
            c = a.deleted > b.deleted ? -1 : a.deleted < b.deleted ? 1 : 0;  // newest first
        if (c == 0)
            c = collator.compare(a.name, b.name);
        return m_ascending ? c < 0 : c > 0;
    });
}

void TrashModel::setSortField(const QString &field)
{
    if (field == m_sortField)
        return;
    m_sortField = field;
    emit sortChanged();
    if (m_active)
        apply(list());
}

void TrashModel::setSortAscending(bool ascending)
{
    if (ascending == m_ascending)
        return;
    m_ascending = ascending;
    emit sortChanged();
    if (m_active)
        apply(list());
}

void TrashModel::apply(const QList<Entry> &next)
{
    if (next == m_entries)
        return;
    // Small lists, and the order is by date: reset, but keep the view's
    // selection by names (the view keeps names).
    beginResetModel();
    m_entries = next;
    endResetModel();
    emit countChanged();
}

int TrashModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QVariant TrashModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return e.name;
    case TypeRole: return e.dir ? QStringLiteral("dir") : QStringLiteral("file");
    case SizeRole: return e.size;
    case ModifiedRole: return e.deleted;
    case PathRole: return e.file;
    case OriginRole: return e.origin;
    }
    return {};
}

QHash<int, QByteArray> TrashModel::roleNames() const
{
    return {
        {NameRole, "name"}, {TypeRole, "type"}, {SizeRole, "size"},
        {ModifiedRole, "modified"}, {PathRole, "path"}, {OriginRole, "origin"},
    };
}

qint64 TrashModel::totalSize() const
{
    qint64 total = 0;
    for (const Entry &e : m_entries)
        total += e.size;
    return total;
}

const TrashModel::Entry *TrashModel::find(const QString &name) const
{
    for (const Entry &e : m_entries) {
        if (e.name == name)
            return &e;
    }
    return nullptr;
}

QString TrashModel::origin(const QString &name) const
{
    const Entry *e = find(name);
    return e ? e->origin : QString();
}

bool TrashModel::isDir(const QString &name) const
{
    const Entry *e = find(name);
    return e && e->dir;
}

void TrashModel::refresh()
{
    watch();
    apply(list());
}

int TrashModel::restore(const QStringList &names)
{
    int done = 0;
    QStringList problems;
    for (const QString &name : names) {
        const Entry *e = find(name);
        if (!e)
            continue;
        if (e->origin.isEmpty()) {
            problems << tr("“%1” does not say where it came from.").arg(name);
            continue;
        }
        QString target = e->origin;
        if (QFileInfo::exists(target) || QFileInfo(target).isSymLink())
            target = freeName(target);
        if (!QDir().mkpath(QFileInfo(target).absolutePath()) || !QFile::rename(e->file, target)) {
            problems << tr("Could not put back “%1” in %2.").arg(name, QFileInfo(target).absolutePath());
            continue;
        }
        QFile::remove(e->info);
        ++done;
    }
    refresh();
    if (!problems.isEmpty())
        emit failed(problems.join(u' '));
    return done;
}

int TrashModel::remove(const QStringList &names)
{
    int done = 0;
    for (const QString &name : names) {
        const Entry *e = find(name);
        if (!e)
            continue;
        if (removeAll(e->file)) {
            QFile::remove(e->info);
            ++done;
        }
    }
    refresh();
    if (done < names.size())
        emit failed(names.size() - done == 1 ? tr("Could not delete one item.")
                                         : tr("Could not delete %1 items.").arg(names.size() - done));
    return done;
}

int TrashModel::empty()
{
    // Everything in every trash, listed or not (a model not shown yet).
    const QList<Entry> all = list();
    int done = 0;
    for (const Entry &e : all) {
        if (removeAll(e.file)) {
            QFile::remove(e.info);
            ++done;
        }
    }
    // The size cache describes files/ (spec 1.0): stale once emptied.
    for (const QString &dir : trashDirs())
        QFile::remove(dir + QStringLiteral("/directorysizes"));
    refresh();
    if (done > 0)
        Freesbee::playSound(QStringLiteral("trash-empty"));
    if (done < all.size())
        emit failed(all.size() - done == 1 ? tr("Could not delete one item.")
                                       : tr("Could not delete %1 items.").arg(all.size() - done));
    return done;
}
