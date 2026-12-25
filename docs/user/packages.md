# Packages

Packages finds, installs and removes software from the FreeBSD repository,
the same packages the `pkg` command installs.

## Finding apps

- **Discover** shows popular apps, by kind: web browsers, office, graphics,
  audio and video, and more.
- The **search** field looks through every package in the repository, about
  35,000 of them, by name and description.
- **Installed** lists the apps on the computer. Choose **All Packages** to
  see everything you installed, not only apps (packages installed only
  because another one needs them are left out).

Click an app or package to see its page: what it is, its version, size,
license and website.

## Installing and removing

Click **Get** on Discover, or **Install** on a package's page. Packages shows
what will be installed (often a few more packages the app needs) and how much
to download, then asks for your password. The progress shows on the
package's page. When it is done, **Open** starts the app; it is also in Apps,
in the bottom bar.

**Remove…** on an installed package's page shows what goes: packages that
need it are removed too. Before removing, Freesbee saves a copy of the
system as a boot environment, as it does for updates, so you can go back
from [Settings](settings.md) → Updates (see
[Updates and boot environments](topics/updates.md)).

Packages never removes FreeBSD itself, `pkg`, or Freesbee: it says so and
stops, even when another package you remove would take them along.

## Updates

Updates for installed packages are in Settings → Updates. **Updates** in the
sidebar opens it, with the number of updates waiting.

## When the list is missing

Packages searches the list of packages the computer keeps. If it has never
been downloaded, Packages offers to **Download the List**. Settings →
Updates refreshes it every day after that.
