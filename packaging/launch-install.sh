#!/bin/sh
# The package's post-install script: from the next login, the Deskbar's
# launch_daemon job starts PowerDesk instead. launch_daemon reads
# settings/user_launch after the system's own jobs, so this one wins.
# Runs as data/powerdesk/launch-install.sh inside the installed package.
#
# The file outlives the package when the pre-uninstall script doesn't run
# (an older system state booted, the package file removed by hand): then
# the job starts the system's Deskbar, as there would be none otherwise.
app=$(cd "$(dirname "$0")/../.." && pwd)/apps/PowerDesk
dir=$(finddir B_SYSTEM_SETTINGS_DIRECTORY)/user_launch
mkdir -p "$dir" &&
printf '# Written by the powerdesk package; removed when it is uninstalled.\ntarget desktop {\n\tservice x-vnd.Be-TSKB {\n\t\tlaunch /bin/sh -c "[ -x %s ] && exec %s || exec /system/Deskbar"\n\t}\n}\n' \
	"$app" "$app" > "$dir/powerdesk"
