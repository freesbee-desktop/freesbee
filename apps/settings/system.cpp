#include "system.h"

#include <freesbee/application.h>
#include <freesbee/freesbeesettings.h>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#endif
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QProcess>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>

#ifdef __FreeBSD__
#include <sys/types.h>
#include <sys/sysctl.h>
#include <unistd.h>
#endif

namespace {

// "wallpaper" is part of Appearance now (SettingsView.parts), and still opens it.
const QStringList pageIds{QStringLiteral("appearance"), QStringLiteral("wallpaper"),
                          QStringLiteral("desktop"), QStringLiteral("displays"), QStringLiteral("keyboard"), QStringLiteral("language"), QStringLiteral("mouse"),
                          QStringLiteral("apps"), QStringLiteral("datetime"), QStringLiteral("about"), QStringLiteral("wifi"), QStringLiteral("network"),
                          QStringLiteral("energy"), QStringLiteral("sound"), QStringLiteral("updates"),
                          QStringLiteral("freebsd")};

QString formatBytes(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 0, QLocale::DataSizeTraditionalFormat);
}

// Output of a short command, or "" if it is missing or fails.
QString run(const QString &program, const QStringList &args)
{
    if (QStandardPaths::findExecutable(program).isEmpty())
        return {};
    QProcess process;
    process.start(program, args, QIODevice::ReadOnly);
    if (!process.waitForFinished(2000) || process.exitCode() != 0)
        return {};
    return QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
}

#ifdef __FreeBSD__
QString sysctlString(const char *name)
{
    char buf[256];
    size_t len = sizeof buf;
    if (sysctlbyname(name, buf, &len, nullptr, 0) != 0 || len == 0)
        return {};
    return QString::fromLocal8Bit(buf, int(len) - 1).trimmed();
}

qint64 sysctlNumber(const char *name)
{
    unsigned long value = 0;
    size_t len = sizeof value;
    if (sysctlbyname(name, &value, &len, nullptr, 0) != 0)
        return 0;
    return qint64(value);
}
#else
// "key : value" from /proc files on Linux, for development machines.
QString procField(const QString &file, const QString &key)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    // /proc files report size 0, so atEnd() is true at once: read it all.
    const QStringList lines = QString::fromUtf8(f.readAll()).split(u'\n');
    for (const QString &line : lines) {
        if (line.startsWith(key)) {
            const qsizetype colon = line.indexOf(u':');
            if (colon > 0)
                return line.mid(colon + 1).trimmed();
        }
    }
    return {};
}
#endif

// The GPU's name as OpenGL reports it ("AMD Radeon Graphics (radeonsi…)").
QString glRenderer()
{
    if (QGuiApplication::platformName() == QLatin1String("offscreen"))
        return {};
    QOpenGLContext context;
    if (!context.create())
        return {};
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if (!surface.isValid() || !context.makeCurrent(&surface))
        return {};
    const auto *name = reinterpret_cast<const char *>(context.functions()->glGetString(GL_RENDERER));
    const QString renderer = name ? QString::fromUtf8(name) : QString();
    context.doneCurrent();
    return renderer;
}

} // namespace

SettingsSystem::SettingsSystem(QObject *parent)
    : QObject(parent)
{
    // freesbee-session says which language it applied; elsewhere (a preview)
    // the saved choice stands for it.
    m_sessionLanguage = qEnvironmentVariableIsSet("FREESBEE_SESSION_LANGUAGE")
        ? qEnvironmentVariable("FREESBEE_SESSION_LANGUAGE")
        : Freesbee::Settings::instance()->value(QStringLiteral("session/language")).toString();
    const QStringList args = QCoreApplication::arguments();
    for (qsizetype i = 1; i < args.size(); ++i) {
        if (pageIds.contains(args.at(i).toLower())) {
            m_startPage = args.at(i).toLower();
            break;
        }
    }

#ifdef __FreeBSD__
    const QString userland = run(QStringLiteral("freebsd-version"), {QStringLiteral("-u")});
    m_osName = userland.isEmpty() ? QSysInfo::prettyProductName()
                                  : QStringLiteral("FreeBSD ") + userland;
    m_processor = sysctlString("hw.model");
    if (const qint64 mem = sysctlNumber("hw.physmem"))
        m_memory = formatBytes(mem);
#else
    m_osName = QSysInfo::prettyProductName();
    m_processor = procField(QStringLiteral("/proc/cpuinfo"), QStringLiteral("model name"));
    const QString memKb = procField(QStringLiteral("/proc/meminfo"), QStringLiteral("MemTotal"));
    if (!memKb.isEmpty())
        m_memory = formatBytes(memKb.section(u' ', 0, 0).toLongLong() * 1024);
#endif
    const int cores = QThread::idealThreadCount();
    if (cores > 1)
        m_processor = m_processor.isEmpty() ? tr("%n threads", nullptr, cores)
                                            : tr("%1, %n threads", nullptr, cores).arg(m_processor);

    m_graphics = glRenderer();

    const QStorageInfo home(QDir::homePath());
    if (home.isValid() && home.bytesTotal() > 0) {
        m_storage = tr("%1 available of %2").arg(formatBytes(home.bytesAvailable()),
                                                 formatBytes(home.bytesTotal()));
        m_storageUsed = 1.0 - double(home.bytesAvailable()) / double(home.bytesTotal());
        m_storageName = QStringLiteral("%1 (%2)").arg(QString::fromLocal8Bit(home.device()),
                                                      QString::fromLatin1(home.fileSystemType()));
    }
}

QString SettingsSystem::hostName() const
{
    return QSysInfo::machineHostName();
}

QString SettingsSystem::kernel() const
{
    return QSysInfo::kernelType() + u' ' + QSysInfo::kernelVersion();
}

QString SettingsSystem::freesbeeVersion() const
{
    return QStringLiteral(FREESBEE_VERSION);
}

QString SettingsSystem::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}

QStringList SettingsSystem::wallpapers() const
{
    QStringList files;
    const QStringList dirs = QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
                                                       QStringLiteral("freesbee/wallpapers"),
                                                       QStandardPaths::LocateDirectory);
    for (const QString &dir : dirs) {
        const QFileInfoList entries = QDir(dir).entryInfoList(
            {QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"),
             QStringLiteral("*.webp")},
            QDir::Files, QDir::Name);
        for (const QFileInfo &entry : entries) {
            const QString name = entry.fileName();
            if (name == QLatin1String("freesbee-signature-dark.png")
                || name == QLatin1String("freesbee-signature-light.png")) {
                continue;
            }
            files << entry.absoluteFilePath();
        }
    }
    return files;
}

QString SettingsSystem::picturesFolder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

QString SettingsSystem::desktopFolder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
}

bool SettingsSystem::exists(const QString &path) const
{
    return !path.isEmpty() && QFileInfo::exists(path);
}

bool SettingsSystem::open(const QString &path) const
{
    return QProcess::startDetached(QStringLiteral("xdg-open"), {path});
}

QString SettingsSystem::displayPath(const QString &path) const
{
    const QString home = QDir::homePath();
    if (path == home)
        return QStringLiteral("~");
    if (path.startsWith(home + u'/'))
        return u'~' + path.mid(home.size());
    return path;
}

namespace {

// A language named in itself, capitalized: "English", "Português (Brasil)".
// English is one entry whatever the country.
QString languageName(const QString &name)
{
    const QLocale locale(name);
    if (locale.language() == QLocale::English || locale.language() == QLocale::C)
        return QStringLiteral("English");
    QString label = locale.nativeLanguageName();
    if (!label.isEmpty())
        label[0] = label[0].toUpper();
    if (name.contains(QLatin1Char('_')) && !locale.nativeTerritoryName().isEmpty())
        label += QStringLiteral(" (%1)").arg(locale.nativeTerritoryName());
    return label;
}

} // namespace

QVariantList SettingsSystem::languages() const
{
    QVariantList list{QVariantMap{{QStringLiteral("value"), QStringLiteral("en_US")},
                                  {QStringLiteral("label"), languageName(QStringLiteral("en_US"))}}};
    for (const QString &name : Freesbee::translations())
        list << QVariantMap{{QStringLiteral("value"), name}, {QStringLiteral("label"), languageName(name)}};
    return list;
}

QString SettingsSystem::loginLanguage() const
{
    QString lang = qEnvironmentVariable("FREESBEE_LOGIN_LANG");
    if (!qEnvironmentVariableIsSet("FREESBEE_LOGIN_LANG"))
        lang = qEnvironmentVariable("LANG");
    lang = lang.section(QLatin1Char('.'), 0, 0);   // pt_BR.UTF-8
    return languageName(lang.isEmpty() ? QStringLiteral("C") : lang);
}

bool SettingsSystem::logOut() const
{
#ifdef __FreeBSD__
    return QProcess::startDetached(QStringLiteral("labwc"), {QStringLiteral("--exit")});
#else
    return false;
#endif
}

bool SettingsSystem::canRestart() const
{
#ifdef __FreeBSD__
    return access("/sbin/shutdown", X_OK) == 0;
#else
    return false;
#endif
}

bool SettingsSystem::restart() const
{
    if (!canRestart())
        return false;
    return QProcess::startDetached(QStringLiteral("/sbin/shutdown"), {QStringLiteral("-r"), QStringLiteral("now")});
}

void SettingsSystem::notify(const QString &summary, const QString &body, bool critical) const
{
#ifdef FREESBEE_HAVE_DBUS
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    QVariantMap hints{{QStringLiteral("desktop-entry"), QStringLiteral("freesbee-settings")}};
    if (critical)
        hints.insert(QStringLiteral("urgency"), QVariant::fromValue(uchar(2)));
    call << tr("Settings") << uint(0) << QStringLiteral("freesbee-settings") << summary << body
         << QStringList() << hints << int(-1);
    QDBusConnection::sessionBus().call(call, QDBus::Block, 2000);
#else
    Q_UNUSED(summary)
    Q_UNUSED(body)
    Q_UNUSED(critical)
#endif
}
