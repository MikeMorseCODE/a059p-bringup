#!/bin/sh
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
sed -e "s|^cd /sys$|cd $dir|" -e 's|/dev/kmsg|kmsg|' "$(dirname "$0")/../3a-s2idle" > "$dir/test"
cd "$dir"
r=class/rtc/rtc0
mkdir -p "$r/device/power" power
echo 'freeze mem' > power/state
echo 100 > "$r/since_epoch"
echo 4 > power/wakeup_count
echo enabled > "$r/device/power/wakeup"
echo 200 > "$r/wakealarm"
if sh test once; then exit 1; fi
test "$(cat "$r/wakealarm")" = 200
: > "$r/wakealarm"
sh test check
test "$(cat power/state)" = 'freeze mem'
test ! -s "$r/wakealarm"
sh test once
test "$(cat power/state)" = freeze
test "$(cat "$r/wakealarm")" = 0
grep -q 'RTC 115' kmsg
echo 's2idle fixtures passed'
