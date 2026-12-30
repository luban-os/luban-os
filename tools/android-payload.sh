#!/usr/bin/env bash
# What the Android package carries of luban, for one ABI, made from luban's own builds:
#   tools/android-payload.sh <x86_64|arm64-v8a> <okrun> <programs directory> <out> [<openhal-terminal> [<xlings.oke>]]
# <programs directory> is `programs` of luban's run images; the terminal maker and xlings.oke given replace the ones
# there. <out>/luban.aar holds the runner and the terminal maker as native libraries; <out>/assets/luban/programs.tar
# holds luban's images without what an application has no use for. Then pack with
#   LUBAN_ANDROID_PAYLOAD=<out> mcpp pack --target <x86_64|aarch64>-linux-android --pkg-format apk
set -euo pipefail
abi=${1:?abi}; okrun=${2:?okrun}; programs=${3:?programs directory}; out=${4:?out}
terminal=${5:-$programs/machine/openhal-terminal}; xlings=${6:-}
case "$abi" in
    x86_64) arch=x86_64 ;;
    arm64-v8a) arch=aarch64 ;;
    *) echo "no such ABI: $abi" >&2; exit 1 ;;
esac
[ -f "$okrun" ] && [ -f "$terminal" ] && [ -f "$programs/luban.oke" ] || { echo "a part is missing" >&2; exit 1; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/aar/jni/$abi" "$work/programs" "$out/assets/luban"
cp "$okrun" "$work/aar/jni/$abi/libokrun.so"
cp "$terminal" "$work/aar/jni/$abi/libopenhal-terminal.so"
printf '<?xml version="1.0" encoding="utf-8"?>\n<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="org.luban.os.programs"/>\n' > "$work/aar/AndroidManifest.xml"
(cd "$work/aar" && zip -q -r "$work/luban.aar" AndroidManifest.xml jni)
cp -r "$programs/." "$work/programs/"
# Of the directory `machine`, what runs a kernel of its own or repeats the native libraries is left out.
rm -f "$work/programs/machine/linux.qcow2" "$work/programs/machine/okrun" "$work/programs/machine/openhal-terminal"
if [ -n "$xlings" ]; then
    mkdir -p "$work/programs/machine/xlings/lib/$arch"
    cp "$xlings" "$work/programs/machine/xlings/lib/$arch/xlings.oke"
fi
[ -f "$work/programs/machine/xlings/lib/$arch/xlings.oke" ] || { echo "no xlings.oke for $arch" >&2; exit 1; }
tar -C "$work/programs" -cf "$out/assets/luban/programs.tar" .
cp "$work/luban.aar" "$out/luban.aar"
du -sh "$out/luban.aar" "$out/assets/luban/programs.tar"
