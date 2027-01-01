#include "foldermodel.h"

#include <freesbee/places.h>

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>

#include <algorithm>

namespace {

// A plain file name: no slash, not "." or "..".
bool isPlainName(const QString &name)
{
    return !name.isEmpty() && !name.contains(u'/') && name != QLatin1String(".")
        && name != QLatin1String("..");
}

bool existsOrLink(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() || info.isSymLink();
}

// name, or "name (2)", "name (3)"… (before the extension) when it is taken,
// as on the desktop.
QString freeName(const QDir &dir, const QString &name, bool folder)
{
    if (!existsOrLink(dir.filePath(name)))
        return name;
    const qsizetype dot = folder ? -1 : name.lastIndexOf(u'.');
    const QString base = dot > 0 ? name.left(dot) : name;
    const QString ext = dot > 0 ? name.mid(dot) : QString();
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1 (%2)%3").arg(base).arg(n).arg(ext);
        if (!existsOrLink(dir.filePath(candidate)))
            return candidate;
    }
}

} // namespace

FolderModel::FolderModel(QObject *parent)
    : QAbstractListModel(parent)
{
    // Copying a hundred files changes the folder a hundred times: read it
    // again once things settle.
    m_reload.setSingleShot(true);
    m_reload.setInterval(150);
    connect(&m_reload, &QTimer::timeout, this, [this] { apply(list()); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reload,
            qOverload<>(&QTimer::start));
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return e.name;
    case TypeRole: return e.dir ? QStringLiteral("dir") : QStringLiteral("file");
    case SizeRole: return e.size;
    case ModifiedRole: return e.modified;
    case PathRole: return QDir(m_path).filePath(e.name);
    case DisplayNameRole: return e.shown;
    }
    return {};
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {TypeRole, "type"},
        {SizeRole, "size"},
        {ModifiedRole, "modified"},
        {PathRole, "path"},
        {DisplayNameRole, "displayName"},
    };
}

void FolderModel::setPath(const QString &path)
{
    const QString clean = QDir::cleanPath(path.isEmpty() ? QDir::homePath() : path);
    if (clean == m_path)
        return;
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    m_path = clean;
    const QFileInfo info(m_path);
    if (info.isDir() && info.isReadable() && info.isExecutable())
        m_watcher.addPath(m_path);
    emit pathChanged();
    // A new folder is a new list: no point diffing it against the old one.
    beginResetModel();
    m_entries = list();
    endResetModel();
    emit countChanged();
}

void FolderModel::setShowHidden(bool show)
{
    if (show == m_showHidden)
        return;
    m_showHidden = show;
    emit showHiddenChanged();
    apply(list());
}

void FolderModel::setSortField(const QString &field)
{
    if (field == m_sortField || (field != QLatin1String("name") && field != QLatin1String("size")
                                 && field != QLatin1String("modified")))
        return;
    m_sortField = field;
    emit sortChanged();
    beginResetModel();
    m_entries = list();
    endResetModel();
}

void FolderModel::setSortAscending(bool ascending)
{
    if (ascending == m_ascending)
        return;
    m_ascending = ascending;
    emit sortChanged();
    beginResetModel();
    m_entries = list();
    endResetModel();
}

qint64 FolderModel::freeSpace() const
{
    const QStorageInfo storage(m_path);
    return storage.isValid() ? storage.bytesAvailable() : -1;
}

QString FolderModel::filePath(const QString &name) const
{
    return isPlainName(name) ? QDir(m_path).filePath(name) : QString();
}

bool FolderModel::exists(const QString &name) const
{
    if (!isPlainName(name))
        return false;
    const QFileInfo info(QDir(m_path).filePath(name));
    return info.exists() || info.isSymLink();
}

bool FolderModel::isDir(const QString &name) const
{
    return isPlainName(name) && QFileInfo(QDir(m_path).filePath(name)).isDir();
}

void FolderModel::refresh()
{
    apply(list());
}

bool FolderModel::rename(const QString &from, const QString &to)
{
    if (!isPlainName(from) || !isPlainName(to)) {
        emit failed(tr("“%1” is not a valid name.").arg(isPlainName(from) ? to : from));
        return false;
    }
    const QDir dir(m_path);
    if (existsOrLink(dir.filePath(to))) {
        emit failed(tr("“%1” already exists here.").arg(to));
        return false;
    }
    if (!QDir().rename(dir.filePath(from), dir.filePath(to))) {
        emit failed(tr("Could not rename “%1”.").arg(from));
        return false;
    }
    apply(list());
    return true;
}

int FolderModel::moveToTrash(const QStringList &names)
{
    // Qt fails (EBADF) when ~/.local/share does not exist yet.
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    int moved = 0;
    for (const QString &name : names) {
        if (isPlainName(name) && QFile::moveToTrash(QDir(m_path).filePath(name)))
            ++moved;
    }
    if (moved < names.size())
        emit failed(tr("Could not move %n item(s) to the Trash.", nullptr, int(names.size() - moved)));
    apply(list());
    return moved;
}

void FolderModel::setError(const QString &error)
{
    if (error == m_error)
        return;
    m_error = error;
    emit errorChanged();
}

bool FolderModel::lessThan(const Entry &a, const Entry &b) const
{
    if (a.dir != b.dir)
        return a.dir;  // folders first, whatever the order
    static const QCollator collator = [] {
        QCollator c;
        c.setNumericMode(true);
        c.setCaseSensitivity(Qt::CaseInsensitive);
        return c;
    }();
    int r = 0;
    if (m_sortField == QLatin1String("size"))
        r = a.size < b.size ? -1 : a.size > b.size ? 1 : 0;
    else if (m_sortField == QLatin1String("modified"))
        r = a.modified < b.modified ? -1 : a.modified > b.modified ? 1 : 0;
    if (r == 0)
        // By the name on screen: Imagens sorts where the eye looks for it.
        r = collator.compare(a.shown.isEmpty() ? a.name : a.shown, b.shown.isEmpty() ? b.name : b.shown);
    return m_ascending ? r < 0 : r > 0;
}

QList<FolderModel::Entry> FolderModel::list() const
{
    QList<Entry> entries;
    const QFileInfo folder(m_path);
    QString error;
    if (!folder.exists())
        error = tr("“%1” does not exist.").arg(m_path);
    else if (!folder.isDir())
        error = tr("“%1” is not a folder.").arg(m_path);
    else if (!folder.isReadable() || !folder.isExecutable())
        error = tr("You do not have permission to see the contents of “%1”.").arg(folder.fileName());
    const_cast<FolderModel *>(this)->setError(error);
    if (!error.isEmpty())
        return entries;

    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System;
    if (m_showHidden)
        filters |= QDir::Hidden;
    const QFileInfoList infos = QDir(m_path).entryInfoList(filters, QDir::NoSort);
    entries.reserve(infos.size());
    const QHash<QString, QString> standard = Freesbee::Places::standardFolders();
    const QDir dir(m_path);
    for (const QFileInfo &info : infos) {
        QString shown;
        if (info.isDir()) {
            shown = standard.value(QDir::cleanPath(dir.filePath(info.fileName())));
            if (shown == info.fileName())
                shown.clear();
        }
        entries.append({info.fileName(), info.isDir(), shown, info.isDir() ? 0 : info.size(), info.lastModified()});
    }
    std::sort(entries.begin(), entries.end(),
              [this](const Entry &a, const Entry &b) { return lessThan(a, b); });
    return entries;
}

// Turns the current rows into `next` with inserts, removals and changes
// instead of a reset, so the view keeps its place. Both lists are in the same
// order; an entry whose sort key changed only costs a remove and an insert.
void FolderModel::apply(const QList<Entry> &next)
{
    const qsizetype before = m_entries.size();
    qsizetype i = 0, j = 0;
    while (i < m_entries.size() || j < next.size()) {
        if (i < m_entries.size() && j < next.size() && m_entries.at(i).name == next.at(j).name) {
            if (!(m_entries.at(i) == next.at(j))) {
                m_entries[i] = next.at(j);
                emit dataChanged(index(int(i)), index(int(i)));
            }
            ++i;
            ++j;
        } else if (j < next.size() && (i >= m_entries.size() || lessThan(next.at(j), m_entries.at(i)))) {
            beginInsertRows({}, int(i), int(i));
            m_entries.insert(i, next.at(j));
            endInsertRows();
            ++i;
            ++j;
        } else {
            beginRemoveRows({}, int(i), int(i));
            m_entries.removeAt(i);
            endRemoveRows();
        }
    }
    if (m_entries.size() != before)
        emit countChanged();
}

QString FolderModel::create(const QString &name, bool folder)
{
    if (!isPlainName(name)) {
        emit failed(tr("“%1” is not a valid name.").arg(name));
        return {};
    }
    const QDir dir(m_path);
    const QString chosen = freeName(dir, name, folder);
    bool ok = false;
    if (folder) {
        ok = dir.mkdir(chosen);
    } else {
        QFile file(dir.filePath(chosen));
        ok = file.open(QIODevice::NewOnly | QIODevice::WriteOnly);
    }
    if (!ok) {
        emit failed(folder ? tr("Could not make a folder here.") : tr("Could not make a file here."));
        return {};
    }
    apply(list());  // in the model now, so the view can rename it at once
    return chosen;
}

QString FolderModel::displayName(const QString &path) const
{
    return Freesbee::Places::displayName(path);
}

QVariantList FolderModel::places()
{
    const QList<QPair<const char *, QStandardPaths::StandardLocation>> list = {
        {"home", QStandardPaths::HomeLocation},
        {"desktop", QStandardPaths::DesktopLocation},
        {"documents", QStandardPaths::DocumentsLocation},
        {"downloads", QStandardPaths::DownloadLocation},
        {"music", QStandardPaths::MusicLocation},
        {"pictures", QStandardPaths::PicturesLocation},
        {"videos", QStandardPaths::MoviesLocation},
    };
    QVariantList out;
    QStringList seen;
    for (const auto &[key, location] : list) {
        const QString path = QStandardPaths::writableLocation(location);
        if (path.isEmpty() || seen.contains(path) || !QFileInfo(path).isDir())
            continue;
        seen << path;
        out << QVariantMap{
            {QStringLiteral("key"), QLatin1String(key)},
            {QStringLiteral("name"), Freesbee::Places::displayName(path)},
            {QStringLiteral("path"), path},
        };
    }
    return out;
}
