#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// The freedesktop Trash, for Mahina's FileManager (roles name, type, size,
// modified, like FolderModel's) plus where each item came from: the home
// trash ($XDG_DATA_HOME/Trash) and the trash of other file systems
// ($topdir/.Trash/$uid, $topdir/.Trash-$uid), the same trash the desktop,
// QFile::moveToTrash and other file managers use. "modified" is when the
// item was deleted. Sorted like FolderModel (folders first); by date, the
// newest first. Watched, so items trashed elsewhere (the
// desktop, another window) appear at once.
class TrashModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    // List only while shown: an unused model does not watch anything.
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY countChanged)
    // "name", "size" or "modified" (when deleted).
    Q_PROPERTY(QString sortField READ sortField WRITE setSortField NOTIFY sortChanged)
    Q_PROPERTY(bool sortAscending READ sortAscending WRITE setSortAscending NOTIFY sortChanged)

public:
    enum Role { NameRole = Qt::UserRole + 1, TypeRole, SizeRole, ModifiedRole, PathRole, OriginRole };

    explicit TrashModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool active() const { return m_active; }
    void setActive(bool active);
    int count() const { return int(m_entries.size()); }
    qint64 totalSize() const;
    QString sortField() const { return m_sortField; }
    void setSortField(const QString &field);
    bool sortAscending() const { return m_ascending; }
    void setSortAscending(bool ascending);

    // Where an item was deleted from (full path), "" when unknown.
    Q_INVOKABLE QString origin(const QString &name) const;
    Q_INVOKABLE bool isDir(const QString &name) const;
    Q_INVOKABLE void refresh();
    // Puts items back where they were deleted from, making the folder again
    // if it is gone. An item whose place is taken comes back as "name (2)".
    // Returns how many came back; failed() says why others did not.
    Q_INVOKABLE int restore(const QStringList &names);
    // Deletes items for good. Returns how many went.
    Q_INVOKABLE int remove(const QStringList &names);
    // Deletes everything in every trash. Returns how many went.
    Q_INVOKABLE int empty();

    // The trash folders this user has (home first), existing or not.
    static QStringList trashDirs();

signals:
    void activeChanged();
    void countChanged();
    void sortChanged();
    void failed(const QString &message);

private:
    struct Entry {
        QString name;      // shown, and the key the view selects by
        QString file;      // in files/
        QString info;      // the .trashinfo
        QString origin;    // full original path
        bool dir = false;
        qint64 size = 0;
        QDateTime deleted;
        bool operator==(const Entry &o) const
        {
            return name == o.name && file == o.file && origin == o.origin && dir == o.dir
                && size == o.size && deleted == o.deleted;
        }
    };

    QList<Entry> list() const;
    void apply(const QList<Entry> &next);
    const Entry *find(const QString &name) const;
    void watch();
    void sortEntries(QList<Entry> &entries) const;

    bool m_active = false;
    QString m_sortField = QStringLiteral("name");
    bool m_ascending = true;
    QList<Entry> m_entries;
    QFileSystemWatcher m_watcher;
    QTimer m_reload;
};
