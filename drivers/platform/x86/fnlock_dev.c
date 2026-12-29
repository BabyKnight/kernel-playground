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

static struct platform_device *fnlock_pdev;

static int __init fnlock_device_init(void)
{
	pr_info("Fn Lock Platform Device initializing\n");
	fnlock_pdev = platform_device_register_simple(
		FNLOCK_DEVICE_NAME,
		PLATFORM_DEVID_NONE,
		NULL,
		0
	);

	if (IS_ERR(fnlock_pdev)) {
		int ret = PTR_ERR(fnlock_pdev);

		pr_err("Failed to register platform device: %d\n", ret);
		return ret;
	}

	pr_info("Platform Device registered\n");

	return 0;
}

static void __exit fnlock_device_exit(void)
{
	platform_device_unregister(fnlock_pdev);

	pr_info("Fn Lock Platform Device unregistered\n");
}

module_init(fnlock_device_init);
module_exit(fnlock_device_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Fn Lock virtual platform device");
