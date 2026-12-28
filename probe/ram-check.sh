# Read-only diagnostics for the RAM image. Sourced by /init.

# Refuse to start the desktop if any Android disk is missing or writable.
lock_disks() {
	for disk in /dev/sda /dev/sdb /dev/sdc /dev/sdd /dev/sde /dev/sdf; do
		[ -b "$disk" ] || return 1
	done
	for disk in /dev/sd*; do
		[ -b "$disk" ] || continue
		blockdev --setro "$disk" || return 1
		[ "$(blockdev --getro "$disk")" = 1 ] || return 1
	done
}

report() {
	echo "A059P RAM CHECK $1"
	uname -a
	grep MemTotal /proc/meminfo
	cat /proc/fb
	cat /proc/cmdline /proc/consoles
	for wdt in /sys/class/watchdog/watchdog*; do
		[ -d "$wdt" ] || continue
		grep -H . "$wdt"/identity "$wdt"/state "$wdt"/timeout "$wdt"/bootstatus
	done
	for disk in /sys/block/sd*; do
		[ -f "$disk/ro" ] || continue
		echo "$disk ro=$(cat "$disk/ro") model=$(cat "$disk/device/model")"
	done
	for part in /sys/class/block/sd*/uevent; do
		grep -E '^PARTNAME=(super|metadata|userdata)$' "$part" && echo "$part"
	done
	ls /sys/class/power_supply /sys/class/typec
	dmesg | grep -iE 'ufshcd|ufs-qcom|focaltech|battmgr|pmic.glink|adc.tm|typec|ramoops|watchdog|gunyah|simpledrm|oops:|panic' | tail -60
	echo 'A059P RAM END'
}

# The serial reader starts independently of the disk scan. The host can
# inspect failures from the shell but cannot start pmOS on writable disks.
(
	state=unprotected
	for _ in 1 2 3 4 5; do
		if lock_disks; then
			state=locked
			break
		fi
		sleep 1
	done
	report "$state" > /tmp/ram-report 2>&1
	cat /tmp/ram-report > /dev/tty0
) &

verify_rootfs() {
	echo '967761df1d9f31368a6151102f98e89aa61fdd3766f78d764bbac9c3217b29ec  /ram/rootfs' | sha256sum -c -
}
