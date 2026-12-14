# Test plan: PowerDesk

PowerDesk replaces the Deskbar, so it can't be started next to it like an
ordinary app, and it needs Renku (Tracker's private API, `ui_is_dark()`).
The x86_64 package is tested on a stock Renku nightly in QEMU/KVM (the
`renku-test` VM), the arm64 package on Renku's arm64 nightly in emulated QEMU
(a fresh image each run: RenkuOS/Source#480), the `.deb` on VitruvianOS 0.7
(`vos-test`). Haiku R1/beta6 can't install it (the package requires
`haiku >= r1~beta6_hrev60072_1284`).

## Fixtures

None.

## Fresh state

Uninstall any earlier PowerDesk and remove
`/boot/system/settings/user_launch/powerdesk` and
`~/config/settings/launch/powerdesk`, then restart, so the stock Deskbar
is running.

## Standard checks

- `install`: `pkgman install -y` of the file, then it's listed in
  `/boot/system/packages`.
- `attrs`: `catattr BEOS:APP_SIG /boot/system/apps/PowerDesk` is
  `application/x-vnd.Be-TSKB`.
- `launch`: restart. After the desktop comes up,
  `roster | grep -i deskbar` shows the team's path is
  `/boot/system/apps/PowerDesk`, and the screenshot shows the bar.
- `log-clean`: PowerDesk is started by launch_daemon, so its output goes to
  the syslog: the `<p>-app.log` is the syslog lines since boot that mention
  PowerDesk, x-vnd.Be-TSKB or Deskbar.
- `quit`: `hey application/x-vnd.Be-TSKB quit`; the team is gone within
  10 s. (launch_daemon restarts a service that quits: that's expected and
  doesn't fail the check, as long as the first team ended.)

## Feature checks

1. `replaces-deskbar`: `launch_roster info x-vnd.Be-TSKB` lists PowerDesk
   in its launch arguments, saved to `<p>-launch.txt` as
   `x-vnd.Be-TSKB <the launch line>`. PASS: it names
   `/boot/system/apps/PowerDesk` and the running team is that file.
2. `bottom`: on a fresh install the Deskbar settings put the bar along the
   bottom or in a corner. Move it to the bottom through the public API,
   `BDeskbar().SetLocation(B_DESKBAR_BOTTOM)` (a ten-line helper built on the
   test machine), or with Deskbar preferences' location control where nothing
   can be built (arm64). `hey Deskbar …` can't do it: hey finds no app called
   Deskbar (it's PowerDesk), and the Deskbar has no scriptable Location. PASS: the shot's bottom
   rows hold the bar (OCR `<p>-screen.txt`), which floats: the bottom 8
   pixel rows at the centre of the screen are desktop colour, not bar.
3. `tray`: the time shows in the bar (OCR of the tray reads a time like
   `12:34`), and the Deskbar menu opens from the logo (OCR shows
   `Applications` and `Shutdown`).

The arm64 run does the same checks.

## VitruvianOS

The same checks, adapted: `install` is `apt install`; `attrs` reads
`user.beos.BEOS:APP_SIG` with getfattr; `launch` and `replaces-deskbar` check
that `/system/apps/Deskbar` links to PowerDesk (janus_session starts the
Deskbar from there before `/system/Deskbar`) and that the running Deskbar is
`/system/apps/PowerDesk`, after a reboot; `log-clean` greps the journal since
boot. `quit` passes when the process ends: VitruvianOS's session restarts the
Deskbar only after a crash or an error exit, so start it again afterwards.
Uninstall: `apt purge powerdesk`, reboot, and `/system/Deskbar` runs again.

## Uninstall

`pkgman uninstall -y powerdesk`, restart. PASS (recorded in the evidence,
not a gate check): the pre-uninstall script removed
`/boot/system/settings/user_launch/powerdesk` and the stock
`/system/Deskbar` runs again.
