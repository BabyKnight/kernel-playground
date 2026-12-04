#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>

#define DEVICE_NAME "virtual_c_device"


static dev_t vdev_num;
static struct cdev vdev_cdev;

static int vdev_open(struct inode *inode, struct file *file)
{
	pr_info("vdev: device opened\n");

	return 0;
}

static int vdev_release(struct inode *inode, struct file *file)
{
	pr_info("vdev: device released\n");

	return 0;
}

/* Define file_operations */
static const struct file_operations vdev_fops = {
	.owner = THIS_MODULE,
	.open = vdev_open,
	.release = vdev_release,
};

static int __init vdev_init(void)
{
	int ret;

	pr_info("vdev: module initialized\n");

	return 0;
}

static void __exit vdev_exit(void)
{
	pr_info("vdev: module removed\n");
}

module_init(vdev_init);
module_exit(vdev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Vincent's Virtual Character Device Driver");
