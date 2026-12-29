#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Stage b3 of TEST-PLAN.md, as root after "stage.sh b2": record 5 s from one ADC/AMIC pair of the
# WCD9378 and print the level. Capture only.
#
#   ./mic-rec.sh ADC AMIC [out.wav]      e.g. ./mic-rec.sh 1 1
#
# The recording is deleted unless out.wav is given. Speakers and microphones share a card, so this
# runs only while both amplifiers are in reset and may not start, and checks that again afterwards.
set -eu
adc=${1:-} amic=${2:-} keep=${3:-}
case "$adc-$amic" in
1-1|1-2|2-2|2-3|3-1|3-4) ;;
*) echo "usage: $0 ADC AMIC [out.wav]; pairs the codec can run: 1-1 1-2 2-2 2-3 3-1 3-4" >&2; exit 2 ;;
esac
die() { echo "STOP: $*" >&2; exit 1; }

[ "$(id -u)" = 0 ] || die "root needed"
exec 9> /run/a059p-audio.lock
flock -n 9 || die "stage.sh or mic-rec.sh is running already"

card=$(awk '/Nothing-Phone-3a-Pro/ && $1 ~ /^[0-9]+$/ { print $1; exit }' /proc/asound/cards)
[ -n "$card" ] || die "no card Nothing-Phone-3a-Pro: run stage.sh b first"

quiet() { # both amplifiers in reset, not allowed to start, no fault; nothing plays
	# a bool parameter reads as Y or N
	[ "$(cat /sys/module/snd_soc_a059p_tfa9873/parameters/allow_start)" = N ] || return 1
	seen=0
	for s in /sys/bus/i2c/drivers/a059p-tfa9873/*-003[45]/status; do
		awk '$1 == "allow_start" && $2 == "0" { a = 1 }
		     $1 == "state" && $2 == "reset" { b = 1 }
		     $1 == "fault" && $2 == "0" { c = 1 }
		     END { exit !(a && b && c) }' "$s" || return 1
		seen=$((seen + 1))
	done
	[ $seen = 2 ] || return 1
	for s in /proc/asound/card"$card"/pcm*p/sub*/status; do
		grep -qx closed "$s" || return 1
	done
}
quiet || die "an amplifier is not safely off, or something plays: see stage.sh status"

set -- /proc/asound/card"$card"/pcm*c
[ $# = 1 ] && [ -d "$1" ] || die "expected one capture device"
pcm=${1##*/pcm}; pcm=${pcm%c}

n=$((adc - 1))		# TX sequencer and codec port index
swr=$((n * 4))		# each ADC has its own SWR master port of 4 channels
umask 077
dir=$(mktemp -d /tmp/mic-rec.XXXXXX)
c() { amixer -q -c "$card" cset "name=$1" "$2"; }
off() {
	c "MultiMedia3 Mixer TX_CODEC_DMA_TX_3" 0 || :
	c "TX_AIF1_CAP Mixer DEC0" 0 || :
	c "TX_AIF1_CAP Mixer DEC1" 0 || :
	c "ADC$adc Switch" 0 || :
	c "TX$n SEQUENCER Switch" 0 || :
	rm -rf "$dir"
}
trap off EXIT
trap 'exit 1' HUP INT TERM

c "ADC$adc MUX" "CH${adc}_AMIC$amic"
c "TX$n MODE" ADC_NORMAL
c "ADC$adc Volume" 12
c "TX$n SEQUENCER Switch" 1
c "ADC$adc Switch" 1
# q6apm-dai captures two channels or more: the same microphone goes through both decimators
for d in 0 1; do
	c "TX DEC$d MUX" SWR_MIC
	c "TX SMIC MUX$d" "SWR_MIC$swr"
	c "TX_DEC$d Volume" 84
	c "TX_AIF1_CAP Mixer DEC$d" 1
done
c "MultiMedia3 Mixer TX_CODEC_DMA_TX_3" 1
# BusyBox timeout leaves a helper behind for a second, which must not keep the lock
timeout 10 arecord -q -D "hw:$card,$pcm" -f S16_LE -r 48000 -c 2 -d 5 "$dir/rec.wav" 9>&-
quiet || die "an amplifier or the gate changed while recording"
# Peak and mean level of the left channel, first second skipped (mute and high-pass settling).
od -An -v -td2 -w4 -j $((44 + 192000)) "$dir/rec.wav" | awk '
	# sqrt() is optional in BusyBox
	function root(x,  r, i) { if (x <= 0) return 0; r = x; for (i = 0; i < 60; i++) r = (r + x / r) / 2; return r }
	{ v = $1; s += v; q += v * v; if (v < 0) v = -v; if (v > p) p = v; n++ }
	END { if (!n) { print "no samples"; exit 1 }
	      m = s / n; printf "samples %d  peak %d  rms %.1f  dc %.1f\n", n, p, root(q / n - m * m), m }'
if [ -n "$keep" ]; then
	cp "$dir/rec.wav" "$keep"
	echo "$keep"
fi
