#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <freesbee/export.h>

class QFileSystemWatcher;
class QJSEngine;
class QQmlEngine;

namespace Freesbee {

// freesbee's own settings, shared by the shell and every freesbee app:
// ~/.config/freesbee/settings.ini (XDG_CONFIG_HOME), an INI file QSettings
// reads and writes. Settings (the app) writes it; everyone else reads it here
// and follows changes at once, since the file is watched. Other programs'
// settings (mimeapps.list, labwc) live in those programs' own files.
//
// In QML (singleton of Freesbee.UI):
//     color: FreesbeeSettings.darkMode ? "black" : "white"
//     onToggled: FreesbeeSettings.darkMode = checked
//
// Unset keys read as freesbee's defaults and are not written, so a changed
// default reaches everyone who never touched the setting.
class FREESBEE_UI_EXPORT Settings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(FreesbeeSettings)
    QML_SINGLETON

    // Appearance: dark mode (light is the default).
    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
    // Wallpaper: a picture's local path; "" is freesbee's own (the tagline).
    Q_PROPERTY(QString wallpaper READ wallpaper WRITE setWallpaper NOTIFY wallpaperChanged)
    // The same as a URL for Image (empty for freesbee's own).
    Q_PROPERTY(QUrl wallpaperUrl READ wallpaperUrl NOTIFY wallpaperChanged)
    // Built-in signature wallpaper URLs (4K 16:9, light and dark pair).
    Q_PROPERTY(QUrl defaultWallpaperLightUrl READ defaultWallpaperLightUrl CONSTANT)
    Q_PROPERTY(QUrl defaultWallpaperDarkUrl READ defaultWallpaperDarkUrl CONSTANT)
    // Lock & login screen backdrop: "hive" (default), "wallpaper", or "solid".
    Q_PROPERTY(QString lockBackdrop READ lockBackdrop WRITE setLockBackdrop NOTIFY lockScreenChanged)
    // Whether the Hive backdrop animates individual glowing cells.
    Q_PROPERTY(bool lockAnimate READ lockAnimate WRITE setLockAnimate NOTIFY lockScreenChanged)
    // Default apps: the terminal, as a command line ("foot"; double quotes
    // group words with spaces). Programs run in it with `-e program args…`,
    // or the option runOption() knows for terminals that differ.
    Q_PROPERTY(QString terminal READ terminal WRITE setTerminal NOTIFY terminalChanged)
    // Desktop: show Home and Trash on it (both by default).
    Q_PROPERTY(bool showHomeOnDesktop READ showHomeOnDesktop WRITE setShowHomeOnDesktop NOTIFY desktopChanged)
    Q_PROPERTY(bool showTrashOnDesktop READ showTrashOnDesktop WRITE setShowTrashOnDesktop NOTIFY desktopChanged)
    // Goes up by one whenever any key changes, for QML bindings on value():
    //     checked: FreesbeeSettings.revision >= 0 && FreesbeeSettings.value("touchpad/tap", true)
    // (the read must be used: "void revision" or "revision, value()" is
    // compiled away, and the binding then never updates)
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // The file, for messages and tests.
    Q_PROPERTY(QString path READ path CONSTANT)

public:
    // The one instance per process (the QML singleton is the same object).
    static Settings *instance();
    static Settings *create(QQmlEngine *, QJSEngine *engine);

    bool darkMode() const { return m_darkMode; }
    void setDarkMode(bool dark);

    QString wallpaper() const { return m_wallpaper; }
    void setWallpaper(const QString &path);
    QUrl wallpaperUrl() const;
    QUrl defaultWallpaperLightUrl() const;
    QUrl defaultWallpaperDarkUrl() const;

    QString lockBackdrop() const { return m_lockBackdrop; }
    void setLockBackdrop(const QString &backdrop);
    bool lockAnimate() const { return m_lockAnimate; }
    void setLockAnimate(bool animate);

    QString terminal() const { return m_terminal; }
    void setTerminal(const QString &command);
    // The terminal's command line split into program and arguments, followed
    // by what runs a program in it: prepend it to that program's argv.
    QStringList terminalCommand() const;
    // What comes between a terminal and the program it runs ("-e").
    static QStringList runOption(const QString &terminalProgram);

    bool showHomeOnDesktop() const { return m_showHome; }
    void setShowHomeOnDesktop(bool shown);
    bool showTrashOnDesktop() const { return m_showTrash; }
    void setShowTrashOnDesktop(bool shown);
    // Any key ("touchpad/tap"), for settings without a property of their
    // own. The value comes back as the fallback's type (INI files hold text),
    // or as stored when there is no fallback; unset keys give the fallback.
    Q_INVOKABLE QVariant value(const QString &key, const QVariant &fallback = {}) const;
    // Writes a key; the fallback (the default) removes it instead.
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value, const QVariant &fallback = {});
    // Whether the file sets the key ("desktop/showHome").
    Q_INVOKABLE bool contains(const QString &key) const;
    int revision() const { return m_revision; }

    QString path() const { return m_path; }

    static constexpr auto defaultTerminal = "foot";

Q_SIGNALS:
    void darkModeChanged();
    void wallpaperChanged();
    void lockScreenChanged();
    void terminalChanged();
    void desktopChanged();
    // Any key changed, here or in the file.
    void changed();

private:
    explicit Settings(QObject *parent = nullptr);

    void reload();
    void write(const QString &key, const QVariant &value, const QVariant &fallback);
    void watch();

    QString m_path;
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer m_reload;

    bool m_darkMode = false;
    QString m_wallpaper;
    QString m_lockBackdrop = QStringLiteral("hive");
    bool m_lockAnimate = true;
    QString m_terminal = QString::fromLatin1(defaultTerminal);
    bool m_showHome = true;
    QVariantMap m_values;  // every key, as last read
    int m_revision = 0;
    bool m_showTrash = true;
};

} // namespace Freesbee
