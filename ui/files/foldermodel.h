#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QList>
#include <QVariantList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// One folder's entries, for Mahina's FileManager (Files, FileChooser) (roles name, type, size,
// modified). Folders first, then by the sort field; names compare the way
// people read them ("file 2" before "file 10"). Watches the folder and
// updates in place, row by row, so the view keeps its scroll position and
// selection when a file appears or goes.
class FolderModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    // "name", "size" or "modified".
    Q_PROPERTY(QString sortField READ sortField WRITE setSortField NOTIFY sortChanged)
    Q_PROPERTY(bool sortAscending READ sortAscending WRITE setSortAscending NOTIFY sortChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    // Why the folder could not be read ("" when it could).
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    // Free space on the folder's file system, in bytes (-1 when unknown).
    Q_PROPERTY(qint64 freeSpace READ freeSpace NOTIFY pathChanged)

public:
    // displayName: a standard folder's name in the user's language
    // (Freesbee::Places), "" for any other entry; Mahina's FileManager shows
    // it in place of name.
    enum Role { NameRole = Qt::UserRole + 1, TypeRole, SizeRole, ModifiedRole, PathRole, DisplayNameRole };

    explicit FolderModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    void setPath(const QString &path);
    bool showHidden() const { return m_showHidden; }
    void setShowHidden(bool show);
    QString sortField() const { return m_sortField; }
    void setSortField(const QString &field);
    bool sortAscending() const { return m_ascending; }
    void setSortAscending(bool ascending);
    int count() const { return int(m_entries.size()); }
    QString error() const { return m_error; }
    qint64 freeSpace() const;

    // Full path of an entry, or "" when there is no such name here.
    Q_INVOKABLE QString filePath(const QString &name) const;
    // Whether `name` is in the folder (a file, a folder or a dangling link).
    Q_INVOKABLE bool exists(const QString &name) const;
    Q_INVOKABLE bool isDir(const QString &name) const;
    // A folder's name as the interface shows it (Freesbee::Places).
    Q_INVOKABLE QString displayName(const QString &path) const;
    // The usual places for a sidebar: one map per existing folder, {key,
    // name, path}; key is "home", "desktop", "documents", "downloads",
    // "music", "pictures" or "videos". Shown once when one is home itself.
    Q_INVOKABLE static QVariantList places();
    // Reads the folder again now (the view's refresh button).
    Q_INVOKABLE void refresh();
    // Renames an entry in this folder; false (and failed() says why) when it
    // fails or the new name is taken or not a plain name.
    Q_INVOKABLE bool rename(const QString &from, const QString &to);
    // Moves entries to the freedesktop trash; returns how many went.
    // TODO: undo, shared with the desktop's (notes: files).
    Q_INVOKABLE int moveToTrash(const QStringList &names);
    // Makes an empty folder (folder true) or an empty file here, named name
    // or, when that is taken, "name (2)" ("New Text File (2).txt"). Returns the
    // name it got, already in the model, or "" (and failed()).
    Q_INVOKABLE QString create(const QString &name, bool folder);

signals:
    void pathChanged();
    void showHiddenChanged();
    void sortChanged();
    void countChanged();
    void errorChanged();
    // An action (rename, trash) went wrong; message is for the user.
    void failed(const QString &message);

private:
    struct Entry {
        QString name;
        bool dir = false;
        QString shown;  // displayName, "" when the same as name
        qint64 size = 0;
        QDateTime modified;
        bool operator==(const Entry &o) const
        {
            return name == o.name && dir == o.dir && shown == o.shown && size == o.size && modified == o.modified;
        }
    };

    QList<Entry> list() const;
    bool lessThan(const Entry &a, const Entry &b) const;
    void apply(const QList<Entry> &next);
    void setError(const QString &error);

    QString m_path;
    bool m_showHidden = false;
    QString m_sortField = QStringLiteral("name");
    bool m_ascending = true;
    QString m_error;
    QList<Entry> m_entries;
    QFileSystemWatcher m_watcher;
    QTimer m_reload;
};
