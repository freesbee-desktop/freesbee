#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <freesbee/export.h>

// Reading .desktop files (XDG Desktop Entry spec), for the shell's app grid
// and Settings' default apps, and opening a file in its default app.
namespace Freesbee::DesktopFile {

// The [Desktop Entry] group; keys keep their locale suffix (Name[pt_BR]).
using Group = QHash<QString, QString>;

FREESBEE_UI_EXPORT Group read(const QString &path);
// The value for the user's language: Name[pt_BR], then Name[pt], then Name.
FREESBEE_UI_EXPORT QString localized(const Group &group, const QString &key);
FREESBEE_UI_EXPORT bool isTrue(const Group &group, const QString &key);
// Splits a list value ("a;b;c;") on unescaped semicolons.
FREESBEE_UI_EXPORT QStringList splitList(const QString &value);
// Splits Exec into program and arguments and drops the field codes (%f, %U…).
FREESBEE_UI_EXPORT QStringList parseExec(const QString &exec);
// Exec for opening one file: %f and %F become the file, %u and %U its file://
// URL, other codes go away; the file is added at the end when Exec has no
// code for it.
FREESBEE_UI_EXPORT QStringList execForFile(const QString &exec, const QString &file);
// Whether the program is installed (in PATH, or an executable absolute path).
FREESBEE_UI_EXPORT bool hasProgram(const QString &program);
// An icon by name in the hicolor theme or pixmaps, under the data
// directories; "" when not found.
FREESBEE_UI_EXPORT QString findIcon(const QString &icon, const QStringList &dataDirs);
// XDG_CURRENT_DESKTOP as a list ("freesbee" when unset).
FREESBEE_UI_EXPORT QStringList currentDesktops();

struct Entry {
    QString id;    // desktop file id: kde/foo.desktop is "kde-foo"
    QString path;
    Group group;
};

// The installed apps that can run: $XDG_DATA_HOME/applications, then each
// $XDG_DATA_DIRS/applications, the first file of an id winning. Leaves out
// hidden entries, ones for other desktops (OnlyShowIn, NotShowIn), and ones
// whose program (Exec, TryExec) is missing. NoDisplay entries are left out
// too unless asked for: they still open files (default apps), they just do
// not show in menus.
FREESBEE_UI_EXPORT QList<Entry> installed(bool withNoDisplay = false);

// The mimeapps.list files in the order the spec reads them: per directory
// (config, then data/applications), the desktop's own file
// (freesbee-mimeapps.list) before the generic one.
FREESBEE_UI_EXPORT QStringList mimeappsFiles();
// [Default Applications] of one mimeapps.list: type → app ids (without
// .desktop), in order.
FREESBEE_UI_EXPORT QHash<QString, QStringList> readDefaults(const QString &path);
// The id of the app among `apps` that opens a file type: the default set in
// mimeapps.list, else an app whose MimeType lists it; failing both, the same
// for the types it is a kind of (text/x-csrc is text/plain). "" when none.
FREESBEE_UI_EXPORT QString defaultApp(const QString &mimeType, const QList<Entry> &apps);
// Opens a file or folder in its default app. Its type comes from its name,
// then its content (Qt's MIME database, as icons do), not from file(1) as
// xdg-open has it outside GNOME and KDE; xdg-open is left for types with no
// app and for terminal apps. False when the file is missing or nothing
// could start.
FREESBEE_UI_EXPORT bool openFile(const QString &path);

} // namespace Freesbee::DesktopFile
