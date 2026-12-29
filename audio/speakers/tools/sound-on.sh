#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Speakers and microphones for applications after a boot, as root: ./sound-on.sh [VOLUME in %]
# The silent checks of TEST-PLAN.md run first; if one fails, the sound stays off.
cd "$(dirname "$0")" || exit 1
sha256sum -c SHA256SUMS >/dev/null || { echo "STOP: damaged files"; exit 1; }
for s in a b b2; do
	./stage.sh $s > "/tmp/sound-on.$s.log" 2>&1 || { tail -5 "/tmp/sound-on.$s.log"; echo "STOP: stage $s, no sound"; exit 1; }
	echo "stage $s passed"
done
# the session of the desktop starts PulseAudio
i=0
while [ ! -d "/run/user/$(id -u "${A059P_USER:-user}")" ] && [ $i -lt 60 ]; do i=$((i + 1)); sleep 1; done
exec ./app-audio.sh on "${1:-60}"
