#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The installed apps, read from their .desktop files (XDG Desktop Entry spec):
// $XDG_DATA_HOME/applications, then each $XDG_DATA_DIRS/applications.
// Rescans when those directories change, so apps installed with pkg show up.
//
// freesbee-shell calls scan() at startup. The desktop preview never does, so
// Apps.qml keeps its fixed list there and screenshots stay the same.
class DesktopEntries : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // One map per app, sorted by name: id, name, comment, keywords,
    // category (Apps.categories id, or "" when none fits), iconSource (file
    // URL, or empty when no icon was found), plate (true unless the icon is
    // Freesbee's own, freesbee-*, or X-Freesbee-Plate=false), square (the
    // icon file is already a square, so it is clipped rather than plated),
    // wmClass (StartupWMClass, which some apps use as their window's app id),
    // command and argv (program and arguments, field codes removed), path
    // (the .desktop file).
    Q_PROPERTY(QVariantList apps READ apps NOTIFY appsChanged)

public:
    explicit DesktopEntries(QObject *parent = nullptr);

    QVariantList apps() const { return m_apps; }

    // One .desktop file anywhere (a shortcut on the desktop), as a map like
    // the ones in apps, or an empty map when it is not an app that can run.
    // Unlike the app grid it ignores NoDisplay and OnlyShowIn: the user put
    // it there.
    static QVariantMap readFile(const QString &path);

    Q_INVOKABLE void scan();

signals:
    void appsChanged();

private:
    void watch();

    QVariantList m_apps;
    QFileSystemWatcher m_watcher;
    QTimer m_rescan;
};
