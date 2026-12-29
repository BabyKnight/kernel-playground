// SPDX-License-Identifier: GPL-2.0
/*
 * Drvier for Fn-lock platform device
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
#include <linux/pm.h>

#define FNLOCK_DEVICE_NAME "fnlock"

enum fnlock_state {
	FNLOCK_DISABLED = 0,
	FNLOCK_ENABLED,
};

/* Device private data */
struct fnlock_data {
	enum fnlock_state state;
	struct mutex lock;
	bool suspended;
};

/* Sysfs callbacks */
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

	if (data->suspended) {
		mutex_unlock(&data->lock);
		return -EBUSY;
	}

	data->state = new_state;

	mutex_unlock(&data->lock);

	dev_info(dev, "Fn Lock: %s\n", new_state == FNLOCK_ENABLED ? "Enabled" : "Disabled");

	return count;
}

static ssize_t available_value_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "Enabled Disabled\n");
}

static ssize_t pm_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct fnlock_data *data = dev_get_drvdata(dev);
	ssize_t ret;

	mutex_lock(&data->lock);

	ret = sysfs_emit(buf, "%s\n", data->suspended ? "Suspended" : "Active");

	mutex_unlock(&data->lock);

	return ret;
}

/* Sysfs attributes */
static DEVICE_ATTR_RW(current_value);
static DEVICE_ATTR_RO(available_value);
static DEVICE_ATTR_RO(pm_state);

static struct attribute *fnlock_attrs[] = {
	&dev_attr_current_value.attr,
	&dev_attr_available_value.attr,
	&dev_attr_pm_state.attr,
	NULL,
};

ATTRIBUTE_GROUPS(fnlock);

/* Probe */
static int fnlock_probe(struct platform_device *pdev)
{
	struct fnlock_data *data;

	dev_info(&pdev->dev, "probe: fnlock driver start probe\n");

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->state = FNLOCK_DISABLED;
	data->suspended = false;
	mutex_init(&data->lock);

	platform_set_drvdata(pdev, data);
	dev_info(&pdev->dev, "probe: Fn Lock device initialized\n");

	return 0;
}

/* Remove */
static void fnlock_remove(struct platform_device *pdev)
{
	struct fnlock_data *data = platform_get_drvdata(pdev);

	dev_info(&pdev->dev, "remove: removing device\n");

	if (data) {
		mutex_lock(&data->lock);
		data->state = FNLOCK_DISABLED;
		mutex_unlock(&data->lock);
	}

	// clean data
	platform_set_drvdata(pdev, NULL);

	dev_info(&pdev->dev, "remove: device removed\n");
}

/* Shutdown */
static void fnlock_shutdown(struct platform_device *pdev)
{
	struct fnlock_data *data = platform_get_drvdata(pdev);

	dev_info(&pdev->dev, "shutdown: preparing device for shutdown\n");

	if (data) {
		mutex_lock(&data->lock);
		data->state = FNLOCK_DISABLED;
		mutex_unlock(&data->lock);
	}

	dev_info(&pdev->dev, "shutdown: device is now disabled and ready for shutdown\n");
}

/* System sleep: Suspend */
static int fnlock_suspend(struct device *dev)
{
	struct fnlock_data *data = dev_get_drvdata(dev);

	dev_info(dev, "PM: suspend started\n");

	mutex_lock(&data->lock);
	data->suspended = true;
	mutex_unlock(&data->lock);

	dev_info(dev, "PM: device suspended\n");

	return 0;
}

/* System sleep: Resume */
static int fnlock_resume(struct device *dev)
{
	struct fnlock_data *data = dev_get_drvdata(dev);

	dev_info(dev, "PM； resume started\n");

	mutex_lock(&data->lock);
	data->suspended = false;
	mutex_unlock(&data->lock);

	dev_info(dev, "PM: device resumed\n");

	return 0;
}

/* Power management operations */
static const struct dev_pm_ops fnlock_pm_ops = {
	.suspend = fnlock_suspend,
	.resume = fnlock_resume,
};

/* Platform Driver */
static struct platform_driver fnlock_driver = {
	.probe = fnlock_probe,
	.remove = fnlock_remove,
	.shutdown = fnlock_shutdown,

	.driver = {
		.name = FNLOCK_DEVICE_NAME,
		.dev_groups = fnlock_groups,
		.pm = &fnlock_pm_ops,
	},
};

static int __init fnlock_init(void)
{
	pr_info("Registering fnlock platform driver\n");

	return platform_driver_register(&fnlock_driver);
}

static void __exit fnlock_exit(void)
{
	platform_driver_unregister(&fnlock_driver);
	pr_info("fnlock driver unregistered\n");
}

module_init(fnlock_init);
module_exit(fnlock_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Virtual Fn Lock Platform Driver");
