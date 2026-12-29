#pragma once

#include <QHash>
#include <QObject>
#include <QProcess>
#include <QSet>

#include <functional>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// What the Packages app shows: the repository's catalog (`pkg rquery`), the
// packages installed (`pkg query`) and which of them are apps (their
// .desktop files, through `pkg which`). All read as the user; installing and
// removing go through the system helper (packages.* operations).
//
// The catalog is the copy pkg keeps after `pkg update`, which the shell's
// daily look for updates refreshes; with none yet, catalogMissing is true
// and the app offers to download it (packages.refresh).
class PackageCatalog : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Packages)
    QML_SINGLETON

    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool catalogMissing READ catalogMissing NOTIFY loaded)
    Q_PROPERTY(QString error READ error NOTIFY loaded)
    Q_PROPERTY(int revision READ revision NOTIFY loaded)
    // The featured apps by category: [{ title, apps: [entry] }].
    Q_PROPERTY(QVariantList featured READ featured NOTIFY loaded)
    // The page to open first: "discover", "installed" or a package name.
    Q_PROPERTY(QString startPage READ startPage CONSTANT)

public:
    struct Package
    {
        QString name, version;
        QString size = {}, origin = {}, comment = {};   // may be left out
    };

    explicit PackageCatalog(QObject *parent = nullptr);

    bool loading() const { return m_running > 0; }
    bool catalogMissing() const { return m_catalogMissing; }
    QString error() const { return m_error; }
    int revision() const { return m_revision; }
    QVariantList featured() const;
    QString startPage() const { return m_startPage; }
    void setStartPage(const QString &page) { m_startPage = page; }

    // Reads everything again (after an install or a removal, or a new catalog).
    Q_INVOKABLE void reload();
    // Packages matching every word, best first: exact name, name start, name,
    // then the description. At most `limit`.
    Q_INVOKABLE QVariantList search(const QString &query, int limit = 200) const;
    // Installed: the apps (with a .desktop file), or every package installed
    // on purpose (not only as a dependency).
    Q_INVOKABLE QVariantList installed(bool appsOnly) const;
    // One package, for its page: the entry plus description, website and
    // licenses (one more pkg call).
    Q_INVOKABLE QVariantMap details(const QString &name) const;
    // Starts an installed app of the package; false if it has none.
    Q_INVOKABLE bool open(const QString &name) const;
    Q_INVOKABLE bool isInstalled(const QString &name) const { return m_installed.contains(name); }
    // Settings → Updates, where updates are installed.
    Q_INVOKABLE void openUpdates() const;

    // Parsing, public for the tests. Lines of tab-separated fields.
    static QList<Package> parsePackages(const QString &output);
    // `pkg which file…`: file → name of the package that installed it, the
    // installed versions telling name and version apart ("foo-bar-1.2_1").
    static QHash<QString, QString> parseWhich(const QString &output, const QHash<QString, Package> &installed);
    static QString pkgProgram();
    // A pkg-descr text with its hard line breaks joined into paragraphs.
    static QString reflow(const QString &text);

signals:
    void loadingChanged();
    void loaded();

private:
    struct App
    {
        QString desktopId, name, iconSource;
        QStringList exec;
    };

    void start(const QStringList &args, std::function<void(int, const QString &)> done);
    void finishOne();
    QVariantMap entry(const Package &package) const;
    void loadFeatured();

    QList<Package> m_catalog;
    QHash<QString, int> m_catalogIndex;
    QHash<QString, Package> m_installed;
    QHash<QString, App> m_apps;          // package name → its first app
    QList<QVariantMap> m_featured;       // name, title, summary, category, glyph
    QSet<QString> m_automatic;           // installed only as dependencies
    bool m_catalogMissing = false;
    QString m_error;
    int m_running = 0;
    int m_revision = 0;
    QString m_startPage = QStringLiteral("discover");
};
