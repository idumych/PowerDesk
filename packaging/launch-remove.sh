#!/bin/sh
# The package's pre-uninstall script: the Deskbar starts again from the next
# login.
rm -f "$(finddir B_SYSTEM_SETTINGS_DIRECTORY)/user_launch/powerdesk"
