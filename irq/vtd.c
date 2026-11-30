#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include "vtd.h"


struct vt_dev {
	int irq;
	unsigned long count;
};


static int hello_count;


void hello(const char *msg)
{
	hello_count++;
	pr_info("Hello %s (call #%d)\n", msg, hello_count);
}

static irqreturn_t vt_irq(int irq, void *dev_id)
{
	struct vt_dev *d = dev_id;

	d->count++;

	pr_info("vt_irq: irq=%d, count=%lu\n", irq, d->count);
	return IRQ_HANDLED;
}

static int vtd_probe(struct platform_device *pdev)
{
	struct vt_dev *d;
	int ret;

	d = devm_kzalloc(&pdev->dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;

	d->irq = platform_get_irq(pdev, 0);
	if (d->irq < 0)
		return d->irq;

	ret = devm_request_irq(&pdev->dev, d->irq, vt_irq, 0, "vt-demo-irq", d);
	if (ret) {
		dev_err(&pdev->dev, "request_irq failed: %d\n", ret);
		return ret;
	}

	platform_set_drvdata(pdev, d);
	dev_info(&pdev->dev, "probed, irq=%d\n", d->irq);
	return 0;
}


static void vtd_remove(struct platform_device *pdev)
{
	dev_info(&pdev->dev, "removed\n");
}


static struct platform_driver vtd_driver = {
	.probe = vtd_probe,
	.remove = vtd_remove,
	.driver = {
		.name = "vincent-test-device"
	},

};


/* Use module_platform_driver auto handel module init and exit
 1. will call platform_driver_register() when module load
 2. will call platform_driver_unregister() when module remove */
module_platform_driver(vtd_driver);


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Vincent Test Device driver");
