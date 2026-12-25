#include "files.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

Files::Files(QObject *parent)
    : QObject(parent)
{
}

QString Files::homePath() const
{
    return QDir::homePath();
}

QString Files::startPath() const
{
    const QStringList args = QCoreApplication::arguments();
    for (qsizetype i = 1; i < args.size(); ++i) {
        const QString &arg = args.at(i);
        if (arg.startsWith(u'-'))
            continue;
        const QUrl url(arg);
        if (url.scheme() == QLatin1String("trash"))
            return trashPath();
        QString path = url.isLocalFile() ? url.toLocalFile() : arg;
        QFileInfo info(QDir::current().absoluteFilePath(path));
        // A file opens its folder.
        if (info.exists() && !info.isDir())
            info = QFileInfo(info.absolutePath());
        if (info.isDir())
            return info.absoluteFilePath();
    }
    return QDir::homePath();
}

bool Files::open(const QString &path)
{
    if (!QFileInfo::exists(path))
        return false;
    return QProcess::startDetached(QStringLiteral("xdg-open"), {path}, QFileInfo(path).absolutePath());
}

bool Files::newWindow(const QString &path)
{
    return QProcess::startDetached(QCoreApplication::applicationFilePath(), {path}, QDir::homePath());
}

QString Files::displayName(const QString &path) const
{
    if (path == trashPath())
        return tr("Trash");
    const QString clean = QDir::cleanPath(path);
    if (clean == QDir::homePath())
        return tr("Home");
    if (clean == QLatin1String("/"))
        return tr("Computer");
    return QFileInfo(clean).fileName();
}

QString Files::formatSize(qint64 bytes) const
{
    return bytes < 0 ? QString() : QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}
