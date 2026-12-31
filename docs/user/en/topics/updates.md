# Updates and boot environments

Updates fix problems and keep FreeBSD and your apps safe. (To install new
apps, see [Packages](../packages.md).) Freesbee looks for
them once a day, and the top bar's quick settings show how many there are.
When it finds new ones, a notification tells you.

## Installing updates

Open [Settings](../settings.md) → Updates. It lists what will change; click
**Install** and type your password. The packages being installed show as they
go. When FreeBSD itself was updated, restart the computer to use it.

You can close Settings while it installs: the install goes on, and when it
ends a notification says so, with the name of the boot environment kept
before it (below).

To stop looking every day, turn off **Check automatically**. You can still
look by hand.

## Boot environments: going back

Before installing, Freesbee saves a copy of the system as it was, called a
**boot environment**, named after the date (`freesbee-2026-12-25-1030`). If
the computer does not work well after an update, go back:

1. Open Settings → Updates and find the boot environment from before the
   update under **Boot Environments**.
2. Click **Use at Next Boot**, and restart.

While the computer runs an older boot environment, the top bar shows its
name, as a reminder.

Freesbee keeps the last three of its boot environments and removes older
ones. Boot environments need FreeBSD installed on ZFS (the installer's
default). Without ZFS, updates still install, but there is no copy to go back
to.

At boot, the FreeBSD loader menu also lists boot environments, for when the
desktop does not start.
