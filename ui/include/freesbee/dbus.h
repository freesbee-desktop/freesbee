#pragma once

// The shell's D-Bus interfaces, on the session bus. freesbee-shell serves
// them; FreesbeeUI apps use them.
//
// Menus, shown in the top bar:
//   Publish(s appId, s menus)    menus as JSON: [{label, items: [{label,
//                                shortcut} or {separator: true}]}]
//   Withdraw(s appId)
//   signal Activated(s appId, i menu, i item)   an item was clicked
//
// The shell drops an app's menus when the app leaves the bus.
namespace Freesbee::DBus {
inline constexpr char service[] = "org.freesbee.Shell";
inline constexpr char menusPath[] = "/org/freesbee/Shell/Menus";
inline constexpr char menusInterface[] = "org.freesbee.Shell.Menus";
// Raise(s appId): bring the app's most recent window forward, switching
// workspace and unminimizing as needed (a single-window app opened again).
inline constexpr char appsPath[] = "/org/freesbee/Shell/Apps";
inline constexpr char appsInterface[] = "org.freesbee.Shell.Apps";
// Play(s name) -> b: a sound of the theme by its freedesktop name
// ("screen-capture"), following Settings and Do Not Disturb; false when
// nothing plays. The shell's own sounds (the volume, the battery, the charger,
// devices, locking, login and logout) are refused. Apps call
// Freesbee::playSound() (freesbee/sound.h).
inline constexpr char soundsPath[] = "/org/freesbee/Shell/Sounds";
inline constexpr char soundsInterface[] = "org.freesbee.Shell.Sounds";
} // namespace Freesbee::DBus
