#!/bin/sh
# Record 5 s from one ADC/AMIC pair of the WCD9378. Capture only.
# usage: mic-rec.sh ADC AMIC [out.wav]      e.g. mic-rec.sh 1 1
set -e
adc=$1 amic=$2 out=${3:-/tmp/mic-adc$1-amic$2.wav}
case "$adc-$amic" in
1-1|1-2|2-2|2-3|3-1|3-4) ;;
*) echo "usage: $0 ADC AMIC [out.wav]; pairs the codec can run: 1-1 1-2 2-2 2-3 3-1 3-4" >&2; exit 2 ;;
esac
card=$(sed -n 's/^ *\([0-9]*\) \[.*Nothing-Phone-3a-Mic.*/\1/p' /proc/asound/cards | head -n1)
[ -n "$card" ] || { echo "card Nothing-Phone-3a-Mic not found" >&2; exit 1; }
if ls -d /proc/asound/card"$card"/pcm*p >/dev/null 2>&1; then
	echo "card $card has a playback device, this script expects none" >&2; exit 1
fi
n=$((adc - 1))		# TX sequencer and codec port index
swr=$((n * 4))		# each ADC has its own SWR master port of 4 channels
c() { amixer -q -c "$card" cset "name=$1" "$2"; }
off() {
	c "MultiMedia3 Mixer TX_CODEC_DMA_TX_3" 0 || :
	c "TX_AIF1_CAP Mixer DEC0" 0 || :
	c "ADC$adc Switch" 0 || :
	c "TX$n SEQUENCER Switch" 0 || :
}
trap off EXIT
c "ADC$adc MUX" "CH${adc}_AMIC$amic"
c "TX$n MODE" ADC_NORMAL
c "ADC$adc Volume" 12
c "TX$n SEQUENCER Switch" 1
c "ADC$adc Switch" 1
c "TX DEC0 MUX" SWR_MIC
c "TX SMIC MUX0" "SWR_MIC$swr"
c "TX_DEC0 Volume" 84
c "TX_AIF1_CAP Mixer DEC0" 1
c "MultiMedia3 Mixer TX_CODEC_DMA_TX_3" 1
pcm=$(ls -d /proc/asound/card"$card"/pcm*c | head -n1 | sed 's/.*pcm\([0-9]*\)c/\1/')
arecord -q -D "hw:$card,$pcm" -f S16_LE -r 48000 -c 1 -d 5 "$out"
# Peak and mean level, first second skipped (mute and high-pass settling).
od -An -v -td2 -w2 -j $((44 + 96000)) "$out" | awk '
	{ v = $1; s += v; q += v * v; if (v < 0) v = -v; if (v > p) p = v; n++ }
	END { if (!n) { print "no samples"; exit 1 }
	      m = s / n; printf "samples %d  peak %d  rms %.1f  dc %.1f\n", n, p, sqrt(q / n - m * m), m }'
echo "$out"
