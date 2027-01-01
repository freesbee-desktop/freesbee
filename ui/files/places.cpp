#include <freesbee/places.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <QStandardPaths>

namespace Freesbee::Places {

QHash<QString, QString> standardFolders()
{
    const QList<QPair<QStandardPaths::StandardLocation, const char *>> names = {
        {QStandardPaths::DesktopLocation, QT_TRANSLATE_NOOP("Places", "Desktop")},
        {QStandardPaths::DocumentsLocation, QT_TRANSLATE_NOOP("Places", "Documents")},
        {QStandardPaths::DownloadLocation, QT_TRANSLATE_NOOP("Places", "Downloads")},
        {QStandardPaths::MusicLocation, QT_TRANSLATE_NOOP("Places", "Music")},
        {QStandardPaths::PicturesLocation, QT_TRANSLATE_NOOP("Places", "Pictures")},
        {QStandardPaths::MoviesLocation, QT_TRANSLATE_NOOP("Places", "Videos")},
        {QStandardPaths::TemplatesLocation, QT_TRANSLATE_NOOP("Places", "Templates")},
        {QStandardPaths::PublicShareLocation, QT_TRANSLATE_NOOP("Places", "Public")},
    };
    const QString home = QDir::cleanPath(QDir::homePath());
    QHash<QString, QString> folders;
    for (const auto &[location, name] : names) {
        const QString path = QDir::cleanPath(QStandardPaths::writableLocation(location));
        // One that is home itself (no user-dirs.dirs entry) is home.
        if (!path.isEmpty() && path != home && !folders.contains(path))
            folders.insert(path, QCoreApplication::translate("Places", name));
    }
    return folders;
}

QString displayName(const QString &path)
{
    const QString clean = QDir::cleanPath(path);
    if (clean == QDir::cleanPath(QDir::homePath()))
        return QCoreApplication::translate("Places", "Home");
    return standardFolders().value(clean, QFileInfo(clean).fileName());
}

} // namespace Freesbee::Places
