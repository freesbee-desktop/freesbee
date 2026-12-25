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

QVariantList Files::favorites() const
{
    const QList<QPair<const char *, QStandardPaths::StandardLocation>> places = {
        {"home", QStandardPaths::HomeLocation},
        {"desktop", QStandardPaths::DesktopLocation},
        {"documents", QStandardPaths::DocumentsLocation},
        {"downloads", QStandardPaths::DownloadLocation},
        {"music", QStandardPaths::MusicLocation},
        {"pictures", QStandardPaths::PicturesLocation},
        {"videos", QStandardPaths::MoviesLocation},
    };
    QVariantList list;
    QStringList seen;
    for (const auto &[key, location] : places) {
        const QString path = QStandardPaths::writableLocation(location);
        // Without xdg-user-dirs some of these are home itself: show it once.
        if (path.isEmpty() || seen.contains(path) || !QFileInfo(path).isDir())
            continue;
        seen << path;
        list << QVariantMap{
            {QStringLiteral("key"), QLatin1String(key)},
            {QStringLiteral("name"), displayName(path)},
            {QStringLiteral("path"), path},
        };
    }
    return list;
}

bool Files::open(const QString &path)
{
    if (!QFileInfo::exists(path))
        return false;
    return QProcess::startDetached(QStringLiteral("xdg-open"), {path}, QFileInfo(path).absolutePath());
}

bool Files::openTrash()
{
    return QProcess::startDetached(QStringLiteral("xdg-open"), {QStringLiteral("trash:///")},
                                   QDir::homePath());
}

bool Files::newWindow(const QString &path)
{
    return QProcess::startDetached(QCoreApplication::applicationFilePath(), {path}, QDir::homePath());
}

QString Files::displayName(const QString &path) const
{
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
