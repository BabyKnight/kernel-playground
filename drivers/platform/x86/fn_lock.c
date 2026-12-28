// SPDX-License-Identifier: GPL-2.0
/*
 * Drvier for Fn-lock hotkey
 *
 * Author: Vincent Hu <vincent.guohua.hu@gmail.com>
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/device.h>

enum fnlock_state {
	FNLOCK_DISABLED = 0,
	FNLOCK_ENABLED,
};

static int __init fnlock_init(void)
{
	pr_info("fnlock driver registered\n");
	return 0;
}

static void __exit fnlock_exit(void)
{
	pr_info("fnlock driver unregistered\n");
}

module_init(fnlock_init);
module_exit(fnlock_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Virtual Fn Lock Platform Driver");
