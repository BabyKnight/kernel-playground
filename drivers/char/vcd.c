// SPDX-License-Identifier: GPL-2.0
/*
 * driver for Vincent's Char Device
 *
 * Author: Vincent Hu <vincent.guohua.hu@gmail.com>
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/cdev.h>

#define DEVICE_NAME "v_c_device"

static int __init vcd_init(void)
{
    pr_info("vcd: module loaded\n");
    return 0;
}

static void __exit vcd_exit(void)
{
    pr_info("vdc: module unloaded\n");
}

module_init(vcd_init);
module_exit(vcd_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Driver Module for Vincent's Character Device");
