#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Reading and writing text files for the text editor, and watching them.
//
// Text reaches the editor with "\n" line ends; the file's own (LF or CRLF),
// its encoding (UTF-8, or ISO-8859-1 when the bytes are not UTF-8) and a
// UTF-8 byte order mark are kept and written back as they were. Files with
// NUL bytes in their start are taken as binary and not opened.
class TextFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString homePath READ homePath CONSTANT)
    // Files from the command line (paths or file:// URLs, as xdg-open
    // passes them), absolute. A path that does not exist yet is kept: it is
    // created on the first save.
    Q_PROPERTY(QStringList startFiles READ startFiles CONSTANT)
    // Whether code can be colored (Mahina built with its extras).
    Q_PROPERTY(bool highlighting READ highlighting CONSTANT)
    // The languages it colors, by name ("Plain Text" first), for a picker.
    Q_PROPERTY(QStringList syntaxes READ syntaxes CONSTANT)

public:
#if defined(FREESBEE_HAVE_HIGHLIGHTER)
    static constexpr bool highlighting() { return true; }
#else
    static constexpr bool highlighting() { return false; }
#endif
    static QStringList syntaxes();
    // The highlighter's name for a language name from language() or
    // syntaxes(); "" for one it does not color.
    Q_INVOKABLE static QString highlighterKey(const QString &language);
    explicit TextFiles(QObject *parent = nullptr);

    QString homePath() const;
    QStringList startFiles() const;

    // { ok, text, encoding, lineEnding ("LF" | "CRLF"), bom, readOnly,
    //   mtime (ms, -1 when the file does not exist), error }. A missing
    //   file reads as empty (ok, mtime -1).
    Q_INVOKABLE QVariantMap read(const QString &path) const;
    // Writes atomically (a new file renamed over the old one, permissions
    // kept). Returns "" or why it failed.
    Q_INVOKABLE QString write(const QString &path, const QString &text, const QString &encoding,
                              const QString &lineEnding, bool bom) const;
    // Last modification, ms since the epoch, or -1.
    Q_INVOKABLE qint64 mtime(const QString &path) const;
    Q_INVOKABLE bool exists(const QString &path) const;

    Q_INVOKABLE QString fileName(const QString &path) const;
    Q_INVOKABLE QString folderOf(const QString &path) const;
    // "~/Documents/notes.md" for a path under home.
    Q_INVOKABLE QString displayPath(const QString &path) const;
    // The kind of text, for the status bar: "Markdown", "Shell", "C++"…,
    // "Plain Text".
    Q_INVOKABLE QString language(const QString &path) const;

    // The files to watch (the open ones that are saved somewhere).
    Q_INVOKABLE void watch(const QStringList &paths);

signals:
    // A watched file changed or went away on disk.
    void changedOnDisk(const QString &path);

private:
    QFileSystemWatcher m_watcher;
};
