#!/bin/sh
# The package's post-install script: from the next login, the Deskbar's
# launch_daemon job starts PowerDesk instead. launch_daemon reads
# settings/user_launch after the system's own jobs, so this one wins.
# Runs as data/powerdesk/launch-install.sh inside the installed package.
#
# PowerDesk is launched directly. Through /bin/sh it never gets the port
# launch_daemon made for the service, so the registrar, BDeskbar and
# shutdown can't reach it; `if file_exists` conditions crash launch_daemon
# when the file is missing. So there is no fallback: if this file outlives
# the package (the package file removed by hand), no Deskbar starts until
# the file is removed.
app=$(cd "$(dirname "$0")/../.." && pwd)/apps/PowerDesk
dir=$(finddir B_SYSTEM_SETTINGS_DIRECTORY)/user_launch
mkdir -p "$dir" &&
printf '# Written by the powerdesk package; removed when it is uninstalled.\ntarget desktop {\n\tservice x-vnd.Be-TSKB {\n\t\tlaunch %s\n\t}\n}\n' \
	"$app" > "$dir/powerdesk"
