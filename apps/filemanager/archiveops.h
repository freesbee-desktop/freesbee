#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <memory>

class QThread;

// Extract and compress archives (.zip, .tar.gz, .tar.xz, .tar.zst, .tar.bz2,
// .tar, .7z) from Files without blocking the UI thread, with libarchive from
// FreeBSD's base system. Extraction never follows a symbolic link: files are
// created with O_NOFOLLOW, folders one level at a time, and every link in the
// result must point inside it before anything is moved into place.
class ArchiveOps : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY busyChanged)

public:
    struct Result {
        bool ok = false;
        QString outputPath;
        QString message;
    };

    explicit ArchiveOps(QObject *parent = nullptr);
    ~ArchiveOps() override;

    bool busy() const { return m_busy; }
    QString statusText() const { return m_statusText; }

    Q_INVOKABLE bool isArchive(const QString &fileName) const;
    Q_INVOKABLE QString baseNameFor(const QString &fileName) const;
    Q_INVOKABLE void extractHere(const QString &archivePath);
    Q_INVOKABLE void compress(const QString &folderPath,
                              const QStringList &itemNames,
                              const QString &archiveName,
                              const QString &format);

    // Pure helpers and synchronous entry points (also exercised by unit tests).
    static bool isArchiveName(const QString &fileName);
    static QString archiveBaseName(const QString &fileName);
    static QString validateEntryPath(const QString &rawPath);
    static bool isSymlinkTargetSafe(const QString &entryRelPath, const QString &linkTarget);
    static QString sanitizeArchiveFileName(const QString &name);
    static QString uniqueDestination(const QString &dir,
                                     const QString &baseName,
                                     const QString &suffix = QString());

    // cancel, when given, is polled between entries and blocks: once set, the
    // work stops and leaves nothing behind.
    static Result extractSync(const QString &archivePath, const QString &parentDir,
                              const std::atomic_bool *cancel = nullptr);
    static Result compressSync(const QString &parentDir,
                               const QStringList &itemNames,
                               const QString &archiveName,
                               const QString &format,
                               const std::atomic_bool *cancel = nullptr);

signals:
    void busyChanged();
    void finished(bool ok, const QString &message, const QString &outputPath);

private:
    void setBusy(bool busy, const QString &status = QString());
    void startWorker(QThread *worker);

    // Shared with the worker; set by the destructor (window closed, app quit).
    std::shared_ptr<std::atomic_bool> m_cancel = std::make_shared<std::atomic_bool>(false);
    QPointer<QThread> m_worker;

    bool m_busy = false;
    QString m_statusText;
};
