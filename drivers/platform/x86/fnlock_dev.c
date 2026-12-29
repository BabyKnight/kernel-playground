// SPDX-License-Identifier: GPL-2.0
/*
 * Fn-lock virtual Platform Device
 *
 * Author: Vincent Hu <vincent.guohua.hu@gmail.com>
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/init.h>
#include <linux/platform_device.h>

#define FNLOCK_DEVICE_NAME "fnlock"
#define FNLOCK_DEVICE_COUNT 2

static struct platform_device *fnlock_pdev[FNLOCK_DEVICE_COUNT];

static int __init fnlock_device_init(void)
{
	int ret;
	int i;

	pr_info("Fn Lock Platform Device initializing\n");

	for (i = 0; i < FNLOCK_DEVICE_COUNT; i++) {
		pr_info("Creating device: %d\n", i);

		fnlock_pdev[i] = platform_device_register_simple(
			FNLOCK_DEVICE_NAME,
			i,
			NULL,
			0
		);

		if (IS_ERR(fnlock_pdev[i])) {
			ret = PTR_ERR(fnlock_pdev[i]);
			fnlock_pdev[i] = NULL;

			pr_err("Failed to register platform device %d: %d\n", i, ret);

			while (--i >= 0)
				platform_device_unregister(fnlock_pdev[i]);

			return ret;
		}

		pr_info("Registered device: %s\n", dev_name(&fnlock_pdev[i]->dev));
	}

	return 0;
}

static void __exit fnlock_device_exit(void)
{
	int i;

	for (i = 0; i < FNLOCK_DEVICE_COUNT; i++) {
		platform_device_unregister(fnlock_pdev[i]);
		pr_info("Unregistered device %d\n", i);
	}
}

module_init(fnlock_device_init);
module_exit(fnlock_device_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Fn Lock virtual platform device");
