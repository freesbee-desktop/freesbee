#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// What Settings needs from the system: facts for About, the start page from
// the command line, and small file helpers for the pages.
// Everything here only reads; settings themselves go through FreesbeeSettings.
class SettingsSystem : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(SettingsSystem)
    QML_SINGLETON

    // The page named on the command line ("" when none).
    Q_PROPERTY(QString startPage READ startPage CONSTANT)

    // About.
    Q_PROPERTY(QString hostName READ hostName NOTIFY hostNameChanged)
    Q_PROPERTY(QString osName READ osName CONSTANT)        // "FreeBSD 15.2-RELEASE-p1"
    Q_PROPERTY(QString kernel READ kernel CONSTANT)
    Q_PROPERTY(QString processor READ processor CONSTANT)  // model and cores
    Q_PROPERTY(QString memory READ memory CONSTANT)        // "16 GB"
    Q_PROPERTY(QString graphics READ graphics CONSTANT)    // "" when unknown
    Q_PROPERTY(QString storage READ storage CONSTANT)      // home's file system: "120 GB available of 476 GB"
    Q_PROPERTY(double storageUsed READ storageUsed CONSTANT)  // 0..1
    Q_PROPERTY(QString storageName READ storageName CONSTANT) // "zroot/home/me (zfs)"
    Q_PROPERTY(QString freesbeeVersion READ freesbeeVersion CONSTANT)
    // The source repository (CMake's HOMEPAGE_URL), for About.
    Q_PROPERTY(QString homepage READ homepage CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)

    // Wallpapers shipped with freesbee (share/freesbee/wallpapers), as local paths.
    Q_PROPERTY(QStringList wallpapers READ wallpapers CONSTANT)
    Q_PROPERTY(QString picturesFolder READ picturesFolder CONSTANT)
    Q_PROPERTY(QString desktopFolder READ desktopFolder CONSTANT)

    // The languages to pick for the session: { value, label }, English and
    // each translation, named in their own language ("Português (Brasil)").
    Q_PROPERTY(QVariantList languages READ languages CONSTANT)
    // The language the login gives, before Settings' choice (freesbee-session
    // keeps it in FREESBEE_LOGIN_LANG), named in its own language.
    Q_PROPERTY(QString loginLanguage READ loginLanguage CONSTANT)
    // The language this session started with (session/language then), so
    // the page knows when a new choice waits for the next login.
    Q_PROPERTY(QString sessionLanguage READ sessionLanguage CONSTANT)

public:
    explicit SettingsSystem(QObject *parent = nullptr);

    QString startPage() const { return m_startPage; }
    QString hostName() const;
    QString osName() const { return m_osName; }
    QString kernel() const;
    QString processor() const { return m_processor; }
    QString memory() const { return m_memory; }
    QString graphics() const { return m_graphics; }
    QString storage() const { return m_storage; }
    double storageUsed() const { return m_storageUsed; }
    QString storageName() const { return m_storageName; }
    QString freesbeeVersion() const;
    QString homepage() const { return QStringLiteral(FREESBEE_HOMEPAGE); }
    QString qtVersion() const;
    QStringList wallpapers() const;
    QString picturesFolder() const;
    QString desktopFolder() const;
    QVariantList languages() const;
    QString loginLanguage() const;
    QString sessionLanguage() const { return m_sessionLanguage; }

    Q_INVOKABLE bool exists(const QString &path) const;
    // A file:// URL from a file dialog as a local path.
    Q_INVOKABLE QString localPath(const QUrl &url) const { return url.toLocalFile(); }
    // Opens a folder or file in its default app (xdg-open).
    Q_INVOKABLE bool open(const QString &path) const;
    // "~/Desktop" for paths in home.
    Q_INVOKABLE QString displayPath(const QString &path) const;
    // Restarts the computer (shutdown(8): root and the operator group), after
    // an update of FreeBSD itself.
    Q_INVOKABLE bool canRestart() const;
    Q_INVOKABLE bool restart() const;
    // Ends the session (labwc --exit), after the language was changed.
    Q_INVOKABLE bool logOut() const;
    // After the computer was renamed.
    Q_INVOKABLE void refreshHostName() { emit hostNameChanged(); }
    // A notification from Settings (org.freedesktop.Notifications), as after
    // an update. It waits for the shell to take it (a moment), so Settings can
    // quit right after.
    Q_INVOKABLE void notify(const QString &summary, const QString &body, bool critical = false) const;

signals:
    void hostNameChanged();

private:
    QString m_startPage;
    QString m_sessionLanguage;
    QString m_osName;
    QString m_processor;
    QString m_memory;
    QString m_graphics;
    QString m_storage;
    QString m_storageName;
    double m_storageUsed = 0;
};
