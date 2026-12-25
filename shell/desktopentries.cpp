#include "desktopentries.h"

#include <freesbee/freesbeesettings.h>

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QLocale>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace {

using Group = QHash<QString, QString>;

// Undoes the escapes of string values: \s \n \t \r \\.
QString unescape(const QString &value)
{
    QString out;
    out.reserve(value.size());
    for (qsizetype i = 0; i < value.size(); ++i) {
        const QChar c = value.at(i);
        if (c != u'\\' || i + 1 == value.size()) {
            out += c;
            continue;
        }
        switch (value.at(++i).unicode()) {
        case 's': out += u' '; break;
        case 'n': out += u'\n'; break;
        case 't': out += u'\t'; break;
        case 'r': out += u'\r'; break;
        case '\\': out += u'\\'; break;
        default: out += u'\\'; out += value.at(i); break;  // \; in lists, kept for split()
        }
    }
    return out;
}

// Splits a list value ("a;b;c;") on unescaped semicolons.
QStringList splitList(const QString &value)
{
    QStringList items;
    QString item;
    for (qsizetype i = 0; i < value.size(); ++i) {
        const QChar c = value.at(i);
        if (c == u'\\' && i + 1 < value.size() && value.at(i + 1) == u';') {
            item += u';';
            ++i;
        } else if (c == u';') {
            if (!item.isEmpty())
                items << item;
            item.clear();
        } else {
            item += c;
        }
    }
    if (!item.isEmpty())
        items << item;
    return items;
}

// Reads the [Desktop Entry] group; keys keep their locale suffix (Name[pt_BR]).
Group readEntry(const QString &path)
{
    Group group;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return group;
    bool inEntry = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith(u'#'))
            continue;
        if (line.startsWith(u'[')) {
            if (inEntry)
                break;  // the [Desktop Entry] group is over
            inEntry = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inEntry)
            continue;
        const qsizetype eq = line.indexOf(u'=');
        if (eq <= 0)
            continue;
        const QString key = line.left(eq).trimmed();
        if (!group.contains(key))
            group.insert(key, unescape(line.mid(eq + 1).trimmed()));
    }
    return group;
}

// The value for the user's language: Name[pt_BR], then Name[pt], then Name.
QString localized(const Group &group, const QString &key)
{
    const QString locale = QLocale::system().name();          // pt_BR
    const QString language = locale.section(u'_', 0, 0);      // pt
    for (const QString &k : {key + u'[' + locale + u']', key + u'[' + language + u']', key}) {
        const auto it = group.constFind(k);
        if (it != group.constEnd())
            return *it;
    }
    return {};
}

bool isTrue(const Group &group, const QString &key)
{
    return group.value(key) == QLatin1String("true");
}

// Splits Exec into program and arguments (quoting rules of the spec) and
// drops the field codes: the shell launches apps without files or URLs.
QStringList parseExec(const QString &exec)
{
    QStringList args;
    QString arg;
    bool quoted = false;
    bool inArg = false;
    for (qsizetype i = 0; i < exec.size(); ++i) {
        const QChar c = exec.at(i);
        if (quoted) {
            if (c == u'\\' && i + 1 < exec.size()) {
                arg += exec.at(++i);
            } else if (c == u'"') {
                quoted = false;
            } else {
                arg += c;
            }
        } else if (c == u'"') {
            quoted = true;
            inArg = true;
        } else if (c == u' ' || c == u'\t') {
            if (inArg)
                args << arg;
            arg.clear();
            inArg = false;
        } else {
            arg += c;
            inArg = true;
        }
    }
    if (inArg)
        args << arg;

    QStringList out;
    for (const QString &a : std::as_const(args)) {
        // A whole argument that is a field code (%f, %U, %i...) goes away.
        if (a.size() == 2 && a.at(0) == u'%' && a.at(1) != u'%')
            continue;
        QString cleaned;
        for (qsizetype i = 0; i < a.size(); ++i) {
            if (a.at(i) == u'%' && i + 1 < a.size()) {
                if (a.at(i + 1) == u'%')
                    cleaned += u'%';
                ++i;  // other codes inside an argument are dropped
            } else {
                cleaned += a.at(i);
            }
        }
        out << cleaned;
    }
    return out;
}

bool hasProgram(const QString &program)
{
    if (program.isEmpty())
        return false;
    if (QDir::isAbsolutePath(program)) {
        const QFileInfo info(program);
        return info.isFile() && info.isExecutable();
    }
    return !QStandardPaths::findExecutable(program).isEmpty();
}

// Freedesktop main categories mapped to the app grid's.
QString category(const QStringList &categories)
{
    static const QList<QPair<const char *, const char *>> map = {
        {"Network", "internet"},
        {"Development", "development"},
        {"Office", "office"},
        {"Education", "office"},
        {"Utility", "office"},
        {"Graphics", "multimedia"},
        {"AudioVideo", "multimedia"},
        {"Audio", "multimedia"},
        {"Video", "multimedia"},
        {"Game", "multimedia"},
        {"System", "system"},
        {"Settings", "system"},
    };
    for (const auto &[main, id] : map) {
        if (categories.contains(QLatin1String(main)))
            return QLatin1String(id);
    }
    return {};
}

// Finds an icon by name in the hicolor theme or in pixmaps, under every data
// directory. Absolute paths are used as they are.
// TODO: follow the user's icon theme (index.theme) once Settings can pick one.
QString findIcon(const QString &icon, const QStringList &dataDirs)
{
    if (icon.isEmpty())
        return {};
    if (QDir::isAbsolutePath(icon))
        return QFileInfo::exists(icon) ? icon : QString();

    QString name = icon;
    for (const char *ext : {".svg", ".png", ".xpm"}) {
        if (name.endsWith(QLatin1String(ext)))
            name.chop(4);
    }

    static const char *sizes[] = {"scalable", "512x512", "256x256", "128x128",
                                  "96x96",    "64x64",   "48x48",   "32x32"};
    QStringList bases;
    bases << QDir::homePath() + QStringLiteral("/.icons");
    for (const QString &dir : dataDirs)
        bases << dir + QStringLiteral("/icons");

    for (const QString &base : std::as_const(bases)) {
        for (const char *size : sizes) {
            for (const char *ext : {".svg", ".png"}) {
                const QString path = base + QStringLiteral("/hicolor/") + QLatin1String(size)
                                   + QStringLiteral("/apps/") + name + QLatin1String(ext);
                if (QFileInfo::exists(path))
                    return path;
            }
        }
    }
    for (const QString &dir : dataDirs) {
        for (const char *ext : {".svg", ".png", ".xpm"}) {
            const QString path = dir + QStringLiteral("/pixmaps/") + name + QLatin1String(ext);
            if (QFileInfo::exists(path))
                return path;
        }
    }
    return {};
}

QStringList currentDesktops()
{
    const QString value = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    QStringList desktops = value.split(u':', Qt::SkipEmptyParts);
    if (desktops.isEmpty())
        desktops << QStringLiteral("freesbee");
    return desktops;
}

bool intersects(const QStringList &a, const QStringList &b)
{
    return std::any_of(a.begin(), a.end(), [&](const QString &s) { return b.contains(s); });
}

// The app map for an entry, or an empty map when it cannot run (no name, no
// program, TryExec missing).
QVariantMap appMap(const Group &entry, const QString &id, const QString &path, const QStringList &dataDirs)
{
    const QString tryExec = entry.value(QStringLiteral("TryExec"));
    if (!tryExec.isEmpty() && !hasProgram(tryExec))
        return {};

    QStringList argv = parseExec(entry.value(QStringLiteral("Exec")));
    if (argv.isEmpty() || !hasProgram(argv.first()))
        return {};
    // In the terminal chosen in settings.
    if (isTrue(entry, QStringLiteral("Terminal")))
        argv = Freesbee::Settings::instance()->terminalCommand() + argv;

    const QString name = localized(entry, QStringLiteral("Name"));
    if (name.isEmpty())
        return {};

    const QString icon = findIcon(entry.value(QStringLiteral("Icon")), dataDirs);
    return QVariantMap{
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("comment"), localized(entry, QStringLiteral("Comment"))},
        {QStringLiteral("keywords"), splitList(localized(entry, QStringLiteral("Keywords")))},
        {QStringLiteral("category"), category(splitList(entry.value(QStringLiteral("Categories"))))},
        {QStringLiteral("iconSource"), icon.isEmpty() ? QString() : QUrl::fromLocalFile(icon).toString()},
        {QStringLiteral("wmClass"), entry.value(QStringLiteral("StartupWMClass"))},
        {QStringLiteral("command"), argv.join(u' ')},
        {QStringLiteral("argv"), argv},
        {QStringLiteral("path"), path},
    };
}

bool isApplication(const Group &entry)
{
    return entry.value(QStringLiteral("Type")) == QLatin1String("Application")
        && !isTrue(entry, QStringLiteral("Hidden"));
}

} // namespace

QVariantMap DesktopEntries::readFile(const QString &path)
{
    const Group entry = readEntry(path);
    if (!isApplication(entry))
        return {};
    QString id = QFileInfo(path).fileName();
    id.chop(int(qstrlen(".desktop")));
    return appMap(entry, id, path,
                  QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation));
}

DesktopEntries::DesktopEntries(QObject *parent)
    : QObject(parent)
{
    // Package installs write several files in a row: rescan once they settle.
    m_rescan.setSingleShot(true);
    m_rescan.setInterval(500);
    connect(&m_rescan, &QTimer::timeout, this, &DesktopEntries::scan);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_rescan,
            qOverload<>(&QTimer::start));
    // Terminal apps run in the terminal from settings: rebuild their commands
    // when it changes (once scan() ran, so never in the preview).
    connect(Freesbee::Settings::instance(), &Freesbee::Settings::terminalChanged, this, [this] {
        if (!m_watcher.directories().isEmpty())
            m_rescan.start();
    });
}

void DesktopEntries::scan()
{
    const QStringList appDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QStringList dataDirs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    const QStringList desktops = currentDesktops();

    QSet<QString> seen;  // desktop file ids: the first directory wins
    QVariantList apps;

    for (const QString &dir : appDirs) {
        QDirIterator it(dir, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            // kde/foo.desktop has the id kde-foo.
            QString id = QDir(dir).relativeFilePath(path);
            id.chop(int(qstrlen(".desktop")));
            id.replace(u'/', u'-');
            if (seen.contains(id))
                continue;
            seen.insert(id);  // a hidden entry still hides the ones after it

            const Group entry = readEntry(path);
            if (!isApplication(entry) || isTrue(entry, QStringLiteral("NoDisplay")))
                continue;

            const QStringList onlyIn = splitList(entry.value(QStringLiteral("OnlyShowIn")));
            const QStringList notIn = splitList(entry.value(QStringLiteral("NotShowIn")));
            if ((!onlyIn.isEmpty() && !intersects(onlyIn, desktops)) || intersects(notIn, desktops))
                continue;

            const QVariantMap app = appMap(entry, id, path, dataDirs);
            if (!app.isEmpty())
                apps << app;
        }
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(apps.begin(), apps.end(), [&](const QVariant &a, const QVariant &b) {
        return collator.compare(a.toMap().value(QStringLiteral("name")).toString(),
                                b.toMap().value(QStringLiteral("name")).toString()) < 0;
    });

    watch();
    if (apps != m_apps) {
        m_apps = apps;
        emit appsChanged();
    }
}

void DesktopEntries::watch()
{
    // Directories created after startup (~/.local/share/applications) are
    // picked up on the next scan.
    const QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &dir : dirs) {
        if (QFileInfo(dir).isDir() && !m_watcher.directories().contains(dir))
            m_watcher.addPath(dir);
    }
}
