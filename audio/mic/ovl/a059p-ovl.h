/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Apply a device tree overlay from /lib/firmware when the module loads. From
 * Nura's nura-ovl.c. There is no exit function: an overlay that drivers have
 * bound to stays until reboot.
 */
#include <linux/firmware.h>
#include <linux/module.h>
#include <linux/of.h>

static int ovcs_id;

static int __init a059p_ovl_init(void)
{
	const struct firmware *fw;
	int ret;

	ret = request_firmware(&fw, OVL_NAME, NULL);
	if (ret)
		return ret;

	ret = of_overlay_fdt_apply(fw->data, fw->size, &ovcs_id, NULL);
	release_firmware(fw);
	if (ret)
		pr_err("a059p-ovl: apply %s failed: %d\n", OVL_NAME, ret);
	else
		pr_info("a059p-ovl: applied %s (id %d)\n", OVL_NAME, ovcs_id);

	return ret;
}
module_init(a059p_ovl_init);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("A059P overlay loader: " OVL_NAME);
