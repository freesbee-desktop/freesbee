#include <freesbee/desktopfile.h>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QSet>
#include <QMimeDatabase>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace Freesbee::DesktopFile {

namespace {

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

bool intersectsAny(const QStringList &a, const QStringList &b)
{
    return std::any_of(a.begin(), a.end(), [&](const QString &s) { return b.contains(s); });
}

} // namespace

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
Group read(const QString &path)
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

namespace {

// Splits Exec into its arguments, following the spec's quoting rules; field
// codes are left in place.
QStringList splitExec(const QString &exec)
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

    return args;
}

// One argument with its field codes (%f, %U…) replaced: files and URLs by the
// file, other codes dropped, %% as %. Sets usedFile when a file code was in it.
QString expandArgument(const QString &a, const QString &file, bool &usedFile)
{
    QString out;
    for (qsizetype i = 0; i < a.size(); ++i) {
        if (a.at(i) != u'%' || i + 1 == a.size()) {
            out += a.at(i);
            continue;
        }
        const QChar code = a.at(++i);
        if (code == u'%') {
            out += u'%';
        } else if (code == u'f' || code == u'F') {
            out += file;
            usedFile = true;
        } else if (code == u'u' || code == u'U') {
            out += QUrl::fromLocalFile(file).toString();
            usedFile = true;
        }
    }
    return out;
}

} // namespace

// Splits Exec into program and arguments (quoting rules of the spec) and
// drops the field codes: the shell launches apps without files or URLs.
QStringList parseExec(const QString &exec)
{
    const QStringList args = splitExec(exec);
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

QStringList execForFile(const QString &exec, const QString &file)
{
    QStringList out;
    bool usedFile = false;
    for (const QString &a : splitExec(exec)) {
        // A whole argument that is a code with nothing to put there (%i, %k…)
        // goes away rather than becoming an empty argument.
        const bool code = a.size() == 2 && a.at(0) == u'%' && a.at(1) != u'%';
        const QString expanded = expandArgument(a, file, usedFile);
        if (!code || !expanded.isEmpty())
            out << expanded;
    }
    // An app whose Exec takes no file still gets it, as xdg-open does.
    if (!out.isEmpty() && !usedFile)
        out << file;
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

QList<Entry> installed(bool withNoDisplay)
{
    const QStringList appDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QStringList desktops = currentDesktops();

    QSet<QString> seen;  // the first directory wins
    QList<Entry> entries;
    for (const QString &dir : appDirs) {
        QDirIterator it(dir, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QString id = QDir(dir).relativeFilePath(path);
            id.chop(int(qstrlen(".desktop")));
            id.replace(u'/', u'-');
            if (seen.contains(id))
                continue;
            seen.insert(id);  // a hidden entry still hides the ones after it

            Group group = read(path);
            if (group.value(QStringLiteral("Type")) != QLatin1String("Application")
                || isTrue(group, QStringLiteral("Hidden")))
                continue;
            if (!withNoDisplay && isTrue(group, QStringLiteral("NoDisplay")))
                continue;
            const QStringList onlyIn = splitList(group.value(QStringLiteral("OnlyShowIn")));
            const QStringList notIn = splitList(group.value(QStringLiteral("NotShowIn")));
            if ((!onlyIn.isEmpty() && !intersectsAny(onlyIn, desktops)) || intersectsAny(notIn, desktops))
                continue;
            const QString tryExec = group.value(QStringLiteral("TryExec"));
            if (!tryExec.isEmpty() && !hasProgram(tryExec))
                continue;
            const QStringList argv = parseExec(group.value(QStringLiteral("Exec")));
            if (argv.isEmpty() || !hasProgram(argv.first()))
                continue;
            entries << Entry{id, path, std::move(group)};
        }
    }
    return entries;
}

QStringList mimeappsFiles()
{
    QStringList desktops;
    for (const QString &d : currentDesktops())
        desktops << d.toLower();

    QStringList files;
    auto add = [&](const QString &dir) {
        for (const QString &d : std::as_const(desktops))
            files << dir + u'/' + d + QStringLiteral("-mimeapps.list");
        files << dir + QStringLiteral("/mimeapps.list");
    };
    for (const QString &dir : QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation))
        add(dir);
    for (const QString &dir : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
        add(dir + QStringLiteral("/applications"));
    return files;
}

QHash<QString, QStringList> readDefaults(const QString &path)
{
    QHash<QString, QStringList> defaults;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return defaults;
    bool inGroup = false;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(u'#'))
            continue;
        if (line.startsWith(u'[')) {
            inGroup = line == QLatin1String("[Default Applications]");
            continue;
        }
        const qsizetype eq = line.indexOf(u'=');
        if (!inGroup || eq <= 0)
            continue;
        QStringList ids;
        for (QString id : splitList(line.mid(eq + 1).trimmed())) {
            if (id.endsWith(QLatin1String(".desktop")))
                id.chop(int(qstrlen(".desktop")));
            ids << id;
        }
        defaults.insert(line.left(eq).trimmed(), ids);
    }
    return defaults;
}

QString defaultApp(const QString &mimeType, const QList<Entry> &apps)
{
    // The type, then the types it is a kind of: C source is plain text.
    // Everything is application/octet-stream at the end, which says nothing
    // about which app fits.
    QStringList types{mimeType};
    const QMimeType type = QMimeDatabase().mimeTypeForName(mimeType);
    if (type.isValid()) {
        if (type.name() != mimeType)
            types << type.name();  // an alias: application/x-sh is application/x-shellscript
        types << type.allAncestors();
    }
    types.removeAll(QStringLiteral("application/octet-stream"));
    types.removeDuplicates();

    QSet<QString> ids;
    for (const Entry &e : apps)
        ids.insert(e.id);
    QList<QHash<QString, QStringList>> files;
    for (const QString &path : mimeappsFiles())
        files << readDefaults(path);

    for (const QString &t : std::as_const(types)) {
        // The default set for the type, the first installed one, file by file.
        for (const auto &defaults : std::as_const(files)) {
            for (const QString &id : defaults.value(t)) {
                if (ids.contains(id))
                    return id;
            }
        }
        // None set: an app that says it opens the type.
        for (const Entry &e : apps) {
            if (splitList(e.group.value(QStringLiteral("MimeType"))).contains(t))
                return e.id;
        }
    }
    return {};
}

bool openFile(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists())
        return false;
    const QString file = info.absoluteFilePath();
    const QString dir = info.isDir() ? file : info.absolutePath();

    // By name first, then by content, as the desktop's and Files' icons
    // are chosen: an empty notes.txt is text, a main.c is C source.
    const QMimeType type = QMimeDatabase().mimeTypeForFile(info);
    const QList<Entry> apps = installed(true);
    const QString id = defaultApp(type.name(), apps);
    const auto app = std::find_if(apps.begin(), apps.end(), [&](const Entry &e) { return e.id == id; });
    // A terminal app needs a terminal around it, which xdg-open knows how
    // to find; so does a type with no app at all.
    if (app != apps.end() && !isTrue(app->group, QStringLiteral("Terminal"))) {
        const QStringList argv = execForFile(app->group.value(QStringLiteral("Exec")), file);
        if (!argv.isEmpty() && QProcess::startDetached(argv.first(), argv.mid(1), dir))
            return true;
    }
    return QProcess::startDetached(QStringLiteral("xdg-open"), {file}, dir);
}

} // namespace Freesbee::DesktopFile
