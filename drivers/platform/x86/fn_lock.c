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
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>

enum fnlock_state {
	FNLOCK_DISABLED = 0,
	FNLOCK_ENABLED,
};

struct fnlock_data {
	enum fnlock_state state;
	struct mutex lock;
};

static ssize_t current_value_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct fnlock_data *data = dev_get_drvdata(dev);
	ssize_t ret;

	mutex_lock(&data->lock);

	ret = sysfs_emit(buf, "%s\n", data->state == FNLOCK_ENABLED ? "Enabled" : "Disabled");

	mutex_unlock(&data->lock);
	return ret;
}

static ssize_t current_value_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct fnlock_data *data = dev_get_drvdata(dev);
	enum fnlock_state new_state;

	if (sysfs_streq(buf, "Enabled"))
		new_state = FNLOCK_ENABLED;
	else if (sysfs_streq(buf, "Disabled"))
		new_state = FNLOCK_DISABLED;
	else
		return -EINVAL;

	mutex_lock(&data->lock);

	data->state = new_state;

	mutex_unlock(&data->lock);

	dev_info(dev, "Fn Lock: %s\n", new_state == FNLOCK_ENABLED ? "Enabled" : "Disabled");

	return count;
}

static ssize_t available_value_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "Enabled Disabled\n");
}

static DEVICE_ATTR_RW(current_value);
static DEVICE_ATTR_RO(available_value);


static struct attribute *fnlock_attrs[] = {
	&dev_attr_current_value.attr,
	&dev_attr_available_value.attr,
	NULL,
};

ATTRIBUTE_GROUPS(fnlock);

static int fnlock_probe(struct platform_device *pdev)
{
	struct fnlock_data *data;

	dev_info(&pdev->dev, "fnlock start probe\n");

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->state = FNLOCK_DISABLED;
	mutex_init(&data->lock);

	platform_set_drvdata(pdev, data);
	dev_info(&pdev->dev, "Fn Lock device initialized\n");

	return 0;
}

static struct platform_driver fnlock_driver = {
	.probe = fnlock_probe,
	.driver = {
		.name = "fnlock",
		.dev_groups = fnlock_groups,
	},
};

static struct platform_device *fnlock_device;

static int __init fnlock_init(void)
{
	int ret;

	ret = platform_driver_register(&fnlock_driver);
	if (ret)
		return ret;

	fnlock_device = platform_device_register_simple(
			"fnlock", PLATFORM_DEVID_NONE, NULL, 0);

	if (IS_ERR(fnlock_device)) {
		ret = PTR_ERR(fnlock_device);
		platform_driver_unregister(&fnlock_driver);
		return ret;
	}

	pr_info("fnlock driver registered\n");
	return 0;
}

static void __exit fnlock_exit(void)
{
	platform_device_unregister(fnlock_device);
	platform_driver_unregister(&fnlock_driver);
	pr_info("fnlock driver unregistered\n");
}

module_init(fnlock_init);
module_exit(fnlock_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Virtual Fn Lock Platform Driver");
