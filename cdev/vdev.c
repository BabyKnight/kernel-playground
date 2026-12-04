#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>

#define DEVICE_NAME "virtual_c_device"

#define BUFFER_SIZE 256


static dev_t vdev_num;
static struct cdev vdev_cdev;

static char vdev_buffer[BUFFER_SIZE];
static size_t vdev_data_size;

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

static ssize_t vdev_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	unsigned long ret;

	pr_info("vdev: write data to device\n");

	/* validate file position */
	if (*ppos < 0)
		return -EINVAL;

	/* Check whether the buffer is already full */
	if (*ppos >= BUFFER_SIZE)
		return -ENOSPC;

	/* Limit the write size */
	if (count > BUFFER_SIZE - *ppos)
		count = BUFFER_SIZE - *ppos;

	/* Copy data from user space */
	ret = copy_from_user(vdev_buffer + *ppos, buf, count);

	if (ret) {
		return -EFAULT;
	}

	/* Update file position */
	*ppos += count;

	/* Update the valid data size*/
	if (*ppos > vdev_data_size)
		vdev_data_size = *ppos;

	pr_info("vdev: wrote %zu bytes, total data size: %zu\n", count, vdev_data_size);

	return count;
}

/* Define file_operations */
static const struct file_operations vdev_fops = {
	.owner = THIS_MODULE,
	.open = vdev_open,
	.release = vdev_release,
	.write = vdev_write,
};

static int __init vdev_init(void)
{
	int ret;
	int major;
	int minor;

	/* 1. Dynamicly allocate the device number */
	ret = alloc_chrdev_region(&vdev_num, 0, 1, DEVICE_NAME);
	if (ret)
		return ret;

	major = MAJOR(vdev_num);
	minor = MINOR(vdev_num);

	pr_info("vdev: allocated device number %d :  %d\n", major, minor);

	/* 2. Initial cdev with defined file_operations */
	cdev_init(&vdev_cdev, &vdev_fops);

	/* 3. Register cdev into the kernel character device subsystem */
	ret = cdev_add(&vdev_cdev, vdev_num, 1);
	if (ret) {
		/* unregister the device from kernel is add cdev failed */
		unregister_chrdev_region(vdev_num, 1);
		return ret;
	}

	pr_info("vdev: module initialized\n");

	return 0;
}

static void __exit vdev_exit(void)
{
	/* Delete the device */
	cdev_del(&vdev_cdev);

	/* unregister the device form kernel character device subsystem */
	unregister_chrdev_region(vdev_num, 1);

	pr_info("vdev: module removed\n");
}

module_init(vdev_init);
module_exit(vdev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Vincent's Virtual Character Device Driver");
