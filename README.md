# Freesbee

A FreeBSD desktop, made for FreeBSD.

Freesbee is not another generic desktop environment made for Linux that also
runs on FreeBSD. It was planned from the beginning to focus entirely on
FreeBSD, and there is no intention to make it work on any other system.

Freesbee stands for "Free is B", the B of BSD, which is where the "bee" comes
from. It's just a joke I tell myself every time I read the name FreeBSD.

The goals are simple:
- a well-functioning desktop with a small set of native apps and one
  consistent look;
- FreeBSD's main features in the interface: ZFS, boot environments, `pkg`,
  jails;
- safe by default.

Freesbee is a desktop environment, not a distribution: it installs on the
FreeBSD you already have.

The native apps so far: Files, Text Editor, Calculator, Settings (including
system updates), Packages, Screenshot, and Help, which shows the user
documentation offline. Planned: a terminal of its own, a calendar, notes, a
clock, an image and PDF viewer, a system monitor, a disk manager, an
archive manager, a music and video player, and a jail manager.

Browsers, office suites, email and image editors are not among them: well-known
apps already do those jobs, and Freesbee makes them fit in instead.

![The Freesbee desktop in dark mode, with the calculator open](docs/screenshots/desktop-dark.png)

## Status

**0.46.0** (December 31, 2026); 0.45.0, the first public release, came out on December 28, 2026. I use and test
Freesbee on a FreeBSD 15 laptop, but it is young: expect rough edges.
What it does and what it does not do yet are in the [CHANGELOG](CHANGELOG.md).

| | |
| --- | --- |
| ![The Text Editor with its File menu open in the top bar](docs/screenshots/menus.png) | ![Quick settings in dark mode: Wi-Fi, Do Not Disturb, brightness, volume, battery and pending updates](docs/screenshots/quick-settings-dark.png) |
| The focused app's menus live in the top bar. | Quick settings, a click from the top bar. |
| ![Settings, on the Appearance page](docs/screenshots/settings.png) | ![Packages, showing featured apps to install](docs/screenshots/packages.png) |
| Settings: one window for the desktop and the system. | Packages installs apps from FreeBSD's repository. |

## Installing

Freesbee needs FreeBSD 15 or later with an Intel or AMD graphics card; ZFS is
recommended, for the boot environments. Follow the
[installation guide](docs/install.md): it sets up the graphics driver, installs
Freesbee from the ports in [`port/`](port/README.md), and shows how to start
it from the console or a login screen.

## Using

Press F1 in any Freesbee app, or open Help from the app grid. The same pages
are in [`docs/user/`](docs/user/en/index.md), in English and Brazilian
Portuguese.

The rest of this README is for people who build Freesbee or write apps for it.

## Layout

```
freesbee/
├── CMakeLists.txt            # main project (Qt 6, Mahina, LayerShellQt)
├── ui/                       # FreesbeeUI: theme and components on top of Mahina
│   ├── include/freesbee/     # C++ API for apps (prepareEngine)
│   ├── application.cpp       # prepareEngine: fonts, QML import path, FREESBEE_SCREENSHOT
│   ├── settings/             # FreesbeeSettings: ~/.config/freesbee/settings.ini, watched
│   ├── desktop/              # .desktop file reading, for the app grid and default apps
│   ├── FreesbeeTheme.qml     # Freesbee colors, applied with Theme.load(); dark mode from settings
│   ├── FreesbeeWindow.qml    # base window for apps
│   ├── HiveMark.qml          # the top bar's mark: a hive cell in the accent colour
│   ├── LogoMark.qml          # the bee's striped body, for the About page
│   ├── Wallpaper.qml         # the desktop background: the bee and the tagline, or an image (desktop, Settings)
│   ├── Tagline.qml           # the wallpaper's art: the bee and the tagline, centered
│   └── Logo.qml              # Freesbee logo: the bee
├── shell/                    # Freesbee.Shell (desktop, bars, app grid) and freesbee-shell
│   ├── main.cpp              # loads the desktop and the bars and puts them on layer-shell layers
│   ├── system.h/.cpp         # bridge to FreeBSD: battery, volume, brightness, Wi-Fi, launching apps
│   ├── desktopentries.h/.cpp # the installed apps, read from their .desktop files
│   ├── desktopfolder.h/.cpp  # what the desktop shows: ~/Desktop, Home, Trash
│   ├── windows.h/.cpp        # open windows from labwc (foreign-toplevel): focus, minimize, Show Desktop
│   ├── workspaces.h/.cpp     # labwc's workspaces (ext-workspace)
│   ├── shellmenus.h/.cpp     # app menus for the top bar, received over D-Bus
│   ├── tray.h/.cpp           # the system tray: apps' icons and menus (StatusNotifierItem, dbusmenu)
│   ├── mediaplayers.h/.cpp   # what is playing, for quick settings (MPRIS)
│   ├── protocols/            # Wayland protocol files (wlr-protocols, wayland-protocols)
│   ├── TopPanel.qml          # top bar: Freesbee's mark, focused app's menus, status icons, clock
│   ├── BottomPanel.qml       # bottom bar: Apps, open apps, Show Desktop
│   ├── WorkspaceSwitcher.qml # workspace buttons at the right of the bottom bar
│   ├── AppGrid.qml           # full-screen grid of installed apps: search, categories
│   ├── AppGridWindow.qml     # layer-shell window for the app grid, opened by the Apps button
│   ├── ShellState.qml        # state shared by the shell's windows: app grid, top bar menus and panels
│   ├── AppIcon.qml           # an app's rounded icon, used in the grid and bars
│   ├── Desktop.qml           # background-layer window: wallpaper and desktop items
│   ├── DesktopIcons.qml      # the grid of desktop items, its menus and questions
│   ├── DesktopIcon.qml       # a desktop item: icon and label
│   ├── QuickSettings.qml     # the panel under the top bar's status icons
│   ├── CalendarPanel.qml     # the month calendar under the clock
│   ├── QuickToggle.qml       # one toggle tile in quick settings
│   ├── NotificationBanners.qml # banners in the top right corner (and the battery warning)
│   ├── NotificationList.qml  # the notification center under the calendar
│   ├── TrayMenu.qml          # a tray icon's menu, as the app sent it
│   ├── Apps.qml              # the app catalog: installed apps, or a fixed sample in the preview
│   ├── TopBar.qml            # layer-shell window for the top panel
│   ├── TopBarPanel.qml       # the top panel bound to ShellState, for TopBar and TopMenus
│   ├── TopMenus.qml          # overlay window for the top bar's open menu or panel
│   └── BottomBar.qml         # layer-shell window for the bottom panel
├── common/displays/          # the screens over wlr-output-management, for Settings and the shell
├── common/helperclient/      # the client side of freesbee-helperd, for Settings and the shell
├── common/power/             # battery, brightness and idle defaults, for Settings and the shell
├── apps/calculator/          # freesbee-calculator
├── apps/filemanager/         # freesbee-filemanager, shown as Files
├── apps/help/                # freesbee-help, shown as Help: the pages in docs/user/<language>
├── apps/packages/            # freesbee-packages, shown as Packages
├── apps/screenshot/          # freesbee-screenshot, shown as Screenshot (protocols/: capture, window list, clipboard)
├── apps/settings/            # freesbee-settings, shown as Settings
├── apps/text-editor/         # freesbee-text-editor, shown as Text Editor
├── tools/desktop-preview/    # freesbee-desktop-preview: the whole desktop in one window, for reviews
├── tools/ci/                 # smoke test run by CI
├── tools/perf/               # performance measurements (perf.py, DTrace scripts)
├── tools/labwc-theme-icons.py  # writes the title bar buttons' SVGs from Mahina's Phosphor font
├── docs/                     # architecture rules and screenshots
│   ├── install.md            # installing Freesbee, for users
│   └── user/<language>/      # the user documentation (Markdown), shown in Help
├── translations/             # the apps' translations (Qt Linguist .ts files)
├── examples/hello-freesbee/  # the smallest Freesbee app: copy it to start one
├── session/                  # freesbee-session, freesbee-labwc-config, freesbee-open-terminal, display manager entry
├── lock/                     # freesbee-lock, the lock screen (ext-session-lock-v1, PAM)
├── helper/                   # freesbee-helperd, the privileged helper for system settings
├── config/labwc/             # compositor configuration (labwc), installed for freesbee-session
├── config/labwc-theme/       # labwc theme: window frames, title bar buttons (Phosphor SVGs), menus, window switcher
├── config/mime/              # the session's default apps (file manager) for xdg-open
└── port/                     # FreeBSD ports for Freesbee and Mahina (an overlay, for now)
```

The rules that keep this layout working are in [docs/architecture.md](docs/architecture.md).

## Dependencies (FreeBSD)

To install rather than develop, follow [docs/install.md](docs/install.md):
it uses the ports in [`port/`](port/README.md), which bring every dependency,
the system helper and the session entry. To build from the sources:

```sh
pkg install cmake ninja git qt6-base qt6-declarative qt6-tools labwc seatd foot dejavu xdg-utils xdg-user-dirs pcmanfm-qt bibata-cursor-theme
pkg install qt6-wayland plasma6-layer-shell-qt unix-selfauth-helper pkgconf wayland
pkg install adwaita-icon-theme dconf xdg-desktop-portal xdg-desktop-portal-gtk xdg-desktop-portal-wlr
pkg install libvorbis freedesktop-sound-theme
```

To run the session on real hardware, set up the graphics driver and seatd
once (as root):

```sh
pkg install drm-kmod dbus
sysrc kld_list+=i915kms        # Intel; amdgpu for AMD, radeonkms for older AMD
sysrc seatd_enable=YES dbus_enable=YES
service seatd start
pw groupmod video -m <your user>
pw groupmod operator -m <your user>
```

seatd gives labwc the screen and input devices without running as root; the
`video` group lets your user use the GPU. `sysrc` only takes effect from the
next boot, which is why seatd is also started by hand: without it labwc fails
with "no backend was able to open a seat". The `operator` group lets your user
shut down, restart and sleep from the system menu (shutdown(8) and
`/dev/acpi` allow it). Log out and back in (or reboot, for
the driver) before the first `freesbee-session`.

A fresh FreeBSD install has no fonts. freesbee installs Inter for labwc's
window titles and menus; `dejavu` (in the package list above) covers foot and
other programs.

`bibata-cursor-theme` gives the mouse pointer its look (Bibata Modern Classic,
24 px); without it `freesbee-session` uses Adwaita's cursors if installed, and
otherwise labwc's small built-in ones. Set `XCURSOR_THEME` and `XCURSOR_SIZE`
before `freesbee-session` to pick another.

Other apps follow Freesbee's light or dark mode, its font and its title bar
buttons, and get Freesbee's folders, files and trash from its icon theme
(`share/icons/freesbee`, with the rest from `adwaita-icon-theme`). GTK apps
read all of it from GSettings, which `dconf` keeps: `freesbee-gtk-settings`
sets it at login and when dark mode changes, and leaves alone anything you
chose yourself. Qt apps built without Mahina follow GTK
(`QT_QPA_PLATFORMTHEME=gtk3`, unless you set your own).

Freesbee's sounds are the Nectar sound theme (`share/sounds/nectar`, made by
`tools/sound-theme.py`): a notification, the bell, the volume, the low battery,
a device or the charger plugged in, and a few optional ones, by their
freedesktop names, over `freedesktop-sound-theme`. The shell plays them on
sound(4) (`common/sound`, with `libvorbisfile`): a notification as it shows (a
critical one with the warning, an app's own `sound-name` from the theme, none
for `suppress-sound`), the volume once it stops moving, the charger plugged in,
a USB device plugged in or taken out (from devd's socket; not hubs, nor as the
computer wakes), and the low battery warning, the one sound Do Not Disturb lets
through. Apps ask for theme sounds by name over D-Bus
(`org.freesbee.Shell.Sounds.Play`, `Freesbee::playSound()` in FreesbeeUI),
except the shell's own: Files plays `trash-empty`, and Screenshot's
notification carries `screen-capture` as its `sound-name`. Each sound opens
`/dev/dsp`, plays and closes it, so sounds that overlap are mixed by the kernel
and a missing or busy device plays nothing. `freesbee-gtk-settings` points GTK
apps at the theme too. **Settings › Sound** has the main volume and mute, the
output device with a test sound, and the sound effects: on or off, their own
volume (a share of the main one) and the volume change sound, saved in
`settings.ini` (`[sound]`).

Apps reach the desktop through XDG desktop portals: `xdg-desktop-portal-gtk`
for file choosers and the colour scheme, `xdg-desktop-portal-wlr` for
screenshots and screen sharing. `share/xdg-desktop-portal/freesbee-portals.conf`
says which serves what.

CMake fetches Mahina automatically (FetchContent). To use an installed Mahina,
pass `-DFREESBEE_USE_SYSTEM_MAHINA=ON`. To build against a Mahina checkout you
are changing, pass `-DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina`. Mahina and
FreesbeeUI are built as shared libraries; `-DFREESBEE_SHARED=OFF` links them
statically into every executable instead.

## Building

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

This builds `freesbee-shell`, `freesbee-calculator`, `freesbee-filemanager`,
`freesbee-settings`, `freesbee-text-editor`, `freesbee-desktop-preview` and the
`hello-freesbee` example.

## Running

**As your desktop (the real thing):** build in Release and install:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

System settings (Wi-Fi, DHCP on cable ports, time zone, automatic time,
computer name, updates, packages) go through `freesbee-helperd`, a small root service with a fixed
list of operations; it lets in members of `wheel` and asks for your password
(through PAM) before changing the system. Members of the helper's group can
do what root can, with their own password, as with sudo: keep it for the
computer's administrators. Wi-Fi itself needs no password, as on macOS. See
[SECURITY.md](SECURITY.md) for what the helper and the lock screen protect. Wi-Fi networks are saved in `/etc/wpa_supplicant.conf`
(the key derived from the password, not the password; the first original is
kept as `wpa_supplicant.conf.freesbee-backup`), so the Wi-Fi interface must be
set up as the FreeBSD installer does (`wlans_<card>="wlan0"`,
`ifconfig_wlan0="WPA DHCP"`). Pulling the network cable moves the default
route to Wi-Fi, and plugging it back returns it once the cable has its DHCP
lease: a devd rule (`etc/devd/freesbee-route.conf`) runs
`libexec/freesbee-route`, which uses only routes that came from DHCP and never
one set by hand; `service devd restart` once after installing. Turn the helper
on once, as root:

```sh
sysrc freesbee_helperd_enable=YES   # freesbee_helperd_group=<group> for another group
service freesbee_helperd start
```

Updates run `pkg upgrade`, which with pkgbase updates FreeBSD itself along
with the packages. Before installing, the helper keeps the system as it was
in a ZFS boot environment (`bectl create freesbee-<date>`; the last three of
these are kept, your own are never touched), and Settings → Updates can
make an older one start at the next boot. If Settings closes halfway, pkg
finishes anyway. The shell looks for updates once a day (a few minutes after
login, then a day after the last look), installs nothing, and shows the
number in quick settings; the top bar marks a session running from a boot
environment other than the default one (picked in the loader menu).

After installing a new build, restart it (`service freesbee_helperd restart`)
so Settings and the helper speak the same operations.

Then start `freesbee-session` from a console login, or pick **Freesbee** in a
display manager (the entry goes to `share/wayland-sessions/`).
`freesbee-session` sets up the session's environment (a private
`XDG_RUNTIME_DIR` when PAM did not set one, `XDG_CURRENT_DESKTOP`, Qt on
Wayland, a D-Bus session bus when `dbus-run-session` is installed) and runs
labwc with freesbee's configuration; labwc then starts `freesbee-shell`. That
configuration is generated: `freesbee-labwc-config` takes freesbee's labwc
files from `share/freesbee/labwc/`, applies the keyboard and pointer choices
from `~/.config/freesbee/settings.ini` and writes the result to
`~/.local/state/freesbee/labwc/`, which labwc reads. The shell writes it again
when those settings change and has labwc reload it. To change more, copy
`share/freesbee/labwc/` to `~/.config/freesbee/labwc/` and edit the copy;
settings still apply on top of it. Your own `~/.config/labwc/` is left alone,
so labwc on its own keeps working as before. Arguments go to
labwc: `freesbee-session -d` logs debug output. The session's output (labwc,
the shell and the apps it starts) goes to `~/.local/state/freesbee/session.log`,
and the previous session's to `session.log.old`.

**Inside another desktop (development):** if LayerShellQt is not found at build
time, the bars open as plain windows at the top and bottom of the screen.

**Windows and workspaces:** the bottom bar shows the apps open on the current
workspace (click one to focus it, or to minimize it when it has focus), Show
Desktop minimizes the workspace's windows and a second click brings them back,
and the workspace tiles follow labwc's workspaces. Super+1..4 switches
workspace and Super+Ctrl+1..4 moves the focused window, as does "Move to
workspace" in the title bar's menu. The top bar shows the focused app's name
and menus: the ones a FreesbeeUI app sends, then a Window menu (Minimize,
Zoom, Close) that every app gets. These come from labwc over Wayland
protocols (foreign-toplevel, ext-workspace), so they need a build with Qt's
Wayland client (`qt6-wayland`). The status icons open quick settings (volume
through the sound(4) mixer, brightness through backlight(9), Wi-Fi on and off
through the system helper, with its arrow opening the networks in Settings,
battery, dark mode, Do Not Disturb, what is playing, available updates) and
the clock opens a month calendar with the notification center under it.

**Now playing:** quick settings shows what a media player plays (any MPRIS
player: Firefox and Chromium for web players, VLC, mpv with its MPRIS script,
Media), with previous, play/pause and next; a click on the art brings the
player forward. The current player is the one that started playing last;
with several, a button steps through them. Cover art is shown only from a
local file: nothing is fetched from the network.

**Notifications:** the shell is the session's notification server
(`org.freedesktop.Notifications`, Desktop Notifications spec 1.2), so
notifications from any app (and `notify-send`) show as banners in the top
right corner, under the battery warning when there is one. They go away
after five seconds (critical ones stay), wait in the notification center
until dismissed, and can carry action buttons; Do Not Disturb holds back all
but critical ones. Text is shown as plain text: no markup, no images loaded
from a notification. If another notification daemon (mako, dunst) already
runs, it keeps the job.

**System tray:** apps that put an icon in the tray (Telegram, KeePassXC,
Nextcloud, Steam) show it in the top bar, left of the status icons. The
shell is the StatusNotifierItem watcher and host; if another watcher already
runs, it shows that one's icons. A click asks the app to show its window, a
right click opens the app's menu (dbusmenu), drawn like the system menu,
with submenus opening in place; a middle click is the app's secondary
action. An app that only marks its icon as passive is not shown.

**Session:** freesbee's mark in the top bar opens the system menu: About This
Computer, Settings, Sleep, Restart…, Shut Down…, Lock Screen and Log Out….
Restart, Shut Down and Log Out ask first, and go ahead by themselves after a
minute. Super+L (or the lock in quick settings) locks the screen:
`freesbee-lock` covers every screen over labwc's ext-session-lock-v1 and asks
for your password through PAM (the `freesbee-lock` service, installed in
`etc/pam.d`, which uses `unix-selfauth-helper` so the locker needs no setuid).
Sleep locks first, then suspends. If the lock screen crashes, it starts again
by itself; the session stays locked meanwhile. On a laptop the lock screen
shows the battery in its top right corner, and below 10% on battery says so
under the password field; when Caps Lock is on, the field shows ⇪ and says so
under it. Running on battery, a warning
shows at 10% and another at 5%. Left alone, the computer locks and turns the
screens off (after 5 minutes on battery, 10 plugged in) and, if chosen in
Settings → Energy, suspends later; a playing video keeps it awake. labwc tells
the shell when the user is away (ext-idle-notify-v1) and turns the screens off
(wlr-output-power-management).

**Settings:** freesbee keeps its own settings in `~/.config/freesbee/settings.ini`
(FreesbeeUI's `FreesbeeSettings`, `ui/settings/`), which the shell and every
freesbee app read and follow as it changes. **Settings** (`freesbee-settings
[wifi|appearance|wallpaper|desktop|displays|sound|energy|keyboard|mouse|apps|datetime|updates|about]`) edits it: light
or dark mode, the wallpaper (freesbee's own or any picture; right-click the
desktop → Change Wallpaper…), Home and Trash on the desktop, displays, energy (battery charge and
capacity, brightness, when the screen turns off and the computer suspends,
locking), keyboard layouts
(and the shortcut that switches them), Caps Lock and key repeat, mouse and
touchpad (speed, natural scrolling, tap to click, secondary click), default
apps, Wi-Fi (join, forget, turn off), the network's cable ports (whether the
cable is in, address, router, DNS, and getting an address from the router
with DHCP), the time zone and automatic time (Date &
Time), updates and boot environments, and an About page (where the computer can be renamed) with the computer's processor, memory, graphics, storage and
FreeBSD version. Changes apply at once; there is no Apply button.

Displays (resolution, refresh rate, scale, rotation, turning a screen off,
and dragging screens into place) talk to labwc over wlr-output-management.
A change that could leave a screen unusable asks to be kept and goes back by
itself after 15 seconds. Kept setups are saved in
`~/.config/freesbee/displays.json`, one per set of connected screens, and
the shell applies the right one at login and when a screen is plugged in or
out, so a laptop gets one setup on its own and another at a desk.

Default apps (web browser, mail, terminal, files, text editor, pictures,
video, music, PDF) offer the installed apps that open each kind of file and
are saved where every desktop and `xdg-open` look:
`[Default Applications]` in `~/.config/mimeapps.list`, the rest of the file
kept as it was. The terminal is freesbee's own setting. freesbee's settings
file itself:

```ini
[appearance]
dark=true

[wallpaper]
source=/home/me/Pictures/beach.jpg

[desktop]
showHome=false

[apps]
terminal=alacritty
```

foot is the default terminal. Super+Return (`freesbee-open-terminal`) and apps
marked `Terminal=true` open in it, running a program with `-e program args…`
(`--` for gnome-terminal, kgx and ptyxis, `-x` for xfce4-terminal,
`start --` for wezterm). Only the
keys you change are written; the rest follow freesbee's defaults.

**App grid:** the Apps button opens every installed app, read from the
`.desktop` files in `$XDG_DATA_HOME/applications` and each
`$XDG_DATA_DIRS/applications`; apps installed with `pkg` show up without a
restart. Type to search (name and keywords), Enter starts the first result,
Escape closes. `freesbee-shell --app-grid` opens it at start. The desktop
preview shows a fixed sample of apps instead, so its screenshots do not depend
on the machine.

**Desktop:** shows the files in your desktop folder (`XDG_DESKTOP_DIR`,
usually `~/Desktop`) plus Home and Trash. Double-click opens an item: apps
start, folders and files open in their default app through `xdg-open`
(`xdg-utils`). The session makes Files the default for folders and the
Trash, with `pcmanfm-qt` as the fallback
(`share/applications/freesbee-mimeapps.list`); your own
`~/.config/mimeapps.list` still wins. Right-click an app in the app grid and pick **Add to Desktop**
to put a shortcut there (a link to its `.desktop` file); right-click an item on
the desktop to remove a shortcut, move a file to the Trash (with Undo), or hide
Home or Trash. Icon positions are kept in `~/.local/state/freesbee/desktop.json`,
never in the folder. A `.desktop` file that freesbee did not create (a
download, say) does not run until you confirm, which marks it executable.

**Files:** `freesbee-filemanager [folder]` browses folders: favorites (Home,
Desktop, Documents, Downloads…) and places in the sidebar, back and forward,
icon and list views, a path bar with the folder's free space. Double-click or
Enter opens a folder in place and a file in its default app; F2 renames,
Delete moves to the Trash, Ctrl+H shows hidden files, Ctrl+N opens another
window. **New Folder** (Ctrl+Shift+N) and **New Text File**, in the File menu
and on a right-click on blank space, make the item and start renaming it. The folder updates as files come and go. **Trash** in the sidebar (or
`freesbee-filemanager trash:///`, which is what the desktop's Trash opens)
lists the freedesktop Trash, shared with the desktop and other file managers,
including other file systems' trash folders: right-click to put items back
where they came from (the folder is made again if it is gone) or delete them
for good, and **Empty Trash** in the toolbar; both ask first. Built on Mahina's
`FileManager` with a C++ folder model (`ui/files/foldermodel.cpp`, in
Freesbee.UI, which also has the `FileChooser` the apps open and save with).
The desktop preview shows sample items; `--desktop-folder` shows the real
folder. On the desktop, a right-click on blank space offers **New Folder…** and
**New Text File…**, which ask for a name and put the item where you clicked.

**Text Editor:** `freesbee-text-editor [file…]` edits plain text, each file in
a tab: New, Open… and Save As… (with Freesbee's own file chooser), Save, Undo
and Redo, Find and Replace, line numbers, word wrap (Alt+Z) and zoom, and code
coloring picked from the file (or from **Syntax** in the toolbar). It keeps a
file's encoding (UTF-8, or Latin-1 when that is what it was), line endings and
byte-order mark, reloads a file changed by another program unless you have
unsaved changes (then it asks), and asks before closing a tab or the window
with unsaved changes. Plain text files open in it by default.

**Packages:** `freesbee-packages [discover|installed|<package>]` finds,
installs and removes software from the FreeBSD repository. Discover shows a
list of popular desktop apps Freesbee keeps (`apps/packages/featured.cpp`;
apps the repository lacks are left out), search covers the whole catalog by
name and description, and Installed lists the apps on the computer (packages
that installed a `.desktop` file) or every package installed on purpose. It
reads the catalog as the user (`pkg rquery`, `pkg query`, `pkg which`);
installing and removing go through the system helper with the user's
password, after showing what pkg would change. Removing keeps a boot
environment first, as updates do, and is refused when it would take FreeBSD
itself, pkg or Freesbee along. Updates stay in Settings → Updates.
`FREESBEE_PKG` points it at a stand-in for pkg (`apps/packages/tests/fake-pkg`,
used by the smoke test).

**Help:** `freesbee-help [page or app id]` shows the user documentation,
written in Markdown in `docs/user/<language>` and installed to
`share/freesbee/help/<language>` (English and Brazilian Portuguese; a
translation falls back to the English page where it has none). Topics in a sidebar built from
`index.md`, search across the pages, back and forward, links between pages
opening inside Help and web links in the browser. Pages render with Qt's own
Markdown support, without HTML and without remote images, and work offline.
F1 in a Freesbee app opens its page (`freesbee-help calculator`), as does the
first item of its Help menu; a FreesbeeUI app gets both by setting
`helpPage` on its `FreesbeeWindow`. Other apps can install
`share/freesbee/help/en/<app-id>.md`, which shows under More Apps. Run from
the build tree, it reads the pages from the sources; `FREESBEE_HELP_DIR=docs/user/en`
shows them while writing.

**Screenshot:** `freesbee-screenshot [toolbar|screen|region|window]` takes
screenshots: every screen (Super+Shift+3), a region dragged over a still
picture of the screen (Super+Shift+4), or a window picked from the open ones,
by itself even when covered; the toolbar (Super+Shift+5, Print) has the three
and the options (save to Pictures/Screenshots, the desktop or only the
clipboard; a 5 or 10 second timer; the pointer). Each one is saved as a PNG,
put on the clipboard and announced in a notification. It talks to labwc over
its own Wayland connection in plain libwayland (`apps/screenshot/capture.cpp`):
ext-image-copy-capture-v1 with ext-image-capture-source-v1 for screens and
windows, ext-foreign-toplevel-list-v1 for the window list and
ext-data-control-v1 for the clipboard, served until another copy replaces it.
It needs `wayland-client` and `wayland-scanner` (pkgconf, `wayland`) to
build. `--file PATH` saves without any interface (`screen`, and `window
--app-id <id>`), which `tools/ci/capture.sh` uses to take real screenshots
under a headless labwc in CI; `--demo` shows the interface with made-up
pictures.

**Desktop preview:** `build/tools/desktop-preview/freesbee-desktop-preview` shows the
whole desktop (wallpaper, bars, an app window) in one 1440×900 window, built
from the real QML. Add `--app-grid` to open the app grid, `--quick-settings`
to open quick settings, `--dark` for dark mode, `--text-editor` to show the
text editor maximized, `--show-desktop` to press Show Desktop, `--menu <name>`
(for example `--menu File`) to open one of the focused app's menus in the top
bar, `--system-menu`, `--power-dialog`, `--lock-screen` or `--battery-warning`
to show those, or `--wallpaper <image>` to try an image as wallpaper. Window frames are
mocked, since labwc draws them.

**Performance:** `freesbee-desktop-preview --measure <file>` writes startup time by
phase, memory use and object counts as JSON. `tools/perf/perf.py measure
--build build --out result.json` runs it five times and keeps the median;
`perf.py compare old.json new.json` prints the difference. CI measures every
commit on FreeBSD and keeps the results on the `perf` branch.

**DTrace:** on FreeBSD, Freesbee has static probes (provider `freesbee`):
`startup` (phases up to the first frame), `frame` (time between frames, per
window) and `event` (actions such as opening the app grid, fired from QML
with `Probes.event()`). They cost nothing until a script enables them, so they
stay in release builds. Ready-made scripts are in `tools/perf/dtrace/`, for
example `dtrace -qZs tools/perf/dtrace/frames.d` while using the desktop.

**Screenshots without a display:** any app that calls `Freesbee::prepareEngine`
saves its windows as PNG and quits when `FREESBEE_SCREENSHOT` is set:

```sh
QT_QPA_PLATFORM=offscreen FREESBEE_SCREENSHOT=shots ./build/examples/hello-freesbee/hello-freesbee
```

## Translations

Freesbee follows the language of the session's locale. Brazilian Portuguese is
the first translation: the apps, the shell, the lock screen, the help pages
and the `.desktop` files. Pick it in Settings → Language; it applies from the
next login. Settings saves the choice as `language=` in the `[session]` group
of `~/.config/freesbee/settings.ini`, and `freesbee-session` sets `LANG` from
it (`pt_BR` becomes `LANG=pt_BR.UTF-8`) over the login's own, from
`~/.login_conf` or the login class. Without a translation for the language,
everything stays in English.

Settings lists English and every `freesbee_<language>.qm` it finds, so a new
translation shows up there once it is built and installed.

The texts are in `translations/freesbee_<language>.ts`, one file per language
for all of Freesbee, edited with Qt Linguist (`qt6-tools`) or any text
editor. After changing texts in the code, `cmake --build build --target
update_translations` brings the `.ts` files up to date; the build turns them
into `.qm` files, installed to `share/freesbee/translations`.
`FREESBEE_TRANSLATIONS=<folder>` loads them from elsewhere. Help pages are
translated by copying `docs/user/en` to `docs/user/<language>`; a page left
out shows in English. Messages from the system helper and from `pkg` stay in
English, and so do a few texts drawn by Mahina.

To start a new language, add `freesbee_<language>.ts` to `freesbee_ts_files` in
`translations/CMakeLists.txt` and run `update_translations`.

## Writing an app

Start from [`examples/hello-freesbee`](examples/hello-freesbee). In short:

1. **QML:** `import Freesbee.UI` and use `FreesbeeWindow` as the root.
2. **C++:** call `Freesbee::prepareEngine(engine)` before loading QML, and set `setDesktopFileName()` to your `.desktop` name: it is the window's app id, which the shell uses to match the window to the app.
3. **Menus:** set `menus` on `FreesbeeWindow` (Mahina `MenuBar` format, with an `action` function per item). While the window has focus, freesbee-shell shows them in the top bar, over D-Bus.
4. **CMake:** link `FreesbeeUI::FreesbeeUI`. Outside the freesbee tree, `find_package(FreesbeeUI 0.45)` finds an installed Freesbee 0.45 or any later 0.x (the port installs FreesbeeUI's package); without one, the example's CMakeLists fetches freesbee with FetchContent. With the installed package, name the QML dependencies by URI in `qt_add_qml_module` (`DEPENDENCIES Freesbee.UI Mahina`), as there are no `FreesbeeUI` and `Mahina` targets to name.
5. **Desktop integration:** install a `.desktop` file and an SVG icon (hicolor theme) so the app shows up in the app grid.
6. **One window, if it fits the app:** call `Freesbee::openedElsewhere(arguments)` after `setDesktopFileName()` and exit when it returns true. Opening the app again then brings its window forward (the shell switches workspace and unminimizes it) and hands the arguments to `AppInstance.opened(request)` in QML, as Help, Packages and Settings do. `FREESBEE_NEW_INSTANCE=1` starts a copy of its own anyway, for testing beside an installed one.

Freesbee's own apps share Mahina and FreesbeeUI as shared libraries, installed privately in `lib/freesbee/` (`FREESBEE_SHARED`, on by default). An app that fetches freesbee into its own build gets both as static libraries instead, so it is self-contained and needs nothing installed beside it. A shared build over an installed Mahina (`FREESBEE_USE_SYSTEM_MAHINA`, as the port builds) also installs FreesbeeUI's package (`FREESBEE_INSTALL_UI_PACKAGE`): the headers in `include/freesbee/`, `lib/cmake/FreesbeeUI/`, and the `Freesbee.UI` qmldir and types in Qt's QML directory, for qmlcachegen and qmllint. It is what app ports build on, with nothing downloaded during the build. The library stays in `lib/freesbee/`, and apps get an rpath to it. Before 1.0 its soname follows the minor version (`libFreesbeeUI.so.0.46`), so apps rebuild with each Freesbee release.

## Roadmap

After 0.45:
- Freesbee in the FreeBSD ports tree, so it installs with `pkg install freesbee`.
- Its own login screen, with the lock screen's look.
- More of the planned apps, starting with the ones a daily desktop misses most.
- Release upgrades of FreeBSD from Settings, booting the new release once on
  trial before keeping it.
- Bluetooth, and NVIDIA graphics tested.
- Shake the mouse to find the pointer, as on macOS: it grows for a moment
  when moved back and forth quickly. labwc draws the pointer, so this is a
  contribution to labwc (an option in rc.xml), turned on by Freesbee with a
  switch in Settings → Mouse; along with it, a pointer size setting.
- A control API for Settings and scripts, designed for security first.
- More languages: translations are welcome (see [Translations](#translations)).
- Apps in repositories of their own, in the
  [freesbee-desktop](https://github.com/freesbee-desktop) organization:
  1. FreesbeeUI installable on its own (`find_package(FreesbeeUI)`, a version
     and a port), as Mahina is, so apps can build against it.
  2. Each app in `apps/` buildable alone against the installed FreesbeeUI,
     with its own translations and help page.
  3. Calculator, Text Editor and Screenshot move out, keeping their history;
     new apps start in their own repositories.
  4. The desktop itself stays here: the shell, the session, the lock screen,
     the system helper, Settings, Packages, Help and Files.

## Contributing

Contributions are welcome. Before you start, open an issue describing what you
want to work on and how, so we can agree on the approach before any code is
written.

If you use AI tools, read the [AI disclaimer](#ai-disclaimer) first.

Every contribution must:
- follow the [architecture rules](docs/architecture.md);
- be understood by you: you must be able to explain every line you submit;
- be tested, on FreeBSD when it touches the system.

> [!IMPORTANT]
> Do not report security problems in public issues: please report them directly
> to security@freesbee.dev, so we can work together to solve them without
> putting anyone at risk. See [SECURITY.md](SECURITY.md).

By contributing, you agree that your work is licensed under the BSD-2-Clause
license, like the rest of Freesbee.

## AI disclaimer

Building a desktop environment usually takes years of work from an experienced
team. As a one-person team aiming to build something different and
FreeBSD-specific, I used generative language models to help shorten this
timeline.

It is important to emphasize that this is not an AI project. Every decision was
mine, and the reasoning behind them was carefully thought through and
researched. AI tools helped me write code faster, but they did not decide what
Freesbee is.

Because I used them myself, I am not against generative models here. If you
use them while contributing, the rules in [Contributing](#contributing) apply
to you as to everyone else, and you must also say in the pull request that AI
tools were used, and for which parts.

I will not accept AI slop. This is not a toy project: it is a desktop
environment that I want to be safe and reliable, for me and for anyone who
decides to use it.

## License

BSD-2-Clause. See [LICENSE](LICENSE).
