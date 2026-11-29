#!/bin/sh
# build-hpkg.sh — builds powerdesk-<version>-<revision>-<arch>.hpkg.
#
#   sh packaging/build-hpkg.sh            on Renku OS (x86_64), with haiku_devel
#   . ~/.cache/haiku-arm64/env.sh && sh packaging/build-hpkg.sh arm64
#                                         on Linux, with the Renku arm64 cross toolchain
#
# From the beos-app-platforms template, with two package scripts added:
# PowerDesk takes the Deskbar's place through a launch_daemon file that the
# post-install script writes and the pre-uninstall script removes.
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)
. ./haiku-app.env

if [ "${1:-}" = arm64 ]; then
	ARCH=arm64 CROSS=1 REQ=$HPKG_REQUIRES_ARM64
	[ -n "${HAIKU_CROSS_CFLAGS:-}" ] || {
		echo "build-hpkg: source the arm64 cross toolchain's env.sh first" >&2; exit 1; }
	TOOLS="aarch64-unknown-haiku-g++ rc xres package addattr"
else
	ARCH=$(getarch) CROSS= REQ=$HPKG_REQUIRES_EXTRA
	TOOLS="rc xres mimeset package"
fi
for tool in $TOOLS; do
	command -v "$tool" >/dev/null 2>&1 || { echo "build-hpkg: '$tool' not found" >&2; exit 1; }
done
OUT="$ROOT/${APP_CMD}-${VERSION}-${REVISION}-${ARCH}.hpkg"

# 1. Build, stripped at link time (xres appends the resources after the ELF data)
make clean >/dev/null
make ${CROSS:+HAIKU_CROSS=1} LDFLAGS="${LDFLAGS:-} -s"

# 2. Package tree, relative to /boot/system
PKG="$ROOT/obj/hpkg-$ARCH"
rm -rf "$PKG"
mkdir -p "$PKG/apps" "$PKG/bin" "$PKG/data/powerdesk" "$PKG/data/licenses" \
	"$PKG/data/deskbar/menu/Applications" "$PKG/documentation/packages/$APP_CMD"
cp "build/$APP_NAME" "$PKG/apps/$APP_NAME"
if [ -n "$CROSS" ]; then
	# the host mimeset can't read arm64 binaries
	addattr -t mime BEOS:TYPE application/x-vnd.Be-elfexecutable "$PKG/apps/$APP_NAME"
	addattr -t mime BEOS:APP_SIG "$APP_SIG" "$PKG/apps/$APP_NAME"
else
	mimeset -f "$PKG/apps/$APP_NAME"
fi
ln -s "../apps/$APP_NAME" "$PKG/bin/$APP_CMD"
ln -s "../../../../apps/$APP_NAME" "$PKG/data/deskbar/menu/Applications/$DESKBAR_NAME"
cp -p packaging/launch-install.sh packaging/launch-remove.sh "$PKG/data/powerdesk/"
cp src/LICENSE "$PKG/data/licenses/Open Tracker License"
cp README.md LICENSE "$PKG/documentation/packages/$APP_CMD/"

# 3. .PackageInfo
DESC=$(sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' -e '2,$s/^/\t/' "$DESCRIPTION_FILE")
cat > "$PKG/.PackageInfo" <<INFO
name			$APP_CMD
version			$VERSION-$REVISION
architecture	$ARCH
summary			"$SUMMARY"
description		"$DESC"
packager		"$PACKAGER"
vendor			"$APP_NAME"
copyrights		{
	"$COPYRIGHT"
}
licenses		{
	"$LICENSE_NAME"
	"Open Tracker License"
}
urls			{
	"$HOMEPAGE"
}
provides		{
	$APP_CMD = $VERSION
	app:$APP_NAME = $VERSION
	cmd:$APP_CMD
}
requires		{
	$REQ
}
post-install-scripts {
	"data/powerdesk/launch-install.sh"
}
pre-uninstall-scripts {
	"data/powerdesk/launch-remove.sh"
}
INFO

# 4. Package
rm -f "$OUT"
package create -C "$PKG" "$OUT"
package list -i "$OUT" >/dev/null
[ -z "$CROSS" ] || make clean >/dev/null
echo "Built $OUT"
