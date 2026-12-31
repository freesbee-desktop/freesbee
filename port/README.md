# FreeBSD ports

Ports for Freesbee and Mahina, kept here until Freesbee is stable enough for
the FreeBSD ports tree:

- `x11-toolkits/mahina`: the Mahina QML library, shared, with MahinaExtras and
  its CMake package. Other programs built on Mahina can use it too.
- `x11/freesbee`: Freesbee, built against that Mahina
  (`FREESBEE_USE_SYSTEM_MAHINA`).
- Freesbee's apps in their own repositories, built against Freesbee's
  FreesbeeUI package (nothing is downloaded while they build):
  `x11/freesbee-terminal`, `graphics/freesbee-preview`,
  `sysutils/freesbee-monitor`, `deskutils/freesbee-notes` and
  `deskutils/freesbee-weather`. Packages lists them under Freesbee Apps.

## Building them

They build like any port, with this folder as an overlay on the ports tree.
In `/etc/make.conf`:

```make
OVERLAYS=	/path/to/freesbee/port
```

Then, as root:

```sh
cd /usr/ports/x11/freesbee
make makesum          # the first time, and after a version change
make install clean
```

`make makesum` downloads the release tarballs and writes `distinfo`, which is
not kept here until there are releases to pin. With poudriere, pass the
folder with `-O`.

To build a commit that has no release yet:

```sh
make GH_TAGNAME=<commit> makesum install clean
```

## Updating

When Freesbee pins a new Mahina release, bump `DISTVERSION` in
`x11-toolkits/mahina` first: Freesbee needs at least the pinned version. With
each Freesbee release, bump `PORTREVISION` in the app ports (or their
`DISTVERSION`, for a new app release): before 1.0 FreesbeeUI's soname follows
Freesbee's minor version, so the apps have to be rebuilt. Check
the plists with `make check-plist` after a change to what either installs.
