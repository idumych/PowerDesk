# PowerDesk

![PowerDesk: The Deskbar, modernised. Screenshots of the rounded bar in dark and light themes, PowerDesk in a corner and along the bottom](docs/hero.png)

Renku OS's Deskbar with a modern look. It *is* the Deskbar (same signature,
settings and translations), so `BDeskbar`, tray replicants and the Deskbar
preferences keep working.

- **In a corner**, the Renku logo sits on a square tinted button with the
  tray beside it, above roomy rows: 24 pixel icons, medium-weight names, and
  how many windows an application has when it's more than one. An open item
  gets a rounded highlight with an accent bar on its left edge.
- **Along the bottom**, the bar sits in the middle of the bottom edge, as
  wide as its contents: the logo on a tinted
  square, a divider, the applications as 32 pixel icons on roomy buttons with
  a dot for each window (up to three), and the tray with the time over the
  date.
- **Clicking an application** with one window brings it up, and clicking it
  again minimises it, as on macOS; with several windows it opens the window
  list. A right-click opens Hide all, Show all and Close all.
- **Live previews**: resting the pointer on an application shows its windows
  as they are, ten times a second, a playing video included, in a panel
  beside the bar. The pictures come from Renku's compositor
  (`BPrivate::get_window_preview()`); where it has none to give — a window
  minimised before the first preview, or a system without the change — the
  application's icon stands in.
- **Floating**: in a corner and along the bottom the bar floats 8 pixels off
  the screen's edges. Menus that open from it stay classic.
- **Rounded corners** come from Renku's compositor, when it rounds windows:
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

![PowerDesk in a corner](docs/screenshots/renku-corner.png)

In the top right corner, with the window count beside Terminal.

![PowerDesk with rounded corners, light theme](docs/screenshots/renku-rounded-light.png)

![PowerDesk with rounded corners, dark theme](docs/screenshots/renku-rounded-dark.png)

With rounded corners, from Power Renku 7 (Renku Light theme) and Power
Renku 6 (Expose Air Dark): their compositor has the `B_ROUNDED_WINDOW`
change. On a stock Renku nightly the bar is square, as above.

## Install

PowerDesk runs on Renku OS only (x86_64 and arm64), nightly hrev60072+1284
or later: it is built from Renku's own Deskbar against Tracker's private
API. It can't run on Haiku R1/beta6, on VitruvianOS or on Linux.

Download the package for your machine from the
[releases](https://github.com/idumych/PowerDesk/releases) and install it
system-wide:

```sh
pkgman install ./powerdesk-0.1.0-1-x86_64.hpkg     # or -arm64.hpkg
```

PowerDesk takes the Deskbar's place from the next login (restart). To go
back, `pkgman uninstall powerdesk` and restart: the Deskbar returns.

Installing writes `/boot/system/settings/user_launch/powerdesk`, which makes
the Deskbar's launch_daemon job start PowerDesk; uninstalling removes it.
If PowerDesk was removed some other way and the bar is missing, run
`/system/Deskbar &` in Terminal and delete that file.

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
on Linux.

## Source

`src/` is Renku's `src/apps/deskbar` at the revision in `UPSTREAM-REVISION`,
with `src/Look.cpp` added. `headers/tracker/` holds Tracker's private headers
from the same revision. The files from Be, Inc. are under the Open Tracker
License (`src/LICENSE`); the changes by Haiku, RenkuOS and PowerDesk are
under the MIT License (`LICENSE`).
