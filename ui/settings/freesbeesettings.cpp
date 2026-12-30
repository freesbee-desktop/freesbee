#include <freesbee/freesbeesettings.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QJSEngine>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

namespace Freesbee {

namespace {

const QString darkKey = QStringLiteral("appearance/dark");
const QString wallpaperKey = QStringLiteral("wallpaper/source");
const QString lockBackdropKey = QStringLiteral("lock/backdrop");
const QString lockAnimateKey = QStringLiteral("lock/animate");
const QString terminalKey = QStringLiteral("apps/terminal");
const QString showHomeKey = QStringLiteral("desktop/showHome");
const QString showTrashKey = QStringLiteral("desktop/showTrash");

QUrl locateDefaultWallpaper(const QString &fileName)
{
    const QStringList candidates = {
#ifdef FREESBEE_BUILD_WALLPAPERS
        QStringLiteral(FREESBEE_BUILD_WALLPAPERS "/") + fileName,
#endif
        QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                               QStringLiteral("freesbee/wallpapers/") + fileName),
#ifdef FREESBEE_INSTALL_WALLPAPERS
        QStringLiteral(FREESBEE_INSTALL_WALLPAPERS "/") + fileName,
#endif
    };
    for (const QString &path : candidates) {
        if (path.isEmpty())
            continue;
        const QFileInfo fi(path);
        if (fi.exists() && fi.isFile() && !fi.isSymLink())
            return QUrl::fromLocalFile(fi.absoluteFilePath());
    }
    return {};
}

} // namespace

QStringList Settings::runOption(const QString &program)
{
    // Most terminals take `-e program args…`; these differ. Keep in step with
    // session/freesbee-open-terminal.
    const QString name = QFileInfo(program).fileName();
    if (name == QLatin1String("gnome-terminal") || name == QLatin1String("kgx")
        || name == QLatin1String("ptyxis"))
        return {QStringLiteral("--")};
    if (name == QLatin1String("xfce4-terminal"))
        return {QStringLiteral("-x")};
    if (name == QLatin1String("wezterm"))
        return {QStringLiteral("start"), QStringLiteral("--")};
    return {QStringLiteral("-e")};
}

Settings *Settings::instance()
{
    static Settings *settings = new Settings(QCoreApplication::instance());
    return settings;
}

Settings *Settings::create(QQmlEngine *, QJSEngine *engine)
{
    Settings *settings = instance();
    // The engine must not delete it: C++ code holds it too.
    engine->setObjectOwnership(settings, QJSEngine::CppOwnership);
    return settings;
}

Settings::Settings(QObject *parent)
    : QObject(parent)
    , m_path(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
             + QStringLiteral("/freesbee/settings.ini"))
    , m_watcher(new QFileSystemWatcher(this))
{
    // Writers replace the file (QSettings saves to a new file and renames
    // it), and an editor may write it in several steps: read once things
    // settle.
    m_reload.setSingleShot(true);
    m_reload.setInterval(100);
    connect(&m_reload, &QTimer::timeout, this, [this] {
        reload();
        watch();
    });
    connect(m_watcher, &QFileSystemWatcher::fileChanged, &m_reload, qOverload<>(&QTimer::start));
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, &m_reload, qOverload<>(&QTimer::start));

    reload();
    watch();
}

// Watches the file, and its folder for when it is created or replaced (a
// replaced file drops out of the watch). The folder is made if missing, so
// a file written later is seen.
void Settings::watch()
{
    const QString dir = QFileInfo(m_path).absolutePath();
    QDir().mkpath(dir);
    if (!m_watcher->directories().contains(dir))
        m_watcher->addPath(dir);
    if (QFileInfo::exists(m_path) && !m_watcher->files().contains(m_path))
        m_watcher->addPath(m_path);
}

void Settings::reload()
{
    QSettings file(m_path, QSettings::IniFormat);

    QVariantMap values;
    for (const QString &key : file.allKeys())
        values.insert(key, file.value(key));
    if (values != m_values) {
        m_values = values;
        ++m_revision;
        Q_EMIT changed();
    }

    const bool dark = file.value(darkKey, false).toBool();
    const QString wallpaper = file.value(wallpaperKey).toString();
    QString lockBackdrop = file.value(lockBackdropKey, QStringLiteral("hive")).toString().trimmed().toLower();
    if (lockBackdrop != QLatin1String("hive") && lockBackdrop != QLatin1String("wallpaper")
        && lockBackdrop != QLatin1String("solid")) {
        lockBackdrop = QStringLiteral("hive");
    }
    const bool lockAnimate = file.value(lockAnimateKey, true).toBool();
    QString terminal = file.value(terminalKey).toString().trimmed();
    if (terminal.isEmpty())
        terminal = QString::fromLatin1(defaultTerminal);
    const bool showHome = file.value(showHomeKey, true).toBool();
    const bool showTrash = file.value(showTrashKey, true).toBool();

    if (dark != m_darkMode) {
        m_darkMode = dark;
        Q_EMIT darkModeChanged();
    }
    if (wallpaper != m_wallpaper) {
        m_wallpaper = wallpaper;
        Q_EMIT wallpaperChanged();
    }
    if (lockBackdrop != m_lockBackdrop || lockAnimate != m_lockAnimate) {
        m_lockBackdrop = lockBackdrop;
        m_lockAnimate = lockAnimate;
        Q_EMIT lockScreenChanged();
    }
    if (terminal != m_terminal) {
        m_terminal = terminal;
        Q_EMIT terminalChanged();
    }
    if (showHome != m_showHome || showTrash != m_showTrash) {
        m_showHome = showHome;
        m_showTrash = showTrash;
        Q_EMIT desktopChanged();
    }
}

bool Settings::contains(const QString &key) const
{
    return m_values.contains(key);
}

QVariant Settings::value(const QString &key, const QVariant &fallback) const
{
    const auto it = m_values.constFind(key);
    if (it == m_values.constEnd())
        return fallback;
    QVariant v = *it;
    if (!fallback.isValid())
        return v;
    // A list read back from "br, us" stays text for a text fallback.
    if (v.metaType().id() == QMetaType::QStringList && fallback.metaType().id() == QMetaType::QString)
        return v.toStringList().join(u',');
    if (v.convert(fallback.metaType()))
        return v;
    return fallback;
}

void Settings::setValue(const QString &key, const QVariant &value, const QVariant &fallback)
{
    if (key.isEmpty())
        return;
    write(key, value, fallback);
    // Read back, so typed properties and change signals stay right.
    reload();
}

void Settings::setShowHomeOnDesktop(bool shown)
{
    if (shown == m_showHome)
        return;
    m_showHome = shown;
    write(showHomeKey, shown, true);
    Q_EMIT desktopChanged();
}

void Settings::setShowTrashOnDesktop(bool shown)
{
    if (shown == m_showTrash)
        return;
    m_showTrash = shown;
    write(showTrashKey, shown, true);
    Q_EMIT desktopChanged();
}

// Writes one key; a value equal to the default removes it instead, so the
// file keeps only what the user changed.
void Settings::write(const QString &key, const QVariant &value, const QVariant &fallback)
{
    QSettings file(m_path, QSettings::IniFormat);
    if (value == fallback)
        file.remove(key);
    else
        file.setValue(key, value);
    file.sync();
    if (file.status() != QSettings::NoError)
        qWarning("freesbee: could not save %s", qPrintable(m_path));
    // Keep the snapshot in step (reload() would otherwise see our own write).
    if (value == fallback)
        m_values.remove(key);
    else
        m_values.insert(key, QSettings(m_path, QSettings::IniFormat).value(key));
    ++m_revision;
    Q_EMIT changed();
}

void Settings::setDarkMode(bool dark)
{
    if (dark == m_darkMode)
        return;
    m_darkMode = dark;
    write(darkKey, dark, false);
    Q_EMIT darkModeChanged();
}

void Settings::setWallpaper(const QString &path)
{
    // Accept a file:// URL too, as QML file dialogs give.
    QString local = path.startsWith(QLatin1String("file:")) ? QUrl(path).toLocalFile() : path;
    if (local == m_wallpaper)
        return;
    m_wallpaper = local;
    write(wallpaperKey, local, QString());
    Q_EMIT wallpaperChanged();
}

QUrl Settings::wallpaperUrl() const
{
    return m_wallpaper.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_wallpaper);
}

QUrl Settings::defaultWallpaperLightUrl() const
{
    return locateDefaultWallpaper(QStringLiteral("freesbee-signature-light.png"));
}

QUrl Settings::defaultWallpaperDarkUrl() const
{
    return locateDefaultWallpaper(QStringLiteral("freesbee-signature-dark.png"));
}

void Settings::setLockBackdrop(const QString &backdrop)
{
    QString norm = backdrop.trimmed().toLower();
    if (norm != QLatin1String("hive") && norm != QLatin1String("wallpaper")
        && norm != QLatin1String("solid")) {
        norm = QStringLiteral("hive");
    }
    if (norm == m_lockBackdrop)
        return;
    m_lockBackdrop = norm;
    write(lockBackdropKey, norm, QStringLiteral("hive"));
    Q_EMIT lockScreenChanged();
}

void Settings::setLockAnimate(bool animate)
{
    if (animate == m_lockAnimate)
        return;
    m_lockAnimate = animate;
    write(lockAnimateKey, animate, true);
    Q_EMIT lockScreenChanged();
}

void Settings::setTerminal(const QString &command)
{
    QString value = command.trimmed();
    if (value.isEmpty())
        value = QString::fromLatin1(defaultTerminal);
    if (value == m_terminal)
        return;
    m_terminal = value;
    write(terminalKey, value, QString::fromLatin1(defaultTerminal));
    Q_EMIT terminalChanged();
}

QStringList Settings::terminalCommand() const
{
    QStringList argv = QProcess::splitCommand(m_terminal);
    if (argv.isEmpty())
        argv = QStringList{QString::fromLatin1(defaultTerminal)};
    argv << runOption(argv.first());
    return argv;
}

} // namespace Freesbee
