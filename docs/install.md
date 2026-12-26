# Installing Freesbee

> [!NOTE]
> This is a draft. Freesbee is not in the FreeBSD ports tree yet, so for now
> it is installed from the ports kept in its own repository. When it reaches
> the ports tree, step 4 becomes `pkg install freesbee`.

Freesbee is a desktop for FreeBSD and runs only there. This guide goes from a
computer with FreeBSD installed to a Freesbee session, and takes about half an
hour, most of it downloading.

## 1. What you need

- **FreeBSD 15.0 or later**, on amd64.
- **An Intel or AMD graphics card** with a driver in `drm-kmod`. NVIDIA cards
  are not tested yet.
- **ZFS** (the FreeBSD installer's default) is strongly recommended: Freesbee
  keeps a boot environment before every update and every removal, so a change
  can be undone. Without ZFS everything works, but there is no going back.
- An internet connection, wired or Wi-Fi.

## 2. Install FreeBSD

Follow the FreeBSD Handbook's chapter on
[installing FreeBSD](https://docs.freebsd.org/en/books/handbook/bsdinstall/).
Along the way:

- choose **Auto (ZFS)** for the disk;
- set up **Wi-Fi** if the computer has it, when the installer offers;
- create your user and, when it asks to invite them into other groups, type
  **wheel**: Freesbee lets members of `wheel` change the system with their own
  password.

Then log in as root on the console for the next steps.

## 3. Graphics, seat and groups

Freesbee runs on labwc, a Wayland compositor, which needs the graphics driver
and seatd (which hands the screen, keyboard and mouse to your session without
running it as root):

```sh
pkg install drm-kmod
sysrc kld_list+=amdgpu         # AMD; i915kms for Intel, radeonkms for older AMD
sysrc seatd_enable=YES dbus_enable=YES
pw groupmod video -m <your user>
pw groupmod operator -m <your user>
```

The `video` group lets your user use the graphics card and change the screen
brightness; `operator` lets them sleep, restart and shut down from Freesbee's
menu.

## 4. Install Freesbee

Until Freesbee is in the ports tree, its ports are an *overlay*: a folder the
ports system reads besides `/usr/ports`. As root:

```sh
pkg install git
git clone --depth 1 https://github.com/freesbee-desktop/freesbee /usr/local/src/freesbee
git clone --depth 1 https://git.FreeBSD.org/ports.git /usr/ports   # if you have no ports tree
echo 'OVERLAYS=/usr/local/src/freesbee/port' >> /etc/make.conf

cd /usr/ports/x11-toolkits/mahina && make makesum install clean
cd /usr/ports/x11/freesbee && make makesum install clean
```

The ports install every program Freesbee needs: labwc, the foot terminal,
fonts and cursors. Building them takes a while; whatever is already a package
(Qt, labwc) is installed as one.

## 5. Turn on the system helper

Settings, updates and Packages change the system through
`freesbee-helperd`, a small service that runs as root and asks for your
password. Turn it on once:

```sh
sysrc freesbee_helperd_enable=YES
service freesbee_helperd start
```

Members of `wheel` can then install software, update the system and change
its settings from Freesbee, with their own password, as with `sudo`. See
[SECURITY.md](../SECURITY.md) for what the helper does and does not allow.

## 6. Start Freesbee

Restart the computer, so the graphics driver and seatd start. Then log in as
your user on the console and run:

```sh
freesbee-session
```

To leave, choose **Log Out** in the menu under Freesbee's mark, at the top
left. You are back at the console.

### A graphical login at boot

To get a login screen instead of the console, install a display manager that
lists Wayland sessions. [ly](https://codeberg.org/fairyglade/ly) is small and
works on the console:

```sh
pkg install ly
```

Add this to `/etc/gettytab`:

```
Ly:\
	:lo=/usr/local/bin/ly_wrapper:\
	:al=root:
```

and in `/etc/ttys`, change the `ttyv1` line to:

```
ttyv1	"/usr/libexec/getty Ly"	xterm	on	secure
```

After a restart, ly shows on the second console (Ctrl+Alt+F2). Pick
**Freesbee** as the session, type your password, and it starts. ly remembers
the session and the user, so next time only the password is needed.

### Logging in automatically

ly can also log you in without asking for a password, straight into
Freesbee, as a Mac with automatic login does. In
`/usr/local/etc/ly/config.ini` (copy it from `config.ini.sample` if it is not
there), set:

```ini
auto_login_user = <your user>
auto_login_session = freesbee
```

> [!WARNING]
> Anyone who turns the computer on gets into your account, files included.
> Use it only on a computer that stays with you and whose disk is encrypted
> (the installer's **Encrypt Disks** option, with ZFS). Locking the screen
> does not help: whoever restarts the computer is logged in again.

To go back to the password, set both lines to `null`.

## 7. Language

Freesbee speaks English and Brazilian Portuguese. Pick the language in
Settings → Language, then log out and back in. Until you pick one, Freesbee
follows your login's language.

## Updating Freesbee

Settings → Updates updates FreeBSD and the packages. While Freesbee comes
from the overlay, update it with:

```sh
cd /usr/local/src/freesbee && git pull
cd /usr/ports/x11-toolkits/mahina && make makesum deinstall install clean
cd /usr/ports/x11/freesbee && make makesum deinstall install clean
service freesbee_helperd restart
```

and log out and back in.

## When something goes wrong

**labwc says "no backend was able to open a seat".** seatd is not running:
`service seatd start` as root, and check `sysrc seatd_enable` says `YES`.

**A black screen, or labwc does not start.** The graphics driver is not
loaded: `kldstat | grep -E 'amdgpu|i915'` should show it. Check the
`kld_list` line in `/etc/rc.conf` and restart.

**Settings says the system helper is not running.** Turn it on as in step 5.
After updating Freesbee, restart it (`service freesbee_helperd restart`).

**Settings says the computer has no Wi-Fi.** FreeBSD has not set up the Wi-Fi
card. See [Wi-Fi](user/en/topics/wifi.md) in Freesbee's help.

**Sleep, Restart and Shut Down are missing from the menu.** Your user is not
in the `operator` group (step 3); log in again after adding it.

Still stuck? Open an
[issue](https://github.com/freesbee-desktop/freesbee/issues) with what you
did, what happened, and the output of `freesbee-session` (run it from the
console to see it).
