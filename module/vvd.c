#include <linux/module.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/kernel.h>

static int vvd_probe(struct platform_device *pdev)
{
	pr_info("vvd_probe: called for %s\n", pdev->name);

	return 0;
}


static void vvd_remove(struct platform_device *pdev)
{
	pr_info("vvd_remove: called\n");
}

static struct platform_driver vvd_driver = {
	.probe = vvd_probe,
	.remove = vvd_remove,
	.driver = {
		.name = "vincent-virtual-device", /* Must exactly matches the device name */
	},
};

static struct platform_device *v_pdev;

static int __init vvd_init(void)
{
	int ret;

	pr_info("vvd_init: Driver init\n");

	v_pdev = platform_device_register_simple("vincent-virtual-device", -1, NULL, 0);
	if(IS_ERR(v_pdev))
		return PTR_ERR(v_pdev);

	ret = platform_driver_register(&vvd_driver);
	if (ret) {
		platform_device_unregister(v_pdev);
		return ret;
	}

	pr_info("vvd_init: Done\n");
	return 0;
}


static void __exit vvd_exit(void)
{
	platform_driver_unregister(&vvd_driver); /* will triger remove*/
	platform_device_unregister(v_pdev);
}


module_init(vvd_init);
module_exit(vvd_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Platform driver + fake device demo");
