#!/bin/sh
# Load the DSP modules for the capture card, with the artifact's snd-q6apm.ko instead of the stock
# one. The stock module does not release the DSP shared memory mapping when the sound card is
# removed, so the next card load fails to map its buffer again (CMD timeout 0x0100100d, error 1 on
# 0x0100100c). The artifact's module has the upstream unmap backports (patches/q6apm).
# Run as root from the directory of the a059p-mic-modules artifact, once after a fresh boot.
set -e
cd "$(dirname "$0")" || exit 1
[ "$(id -u)" = 0 ] || { echo "root needed" >&2; exit 1; }
[ -f ./snd-q6apm.ko ] || { echo "snd-q6apm.ko not found in $PWD" >&2; exit 1; }
loaded() { [ -d "/sys/module/$1" ]; }
# q6prm uses snd-q6apm, so it goes first; q6prm_clocks uses q6prm. modprobe would pull the stock
# snd-q6apm in, so ours is loaded before anything that names it.
for m in q6apm_dai q6apm_lpass_dais q6prm_clocks q6prm snd_q6apm; do
	! loaded "$m" || rmmod "$m" || { echo "$m is in use: close the application, or reboot" >&2; exit 1; }
done
insmod ./snd-q6apm.ko || { echo "snd-q6apm.ko did not load (vermagic?)" >&2; exit 1; }
modprobe pinctrl-milos-lpass-lpi || echo "missing pinctrl-milos-lpass-lpi"
for m in q6prm q6prm-clocks q6apm-dai q6apm-lpass-dais; do
	modprobe "$m" || echo "missing $m"
done
loaded snd_q6apm || { echo "snd-q6apm is not loaded" >&2; exit 1; }
echo "snd-q6apm loaded from $PWD/snd-q6apm.ko"
