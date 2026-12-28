// SPDX-License-Identifier: GPL-2.0
/*
 * Apply one device tree overlay from /lib/firmware when the module loads. Same mechanism as
 * nura-ovl.c (UnderWeek/nura-nothing-phone-4a) and the 3a-ovl-* modules. The overlay stays until
 * reboot: nothing removes live audio nodes. Load it with speakers=0, rmmod, load with speakers=1.
 */
#include <linux/firmware.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>

/* 0: a059p-amp-bus.dtbo, the I2C bus alone (stage A). 1: a059p-speakers.dtbo on top, amps and card. */
static bool speakers;
module_param(speakers, bool, 0444);

static int __init a059p_ovl_init(void)
{
	const char *name = speakers ? "a059p-speakers.dtbo" : "a059p-amp-bus.dtbo";
	const struct firmware *fw;
	int ret, id = 0;

	/* the Phone (3a) and the Pro share this compatible in the bring-up device tree */
	if (!of_machine_is_compatible("nothing,asteroids")) {
		pr_err("a059p-ovl-speakers: not this phone\n");
		return -ENODEV;
	}
	/* the reference port's overlay puts the vendor driver's nodes on the same bus */
	if (of_find_compatible_node(NULL, NULL, "tfa,tfa98xx") ||
	    of_find_compatible_node(NULL, NULL, "nothing,a059p-tfa9873")) {
		pr_err("a059p-ovl-speakers: amplifier nodes exist already, reboot first\n");
		return -EBUSY;
	}

	ret = request_firmware(&fw, name, NULL);
	if (ret)
		return ret;
	ret = of_overlay_fdt_apply(fw->data, fw->size, &id, NULL);
	release_firmware(fw);
	if (ret)
		pr_err("a059p-ovl-speakers: %s failed: %d\n", name, ret);
	else
		pr_info("a059p-ovl-speakers: applied %s (id %d)\n", name, id);
	return ret;
}
module_init(a059p_ovl_init);

/* only so that it can be loaded again for the second overlay */
static void __exit a059p_ovl_exit(void)
{
}
module_exit(a059p_ovl_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Device tree overlay for the speakers of the Nothing Phone (3a) Pro");
