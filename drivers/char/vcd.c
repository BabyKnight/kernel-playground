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

#define DEVICE_NAME "vcdevice"

static dev_t v_cdev_num;
static struct cdev v_cdev;

static struct class *v_cdev_class;
static struct device *v_cdev_device;


static int vcdev_open(struct inode *inode, struct file *file)
{
	pr_info("vcd: device opened\n");
	return 0;
}

static int vcdev_release(struct inode *inode, struct file *file)
{
	pr_info("vdc: device released\n");
	return 0;
}

static ssize_t vcdev_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
{
	pr_info("vcd: read data from device\n");
	return 0;
}

static ssize_t vcdev_write(struct file *file, const char __user *buf, size_t count, loff_t *offset)
{
	pr_info("vcd: write data to device\n");
	return 0;
}


static const struct file_operations vcdev_fops = {
	.owner =  THIS_MODULE,
	.open = vcdev_open,
	.release = vcdev_release,
	.read = vcdev_read,
	.write = vcdev_write,
};


static int __init vcd_init(void)
{
	int ret;

	/* 1. Allocate device number */
	ret = alloc_chrdev_region(&v_cdev_num, 0, 1, DEVICE_NAME);
	if (ret)
		return ret;

	/* 2. Initialize cdev with defined file_operations */
	cdev_init(&v_cdev, &vcdev_fops);
	v_cdev.owner = THIS_MODULE;

	/* 3. Register cdev into the kernel character device subsystem */
	ret = cdev_add(&v_cdev, v_cdev_num, 1);
	if (ret){
		/* unregister the device from kernel is add cdev failed */
		goto err_unregister;
	}
	pr_info("vcd: register cdev into kernel character device subsystem complete\n");

	/* 4. Create device class */
	v_cdev_class = class_create(DEVICE_NAME);
	if (IS_ERR(v_cdev_class)) {
		ret = PTR_ERR(v_cdev_class);
		goto err_cdev;
	}

	/* 5. Create device node */
	v_cdev_device = device_create(v_cdev_class, NULL, v_cdev_num, NULL, DEVICE_NAME);
	if (IS_ERR(v_cdev_device)) {
		ret = PTR_ERR(v_cdev_device);
		goto err_class;
	}

	pr_info("vcd: registered major= %d: minor=%d\n", MAJOR(v_cdev_num), MINOR(v_cdev_num));

    return 0;

err_class:
	class_destroy(v_cdev_class);

err_cdev:
	cdev_del(&v_cdev);

err_unregister:
	unregister_chrdev_region(v_cdev_num, 1);

	return ret;
}

static void __exit vcd_exit(void)
{
	/* Destroy device */
	device_destroy(v_cdev_class, v_cdev_num);

	/* Destroy class */
	class_destroy(v_cdev_class);

	/* Delete character device */
	cdev_del(&v_cdev);

	/* unregister the device from kernel character device subsystem */
	unregister_chrdev_region(v_cdev_num, 1);

    pr_info("vdc: module unloaded\n");
}

module_init(vcd_init);
module_exit(vcd_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Driver Module for Vincent's Character Device");
