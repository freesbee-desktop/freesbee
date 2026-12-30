#include "desktopentries.h"

#include <freesbee/desktopfile.h>
#include <freesbee/freesbeesettings.h>

#include <QCollator>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QImageReader>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace {

using namespace Freesbee::DesktopFile;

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

// Whether an icon file is already a square: more than 82% of its canvas
// opaque. A disc covers at most 78.5% (pi / 4), so no round icon passes. Such
// an icon is clipped to the plate's shape instead of set on it, which would
// make a square inside a square.
bool isSquare(const QString &file)
{
    // Rescans come with every package install: measure each icon once.
    static QHash<QString, QPair<QDateTime, bool>> known;
    const QDateTime modified = QFileInfo(file).lastModified();
    const auto it = known.constFind(file);
    if (it != known.cend() && it->first == modified)
        return it->second;

    QImageReader reader(file);
    const QSize size(128, 128);
    reader.setScaledSize(size);
    const QImage image = reader.read().convertToFormat(QImage::Format_ARGB32);
    if (image.size() != size) {
        known.insert(file, {modified, false});
        return false;
    }
    qsizetype opaque = 0;
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x)
            opaque += qAlpha(line[x]) > 128;
    }
    const bool square = opaque > qsizetype(0.82 * size.width() * size.height());
    known.insert(file, {modified, square});
    return square;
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

    const QString iconName = entry.value(QStringLiteral("Icon"));
    const QString icon = findIcon(iconName, dataDirs);
    // Freesbee's own icons are drawn on their plate; every other app's icon
    // is set on a neutral one, so the grid has one shape.
    const bool plate = !iconName.startsWith(QLatin1String("freesbee-"))
        && entry.value(QStringLiteral("X-Freesbee-Plate")) != QLatin1String("false");
    return QVariantMap{
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("comment"), localized(entry, QStringLiteral("Comment"))},
        {QStringLiteral("keywords"), splitList(localized(entry, QStringLiteral("Keywords")))},
        {QStringLiteral("category"), category(splitList(entry.value(QStringLiteral("Categories"))))},
        {QStringLiteral("iconSource"), icon.isEmpty() ? QString() : QUrl::fromLocalFile(icon).toString()},
        {QStringLiteral("plate"), plate},
        {QStringLiteral("square"), plate && !icon.isEmpty() && isSquare(icon)},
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
    const Group entry = read(path);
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
    const QStringList dataDirs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);

    QVariantList apps;
    for (const Entry &entry : installed()) {
        const QVariantMap app = appMap(entry.group, entry.id, entry.path, dataDirs);
        if (!app.isEmpty())
            apps << app;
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
