#include <freesbee/places.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <QStandardPaths>

namespace Freesbee::Places {

QString displayName(const QString &path)
{
    const QString clean = QDir::cleanPath(path);
    if (clean == QDir::homePath())
        return QCoreApplication::translate("Places", "Home");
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
    // A standard folder that is home itself (no user-dirs.dirs entry) is home.
    for (const auto &[location, name] : names) {
        const QString standard = QDir::cleanPath(QStandardPaths::writableLocation(location));
        if (standard == clean)
            return QCoreApplication::translate("Places", name);
    }
    return QFileInfo(clean).fileName();
}

} // namespace Freesbee::Places
