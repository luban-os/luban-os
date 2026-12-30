#!/usr/bin/env bash
# The package of a computer: the application with luban and xlings beside it, so that nothing else has to be installed.
#   tools/desktop-package.sh <application> <luban's release, unpacked> <xlings' release, unpacked> <out.tar.gz>
set -euo pipefail
[ "$#" = 4 ] || { echo "usage: $0 <application> <luban directory> <xlings directory> <out.tar.gz>" >&2; exit 2; }
app=$1; luban=$2; xlings=$3; out=$4
[ -x "$app" ] || { echo "no application at $app" >&2; exit 1; }
[ -x "$luban/bin/luban" ] || { echo "no bin/luban in $luban" >&2; exit 1; }
[ -x "$xlings/bin/xlings" ] || { echo "no bin/xlings in $xlings" >&2; exit 1; }
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
root="$work/luban-os"
mkdir -p "$root"
cp "$app" "$root/luban-os"
cp -R "$luban" "$root/luban"
cp -R "$xlings" "$root/xlings"
cp "$here/shells/linux/org.luban.os.desktop" "$here/assets/luban-os.svg" "$here/LICENSE" "$root/"
tar -czf "$out" -C "$work" luban-os
echo "$out"
