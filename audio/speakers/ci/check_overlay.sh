#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# check_overlay.sh PREPROCESSED.dtso...: each &target may be used once per overlay.
#
# dtc makes one fragment of every "&target { }" block, and the kernel refuses an overlay in which two
# fragments add the same node or property. fdtoverlay accepts it, so a host test does not notice.
set -eu
bad=0
for f in "$@"; do
	dup=$(sed -n 's/^\(&[^ ]*\) *{.*/\1/p' "$f" | sort | uniq -d)
	[ -z "$dup" ] || { echo "$f: more than one block for $dup" >&2; bad=1; }
done
exit $bad
