#include "defaultapps.h"

#include <freesbee/desktopfile.h>
#include <freesbee/freesbeesettings.h>

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

using namespace Freesbee::DesktopFile;

namespace {

struct Category {
    const char *id;
    const char *label;
    // The file types it sets; an app is offered when it opens any of them,
    // and the current default is the first type's.
    QStringList types;
};

const QList<Category> &categoryList()
{
    static const QList<Category> list = {
        {"browser", QT_TRANSLATE_NOOP("DefaultApps", "Web browser"),
         {"x-scheme-handler/http", "x-scheme-handler/https", "text/html", "application/xhtml+xml"}},
        {"mail", QT_TRANSLATE_NOOP("DefaultApps", "Mail"), {"x-scheme-handler/mailto"}},
        {"terminal", QT_TRANSLATE_NOOP("DefaultApps", "Terminal"), {}},
        {"files", QT_TRANSLATE_NOOP("DefaultApps", "Files"), {"inode/directory", "x-scheme-handler/trash"}},
        {"text", QT_TRANSLATE_NOOP("DefaultApps", "Text editor"), {"text/plain"}},
        {"images", QT_TRANSLATE_NOOP("DefaultApps", "Pictures"),
         {"image/png", "image/jpeg", "image/gif", "image/webp", "image/bmp", "image/tiff"}},
        {"video", QT_TRANSLATE_NOOP("DefaultApps", "Video"),
         {"video/mp4", "video/x-matroska", "video/webm", "video/mpeg", "video/quicktime", "video/x-msvideo"}},
        {"music", QT_TRANSLATE_NOOP("DefaultApps", "Music"),
         {"audio/mpeg", "audio/flac", "audio/ogg", "audio/x-vorbis+ogg", "audio/mp4", "audio/x-wav"}},
        {"pdf", QT_TRANSLATE_NOOP("DefaultApps", "PDF documents"), {"application/pdf"}},
    };
    return list;
}

// The mimeapps.list files in the order the spec reads them: per directory,
// the desktop's own file (freesbee-mimeapps.list) before the generic one.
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

// [Default Applications] of one file: type → app ids, in order.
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

// A command line for an argv, quoting words with spaces.
QString commandLine(const QStringList &argv)
{
    QStringList words;
    for (const QString &a : argv)
        words << (a.contains(u' ') || a.isEmpty() ? u'"' + QString(a).replace(u'"', QStringLiteral("\\\"")) + u'"' : a);
    return words.join(u' ');
}

QString programName(const QString &command)
{
    const QStringList words = QProcess::splitCommand(command);
    return words.isEmpty() ? QString() : QFileInfo(words.first()).fileName();
}

} // namespace

DefaultApps::DefaultApps(QObject *parent)
    : QObject(parent)
{
    connect(Freesbee::Settings::instance(), &Freesbee::Settings::terminalChanged, this, &DefaultApps::refresh);
    refresh();
}

QString DefaultApps::userFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
         + QStringLiteral("/mimeapps.list");
}

void DefaultApps::refresh()
{
    const QStringList dataDirs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    // Apps that only open files (NoDisplay) can be defaults too.
    const QList<Entry> apps = installed(true);
    QHash<QString, const Entry *> byId;
    for (const Entry &e : apps)
        byId.insert(e.id, &e);

    QList<QHash<QString, QStringList>> files;
    for (const QString &path : mimeappsFiles())
        files << readDefaults(path);

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    auto appMap = [&](const Entry &e) {
        const QString icon = findIcon(e.group.value(QStringLiteral("Icon")), dataDirs);
        return QVariantMap{
            {QStringLiteral("id"), e.id},
            {QStringLiteral("name"), localized(e.group, QStringLiteral("Name"))},
            {QStringLiteral("iconSource"), icon.isEmpty() ? QString() : QUrl::fromLocalFile(icon).toString()},
        };
    };

    QVariantList categories;
    for (const Category &c : categoryList()) {
        QList<const Entry *> offered;
        for (const Entry &e : apps) {
            const bool shown = !isTrue(e.group, QStringLiteral("NoDisplay"));
            if (c.types.isEmpty()) {
                // Terminals: from the menus, by category.
                if (shown && splitList(e.group.value(QStringLiteral("Categories"))).contains(QLatin1String("TerminalEmulator")))
                    offered << &e;
                continue;
            }
            const QStringList types = splitList(e.group.value(QStringLiteral("MimeType")));
            if (std::any_of(c.types.begin(), c.types.end(), [&](const QString &t) { return types.contains(t); }))
                offered << &e;
        }
        std::sort(offered.begin(), offered.end(), [&](const Entry *a, const Entry *b) {
            return collator.compare(localized(a->group, QStringLiteral("Name")),
                                    localized(b->group, QStringLiteral("Name"))) < 0;
        });

        QString current;
        QString custom;
        bool automatic = false;
        if (c.types.isEmpty()) {
            const QString terminal = Freesbee::Settings::instance()->terminal();
            const QString program = programName(terminal);
            for (const Entry *e : std::as_const(offered)) {
                const QStringList argv = parseExec(e->group.value(QStringLiteral("Exec")));
                if (!argv.isEmpty() && QFileInfo(argv.first()).fileName() == program) {
                    current = e->id;
                    break;
                }
            }
            if (current.isEmpty())
                custom = terminal;
        } else {
            // The first installed app listed for the first type, file by file.
            const QString type = c.types.first();
            for (const auto &defaults : std::as_const(files)) {
                for (const QString &id : defaults.value(type)) {
                    if (byId.contains(id)) {
                        current = id;
                        break;
                    }
                }
                if (!current.isEmpty())
                    break;
            }
            if (current.isEmpty() && !offered.isEmpty()) {
                // No default: xdg-open picks an app that opens the type.
                for (const Entry *e : std::as_const(offered)) {
                    if (splitList(e->group.value(QStringLiteral("MimeType"))).contains(type)) {
                        current = e->id;
                        automatic = true;
                        break;
                    }
                }
            }
        }

        QVariantList list;
        for (const Entry *e : std::as_const(offered))
            list << appMap(*e);
        categories << QVariantMap{
            {QStringLiteral("id"), QString::fromLatin1(c.id)},
            {QStringLiteral("label"), tr(c.label)},
            {QStringLiteral("apps"), list},
            {QStringLiteral("current"), current},
            {QStringLiteral("automatic"), automatic},
            {QStringLiteral("custom"), custom},
        };
    }

    if (categories != m_categories) {
        m_categories = categories;
        Q_EMIT changed();
    }
}

bool DefaultApps::setDefault(const QString &category, const QString &appId)
{
    const auto it = std::find_if(categoryList().begin(), categoryList().end(),
                                 [&](const Category &c) { return category == QLatin1String(c.id); });
    if (it == categoryList().end())
        return false;

    const QList<Entry> apps = installed(true);
    const auto app = std::find_if(apps.begin(), apps.end(), [&](const Entry &e) { return e.id == appId; });
    if (app == apps.end())
        return false;

    if (it->types.isEmpty()) {
        Freesbee::Settings::instance()->setTerminal(commandLine(parseExec(app->group.value(QStringLiteral("Exec")))));
        refresh();
        return true;
    }

    // Rewrite ~/.config/mimeapps.list: the types' lines in [Default
    // Applications] change or are added; every other line stays as it was.
    const QString path = userFile();
    QStringList lines;
    {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text))
            lines = QString::fromUtf8(file.readAll()).split(u'\n');
    }
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        lines.removeLast();

    // The category's main type always; the others only when the app says it
    // opens them (Files' second type, the Trash, is not every file
    // manager's).
    const QStringList declared = splitList(app->group.value(QStringLiteral("MimeType")));
    QStringList pending;
    for (const QString &type : it->types) {
        if (pending.isEmpty() || declared.contains(type))
            pending << type;
    }
    const QString value = appId + QStringLiteral(".desktop;");
    qsizetype groupStart = -1, groupEnd = lines.size();
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString line = lines.at(i).trimmed();
        if (line.startsWith(u'[')) {
            if (groupStart >= 0) {
                groupEnd = i;
                break;
            }
            if (line == QLatin1String("[Default Applications]"))
                groupStart = i;
            continue;
        }
        const qsizetype eq = line.indexOf(u'=');
        if (groupStart >= 0 && eq > 0) {
            const QString type = line.left(eq).trimmed();
            if (pending.contains(type)) {
                lines[i] = type + u'=' + value;
                pending.removeAll(type);
            }
        }
    }
    QStringList added;
    for (const QString &type : std::as_const(pending))
        added << type + u'=' + value;
    if (groupStart < 0) {
        if (!lines.isEmpty())
            lines << QString();
        lines << QStringLiteral("[Default Applications]") << added;
    } else {
        // After the group's last non-empty line.
        qsizetype at = groupEnd;
        while (at > groupStart + 1 && lines.at(at - 1).trimmed().isEmpty())
            --at;
        for (qsizetype k = 0; k < added.size(); ++k)
            lines.insert(at + k, added.at(k));
    }

    QDir().mkpath(QFileInfo(path).path());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write((lines.join(u'\n') + u'\n').toUtf8());
    if (!file.commit())
        return false;
    refresh();
    return true;
}
