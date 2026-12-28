/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Interlock between the protected PCM driver (q6apm-dai.ko built from this directory) and the
 * amplifier driver. The amplifier module needs this symbol, so it cannot be loaded next to the
 * stock q6apm-dai.ko.
 */
#ifndef SPKPROT_KAPI_H
#define SPKPROT_KAPI_H

/*
 * 0 while exactly one playback stream runs through the protection and the ADSP has acknowledged
 * the fixed attenuation for its graph; a negative error number otherwise.
 */
int a059p_spkprot_ready(void);

#endif
