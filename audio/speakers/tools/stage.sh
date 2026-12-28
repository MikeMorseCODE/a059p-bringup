#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Stages of TEST-PLAN.md, on the phone, as root, from the directory of the CI artifact:
#
#   ./stage.sh a        bus only, reads two registers of each amplifier, writes none
#   ./stage.sh b        amplifiers probed and held in reset, sound card registered
#   ./stage.sh b2       silence through protection and ADSP, amplifiers still in reset
#   ./stage.sh c left|right --user-approved-this-tone
#   ./stage.sh status   protection and amplifier status
#   ./stage.sh off      card and drivers removed
#
# Nothing here is installed permanently, except files with our own names in /lib/firmware.
set -u
cd "$(dirname "$0")" || exit 1
LOG=/tmp/a059p-speakers.log
OKB=/run/a059p-speakers.b2-ok
Q6APM=/run/a059p-speakers.q6apm
FROZEN=/run/a059p-speakers.frozen
SWITCH='PRIMARY_MI2S_RX Audio Mixer MultiMedia1'

say() { echo "$*" | tee -a "$LOG"; }
die() { say "STOP: $*"; exit 1; }
loaded() { [ -d "/sys/module/$1" ]; }
amps() { for a in /sys/bus/i2c/drivers/a059p-tfa9873/*-003[45]; do [ -e "$a/status" ] && echo "$a"; done; }
prot() { cat /sys/bus/platform/drivers/q6apm-dai/*/spkprot 2>/dev/null; }
field() { awk -v k="$1" '$1 == k { $1 = ""; print substr($0, 2) }'; }
card() { awk '/Nothing-Phone-3a-Pro/ && $1 ~ /^[0-9]+$/ { print $1; f = 1; exit } END { exit !f }' /proc/asound/cards; }

kernel_log() { dmesg | grep -iE 'a059p|tfa9873|q6apm|q6prm|spkprot|sc8280xp|asoc|gprsvc' | tail -60 >> "$LOG"; }

check_files() {
	[ "$(id -u)" = 0 ] || die "root needed"
	sha256sum -c SHA256SUMS >/dev/null 2>&1 || die "files damaged, or not from one CI build"
	for m in *.ko; do
		[ "$(modinfo -F vermagic "./$m" | cut -d' ' -f1)" = "$(uname -r)" ] || die "$m is for another kernel"
	done
	! loaded snd_soc_tfa98xx || die "the vendor amplifier driver is loaded, reboot without it"
	! grep -rqsa 'tfa,tfa98xx' /proc/device-tree/soc@0/geniqup@8c0000/ ||
		die "the reference audio overlay is applied, reboot without it"
}

overlay() { # 0 or 1
	cp ./*.dtbo /lib/firmware/ || die "cannot write /lib/firmware"
	insmod ./a059p-ovl-speakers.ko speakers="$1" || die "overlay not applied, see dmesg"
	rmmod a059p_ovl_speakers
}

bus() {
	for b in /sys/bus/i2c/devices/i2c-*; do
		case "$(readlink -f "$b/of_node")" in */i2c@898000) echo "${b##*-}"; return 0;; esac
	done
	return 1
}

# An audio server would open the new card at once. Stopped processes open nothing.
freeze() {
	p=$(pidof pipewire wireplumber pipewire-pulse pulseaudio)
	[ -z "$p" ] || { kill -STOP $p; echo "$p" >> "$FROZEN"; say "audio servers stopped: $p"; }
}

off() {
	n=$(card) && amixer -q -c "$n" cset name="$SWITCH" 0
	for m in snd_soc_sc8280xp snd_soc_a059p_tfa9873; do
		! loaded $m || rmmod $m || die "$m is in use: close the application"
	done
	# shellcheck disable=SC2046  # a list of process numbers
	[ ! -f "$FROZEN" ] || { kill -CONT $(cat "$FROZEN") 2>/dev/null; rm -f "$FROZEN"; }
	return 0
}

# The artifact's snd-q6apm has the DSP shared memory unmap backports (patches 0010-0012). The stock
# one leaks the mapping when the sound card is removed, and then the card cannot be mapped again.
# Loaded once per boot, before q6prm: modprobe would pull the stock snd_q6apm in.
ensure_q6apm() {
	if [ -e "$Q6APM" ] && loaded snd_q6apm; then
		return 0
	fi
	# q6prm uses snd-q6apm, so it goes first; q6prm_clocks uses q6prm
	for m in q6apm_dai q6apm_lpass_dais q6prm_clocks q6prm snd_q6apm; do
		! loaded $m || rmmod $m || die "$m is in use: close the application, or reboot"
	done
	insmod ./snd-q6apm.ko || die "snd-q6apm"
	: > "$Q6APM"
}

load() { # allow_start
	loaded snd_soc_a059p_tfa9873 || insmod ./snd-soc-a059p-tfa9873.ko allow_start="$1" max_on_ms=1500 ||
		die "amplifier driver not loaded"
	loaded snd_soc_sc8280xp || insmod ./snd-soc-sc8280xp.ko || die "card driver not loaded"
	i=0
	until card >/dev/null; do
		i=$((i + 1)); [ $i -lt 20 ] || { kernel_log; die "no sound card, see $LOG"; }
		sleep 0.5
	done
	[ "$(amps | wc -l)" = 2 ] || { kernel_log; off; die "not both amplifiers answered, see $LOG"; }
}

show() {
	prot | tee -a "$LOG"
	for a in $(amps); do say "--- ${a##*/}"; tee -a "$LOG" < "$a/status"; done
}

play() { # file; watches the status meanwhile
	n=$(card) || die "no card"
	amixer -q -c "$n" cset name="$SWITCH" 1 || die "no '$SWITCH' control"
	timeout 5 aplay -q -D "hw:$n,0" --period-size=960 --buffer-size=3840 "$1" 2>> "$LOG" &
	pid=$!
	for i in 1 2 3 4 5 6; do
		sleep 0.2
		for a in $(amps); do
			echo "t=$i ${a##*/} $(head -14 "$a/status" | tr '\n' ' ')" >> "$LOG"
		done
	done
	wait $pid; ret=$?
	amixer -q -c "$n" cset name="$SWITCH" 0
	return $ret
}

stage_a() {
	check_files
	b=$(bus) || { overlay 0; sleep 1; b=$(bus); } || die "bus did not appear"
	loaded snd_soc_a059p_tfa9873 && die "stage A comes before the driver is loaded"
	for addr in 0x34 0x35; do
		# writes only the register number, then reads two bytes; no -f
		for reg in 0x03 0x00; do
			say "bus $b chip $addr register $reg: $(i2ctransfer -y "$b" "w1@$addr" $reg r2 2>&1)"
		done
	done
	say "expected: register 0x03 = 0x0b 0x73. 'No such device' may only mean that the chip is held in reset."
}

stage_b() {
	check_files
	bus >/dev/null || die "stage A first"
	grep -qx running /sys/class/remoteproc/remoteproc*/state 2>/dev/null || die "ADSP not running"
	freeze
	if ! loaded snd_soc_a059p_tfa9873; then
		card >/dev/null && die "a sound card exists already"
		ls -d /proc/device-tree/sound >/dev/null 2>&1 || overlay 1
		ensure_q6apm
		for m in q6prm q6prm_clocks snd_soc_qcom_common snd_soc_qcom_sdw; do
			modprobe $m || die "no $m"
		done
		# the stock ones have no protection, and they have not seen the bit clock of the overlay
		if [ -z "$(prot)" ]; then
			! loaded q6apm_dai || rmmod q6apm_dai || die "stock q6apm-dai is in use"
			! loaded q6apm_lpass_dais || rmmod q6apm_lpass_dais || die "stock q6apm-lpass-dais is in use"
			insmod ./q6apm-lpass-dais.ko || die "q6apm-lpass-dais"
			insmod ./q6apm-dai.ko || die "q6apm-dai (self-test of the protection?)"
		fi
		mkdir -p /lib/firmware/qcom/milos
		cp Nothing-Phone-3a-Pro-tplg.bin /lib/firmware/qcom/milos/ || die "cannot write /lib/firmware"
	fi
	load 0
	for a in $(amps); do
		[ "$(field allow_start < "$a/status")" = 0 ] || die "amplifier driver loaded with allow_start=1: ./stage.sh off"
		[ "$(field state < "$a/status")" = reset ] || die "${a##*/} is not in reset"
	done
	[ "$(prot | field adsp_gain_q13)" = 2057 ] || die "protection missing"
}

stage_b2() {
	stage_b
	rm -f "$OKB"
	frames=$(prot | field frames); peak=$(prot | field max_out_ppm_fs)
	play silence.wav || { kernel_log; show; die "aplay failed, see $LOG"; }
	for a in $(amps); do
		[ "$(field polls < "$a/status")" = 0 ] && [ "$(field state < "$a/status")" = reset ] ||
			die "${a##*/} left reset"
	done
	[ $(($(prot | field frames) - frames)) -ge 48000 ] || die "the stream did not go through the protection"
	[ "$(prot | field max_out_ppm_fs)" = "$peak" ] || die "silence is not silent"
	kernel_log
	touch "$OKB"
}

stage_c() {
	case "$1" in left|right) ;; *) die "left or right";; esac
	[ "$2" = --user-approved-this-tone ] ||
		die "the owner of the phone has to approve this tone first, then add --user-approved-this-tone"
	[ -e "$OKB" ] || die "stage b2 has not passed since the last boot"
	stage_b
	off; freeze
	load 1
	play "tone-$1.wav"; ret=$?
	kernel_log; show
	bad=
	[ $ret = 0 ] || bad="aplay returned $ret"
	for a in $(amps); do
		s=$(cat "$a/status")
		f() { echo "$s" | field "$1"; }
		[ "$(f polls)" -ge 5 ] || bad="$bad; ${a##*/} was not on ($(f last_off))"
		[ "$(f fault)" = 0 ] && [ "$(f fault_bits)" = 0000 ] || bad="$bad; ${a##*/} fault: $(f last_off)"
		[ "$(f state)" = reset ] || bad="$bad; ${a##*/} is not back in reset"
	done
	[ "$(prot | field max_out_ppm_fs)" -le 3300 ] || bad="$bad; level above the plan"
	off		# removes allow_start=1 as well
	[ -z "$bad" ] || die "$bad. Do not repeat; send $LOG"
}

echo "=== $(date) $*" >> "$LOG"
case "${1:-}" in
a) stage_a;;
b) stage_b; show;;
b2) stage_b2; show;;
c) stage_c "${2:-}" "${3:-}";;
status) show; exit;;
off) off;;
*) sed -n '3,/^set/s/^#//p' "${0##*/}"; exit 1;;
esac
say "stage $1 done, log in $LOG"
