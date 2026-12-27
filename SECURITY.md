# Security

## Reporting a problem

Please do not report security problems in public issues or pull requests.
Write to **security@freesbee.dev** instead, with what you found, how to
reproduce it, and the Freesbee version or commit. You will get an answer within
a week. Once a fix is out, the problem is described in the release notes, with
credit to you if you want it.

Freesbee is a one-person project for now: there is no bug bounty.

## Supported versions

Only the latest release, and the `main` branch, get security fixes.

## What Freesbee protects, and what it does not

Two parts of Freesbee stand between a user and something they should not
reach. They get the most care, and reports about them are the most welcome.

### freesbee-helperd, the system helper

A root service that makes a fixed list of system changes for the Settings and
Packages apps: time zone, automatic time, computer name, Wi-Fi, DHCP on cable
ports, updates, boot environments, and installing and removing packages.

- It listens on `/var/run/freesbee-helperd.sock` (mode 0660, root and the
  helper's group, `wheel` by default) and checks the group again from the
  peer's credentials. Users outside the group cannot ask for anything.
- Changes to the system need the user's own password, checked through PAM
  (`/usr/local/etc/pam.d/freesbee-helper`). It is good for 15 minutes, for
  that connection only. After wrong passwords the user waits 1, 2, 4… up to
  30 seconds, across all their connections. Only one password check per user
  runs at a time, and each user has at most 8 connections.
- Commands run by absolute path, with no shell, a fixed environment and
  checked arguments. Changes to installed software and boot environments run
  one at a time. Passwords are never logged; Wi-Fi passwords are stored only as
  the derived key.

The helper's group is meant for the computer's administrators. **A member of
it, with their own password, can do what root can**, as with sudo:
installing a package runs that package's scripts as root. Do not put users
in the group whom you would not give sudo.

Some operations need no password, as on macOS: reading the Wi-Fi state,
scanning, turning Wi-Fi on and off, joining and forgetting networks, looking
for updates and refreshing the package list. Any program run by a group member
can do these, so such a program could, for example, join the computer to an
open network of its choosing.

### freesbee-lock, the lock screen

It locks the session with the Wayland `ext-session-lock-v1` protocol: while
locked, the compositor (labwc) shows and sends input to nothing but the lock
screen. If freesbee-lock crashes, the session stays locked and a new locker
takes over. The password is checked through PAM (`freesbee-lock`, using
`unix-selfauth-helper`, so freesbee-lock needs no setuid). Each wrong password
costs a second, and an empty password never unlocks.

### Files, archives

An archive from the internet may be hostile. Files extracts it with libarchive
into a hidden folder next to it and only moves the result into place once
every check passed; on any failure, nothing is left behind.

- Absolute paths, `..`, hard links, devices and FIFOs are refused or skipped;
  no setuid, setgid or sticky bit is ever set.
- Nothing is created or written through a symbolic link: folders are made one
  level at a time and refuse an existing link, and files are created new with
  `O_NOFOLLOW`.
- Every symbolic link in the result must point inside it, following the links
  on the way, so a chain such as `s -> .`, `t -> s/..` cannot reach outside.
- At most 50,000 entries and 4 GiB.

### Out of scope

- **Programs running as the same user.** Freesbee cannot protect a user from
  programs they run themselves: such a program can draw a fake password
  dialog, read the memory of the user's apps, or change their settings. This
  holds for any desktop, and for sudo.
- **Physical access** to an unlocked or unencrypted computer. Use FreeBSD's
  disk encryption (GELI or ZFS native encryption) for that.
- **The software installed through Packages**, which comes from the FreeBSD
  package repository and is as trustworthy as that repository.
- Bugs in FreeBSD, labwc, Qt or other programs Freesbee uses: report them to
  those projects. If Freesbee uses one of them unsafely, that is ours.
