
#include <linux/module.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/irq_sim.h>
#include <linux/irqdomain.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/string.h>

static struct platform_device *vtd_pdev;
static struct irq_domain *sim_domain;
static unsigned int sim_virq;

static ssize_t fire_store(struct device *dev,
                          struct device_attribute *attr,
                          const char *buf,
                          size_t count)
{
    bool v;
    int ret;

    if (kstrtobool(buf, &v))
        return -EINVAL;

    if (v) {
        ret = irq_set_irqchip_state(
            sim_virq,
            IRQCHIP_STATE_PENDING,
            true
        );

        if (ret) {
            pr_err("vtd_dev: failed to trigger IRQ: %d\n", ret);
            return ret;
        }

        pr_info("vtd_dev: IRQ %u triggered\n", sim_virq);
    }

    return count;
}

static DEVICE_ATTR_WO(fire);

static int __init vtd_init(void)
{
    struct resource res = {
        .flags = IORESOURCE_IRQ,
    };

    int ret;

    /* 1. Create IRQ simulation domain with one IRQ */
    sim_domain = irq_domain_create_sim(NULL, 1);

    if (IS_ERR(sim_domain))
        return PTR_ERR(sim_domain);

    /* 2. Create mapping: hwirq 0 -> Linux virq */
    sim_virq = irq_create_mapping(sim_domain, 0);

    if (!sim_virq) {
        pr_err("vtd_dev: failed to create IRQ mapping\n");
        ret = -EINVAL;
        goto err_domain;
    }

    /* 3. Create a platform device with IRQ resource */
    res.start = sim_virq;
    res.end = sim_virq;

    vtd_pdev = platform_device_register_simple(
        "vincent-test-device",
        -1,
        &res,
        1
    );

    if (IS_ERR(vtd_pdev)) {
        ret = PTR_ERR(vtd_pdev);
        goto err_domain;
    }

    /* 4. Create sysfs attribute */
    ret = device_create_file(&vtd_pdev->dev, &dev_attr_fire);

    if (ret)
        goto err_pdev;

    pr_info(
        "vtd_dev: virq=%u\n"
        "Write 1 to /sys/devices/platform/vincent-test-device/fire\n",
        sim_virq
    );

    return 0;

err_pdev:
    platform_device_unregister(vtd_pdev);

err_domain:
    irq_domain_remove_sim(sim_domain);
    return ret;
}

static void __exit vtd_exit(void)
{
    /* Remove device first, so consumer driver can release its IRQ */
    device_remove_file(&vtd_pdev->dev, &dev_attr_fire);

    platform_device_unregister(vtd_pdev);

    /* Remove IRQ simulation domain */
    irq_domain_remove_sim(sim_domain);

    pr_info("vtd_dev: unloaded\n");
}

module_init(vtd_init);
module_exit(vtd_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Virtual Vincent Test Device and IRQ Trigger");
