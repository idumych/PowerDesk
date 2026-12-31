# PowerDesk

![PowerDesk: The Deskbar, modernised. Screenshots of the rounded bar in dark and light themes on Renku OS, PowerDesk in a corner, and along the bottom on Renku OS and VitruvianOS](docs/hero.png)

**The Deskbar of [Renku OS](https://github.com/RenkuOS/Source) and
[VitruvianOS](https://v-os.dev) (a BeOS-like OS based on Linux), with a modern
look.** It *is* the Deskbar (same signature, settings and translations), so
`BDeskbar`, tray replicants and the Deskbar preferences keep working.

> **[Download PowerDesk 0.3.1](https://github.com/idumych/PowerDesk/releases/tag/v0.3.1)**
> for Renku OS (x86_64) and VitruvianOS 0.7 (amd64 and arm64):
> `pkgman install ./powerdesk-0.3.1-1-x86_64.hpkg`, or
> `sudo apt install ./powerdesk_0.3.1-1_amd64.deb` (`_arm64.deb` on arm64).
> It takes the Deskbar's place from the next login. See [Status](#status) for
> what was tested. For Renku OS arm64,
> [0.2.0](https://github.com/idumych/PowerDesk/releases/tag/v0.2.0) is still the
> latest package.
>
> On Renku OS, PowerDesk is also in [Spritz Depot](https://spritzdepot.desktoponfire.com/app/io.github.idumych.powerdesk), which installs it and follows new releases.

- **In a corner**, the system's logo (Renku's, or VitruvianOS's atom) sits on a square tinted button with the
  tray beside it, above roomy rows: 24 pixel icons, medium-weight names, and
  how many windows an application has when it's more than one. An open item
  gets a rounded highlight with an accent bar on its left edge.
- **Along the bottom**, the bar sits in the middle of the bottom edge, as
  wide as its contents: the logo on a tinted
  square, a divider, the applications as 32 pixel icons on roomy buttons with
  a dot for each window (up to three), and the tray with the time over the
  date. With many tray icons the bar grows to 95% of the screen's width,
  then the icons come in pages, with an arrow before the clock.
- **Workspaces** (off at first): a tile for each workspace around the
  current one, with outlines of its windows; the current one is in its
  desktop's colour. Along the bottom they sit between the apps and the
  tray; in a corner they get a row of their own under the logo and the
  tray. Clicking a tile switches to it, and dragging an app's button onto
  one moves that app's windows there. Turn it on from the tray's
  right-click menu (on the clock or empty tray space): **Show workspaces**.
  It shows 4 at first; its own right-click menu picks 3, 4, 5, 7 or 9, or
  hides it.
- **Clicking an application** with one window brings it up, and clicking it
  again minimises it, as on macOS; with several windows it opens the window
  list. A right-click opens Hide all, Show all and Close all.
- **Live previews** (Renku OS): resting the pointer on an application shows its windows
  as they are, ten times a second, a playing video included, in a panel
  beside the bar. The pictures come from Renku's compositor
  (`BPrivate::get_window_preview()`); where it has none to give — a window
  minimised before the first preview, or a system without the change — the
  application's icon stands in.
- **Floating**: in a corner and along the bottom the bar floats 8 pixels off
  the screen's edges. Menus that open from it stay classic.
- **Rounded corners** (Renku OS) come from Renku's compositor, when it rounds windows:
  the bar asks for them with `B_ROUNDED_WINDOW` (a Renku window flag, from
  the `app_server/rounded-window-flag` change). Without that change the bar
  is square.
- **Colours** are the running theme's: its menu colours, with its
  highlight colour as the accent, shaded lighter or darker as
  `ui_is_dark()` says, and they change as soon as the theme does. Menus that
  open from the bar keep the theme's own look.

## Screenshots

![PowerDesk along the bottom](docs/screenshots/renku-bottom.png)

Along the bottom: the logo, Tracker, StyledEdit and Terminal (two windows),
then the tray (Renku OS nightly, x86_64).

![PowerDesk with the workspaces widget](docs/screenshots/renku-workspaces.png)

The workspaces widget between the apps and the tray: four tiles, the
current one in its desktop's colour, and the tooltip over the third.

![PowerDesk in a corner with the workspaces widget](docs/screenshots/renku-workspaces-corner.png)

In a corner the workspaces get a row of their own under the logo and the
tray.

![PowerDesk in a corner](docs/screenshots/renku-corner.png)

In the top right corner, with the window count beside Terminal.

![PowerDesk along the bottom on VitruvianOS](docs/screenshots/vos-bottom.png)

On VitruvianOS 0.7: VitruvianOS's atom, Tracker, Terminal (two windows) and
StyledEdit, then the tray. The bar is square there.

![PowerDesk with rounded corners, light theme](docs/screenshots/renku-rounded-light.png)

![PowerDesk with rounded corners, dark theme](docs/screenshots/renku-rounded-dark.png)

With rounded corners, from Power Renku 7 (Renku Light theme) and Power
Renku 6 (Expose Air Dark): their compositor has the `B_ROUNDED_WINDOW`
change. On a stock Renku nightly the bar is square, as above.

## Install

**Renku OS** (x86_64 and arm64), nightly hrev60072+1284 or later: PowerDesk
is built from Renku's own Deskbar against Tracker's private API, so it can't
run on Haiku R1/beta6.

```sh
pkgman install ./powerdesk-0.3.1-1-x86_64.hpkg     # arm64: 0.2.0's -arm64.hpkg
```

PowerDesk takes the Deskbar's place from the next login (restart). To go
back, `pkgman uninstall powerdesk` and restart: the Deskbar returns.

Installing writes `/boot/system/settings/user_launch/powerdesk`, which makes
the Deskbar's launch_daemon job start PowerDesk; uninstalling removes it.
If PowerDesk was removed some other way and the bar is missing, run
`/system/Deskbar &` in Terminal and delete that file.

**VitruvianOS 0.7** (amd64 and arm64):

```sh
sudo apt install ./powerdesk_0.3.1-1_amd64.deb     # arm64: _arm64.deb
```

The package links `/system/apps/Deskbar` to PowerDesk, and VitruvianOS's
session starts the Deskbar from there before `/system/Deskbar`, so PowerDesk
takes over from the next login. `sudo apt remove powerdesk` and a new login
bring VitruvianOS's own Deskbar back. On VitruvianOS PowerDesk includes that
system's own Deskbar changes (log out, lock screen, suspend and hibernate),
and it differs from Renku in three ways: the bar is square (VitruvianOS's
app_server doesn't round windows), resting the pointer on an application
shows its icon rather than live previews (no window previews there), and
menus have no ZSnake.

## Status

| Part | State |
|---|---|
| Renku OS x86_64 | Tested on a stock Renku nightly in a VM: see the release notes |
| Renku OS arm64 | 0.2.0 tested on Renku's arm64 nightly in emulated QEMU, not real hardware; no newer package yet (Renku's arm64 repository is missing the packages the build needs) |
| VitruvianOS 0.7 amd64 | Tested on VitruvianOS 0.7.0 installed in a VM |
| VitruvianOS arm64 | Tested on VitruvianOS 0.7.0 arm64 in emulated QEMU, not real hardware |

## Platforms

| Platform | State |
|---|---|
| Renku OS x86_64, arm64 | Yes (`.hpkg`) |
| VitruvianOS 0.7 amd64, arm64 | Yes (`.deb`) |
| Haiku R1/beta6 | No: needs Renku's private API changes |
| Linux | No: there's no Deskbar to replace |

## Build

On Renku OS with `gcc`, `make` and `haiku_devel`:

```sh
make
make install     # PowerDesk replaces the Deskbar from the next login
make uninstall   # the Deskbar comes back at the next login
```

`make install` copies PowerDesk to `~/config/non-packaged/apps` and writes
`~/config/settings/launch/powerdesk`, which makes the Deskbar's launch_daemon
job start PowerDesk instead. `sh packaging/build-hpkg.sh` builds the
package; `sh packaging/build-hpkg.sh arm64` cross-builds the arm64 package
on Linux (in CI: `.github/workflows/hpkg-arm64.yml`).

For VitruvianOS, on VitruvianOS 0.7 with `vos-dev` installed, or anywhere
after `sh tools/vos-sdk/make-sdk.sh && . .vos-sdk/sdk/env.sh` (VitruvianOS's own
packages as a link-time SDK): `make`, or `sh packaging/build-deb.sh` for the
`.deb` (in CI: `.github/workflows/deb.yml`).

## Source

`src/` is Renku's `src/apps/deskbar` at the revision in `UPSTREAM-REVISION`,
with `src/Look.cpp` added. `headers/tracker/` holds Tracker's private headers
from the same revision. VitruvianOS 0.7.0's own Deskbar changes are merged in
behind `APP_VOS`, so the Renku build is unchanged; `headers/vos-tracker/` holds
VitruvianOS 0.7.0's Tracker headers and `src/vos/logo.rdef` its logo. The files from Be, Inc. are under the Open Tracker
License (`src/LICENSE`); the changes by Haiku, RenkuOS and PowerDesk are
under the MIT License (`LICENSE`).
