# SPDX-License-Identifier: BSD-3-Clause
# Copyright, Linaro Ltd, 2023
# AudioReach topology of the Nothing Phone (3a) Pro, reduced to what can be protected: one playback
# front end, no volume control, no compressed offload, no other playback device.
# From Nothing-Phone-4a.m4 (Nura) / Nothing-Phone-3a.m4 (qu33rl1nk/pmos-nothing-phone-3a).
include(`audioreach/audioreach.m4')
include(`audioreach/stream-subgraph.m4')
include(`audioreach/device-subgraph.m4')
include(`util/route.m4')
include(`util/mixer.m4')
include(`audioreach/tokens.m4')
#
# MultiMedia1: [WR_SH] -> [PCM DEC] -> [PCM CONV] -> [VOL, fixed] -> [MFC] -> [LOG]
#
dnl Playback MultiMedia1, the only one: q6apm-dai refuses the card if there is a second
STREAM_SG_PCM_ADD(subgraph-stream-fixedvol-playback.m4, FRONTEND_DAI_MULTIMEDIA1,
	`S16_LE', 48000, 48000, 2, 2,
	0x00004001, 0x00004001, 0x00006001, `110000')
#
# Primary MI2S playback: [LOG] -> [I2S EP, SD1]
#
DEVICE_SG_ADD(audioreach/subgraph-device-i2s-playback.m4, `Primary', PRIMARY_MI2S_RX,
	`S32_LE', 48000, 48000, 2, 2,
	LPAIF_INTF_TYPE_LPAIF, I2S_INTF_TYPE_PRIMARY, SD_LINE_IDX_I2S_SD1, DATA_FORMAT_FIXED_POINT,
	0x00004006, 0x00004006, 0x00006060, `PRIMARY_MI2S_RX')
dnl
STREAM_DEVICE_PLAYBACK_MIXER(PRIMARY_MI2S_RX, ``PRIMARY_MI2S_RX'', ``MultiMedia1'')
STREAM_DEVICE_PLAYBACK_ROUTE(PRIMARY_MI2S_RX, ``PRIMARY_MI2S_RX Audio Mixer'', ``MultiMedia1, stream0.logger1'')
dnl
dnl Room for the microphones (branch audio/mic). The numbers 0x4003, 0x4004, 0x4008, 0x4009 and modules
dnl 0x6020-0x603f, 0x6080-0x609f are free for them, as in the reference topology.
sinclude(`a059p-capture.m4') dnl
