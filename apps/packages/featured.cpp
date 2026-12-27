#include "featured.h"

#include <QtGlobal>

// The apps on Discover, in order: package name, title (the app's own name,
// not translated), what it is, its category, and a Phosphor glyph for its
// icon until it is installed. Apps the repository lacks are left out at run
// time, so a name that changes in the ports tree only hides its card.
// Summaries and categories are translated (context "Featured").
const QList<FeaturedApp> featuredApps = {
    // Freesbee's own apps, first, so a new desktop is one click from them.
    // Their ports come after 0.45; until then the repository lacks them and
    // the section stays hidden.
    {"freesbee-terminal", "Terminal", QT_TRANSLATE_NOOP("Featured", "Command line, with tabs"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "terminalWindow"},
    {"freesbee-preview", "Preview", QT_TRANSLATE_NOOP("Featured", "View images and PDFs"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "image"},
    {"freesbee-monitor", "Monitor", QT_TRANSLATE_NOOP("Featured", "See what uses the processor and memory"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "gauge"},
    {"freesbee-notes", "Notes", QT_TRANSLATE_NOOP("Featured", "Quick notes in Markdown"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "notePencil"},
    {"freesbee-disks", "Disks", QT_TRANSLATE_NOOP("Featured", "Disks, ZFS pools and boot environments"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "hardDrives"},
    {"freesbee-jails", "Jails", QT_TRANSLATE_NOOP("Featured", "See the jails on this computer"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "shippingContainer"},
    {"freesbee-media", "Media", QT_TRANSLATE_NOOP("Featured", "Play videos and music"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "playCircle"},
    {"freesbee-clock", "Clock", QT_TRANSLATE_NOOP("Featured", "World clocks, alarms, stopwatch and timer"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "alarm"},
    {"freesbee-logs", "Logs", QT_TRANSLATE_NOOP("Featured", "Read the system and session logs"), QT_TRANSLATE_NOOP("Featured", "Freesbee Apps"), "listMagnifyingGlass"},
    {"firefox", "Firefox", QT_TRANSLATE_NOOP("Featured", "Web browser from Mozilla"), QT_TRANSLATE_NOOP("Featured", "Internet"), "globe"},
    {"chromium", "Chromium", QT_TRANSLATE_NOOP("Featured", "Web browser, the open source base of Chrome"), QT_TRANSLATE_NOOP("Featured", "Internet"), "globe"},
    {"thunderbird", "Thunderbird", QT_TRANSLATE_NOOP("Featured", "Mail, calendar and contacts"), QT_TRANSLATE_NOOP("Featured", "Internet"), "envelope"},
    {"qbittorrent", "qBittorrent", QT_TRANSLATE_NOOP("Featured", "Download torrents"), QT_TRANSLATE_NOOP("Featured", "Internet"), "downloadSimple"},
    {"filezilla", "FileZilla", QT_TRANSLATE_NOOP("Featured", "Transfer files with FTP and SFTP"), QT_TRANSLATE_NOOP("Featured", "Internet"), "swap"},
    {"libreoffice", "LibreOffice", QT_TRANSLATE_NOOP("Featured", "Documents, spreadsheets and presentations"), QT_TRANSLATE_NOOP("Featured", "Office"), "fileText"},
    {"keepassxc", "KeePassXC", QT_TRANSLATE_NOOP("Featured", "Keep your passwords safe"), QT_TRANSLATE_NOOP("Featured", "Office"), "key"},
    {"gimp", "GIMP", QT_TRANSLATE_NOOP("Featured", "Edit photos and images"), QT_TRANSLATE_NOOP("Featured", "Graphics"), "paintBrush"},
    {"inkscape", "Inkscape", QT_TRANSLATE_NOOP("Featured", "Vector drawing"), QT_TRANSLATE_NOOP("Featured", "Graphics"), "penNib"},
    {"krita", "Krita", QT_TRANSLATE_NOOP("Featured", "Digital painting"), QT_TRANSLATE_NOOP("Featured", "Graphics"), "palette"},
    {"darktable", "darktable", QT_TRANSLATE_NOOP("Featured", "Develop and organize raw photos"), QT_TRANSLATE_NOOP("Featured", "Graphics"), "camera"},
    {"vlc", "VLC", QT_TRANSLATE_NOOP("Featured", "Plays almost any video or music"), QT_TRANSLATE_NOOP("Featured", "Audio & Video"), "filmStrip"},
    {"mpv", "mpv", QT_TRANSLATE_NOOP("Featured", "A minimal video player"), QT_TRANSLATE_NOOP("Featured", "Audio & Video"), "play"},
    {"strawberry", "Strawberry", QT_TRANSLATE_NOOP("Featured", "Music player and collection"), QT_TRANSLATE_NOOP("Featured", "Audio & Video"), "musicNotes"},
    {"audacity", "Audacity", QT_TRANSLATE_NOOP("Featured", "Record and edit audio"), QT_TRANSLATE_NOOP("Featured", "Audio & Video"), "waveform"},
    {"obs-studio", "OBS Studio", QT_TRANSLATE_NOOP("Featured", "Record and stream your screen"), QT_TRANSLATE_NOOP("Featured", "Audio & Video"), "videoCamera"},
    {"vscode", "Visual Studio Code", QT_TRANSLATE_NOOP("Featured", "Code editor"), QT_TRANSLATE_NOOP("Featured", "Development"), "code"},
    {"foot", "foot", QT_TRANSLATE_NOOP("Featured", "Fast, light terminal (Freesbee's default)"), QT_TRANSLATE_NOOP("Featured", "Utilities"), "terminalWindow"},
    {"alacritty", "Alacritty", QT_TRANSLATE_NOOP("Featured", "Terminal drawn on the graphics card"), QT_TRANSLATE_NOOP("Featured", "Utilities"), "terminalWindow"},
};
