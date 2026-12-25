#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// What Files needs from the system besides listing a folder: the places in
// the sidebar, opening files with their default app, a new window.
class Files : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString homePath READ homePath CONSTANT)
    // The folder to show first: the command line's (a path or a file:// URL,
    // as xdg-open passes it), else home.
    Q_PROPERTY(QString startPath READ startPath CONSTANT)
    // Sidebar favorites: one map per existing folder, {key, name, path};
    // key is "home", "desktop", "documents", "downloads", "music",
    // "pictures" or "videos", for the icon.
    Q_PROPERTY(QVariantList favorites READ favorites CONSTANT)

public:
    explicit Files(QObject *parent = nullptr);

    QString homePath() const;
    QString startPath() const;
    QVariantList favorites() const;

    // Opens a file with its default app (xdg-open, mimeapps.list).
    Q_INVOKABLE bool open(const QString &path);
    // The trash, in the default trash handler until Files has its own view.
    Q_INVOKABLE bool openTrash();
    // Another Files window, at path.
    Q_INVOKABLE bool newWindow(const QString &path);
    // Last component of a path, "/" for the root, "Home" for home.
    Q_INVOKABLE QString displayName(const QString &path) const;
    // A size in bytes for people: "4.2 GB".
    Q_INVOKABLE QString formatSize(qint64 bytes) const;
};
