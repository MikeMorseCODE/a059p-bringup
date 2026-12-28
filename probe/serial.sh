# Shared by the two RAM initramfs entry points.
# Open GS0 before binding the gadget. gserial_connect() can then queue RX
# immediately. Keep the same open file for the header, shell and binary body.
# NOW and gs1_pid are consumed by the sourcing init.
gs0_open() {
	exec 3<>/dev/ttyGS0
	gs0_raw
}

gs0_raw() {
	stty raw -echo -ixon -ixoff -icrnl -inlcr -istrip clocal min 1 time 0 <&3
}

gs0_shell() {
	# Avoid line editing and job control on the raw CDC channel.
	echo 'GS0 SHELL' >&3
	sh -s <&3 >&3 2>&1
	gs0_raw && echo 'GS0 HEADER' >&3
}

# shellcheck disable=SC2034
gs0_header() {
	# Legacy senders start with SIZE [EPOCH]. A terminal can request a
	# shell first, then exit it and send the normal header.
	while :; do
		# Disconnect hangs up the old tty. Keep PID 1 alive and re-open.
		if ! IFS=' ' read -r SZ NOW <&3; then
			exec 3>&-
			sleep 1
			gs0_open
			continue
		fi
		case "$SZ" in
			ping) echo 'GS0 PONG' >&3 ;;
			''|0|shell) gs0_shell ;;
			*[!0-9]*) echo 'GS0: shell or SIZE [EPOCH]' >&3 ;;
			*) return 0 ;;
		esac
	done
}

# shellcheck disable=SC2034
gs1_start() {
	# A host that never opens the log port must not block GS0.
	(
		exec 3>&-
		exec 4<>/dev/ttyGS1
		stty raw -echo clocal <&4
		exec cat /dev/kmsg >&4
	) &
	gs1_pid=$!
}
