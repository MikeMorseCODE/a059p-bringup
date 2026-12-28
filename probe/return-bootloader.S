/* SPDX-License-Identifier: GPL-2.0-only */
/* Explicit RESTART2 from the serial shell. No timer or watchdog writes. */
.text
.global _start
_start:
	mov	x0, #0xdead
	movk	x0, #0xfee1, lsl #16
	mov	x1, #0x1969
	movk	x1, #0x2812, lsl #16
	mov	x2, #0xc3d4
	movk	x2, #0xa1b2, lsl #16	/* LINUX_REBOOT_CMD_RESTART2 */
	adr	x3, target
	mov	x8, #142		/* reboot */
	svc	#0
	mov	x0, #1
	mov	x8, #93			/* exit on failure */
	svc	#0
target:
	.asciz "bootloader"
