#include "desktopfolder.h"

#include <algorithm>

#include <freesbee/desktopfile.h>
#include <freesbee/freesbeesettings.h>

#include "desktopentries.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QProcess>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

namespace {

const QString homeKey = QStringLiteral(":home");
const QString trashKey = QStringLiteral(":trash");

bool isSystem(const QString &key)
{
    return key == homeKey || key == trashKey;
}

// The Trash opens through xdg-open, as a trash:/// URL; files and folders go
// through Freesbee::DesktopFile::openFile.
bool xdgOpen(const QString &path)
{
    return QProcess::startDetached(QStringLiteral("xdg-open"), {path}, QDir::homePath());
}

// A link into an application directory (an installed app), or a file the
// user marked executable.
bool isTrusted(const QFileInfo &info)
{
    const QString target = info.canonicalFilePath();
    if (target.isEmpty())
        return false;
    if (info.isSymLink()) {
        const QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
        for (const QString &dir : dirs) {
            const QString canonical = QFileInfo(dir).canonicalFilePath();
            if (!canonical.isEmpty() && target.startsWith(canonical + u'/'))
                return true;
        }
    }
    return QFileInfo(target).isExecutable();
}

// The user folder (XDG user dir) a folder is, or "" for any other: these
// get the full honey folder with their emblem, as Files' sidebar has them.
QString place(const QFileInfo &info)
{
    static const QList<QPair<QStandardPaths::StandardLocation, const char *>> places = {
        {QStandardPaths::DocumentsLocation, "documents"},
        {QStandardPaths::DownloadLocation, "downloads"},
        {QStandardPaths::MusicLocation, "music"},
        {QStandardPaths::PicturesLocation, "pictures"},
        {QStandardPaths::MoviesLocation, "videos"},
    };
    const QString target = info.canonicalFilePath();
    const QString home = QDir::home().canonicalPath();
    for (const auto &[location, id] : places) {
        const QString dir = QFileInfo(QStandardPaths::writableLocation(location)).canonicalFilePath();
        // Unset XDG dirs fall back to Home, which is not one of them.
        if (!dir.isEmpty() && dir != home && dir == target)
            return QLatin1String(id);
    }
    return {};
}

// A broad kind of file, for its icon.
QString fileType(const QFileInfo &info)
{
    static const QMimeDatabase db;
    const QMimeType mime = db.mimeTypeForFile(info);
    const QString name = mime.name();
    if (name.startsWith(QLatin1String("image/")))
        return QStringLiteral("image");
    if (name.startsWith(QLatin1String("audio/")))
        return QStringLiteral("audio");
    if (name.startsWith(QLatin1String("video/")))
        return QStringLiteral("video");
    if (name == QLatin1String("application/pdf"))
        return QStringLiteral("pdf");
    for (const char *archive : {"application/zip", "application/x-tar", "application/gzip",
                                "application/x-xz", "application/x-bzip2", "application/zstd",
                                "application/x-7z-compressed", "application/vnd.rar",
                                "application/x-compressed-tar"}) {
        if (mime.inherits(QLatin1String(archive)))
            return QStringLiteral("archive");
    }
    for (const char *code : {"application/x-shellscript", "application/json", "application/xml",
                             "text/html", "text/css", "application/javascript"}) {
        if (mime.inherits(QLatin1String(code)))
            return QStringLiteral("code");
    }
    if (mime.inherits(QStringLiteral("text/plain")))
        return name.startsWith(QLatin1String("text/x-")) ? QStringLiteral("code") : QStringLiteral("text");
    return QStringLiteral("file");
}

// "Notes.txt" → "Notes (2).txt", the first name not taken in dir.
QString freeName(const QDir &dir, const QString &name)
{
    if (!QFileInfo(dir.filePath(name)).exists() && !QFileInfo(dir.filePath(name)).isSymLink())
        return name;
    const qsizetype dot = name.indexOf(u'.', 1);
    const QString base = dot > 0 ? name.left(dot) : name;
    const QString ext = dot > 0 ? name.mid(dot) : QString();
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1 (%2)%3").arg(base).arg(n).arg(ext);
        const QFileInfo info(dir.filePath(candidate));
        if (!info.exists() && !info.isSymLink())
            return candidate;
    }
}

} // namespace

DesktopFolder::DesktopFolder(QObject *parent)
    : QObject(parent)
    , m_path(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation))
    , m_statePath(QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation)
                  + QStringLiteral("/freesbee/desktop.json"))
{
    // Copying many files writes the folder many times: rescan once it settles.
    m_rescan.setSingleShot(true);
    m_rescan.setInterval(200);
    connect(&m_rescan, &QTimer::timeout, this, &DesktopFolder::scan);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_rescan,
            qOverload<>(&QTimer::start));
    // Home and Trash are shown or hidden in settings (Settings → Desktop, or
    // their right-click menu here).
    connect(Freesbee::Settings::instance(), &Freesbee::Settings::desktopChanged, this, [this] {
        if (m_active)
            scan();
    });
}

bool DesktopFolder::systemShown(const QString &key) const
{
    const auto *settings = Freesbee::Settings::instance();
    return key == homeKey ? settings->showHomeOnDesktop() : settings->showTrashOnDesktop();
}

QString DesktopFolder::trashFiles() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
         + QStringLiteral("/Trash/files");
}

QString DesktopFolder::filePath(const QString &key) const
{
    if (key == homeKey)
        return QDir::homePath();
    if (key == trashKey)
        return trashFiles();
    if (key.isEmpty() || key.contains(u'/') || key == QLatin1String("..") || key == QLatin1String("."))
        return {};
    return QDir(m_path).filePath(key);
}

QString DesktopFolder::lastTrashed() const
{
    return m_trashedFrom.isEmpty() ? QString() : QFileInfo(m_trashedFrom).fileName();
}

void DesktopFolder::setRows(int rows)
{
    if (rows <= 0 || (rows == m_rows && m_rowsKnown))
        return;
    m_rows = rows;
    m_rowsKnown = true;
    if (m_active)
        scan();
    else
        emit changed();
}

void DesktopFolder::load()
{
    QFile file(m_statePath);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonObject cells = root.value(QStringLiteral("positions")).toObject();
    for (auto it = cells.begin(); it != cells.end(); ++it) {
        const QJsonArray cell = it.value().toArray();
        if (cell.size() == 2)
            m_cells.insert(it.key(), QPoint(cell.at(0).toInt(), cell.at(1).toInt()));
    }

    // Before settings.ini, Home and Trash being hidden was kept here: move it
    // there once, then save the file without it.
    const QJsonObject system = root.value(QStringLiteral("system")).toObject();
    if (!system.isEmpty()) {
        auto *settings = Freesbee::Settings::instance();
        if (!system.value(QStringLiteral("home")).toBool(true) && !settings->contains(QStringLiteral("desktop/showHome")))
            settings->setShowHomeOnDesktop(false);
        if (!system.value(QStringLiteral("trash")).toBool(true) && !settings->contains(QStringLiteral("desktop/showTrash")))
            settings->setShowTrashOnDesktop(false);
        save();
    }
}

void DesktopFolder::save() const
{
    QJsonObject cells;
    for (auto it = m_cells.begin(); it != m_cells.end(); ++it)
        cells.insert(it.key(), QJsonArray{it.value().x(), it.value().y()});
    const QJsonObject root{
        {QStringLiteral("version"), 1},
        {QStringLiteral("positions"), cells},
    };
    QDir().mkpath(QFileInfo(m_statePath).path());
    QSaveFile file(m_statePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
        file.commit();
    }
}

void DesktopFolder::watch()
{
    for (const QString &dir : {m_path, trashFiles()}) {
        if (QFileInfo(dir).isDir() && !m_watcher.directories().contains(dir))
            m_watcher.addPath(dir);
    }
}

void DesktopFolder::scan()
{
    if (!m_active) {
        m_active = true;
        load();
    }
    watch();

    QList<QVariantMap> list;
    for (const QString &key : {homeKey, trashKey}) {
        if (systemShown(key)) {
            list << QVariantMap{
                {QStringLiteral("key"), key},
                {QStringLiteral("name"), key == homeKey ? tr("Home") : tr("Trash")},
                {QStringLiteral("kind"), key.mid(1)},
            };
        }
    }

    // Folders first, then files, by name; hidden files stay hidden. System
    // lists broken links too.
    const QFileInfoList entries = QDir(m_path).entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase | QDir::LocaleAware);
    for (const QFileInfo &info : entries) {
        const QString key = info.fileName();
        QVariantMap item{
            {QStringLiteral("key"), key},
            {QStringLiteral("name"), key},
            {QStringLiteral("link"), info.isSymLink()},
        };
        const bool desktopFile = key.endsWith(QLatin1String(".desktop"));
        const QString shortName = desktopFile ? key.chopped(int(qstrlen(".desktop"))) : key;
        if (info.isSymLink() && !info.exists()) {
            item[QStringLiteral("kind")] = QStringLiteral("broken");
            item[QStringLiteral("name")] = shortName;
        } else if (desktopFile && info.isFile()) {
            const QVariantMap app = DesktopEntries::readFile(info.absoluteFilePath());
            if (app.isEmpty()) {
                // Not an app, or its program is gone (uninstalled).
                item[QStringLiteral("kind")] = QStringLiteral("broken");
                item[QStringLiteral("name")] = shortName;
            } else {
                item[QStringLiteral("kind")] = QStringLiteral("app");
                item[QStringLiteral("name")] = app.value(QStringLiteral("name"));
                item[QStringLiteral("iconSource")] = app.value(QStringLiteral("iconSource"));
                item[QStringLiteral("plate")] = app.value(QStringLiteral("plate"));
                item[QStringLiteral("square")] = app.value(QStringLiteral("square"));
                item[QStringLiteral("trusted")] = isTrusted(info);
            }
        } else if (info.isDir()) {
            item[QStringLiteral("kind")] = QStringLiteral("folder");
            item[QStringLiteral("place")] = place(info);
        } else {
            item[QStringLiteral("kind")] = QStringLiteral("file");
            item[QStringLiteral("fileType")] = fileType(info);
        }
        list << item;
    }

    // Cells: items keep theirs; names gone from the folder lose theirs; new
    // ones (and any on a row that no longer fits, or on a taken cell) take
    // the first free cell, down a column, then the next column. Until the
    // screen says how many rows fit, nothing is decided for good.
    QHash<QString, QPoint> cells = m_cells;
    bool dirty = false;
    QSet<QString> present;
    for (const QVariantMap &item : std::as_const(list))
        present.insert(item.value(QStringLiteral("key")).toString());
    for (auto it = cells.begin(); it != cells.end();) {
        if (present.contains(it.key())) {
            ++it;
        } else {
            it = cells.erase(it);
            dirty = true;
        }
    }

    auto cellId = [](QPoint p) { return (quint64(quint32(p.x())) << 32) | quint32(p.y()); };
    QSet<quint64> taken;
    QStringList unplaced;
    for (const QVariantMap &item : std::as_const(list)) {
        const QString key = item.value(QStringLiteral("key")).toString();
        const auto it = cells.constFind(key);
        if (it != cells.constEnd() && it->x() >= 0 && it->y() >= 0 && it->y() < m_rows
            && !taken.contains(cellId(*it))) {
            taken.insert(cellId(*it));
        } else {
            unplaced << key;
        }
    }
    QPoint next(0, 0);
    for (const QString &key : std::as_const(unplaced)) {
        while (taken.contains(cellId(next))) {
            next.ry() += 1;
            if (next.y() >= m_rows)
                next = QPoint(next.x() + 1, 0);
        }
        cells.insert(key, next);
        taken.insert(cellId(next));
        dirty = true;
    }
    if (m_rowsKnown) {
        m_cells = cells;
        if (dirty)
            save();
    }

    QVariantList items;
    for (QVariantMap &item : list) {
        const QPoint cell = cells.value(item.value(QStringLiteral("key")).toString());
        item[QStringLiteral("column")] = cell.x();
        item[QStringLiteral("row")] = cell.y();
        items << item;
    }

    const bool trashFull = !QDir(trashFiles()).isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot
                                                       | QDir::Hidden | QDir::System);
    if (items != m_items || trashFull != m_trashFull) {
        m_items = items;
        m_trashFull = trashFull;
        emit changed();
    }
}

bool DesktopFolder::open(const QString &key)
{
    const QString path = filePath(key);
    if (path.isEmpty())
        return false;
    // The trash as a trash (restore, empty), not as the folder it keeps
    // files in: the file manager handles trash:/// (freesbee-mimeapps.list).
    if (key == trashKey)
        return xdgOpen(QStringLiteral("trash:///"));
    const QFileInfo info(path);
    if (key.endsWith(QLatin1String(".desktop")) && info.isFile()) {
        if (!isTrusted(info))
            return false;
        const QStringList argv = DesktopEntries::readFile(path).value(QStringLiteral("argv")).toStringList();
        return !argv.isEmpty()
            && QProcess::startDetached(argv.first(), argv.mid(1), QDir::homePath());
    }
    return Freesbee::DesktopFile::openFile(path);
}

bool DesktopFolder::trustAndOpen(const QString &key)
{
    const QString path = filePath(key);
    if (path.isEmpty() || isSystem(key))
        return false;
    const QString target = QFileInfo(path).canonicalFilePath();
    if (target.isEmpty())
        return false;
    QFile file(target);
    if (!file.setPermissions(file.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser))
        return false;
    scan();
    return open(key);
}

bool DesktopFolder::addApp(const QString &desktopFile)
{
    const QString target = QFileInfo(desktopFile).canonicalFilePath();
    if (target.isEmpty() || !QDir().mkpath(m_path))
        return false;
    const QDir dir(m_path);
    const QFileInfoList links = dir.entryInfoList(QDir::Files | QDir::System);
    for (const QFileInfo &info : links) {
        if (info.isSymLink() && info.canonicalFilePath() == target)
            return true;  // already there
    }
    const QString name = freeName(dir, QFileInfo(desktopFile).fileName());
    if (!QFile::link(desktopFile, dir.filePath(name)))
        return false;
    scan();
    return true;
}

bool DesktopFolder::removeLink(const QString &key)
{
    const QString path = filePath(key);
    if (path.isEmpty() || isSystem(key) || !QFileInfo(path).isSymLink())
        return false;
    if (!QFile::remove(path))
        return false;
    scan();
    return true;
}

bool DesktopFolder::moveToTrash(const QString &key)
{
    const QString path = filePath(key);
    if (path.isEmpty() || isSystem(key))
        return false;
    // Qt fails (EBADF) when ~/.local/share does not exist yet, as on a new
    // account.
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    QString inTrash;
    if (!QFile::moveToTrash(path, &inTrash))
        return false;
    m_trashedFrom = path;
    m_trashedTo = inTrash;
    m_trashedCell = m_cells.value(key, QPoint(-1, -1));
    scan();
    emit changed();  // lastTrashed
    emit trashed(lastTrashed());
    return true;
}

bool DesktopFolder::undoTrash()
{
    if (m_trashedFrom.isEmpty())
        return false;
    const QFileInfo from(m_trashedFrom);
    if (from.exists() || from.isSymLink() || !QDir().rename(m_trashedTo, m_trashedFrom))
        return false;
    // The trash spec keeps a .trashinfo next to files/, in info/.
    const QFileInfo inTrash(m_trashedTo);
    QFile::remove(inTrash.dir().filePath(QStringLiteral("../info/") + inTrash.fileName()
                                         + QStringLiteral(".trashinfo")));
    if (m_trashedCell.x() >= 0)
        m_cells.insert(from.fileName(), m_trashedCell);  // back in its cell
    m_trashedFrom.clear();
    m_trashedTo.clear();
    scan();
    emit changed();
    return true;
}

QString DesktopFolder::create(const QString &name, bool folder, int column, int row)
{
    if (name.isEmpty() || name.contains(u'/') || name == QLatin1String(".") || name == QLatin1String("..")
        || !QDir().mkpath(m_path))
        return {};
    const QDir dir(m_path);
    const QString chosen = freeName(dir, name);
    bool ok = false;
    if (folder) {
        ok = dir.mkdir(chosen);
    } else {
        QFile file(dir.filePath(chosen));
        ok = file.open(QIODevice::NewOnly | QIODevice::WriteOnly);
    }
    if (!ok)
        return {};
    // Where it was asked for, when that cell is free and on the screen.
    const QPoint cell(column, row);
    const bool free = column >= 0 && row >= 0 && row < m_rows
        && std::none_of(m_cells.cbegin(), m_cells.cend(), [&](const QPoint &p) { return p == cell; });
    if (free)
        m_cells.insert(chosen, cell);
    scan();
    return chosen;
}

void DesktopFolder::setSystemShown(const QString &key, bool shown)
{
    if (!isSystem(key))
        return;
    // Settings signals desktopChanged, which rescans.
    if (key == homeKey)
        Freesbee::Settings::instance()->setShowHomeOnDesktop(shown);
    else
        Freesbee::Settings::instance()->setShowTrashOnDesktop(shown);
}
