#include "packagecatalog.h"
#include "featured.h"

#include <freesbee/desktopfile.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

namespace {

const QString catalogFormat = QStringLiteral("%n\t%v\t%sh\t%o\t%c");

// The words of a query, lower case.
QStringList words(const QString &query)
{
    return query.simplified().toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
}

} // namespace

PackageCatalog::PackageCatalog(QObject *parent)
    : QObject(parent)
{
    loadFeatured();
    reload();
}

QString PackageCatalog::pkgProgram()
{
    // FREESBEE_PKG: a stand-in for tests and screenshots off FreeBSD.
    const QString own = qEnvironmentVariable("FREESBEE_PKG");
    if (!own.isEmpty())
        return own;
    const QString found = QStandardPaths::findExecutable(QStringLiteral("pkg"), {QStringLiteral("/usr/sbin"), QStringLiteral("/usr/local/sbin")});
    return found.isEmpty() ? QStringLiteral("pkg") : found;
}

void PackageCatalog::loadFeatured()
{
    for (const FeaturedApp &app : featuredApps) {
        m_featured << QVariantMap{
            {QStringLiteral("name"), QString::fromLatin1(app.name)},
            {QStringLiteral("title"), QString::fromUtf8(app.title)},
            {QStringLiteral("summary"), QCoreApplication::translate("Featured", app.summary)},
            {QStringLiteral("category"), QCoreApplication::translate("Featured", app.category)},
            {QStringLiteral("glyph"), QString::fromLatin1(app.glyph)}};
    }
}

QList<PackageCatalog::Package> PackageCatalog::parsePackages(const QString &output)
{
    QList<Package> packages;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    packages.reserve(lines.size());
    for (const QString &line : lines) {
        const QStringList f = line.split(QLatin1Char('\t'));
        if (f.size() < 5 || f.at(0).isEmpty())
            continue;
        packages.append({f.at(0), f.at(1), f.at(2), f.at(3), f.at(4)});
    }
    return packages;
}

QHash<QString, QString> PackageCatalog::parseWhich(const QString &output, const QHash<QString, Package> &installed)
{
    static const QRegularExpression owned(QStringLiteral("^(.+) was installed by package (\\S+)$"));
    QHash<QString, QString> owners;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QRegularExpressionMatch m = owned.match(line);
        if (!m.hasMatch())
            continue;
        const QString nameVersion = m.captured(2);
        // The name is everything before the last "-" whose rest is the
        // installed version; names have dashes too.
        for (qsizetype dash = nameVersion.lastIndexOf(QLatin1Char('-')); dash > 0;
             dash = nameVersion.lastIndexOf(QLatin1Char('-'), dash - 1)) {
            const QString name = nameVersion.left(dash);
            if (installed.contains(name) && installed.value(name).version == nameVersion.mid(dash + 1)) {
                owners.insert(m.captured(1), name);
                break;
            }
        }
    }
    return owners;
}

void PackageCatalog::start(const QStringList &args, std::function<void(int, const QString &)> done)
{
    auto *process = new QProcess(this);
    process->setProcessChannelMode(QProcess::MergedChannels);
    ++m_running;
    if (m_running == 1)
        emit loadingChanged();
    connect(process, &QProcess::finished, this, [this, process, done](int code, QProcess::ExitStatus status) {
        done(status == QProcess::NormalExit ? code : -1, QString::fromUtf8(process->readAll()));
        process->deleteLater();
        finishOne();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        done(-1, QStringLiteral("pkg is not installed"));
        process->deleteLater();
        finishOne();
    });
    process->start(pkgProgram(), args);
}

void PackageCatalog::finishOne()
{
    if (--m_running > 0)
        return;
    ++m_revision;
    emit loadingChanged();
    emit loaded();
}

void PackageCatalog::reload()
{
    if (m_running > 0)
        return;
    m_error.clear();

    start({QStringLiteral("rquery"), QStringLiteral("-a"), catalogFormat}, [this](int code, const QString &out) {
        m_catalog.clear();
        m_catalogIndex.clear();
        m_catalogMissing = false;
        if (code != 0) {
            // No catalog downloaded yet, or no repository set up.
            m_catalogMissing = true;
            if (code < 0)
                m_error = out;
            return;
        }
        m_catalog = parsePackages(out);
        m_catalogMissing = m_catalog.isEmpty();
        for (int i = 0; i < m_catalog.size(); ++i)
            m_catalogIndex.insert(m_catalog.at(i).name, i);
    });

    start({QStringLiteral("query"), QStringLiteral("-a"), catalogFormat + QStringLiteral("\t%a")},
          [this](int code, const QString &out) {
        m_installed.clear();
        m_automatic.clear();
        m_apps.clear();
        if (code != 0)
            return;
        const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const Package &package : parsePackages(out))
            m_installed.insert(package.name, package);
        for (const QString &line : lines) {
            if (line.endsWith(QLatin1String("\t1")))
                m_automatic.insert(line.section(QLatin1Char('\t'), 0, 0));
        }

        // Which installed packages are apps: who installed each .desktop file.
        const QList<Freesbee::DesktopFile::Entry> entries = Freesbee::DesktopFile::installed();
        QStringList paths;
        for (const auto &entry : entries)
            paths << entry.path;
        if (paths.isEmpty())
            return;
        start(QStringList{QStringLiteral("which")} + paths, [this, entries](int, const QString &out) {
            const QHash<QString, QString> owners = parseWhich(out, m_installed);
            const QStringList dataDirs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
            for (const auto &entry : entries) {
                const QString owner = owners.value(entry.path);
                if (owner.isEmpty() || m_apps.contains(owner))
                    continue;
                const QString icon = Freesbee::DesktopFile::findIcon(entry.group.value(QStringLiteral("Icon")), dataDirs);
                m_apps.insert(owner, {entry.id, Freesbee::DesktopFile::localized(entry.group, QStringLiteral("Name")),
                                      icon.isEmpty() ? QString() : QUrl::fromLocalFile(icon).toString(),
                                      Freesbee::DesktopFile::parseExec(entry.group.value(QStringLiteral("Exec")))});
            }
        });
    });
}

QVariantMap PackageCatalog::entry(const Package &package) const
{
    QVariantMap map{{QStringLiteral("name"), package.name},
                    {QStringLiteral("version"), package.version},
                    {QStringLiteral("size"), package.size},
                    {QStringLiteral("origin"), package.origin},
                    {QStringLiteral("comment"), package.comment},
                    {QStringLiteral("title"), package.name},
                    {QStringLiteral("installed"), m_installed.contains(package.name)},
                    {QStringLiteral("installedVersion"), m_installed.value(package.name).version},
                    {QStringLiteral("hasApp"), m_apps.contains(package.name)},
                    {QStringLiteral("iconSource"), m_apps.value(package.name).iconSource},
                    {QStringLiteral("glyph"), QString()},
                    {QStringLiteral("featured"), false}};
    if (const App app = m_apps.value(package.name); !app.name.isEmpty())
        map.insert(QStringLiteral("title"), app.name);
    for (const QVariantMap &featured : m_featured) {
        if (featured.value(QStringLiteral("name")) == package.name) {
            map.insert(QStringLiteral("title"), featured.value(QStringLiteral("title")));
            map.insert(QStringLiteral("summary"), featured.value(QStringLiteral("summary")));
            map.insert(QStringLiteral("glyph"), featured.value(QStringLiteral("glyph")));
            map.insert(QStringLiteral("featured"), true);
            break;
        }
    }
    if (!map.contains(QStringLiteral("summary")))
        map.insert(QStringLiteral("summary"), package.comment);
    return map;
}

QVariantList PackageCatalog::featured() const
{
    // In the file's order; ones the repository does not have are left out.
    QVariantList sections;
    QStringList order;
    QHash<QString, QVariantList> byCategory;
    for (const QVariantMap &app : m_featured) {
        const QString name = app.value(QStringLiteral("name")).toString();
        const int i = m_catalogIndex.value(name, -1);
        if (i < 0 && !m_installed.contains(name))
            continue;
        const QString category = app.value(QStringLiteral("category")).toString();
        if (!order.contains(category))
            order << category;
        byCategory[category] << entry(i >= 0 ? m_catalog.at(i) : m_installed.value(name));
    }
    for (const QString &category : std::as_const(order))
        sections << QVariantMap{{QStringLiteral("title"), category}, {QStringLiteral("apps"), byCategory.value(category)}};
    return sections;
}

QVariantList PackageCatalog::search(const QString &query, int limit) const
{
    const QStringList wanted = words(query);
    if (wanted.isEmpty())
        return {};
    const QString first = wanted.first();
    // Ranks: 0 exact name, 1 name starts with it, 2 in the name, 3 elsewhere.
    QList<QList<const Package *>> ranks(4);
    auto consider = [&](const Package &package) {
        const QString name = package.name.toLower();
        const QString all = name + QLatin1Char(' ') + package.comment.toLower();
        for (const QString &word : wanted) {
            if (!all.contains(word))
                return;
        }
        const int rank = name == first ? 0 : name.startsWith(first) ? 1 : name.contains(first) ? 2 : 3;
        ranks[rank] << &package;
    };
    for (const Package &package : m_catalog)
        consider(package);
    // Installed packages the repository does not list (any more).
    for (const Package &package : m_installed) {
        if (!m_catalogIndex.contains(package.name))
            consider(package);
    }
    QVariantList results;
    for (auto &rank : ranks) {
        std::sort(rank.begin(), rank.end(), [](const Package *a, const Package *b) { return a->name < b->name; });
        for (const Package *package : std::as_const(rank)) {
            if (results.size() >= limit)
                return results;
            results << entry(*package);
        }
    }
    return results;
}

QVariantList PackageCatalog::installed(bool appsOnly) const
{
    QList<Package> list;
    for (const Package &package : m_installed) {
        if (appsOnly ? m_apps.contains(package.name) : !m_automatic.contains(package.name))
            list << package;
    }
    QVariantList entries;
    for (const Package &package : std::as_const(list))
        entries << entry(package);
    std::sort(entries.begin(), entries.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("title")).toString().compare(
                   b.toMap().value(QStringLiteral("title")).toString(), Qt::CaseInsensitive) < 0;
    });
    return entries;
}

QVariantMap PackageCatalog::details(const QString &name) const
{
    const int i = m_catalogIndex.value(name, -1);
    if (i < 0 && !m_installed.contains(name))
        return {};
    QVariantMap map = entry(i >= 0 ? m_catalog.at(i) : m_installed.value(name));
    // Description, website, licenses: from the installed package, else the
    // catalog. Licenses apart: pkg repeats the line once per license.
    const QString command = m_installed.contains(name) ? QStringLiteral("query") : QStringLiteral("rquery");
    auto ask = [command, &name](const QString &format) {
        QProcess process;
        process.start(pkgProgram(), {command, format, name});
        if (!process.waitForFinished(5000) || process.exitCode() != 0)
            return QString();
        return QString::fromUtf8(process.readAllStandardOutput());
    };
    const QString about = ask(QStringLiteral("%w\t%e"));
    const QString website = about.section(QLatin1Char('\t'), 0, 0).trimmed();
    if (website.startsWith(QLatin1String("https://")) || website.startsWith(QLatin1String("http://")))
        map.insert(QStringLiteral("website"), website);
    map.insert(QStringLiteral("description"), reflow(about.section(QLatin1Char('\t'), 1)));
    map.insert(QStringLiteral("license"),
               ask(QStringLiteral("%L")).split(QLatin1Char('\n'), Qt::SkipEmptyParts).join(QStringLiteral(", ")));
    return map;
}

void PackageCatalog::openUpdates() const
{
    // Installed, freesbee-settings is in PATH; in the build tree, next door.
    QString program = QStandardPaths::findExecutable(QStringLiteral("freesbee-settings"));
    const QString sibling = QCoreApplication::applicationDirPath() + QStringLiteral("/../settings/freesbee-settings");
    if (program.isEmpty() && QFileInfo(sibling).isExecutable())
        program = sibling;
    if (!program.isEmpty())
        QProcess::startDetached(program, {QStringLiteral("updates")}, QDir::homePath());
}

QString PackageCatalog::reflow(const QString &text)
{
    // pkg-descr files are wrapped at about 72 columns: lines join into
    // paragraphs again, except blank lines and ones that start a list item or
    // are indented (keep their own line).
    const QStringList lines = text.trimmed().split(QLatin1Char('\n'));
    QString out;
    bool newParagraph = true;
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            out += QStringLiteral("\n\n");
            newParagraph = true;
            continue;
        }
        const bool ownLine = line.startsWith(QLatin1Char(' ')) || line.startsWith(QLatin1Char('\t'))
                             || trimmed.startsWith(QLatin1String("- ")) || trimmed.startsWith(QLatin1String("* "))
                             || trimmed.startsWith(QLatin1String("WWW:"));
        if (!newParagraph)
            out += ownLine ? QStringLiteral("\n") : QStringLiteral(" ");
        out += ownLine ? line.trimmed() : trimmed;
        newParagraph = false;
    }
    static const QRegularExpression blanks(QStringLiteral("\n{3,}"));
    return out.replace(blanks, QStringLiteral("\n\n"));
}

bool PackageCatalog::open(const QString &name) const
{
    const App app = m_apps.value(name);
    if (app.exec.isEmpty())
        return false;
    return QProcess::startDetached(app.exec.first(), app.exec.mid(1), QDir::homePath());
}
