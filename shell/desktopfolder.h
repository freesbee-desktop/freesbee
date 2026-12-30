#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QPoint>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// What the desktop shows: the files in the desktop folder (XDG_DESKTOP_DIR,
// usually ~/Desktop) plus Home and Trash, each in a cell of a grid. The cells
// are kept in ~/.local/state/freesbee/desktop.json, never in the folder.
// Watches the folder, so files other programs save there show up at once.
//
// .desktop files run commands, so one only starts on double-click when it is
// trusted: a link into the system's application directories (what "Add to
// Desktop" makes) or a file with the executable bit. open() refuses the
// others; trustAndOpen() sets the bit first, after the user agreed.
//
// freesbee-shell calls scan() at startup. The desktop preview never does
// (unless --desktop-folder), so DesktopIcons keeps sample items there.
class DesktopFolder : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // True once scan() ran: items are the real ones.
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(QString path READ path CONSTANT)
    // One map per item: key (file name, or ":home" / ":trash"), name, kind
    // ("home", "trash", "app", "broken", "folder", "file"), fileType for
    // files ("text", "image", "audio", "video", "pdf", "archive", "code" or
    // "file"), place for folders (the user folder it is: "documents",
    // "downloads", "music", "pictures", "videos", or ""), iconSource, plate
    // and square (apps, as in DesktopEntries), trusted (apps), link (a
    // symbolic link), column and row.
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    // Rows of cells that fit on the screen; new items fill a column, then the
    // next one. Set by DesktopIcons from its height.
    Q_PROPERTY(int rows READ rows WRITE setRows NOTIFY changed)
    Q_PROPERTY(bool trashFull READ trashFull NOTIFY changed)
    // The last item moved to the trash, which undoTrash() brings back, or "".
    Q_PROPERTY(QString lastTrashed READ lastTrashed NOTIFY changed)

public:
    explicit DesktopFolder(QObject *parent = nullptr);

    bool active() const { return m_active; }
    QString path() const { return m_path; }
    QVariantList items() const { return m_items; }
    int rows() const { return m_rows; }
    void setRows(int rows);
    bool trashFull() const { return m_trashFull; }
    QString lastTrashed() const;

    Q_INVOKABLE void scan();

    // Double-click. Returns false when the item is an untrusted app (ask
    // the user, then call trustAndOpen) or could not be opened.
    Q_INVOKABLE bool open(const QString &key);
    Q_INVOKABLE bool trustAndOpen(const QString &key);

    // A link to an installed app's .desktop file. Adding an app that is
    // already there does nothing.
    Q_INVOKABLE bool addApp(const QString &desktopFile);
    // Deletes a symbolic link (a shortcut), never a file or folder.
    Q_INVOKABLE bool removeLink(const QString &key);
    Q_INVOKABLE bool moveToTrash(const QString &key);
    Q_INVOKABLE bool undoTrash();
    // Makes an empty folder (folder true) or file named name (or "name (2)"
    // when taken) in the cell given, if free. Returns its key, or "".
    Q_INVOKABLE QString create(const QString &name, bool folder, int column, int row);
    // Shows or hides Home (":home") or Trash (":trash").
    Q_INVOKABLE void setSystemShown(const QString &key, bool shown);

signals:
    void changed();
    // After moveToTrash(), for the Undo bar.
    void trashed(const QString &name);

private:
    QString filePath(const QString &key) const;
    QString trashFiles() const;
    void watch();
    void load();
    void save() const;
    bool systemShown(const QString &key) const;

    bool m_active = false;
    QString m_path;
    QString m_statePath;
    QVariantList m_items;
    int m_rows = 6;
    bool m_rowsKnown = false;  // set by DesktopIcons; cells are saved after
    bool m_trashFull = false;
    QHash<QString, QPoint> m_cells;
    QString m_trashedFrom, m_trashedTo;  // for undoTrash()
    QPoint m_trashedCell{-1, -1};
    QFileSystemWatcher m_watcher;
    QTimer m_rescan;
};
