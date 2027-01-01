#pragma once

#include <QHash>
#include <QString>

#include <freesbee/export.h>

// The standard folders of a home (XDG user directories), for the places a
// file manager lists.
namespace Freesbee::Places {

// A folder's name as the interface shows it: home and the standard folders
// (Desktop, Documents, Downloads, Music, Pictures, Videos, Templates, Public,
// by ~/.config/user-dirs.dirs) in the user's language, whatever they are
// called on disk, as the session makes them in English; any other folder,
// its own name.
FREESBEE_UI_EXPORT QString displayName(const QString &path);
// The standard folders that are not home itself, by clean path, with their
// names in the user's language: for naming many entries at once without
// reading user-dirs.dirs for each.
FREESBEE_UI_EXPORT QHash<QString, QString> standardFolders();

} // namespace Freesbee::Places
