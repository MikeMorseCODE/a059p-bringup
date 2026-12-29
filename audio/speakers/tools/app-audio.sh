#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Sound from normal applications, as root after "stage.sh b2" (and best after stage e) of the same boot.
#
#   ./app-audio.sh on [60]   PulseAudio gets the protected speaker stream and the microphones as its defaults; volume in %
#   ./app-audio.sh off       amplifiers closed again; the desktop has no sound and no microphone
#   ./app-audio.sh status
#
# While it is on, the amplifiers run whenever a stream is open and PulseAudio closes it after some seconds
# without sound. Unchanged: ceiling, power governor and high-pass in q6apm-dai, and in the amplifier driver
# the fault flags, 60 C, 5 V, and the end of the output without readings. Only the time limit is lifted.
set -u
P=/sys/module/snd_soc_a059p_tfa9873/parameters
RULE=/run/udev/rules.d/89-a059p-audio.rules
SWITCH='PRIMARY_MI2S_RX Audio Mixer MultiMedia1'
SINK=a059p_speakers
SOURCE=a059p_mic
PA=/etc/pulse/default.pa.d/a059p-audio.pa
WHO=${A059P_USER:-user}

die() { echo "STOP: $*" >&2; exit 1; }
card() { awk '/Nothing-Phone-3a-Pro/ && $1 ~ /^[0-9]+$/ { print $1; f = 1; exit } END { exit !f }' /proc/asound/cards; }
amps() { cat /sys/bus/i2c/drivers/a059p-tfa9873/*-003[45]/status; }
as_user() { su "$WHO" -s /bin/sh -c "export XDG_RUNTIME_DIR=/run/user/$(id -u "$WHO"); $1"; }

shut() {
	echo N > "$P/allow_start"
	echo 1500 > "$P/max_on_ms"
}

# Left AMIC1 through ADC1, right AMIC3 through ADC2, the pair of the stock "speaker-mic". The codec powers
# them only while a program records.
mic() { # 1 or 0
	set -- "$1" "amixer -q -c $n cset"
	if [ "$1" = 1 ]; then
		$2 name='ADC1 MUX' CH1_AMIC1 && $2 name='ADC2 MUX' CH2_AMIC3 || return
		for i in 0 1; do
			$2 name="TX$i MODE" ADC_NORMAL && $2 name="ADC$((i + 1)) Volume" 12 &&
			$2 name="TX DEC$i MUX" SWR_MIC && $2 name="TX SMIC MUX$i" SWR_MIC$((i * 4)) &&
			$2 name="TX_DEC$i Volume" 84 || return
		done
	fi
	r=0
	for i in 0 1; do
		$2 name="TX$i SEQUENCER Switch" "$1" && $2 name="ADC$((i + 1)) Switch" "$1" &&
		$2 name="TX_AIF1_CAP Mixer DEC$i" "$1" || r=1
	done
	$2 name='MultiMedia3 Mixer TX_CODEC_DMA_TX_3' "$1" && return $r
}

[ "$(id -u)" = 0 ] || die "root needed"
case "${1:-}" in
on|off) exec 9> /run/a059p-audio.lock; flock -n 9 || die "stage.sh or mic-rec.sh is running";;
status) echo "gate $(cat $P/allow_start), limit $(cat $P/max_on_ms) ms"; amps | grep -E '^(state|fault|last_off|on_ms|max_temp_c|max_vddp_mv) '
	cat /sys/bus/platform/drivers/q6apm-dai/*/spkprot; as_user 'pactl list short sinks; pactl list short sink-inputs; pactl list short sources'; exit;;
*) sed -n '3,/^set/s/^#//p' "$0"; exit 1;;
esac

vol=${2:-60}
case "$vol" in *[!0-9]*) die "volume: a number from 0 to 100";; esac
[ "$vol" -le 100 ] || die "volume: at most 100"
n=$(card) || die "no card: run stage.sh a, b and b2 first"
if [ "$1" = off ]; then
	shut
	rm -f "$PA"
	as_user "pactl unload-module module-alsa-sink; pactl unload-module module-alsa-source" 2>/dev/null
	mic 0
	amixer -q -c "$n" cset name="$SWITCH" 0
	echo "off"
	exit
fi

[ -e /run/a059p-speakers.b2-ok ] || die "stage b2 has not passed since the last boot"
[ "$(amps | grep -cx 'fault 0')" = 2 ] || die "an amplifier has a fault or is missing: reboot"
[ "$(amps | grep -cx 'state reset')" = 2 ] || die "an amplifier is already on"
[ "$(awk '$1 == "adsp_gain_q13" { print $2 }' /sys/bus/platform/drivers/q6apm-dai/*/spkprot)" = 4095 ] || die "protection missing"

# The servers must not open the card on their own: they would also try the capture device.
mkdir -p "${RULE%/*}"
echo 'SUBSYSTEM=="sound", KERNEL=="card*", ENV{PULSE_IGNORE}="1", ENV{ACP_IGNORE}="1"' > "$RULE"
udevadm control --reload && udevadm trigger --action=change "/sys/class/sound/card$n" && udevadm settle --timeout=5

trap shut EXIT
trap 'exit 1' HUP INT TERM
amixer -q -c "$n" cset name="$SWITCH" 1 || die "no '$SWITCH' control"
mic 1 || echo "a microphone control is missing" >&2
echo 0 > "$P/max_on_ms"
echo Y > "$P/allow_start"
pcm=$(echo /proc/asound/card"$n"/pcm*c); pcm=${pcm##*/pcm}
# Read at every start of PulseAudio, so that both come back if it ends.
cat > "$PA" <<EOF || die "cannot write $PA"
.nofail
load-module module-alsa-sink device=hw:$n,0 sink_name=$SINK rate=48000 format=s16le channels=2 mmap=0 tsched=0 fragments=4 fragment_size=3840 sink_properties=device.description=Speakers
load-module module-alsa-source device=hw:$n,${pcm%c} source_name=$SOURCE rate=48000 format=s16le channels=2 mmap=0 tsched=0 source_properties=device.description=Microphones
set-default-sink $SINK
set-default-source $SOURCE
EOF
chmod 644 "$PA"

# stage.sh stopped them. PulseAudio has the card in its queue from before the rule, so it starts afresh.
old=$(pidof pulseaudio) && kill -TERM $old
rm -f /run/a059p-speakers.frozen
p=$(pidof pipewire wireplumber pulseaudio) && kill -CONT $p
# Only the old one has to go: a client of the desktop may start the next one at once.
i=0
for p in $old; do
	while [ -d "/proc/$p" ]; do i=$((i + 1)); [ $i -lt 25 ] || die "PulseAudio does not end"; sleep 0.2; done
done
as_user "pulseaudio --start --log-target=syslog 9>&-" || die "PulseAudio does not start"
i=0
until as_user "pactl list short sinks" | grep -q "$SINK"; do
	i=$((i + 1)); [ $i -lt 10 ] || die "no sink, see the system log"; sleep 0.5
done
as_user "pactl set-sink-volume $SINK $vol%" || die "no volume control"
trap - EXIT
as_user "pactl list short sources" | grep -q "$SOURCE" || echo "no microphone, see the system log" >&2
echo "on: applications play on the speakers, volume $vol %"
