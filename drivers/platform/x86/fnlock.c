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
#include <linux/pm_runtime.h>
#include <linux/delay.h>
#include <linux/dmi.h>
#include <linux/acpi.h>

#define FNLOCK_DEVICE_NAME "fnlock"
#define FNLOCK_AUTOSUSPEND_DELAY_MS 10000

enum fnlock_state {
	FNLOCK_DISABLED = 0,
	FNLOCK_ENABLED,
};

/* Device private data */
struct fnlock_data {
	enum fnlock_state state;
	struct mutex lock;
	/* System Sleep PM state */
	bool suspended;
};

/* ACPI Method Helper */

/* acpi namespace path helper */
static void fnlock_print_acpi_dev_info(struct device *dev)
{
	struct acpi_device *adev;
	struct acpi_buffer buffer = {
		.length = ACPI_ALLOCATE_BUFFER,
		.pointer = NULL,
	};
	const char *hid;
	const char *uid;
	acpi_status status;
	acpi_handle handle;

	/* Get ACPI companion */
	adev = ACPI_COMPANION(dev);
	if (!adev) {
		dev_err(dev, "No ACPI companion found\n");
		return; // -ENODEV
	}

	/* Get ACPI HID */
	hid = acpi_device_hid(adev);
	dev_info(dev, "ACPI HID: %s\n", hid ? hid : "(none)");

	/* Get ACPI UID */
	uid = acpi_device_uid(adev);
	dev_info(dev, "ACPI UID: %s\n", uid ? uid : "(none)");

	/* Get ACPI handle */
	handle = ACPI_HANDLE(dev);

	if (handle) {
		dev_info(dev, "ACPI Handle: %p\n", handle);

		/* Get ACPI Path */
		status = acpi_get_name(handle, ACPI_FULL_PATHNAME, &buffer);
		if (ACPI_FAILURE(status)) {
			dev_err(dev, "Failed to get ACPI device path\n");
			return;
		}
		dev_info(dev, "ACPI Path: %s\n", (char *)buffer.pointer);
		// kfree(buffer.pointer);
		ACPI_FREE(buffer.pointer);
	}
}

/* call acpi method to get fnlock status */
static int fnlock_get_status(struct device *dev, int *hw_state)
{
	union acpi_object output;
	struct acpi_buffer result = {
		.length = sizeof(output),
		.pointer = &output,
	};
	acpi_status status;
	acpi_handle handle;

	handle = ACPI_HANDLE(dev);
	if (!handle)
		return -EINVAL;

	status = acpi_evaluate_object(handle, "GFNK", NULL, &result);

	if (ACPI_FAILURE(status)) {
		dev_err(dev, "Failed to execute ACPI method GFNK: 0x%x\n", status);
		return -EIO;
	}

	if (output.type != ACPI_TYPE_INTEGER) {
		dev_err(dev, "GFNK method returned non-integer object\n");
		return -EINVAL;
	}

	*hw_state = output.integer.value;
	dev_info(dev, "GFNK method returned: %d\n", *hw_state);

	return 0;
}

/* call acpi method to set fnlock status */
static int fnlock_set_status(struct device *dev, unsigned long long input_value)
{
	acpi_status status;
	acpi_handle handle;

	union acpi_object arg;
	struct acpi_object_list input;
	struct acpi_buffer output = {
		.length = ACPI_ALLOCATE_BUFFER,
		.pointer = NULL,
	};

	arg.type = ACPI_TYPE_INTEGER;
	arg.integer.value = input_value;

	input.count = 1;
	input.pointer = &arg;

	if (input_value > 1)
		return -EINVAL;

	handle = ACPI_HANDLE(dev);
	if (!handle)
		return -EINVAL;

	status = acpi_evaluate_object(handle, "SFNK", &input, &output);

	if (ACPI_FAILURE(status))
		return status;

	if (!output.pointer)
		return AE_NULL_OBJECT;

	ACPI_FREE(output.pointer);

	dev_info(dev, "SFNK method to update HW state successful: %llu\n", input_value);

	return AE_OK;
}

/* Runtime PM helper */
static int fnlock_runtime_get(struct device *dev)
{
	int ret;

	ret = pm_runtime_resume_and_get(dev);

	if (ret < 0) {
		dev_err(dev, "Failed to resume device: %d\n", ret);
		return ret;
	}

	return 0;
}

static void fnlock_runtime_put(struct device *dev)
{
	pm_runtime_mark_last_busy(dev);
	pm_runtime_put_autosuspend(dev);
}

/* Sysfs callbacks */
static ssize_t current_value_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	/* Keep the state in driver data sync with hw state
	 * and only query driver data when getting state
	 */
	struct fnlock_data *data = dev_get_drvdata(dev);
	ssize_t ret;

	ret = fnlock_runtime_get(dev);
	if (ret < 0)
		return ret;

	mutex_lock(&data->lock);

	ret = sysfs_emit(buf, "%s\n", data->state == FNLOCK_ENABLED ? "Enabled" : "Disabled");

	mutex_unlock(&data->lock);

	fnlock_runtime_put(dev);

	return ret;
}

static ssize_t current_value_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct fnlock_data *data = dev_get_drvdata(dev);
	int ret;
	enum fnlock_state current_state;

	ret = fnlock_runtime_get(dev);
	if (ret < 0)
		return ret;

	mutex_lock(&data->lock);

	if (data->suspended) {
		mutex_unlock(&data->lock);
		fnlock_runtime_put(dev);
		return -EBUSY;
	}

	current_state = data->state;

	if (sysfs_streq(buf, "Enabled")) {
		/* Do nothing if alreay in the same state in driver data */
		if (data->state == FNLOCK_ENABLED) {
			dev_info(dev, "Nothing to do. FnLock state in driver data alreay: Enabled.\n");
			return 0;
		}
		ret = fnlock_set_status(dev,  1);
		if (ret)
			return ret;
		/* Only update driver data when ACPI update HW state success */
		data->state = FNLOCK_ENABLED;
	} else if (sysfs_streq(buf, "Disabled")) {
		if (data->state == FNLOCK_DISABLED) {
			dev_info(dev, "Nothing to do. FnLock state in driver data alreay: Disabled.\n");
			return 0;
		}
		ret = fnlock_set_status(dev,  0);
		if (ret)
			return ret;
		data->state = FNLOCK_DISABLED;
	} else {
		mutex_unlock(&data->lock);
		fnlock_runtime_put(dev);
		return -EINVAL;
	}

	mutex_unlock(&data->lock);

	dev_info(dev, "Fn Lock: %s\n", data->state == FNLOCK_ENABLED ? "Enabled" : "Disabled");

	fnlock_runtime_put(dev);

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

static ssize_t runtime_status_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%s\n", pm_runtime_status_suspended(dev) ? "Suspended" : "Active");
}

static ssize_t runtime_control_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	int ret;

	if (sysfs_streq(buf, "suspend")) {
		ret = pm_runtime_suspend(dev);
	} else if (sysfs_streq(buf, "resume")) {
		ret = pm_runtime_resume(dev);
	} else {
		return -EINVAL;
	}

	if (ret < 0) {
		dev_err(dev, "Runtime PM operation failed: %d\n", ret);
		return ret;
	}

	return count;
}

/* Simulate hardware access and work */
static ssize_t work_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
	struct fnlock_data *data = dev_get_drvdata(dev);
	int ret;

	if (!sysfs_streq(buf, "1"))
		return -EINVAL;

	/* 1. Resume device and acquire usage reference */
	ret = pm_runtime_resume_and_get(dev);
	if (ret < 0)
		return ret;

	/* 2. Simulate device operation */
	mutex_lock(&data->lock);
	dev_info(dev, "Device is working\n");
	mutex_unlock(&data->lock);

	/* 3. Simulate hardware access */
	msleep(1000);
	mutex_lock(&data->lock);
	dev_info(dev, "Device work complete\n");
	mutex_unlock(&data->lock);

	/* 4. Mark last busy time */
	/* 5. Release usage reference and schedule autosuspend */
	fnlock_runtime_put(dev);

	return count;
}

/* Sysfs attributes */
static DEVICE_ATTR_RW(current_value);
static DEVICE_ATTR_RO(available_value);
static DEVICE_ATTR_RO(pm_state);
static DEVICE_ATTR_RO(runtime_status);
static DEVICE_ATTR_WO(runtime_control);
static DEVICE_ATTR_WO(work);

static struct attribute *fnlock_attrs[] = {
	&dev_attr_current_value.attr,
	&dev_attr_available_value.attr,
	&dev_attr_pm_state.attr,
	&dev_attr_runtime_status.attr,
	&dev_attr_runtime_control.attr,
	&dev_attr_work.attr,
	NULL,
};

ATTRIBUTE_GROUPS(fnlock);



/* Probe */
static int fnlock_probe(struct platform_device *pdev)
{
	struct fnlock_data *data;
	int hw_state;
	int ret;

	dev_info(&pdev->dev, "probe: ACPI matched FnLock device: %s\n", dev_name(&pdev->dev));
	dev_info(&pdev->dev, "probe: fnlock driver start probe\n");

	/* Print ACPI device info */
	fnlock_print_acpi_dev_info(&pdev->dev);

	/* Get initial HW status by executing ACPI AML method: GFNK*/
	dev_info(&pdev->dev, "probe: Get initial HW status and initialize driver data\n");
	ret = fnlock_get_status(&pdev->dev, &hw_state);
	if (ret) {
		/* If get HW init status failed, set the default HW state as Enabled */
		ret = fnlock_set_status(&pdev->dev,  1);
		if (ret)
			return ret;
		hw_state = FNLOCK_ENABLED;
	}

	/* Init status in driver data */
	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	// data->state = FNLOCK_DISABLED;
	data->state = hw_state;
	data->suspended = false;
	mutex_init(&data->lock);

	platform_set_drvdata(pdev, data);

	/*
	 * Initialize Runtime PM state
	 * The device starts in the active state
	 */
	ret = pm_runtime_set_active(&pdev->dev);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to set rumtime PM active: %d\n", ret);
		platform_set_drvdata(pdev, NULL);
		return ret;
	}

	/* allow auto runtime suspend after idle 10000ms */
	pm_runtime_set_autosuspend_delay(&pdev->dev, FNLOCK_AUTOSUSPEND_DELAY_MS);
	pm_runtime_use_autosuspend(&pdev->dev);

	pm_runtime_enable(&pdev->dev);

	pm_runtime_mark_last_busy(&pdev->dev);
	pm_runtime_put_autosuspend(&pdev->dev);

	dev_info(&pdev->dev, "probe: probe complete, Fn Lock device initialized\n");

	return 0;
}

/* Remove */
static void fnlock_remove(struct platform_device *pdev)
{
	struct fnlock_data *data = platform_get_drvdata(pdev);

	dev_info(&pdev->dev, "remove: removing device\n");

	/* Disable rumtime PM in Framework */
	pm_runtime_get_sync(&pdev->dev);
	pm_runtime_disable(&pdev->dev);
	pm_runtime_put_noidle(&pdev->dev);

	/* clean data */
	platform_set_drvdata(pdev, NULL);

	if (data) {
		mutex_destroy(&data->lock);
	}

	dev_info(&pdev->dev, "remove: device removed\n");
}

/* Shutdown */
static void fnlock_shutdown(struct platform_device *pdev)
{
	struct fnlock_data *data = platform_get_drvdata(pdev);

	dev_info(&pdev->dev, "shutdown: preparing device for shutdown\n");

	if (data) {
		dev_info(&pdev->dev, "shutdown: current value is %s\n", data->state == FNLOCK_ENABLED ? "Enabled" : "Disabled");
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

/* Runtime PM: Suspend */
static int fnlock_runtime_suspend(struct device *dev)
{
	struct fnlock_data *data = dev_get_drvdata(dev);

	dev_info(dev, "Runtime suspend\n");

	mutex_lock(&data->lock);
	/*
	 * Saving device state
	 * before entering low-power mode
	 */
	mutex_unlock(&data->lock);

	return 0;
}

/* Runtime PM: Resume */
static int fnlock_runtime_resume(struct device *dev)
{
	struct fnlock_data *data = dev_get_drvdata(dev);

	dev_info(dev, "Runtime resume\n");

	mutex_lock(&data->lock);
	/*
	 * Restoring device state
	 * after leaving low-power mode
	 */
	mutex_unlock(&data->lock);

	return 0;
}

/* Power management operations */
static const struct dev_pm_ops fnlock_pm_ops = {
	/* System Sleep PM */
	.suspend = fnlock_suspend,
	.resume = fnlock_resume,

	/* Runtime PM */
	.runtime_suspend = fnlock_runtime_suspend,
	.runtime_resume = fnlock_runtime_resume,
};

static const struct acpi_device_id fnlock_acpi_match[] = {
	{ "VFNK0001", 0 },
	{  }
};

MODULE_DEVICE_TABLE(acpi, fnlock_acpi_match);

static const struct dmi_system_id fnlock_dmi_table[] = {
	{
		.ident = "Dell XPS 14 DA14260",
		.matches = {
			DMI_MATCH(DMI_SYS_VENDOR, "Dell Inc."),
			DMI_MATCH(DMI_PRODUCT_NAME, "XPS 14 DA14260"),
		},
	},
	{}
};

/* Platform Driver */
static struct platform_driver fnlock_driver = {
	.probe = fnlock_probe,
	.remove = fnlock_remove,
	.shutdown = fnlock_shutdown,

	.driver = {
		.name = FNLOCK_DEVICE_NAME,
		.acpi_match_table = fnlock_acpi_match,
		/* enable sysfs interface */
		.dev_groups = fnlock_groups,
		.pm = &fnlock_pm_ops,
	},
};

static int __init fnlock_init(void)
{
	int ret;

	if (!dmi_check_system(fnlock_dmi_table)) {
		pr_info("Not a Dell XPS system, driver will not initialize\n");
		return -ENODEV;
	}

	pr_info("Dell system (XPS 14 DA14260) detected!\n");

	ret = platform_driver_register(&fnlock_driver);
	if (ret)
		return ret;

	pr_info("Registering fnlock platform driver\n");
	return 0;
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
MODULE_DESCRIPTION("Fn Lock Platform Driver for Dell system");
