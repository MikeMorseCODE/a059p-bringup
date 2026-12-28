#!/bin/bash
# Build only. No overlays are installed, loaded, or added to the boot image.
set -eu
p=$(cd "$(dirname "$0")/.." && pwd)
src=${1:?pass a local a059p-bringup git repository}
rev=2d458b44565f48bd814fdc4d842305707b658008
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for f in a059p-mic-codec.dtsi a059p-mic-capture-link.dtsi a059p-mic-codec.dtso a059p-mic.dtso; do
    git -C "$src" show "$rev:audio/mic/dts/$f" > "$work/$f"
done
for mode in codec capture headset; do
    case "$mode" in
        codec) cp "$work/a059p-mic-codec.dtso" "$work/3a-codec.dtso" ;;
        capture) cp "$work/a059p-mic.dtso" "$work/3a-capture.dtso" ;;
        headset) cp "$p/audio/3a-headset.dtso" "$work/" ;;
    esac
    tree=$(bash "$p/check-dt.sh" "$work/3a-$mode.dtso")
    rx=$(fdtget "$tree" /__symbols__ wcd9378_rx)
    tx=$(fdtget "$tree" /__symbols__ wcd9378_tx)
    test "$(fdtget "$tree" "$tx" qcom,rx-device)" = "$(fdtget "$tree" "$rx" phandle)"
    test "$(fdtget "$tree" "$tx" reg)" = '0 3'
    test "$(fdtget "$tree" "$rx" reg)" = '0 4'
    if [ "$mode" != codec ]; then
        fdtget "$tree" /sound/wcd-capture-dai-link/cpu sound-dai >/dev/null
    fi
    if [ "$mode" = headset ]; then
        fdtget "$tree" /sound/wcd-playback-dai-link/cpu sound-dai >/dev/null
    fi
    echo "$mode: linked $rx and $tx"
done
