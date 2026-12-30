#!/usr/bin/env bash
# What the Android package carries of luban, made from luban's own builds:
#   tools/android-payload.sh <okrun> <openhal-terminal> <programs directory> <xlings.oke> <out>
# <out>/luban.aar holds the runner and the terminal maker as native libraries; <out>/assets/luban/programs.tar holds
# luban's images, with the xlings given, and without what an application has no use for. Then pack with
#   LUBAN_ANDROID_PAYLOAD=<out> mcpp pack --target x86_64-linux-android --pkg-format apk
set -euo pipefail
okrun=${1:?okrun}; terminal=${2:?openhal-terminal}; programs=${3:?programs directory}; xlings=${4:?xlings.oke}; out=${5:?out}
[ -f "$okrun" ] && [ -f "$terminal" ] && [ -f "$programs/luban.oke" ] && [ -f "$xlings" ] || { echo "a part is missing" >&2; exit 1; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/aar/jni/x86_64" "$work/programs" "$out/assets/luban"
cp "$okrun" "$work/aar/jni/x86_64/libokrun.so"
cp "$terminal" "$work/aar/jni/x86_64/libopenhal-terminal.so"
printf '<?xml version="1.0" encoding="utf-8"?>\n<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="org.luban.os.programs"/>\n' > "$work/aar/AndroidManifest.xml"
(cd "$work/aar" && zip -q -r "$work/luban.aar" AndroidManifest.xml jni)
cp -r "$programs/." "$work/programs/"
# Of the directory `machine`, what runs a kernel of its own or repeats the native libraries is left out.
rm -f "$work/programs/machine/linux.qcow2" "$work/programs/machine/okrun" "$work/programs/machine/openhal-terminal"
mkdir -p "$work/programs/machine/xlings/lib/x86_64"
cp "$xlings" "$work/programs/machine/xlings/lib/x86_64/xlings.oke"
tar -C "$work/programs" -cf "$out/assets/luban/programs.tar" .
cp "$work/luban.aar" "$out/luban.aar"
du -sh "$out/luban.aar" "$out/assets/luban/programs.tar"
