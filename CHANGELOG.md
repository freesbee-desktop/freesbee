# Changelog

All notable changes to Freesbee are documented here. Versions are tagged
`vX.Y.Z`.

## 0.47.0 (2027-01-01)

The top bar's menus take clicks again, and the standard folders, Downloads
among them, are made at login and read in the user's language.

### Desktop

- A click on an item of an app's menu in the top bar reaches it. In 0.46.0
  the menus opened but every item, in every app and in the Window menu, only
  closed the menu.
- The standard folders (Desktop, Documents, Downloads, Music, Pictures,
  Videos, Templates, Public) are made at login, named in English whatever the
  language, so paths are the same in the terminal and in scripts; folders
  already set up, in any language, are left as they are. The freesbee port
  depends on `xdg-user-dirs` for it.
- Files and the file chooser show the standard folders in the user's
  language, in the sidebar, the title, the path bar and the file list, which
  sorts by the name shown: Documentos, Imagens, Vídeos in Portuguese.

### For developers

- `Freesbee::Places::displayName()` (`freesbee/places.h`) gives a folder's
  name as the interface shows it.
- Mahina 0.45.34, whose `FileManager` shows an optional `displayName`.
- A build without Qt LinguistTools warns that it runs in English only and
  says how to add it (`pkg install qt6-tools`).

## 0.46.0 (2026-12-31)

Freesbee's apps outside this repository install from ports, built on an
installed Freesbee, and the desktop gains sounds, a system tray and media
controls.

### Desktop

- Sounds: Nectar, Freesbee's own sound theme, by the freedesktop names, played
  on sound(4) for notifications, the volume, the charger, a low battery, USB
  devices plugged in and taken out, the screenshot shutter and the Trash. Apps
  play theme sounds through the shell, and a notification's `sound-name`
  plays with it.
- A system tray in the top bar, with apps' icons and their menus.
- What is playing, in quick settings, with play, pause, next and previous.
- A hive cell as Freesbee's mark in the top bar, in the accent colour.
- One shape for every app icon; the core apps redrawn in one style, on a
  lighter navy plate in dark mode. Folders, files and the Trash are drawn as
  themselves on the desktop.
- Soft shadows by elevation on menus, popovers, dialogs, windows and both
  bars, matched to labwc's window shadows; dark title bars follow dark mode.
- The notification center has the calendar's surface, with its notifications
  as groups on it.
- 4K light and dark signature wallpapers as the default background.
- A double-clicked file opens in the default app for its type, found by its
  name first: an empty `.txt` or a `.c` opens in the Text Editor, on the
  desktop and in Files.
- The empty desktop has no menus in the top bar.
- The lock screen shows the battery in its corner and warns when it is low,
  says when Caps Lock is on, and can have an animated hive backdrop.

### Settings

- **Sound**: the volume and mute, the output device, the sound effects with
  their own volume, and a test sound.
- **Appearance** holds the mode, the wallpaper and the lock screen, chosen on
  pictures of the desktop. Wallpaper is no longer a page of its own.
- Section headings a step above their rows, on every page.
- When an install from Updates ends, a notification says so, names the boot
  environment kept before it and says when FreeBSD needs a restart, even with
  Settings closed.

### Other apps

- GTK and Qt apps draw Freesbee's folders, files and trash, follow its light
  or dark mode, font and title bar buttons, and GTK 3 apps follow dark mode.
- Freesbee names the desktop portals it uses, so GTK apps get a file chooser
  and screens can be shared.

### FreeBSD

- With the cable and Wi-Fi both up, pulling the cable moves the connection to
  Wi-Fi, and plugging it back returns it, also with both on one network. It
  needs `service devd restart` once after installing.

### For developers

- FreesbeeUI installs as a CMake package (`find_package(FreesbeeUI)`), so
  apps in their own repositories build on an installed Freesbee, with
  nothing downloaded during the build. Before 1.0 its soname follows the
  minor version (`libFreesbeeUI.so.0.46`): apps rebuild with each release.
- Ports for Terminal, Preview, Monitor, Notes and Weather in `port/`.
- C++20 without GNU extensions; FreesbeeUI requires it of the apps that link
  it. Six glyph sizes as tokens, and CI checks for glyphs and app icons.
- Mahina 0.45.33.
- The desktop preview tool is `freesbee-desktop-preview`.

## 0.45.0 (2026-12-28)

The first public release. Freesbee runs on FreeBSD 15 with an Intel or AMD
graphics card, on the labwc Wayland compositor. It installs from the ports in
[`port/`](port/README.md); see [docs/install.md](docs/install.md).

### Desktop

- A top bar with the focused app's menus, the status icons (Wi-Fi, volume,
  battery), the clock and calendar, and the system menu under Freesbee's mark:
  About This Computer, Settings, Sleep, Restart, Shut Down, Lock Screen and
  Log Out.
- A bottom bar with the app grid, the apps open on the current workspace, Show
  Desktop and four workspaces: Super+1…4 switches, Super+Ctrl+1…4 moves the
  focused window. A popup in the middle of the screen shows the workspace
  you switch to.
- Windows with minimize, maximize and close on the right of the title bar,
  and Alt+Tab with pictures of the open windows.
- Quick settings: Wi-Fi, Do Not Disturb, dark mode, brightness, volume with
  mute, battery, and the number of pending updates.
- The desktop shows Home, Trash and the files in `~/Desktop`; the wallpaper is
  the bee and the tagline, or an image of your choice.
- Notifications, with banners, a notification center and Do Not Disturb.
- Its own lock screen, which locks before sleep and after the screen turns off
  when idle, and a warning when the battery runs low.
- Light mode by default (off-white and navy); dark mode in navy and honey.

### Apps

- **Files**: browse folders, create folders and text files, the Trash with
  Put Back, Delete Immediately and Empty Trash, and archives: double-click to
  extract (`.zip`, `.tar.*`, `.7z`), Compress… to `.zip`, `.tar.gz` or
  `.tar.zst`.
- **Text Editor**: tabs, syntax coloring, word wrap, find, and the File, Edit
  and View menus in the top bar.
- **Calculator**.
- **Settings**: Wi-Fi, Network (cable ports), Appearance, Wallpaper, Desktop, Displays, Energy,
  Keyboard, Language, Mouse & Touchpad, Default Apps, Date & Time, Updates,
  About and FreeBSD.
- **Packages**: find, install and remove software from FreeBSD's repository,
  with a list of featured apps.
- **Screenshot**: the whole screen (Super+Shift+3), a part of it dragged over
  a still picture (Super+Shift+4), or a window by itself, picked from the open
  ones; the toolbar (Super+Shift+5 or Print) adds a timer and where to save.
  Each screenshot is saved as a PNG in Pictures/Screenshots (or on the
  desktop), copied to the clipboard, and announced in a notification.
- **Help**: the user documentation, offline, opened with F1 or each app's Help
  menu.
- Help, Packages and Settings open a single window: launching one again
  brings the open window forward.
- The terminal is foot unless another is chosen in Settings → Default Apps.

### FreeBSD

- Updates through `pkg`, which with pkgbase also updates FreeBSD itself. Before
  installing, Freesbee keeps a ZFS boot environment, and Settings → Updates can
  boot the one from before. It looks for updates once a day.
- System changes go through `freesbee-helperd`, a small root service that asks
  members of `wheel` for their own password and runs FreeBSD's tools (`pkg`,
  `bectl`, `sysrc`, `wpa_cli`, `tzsetup`). Password attempts are throttled per
  user, and only one system change runs at a time. See
  [SECURITY.md](SECURITY.md).
- Wi-Fi networks, DHCP on cable ports, the computer's name, the time zone and
  automatic time are set from Settings.
- `freesbee-session` starts labwc with a configuration generated from
  Freesbee's settings (keyboard layout, pointer, displays) and a session entry
  for display managers.

### Languages

- English and Brazilian Portuguese: the apps, the desktop, the help pages and
  the app entries. Pick the language in Settings → Language.

### Known limitations

- Freesbee is not in the FreeBSD ports tree yet; it installs from its own
  ports.
- There is no Freesbee login screen yet: start it from the console with
  `freesbee-session`, or with a display manager such as ly.
- Bluetooth is not supported yet, and NVIDIA graphics cards are untested.
