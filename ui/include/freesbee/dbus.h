#pragma once

// The shell's D-Bus interface for app menus, on the session bus. freesbee-shell
// serves it; FreesbeeUI apps use it to show their menus in the top bar.
//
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
} // namespace Freesbee::DBus
