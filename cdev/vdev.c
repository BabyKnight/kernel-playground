#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/overflow.h>

#define DEVICE_NAME "virtual_c_device"

#define BUFFER_SIZE 256


static dev_t vdev_num;
static struct cdev vdev_cdev;

static struct class *vdev_class;
static struct device *vdev_device;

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

	if (count == 0)
		return count;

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

static ssize_t vdev_read(struct file *file, char __user *buff, size_t count, loff_t *ppos)
{
	unsigned long ret;

	pr_info("vdev: read data from device\n");

	/* Validate file position */
	if (*ppos < 0) {
		return -EINVAL;
	}

	/* check EOF */
	if (*ppos >= vdev_data_size){
		pr_info("vdev: read 0 byte, EOF\n");
		return 0;
	}

	/* Limit the read size */
	if (count > vdev_data_size - *ppos)
		count = vdev_data_size - *ppos;

	/* Copy data to userspace */
	ret = copy_to_user(buff, vdev_buffer + *ppos, count);

	if (ret)
		return -EFAULT;

	*ppos += count;

	pr_info("vdev: read %zu bytes, total data size: %zu bytes\n", count, vdev_data_size);

	return count;
}

static loff_t vdev_llseek(struct file *file, loff_t offset, int whence)
{
	loff_t new_pos;

	pr_info("vdev: lseek called\n");
	switch(whence) {
	case SEEK_SET:
		new_pos = offset;
		break;

	case SEEK_CUR:
		// new_pos = file->f_pos + offset;
		if (check_add_overflow(file->f_pos, offset, &new_pos))
			return -EOVERFLOW;
		break;

	case  SEEK_END:
		// new_pos = vdev_data_size + offset;
		if (check_add_overflow((loff_t)vdev_data_size, offset, &new_pos))
			return -EOVERFLOW;
		break;

	default:
		return -EINVAL;
	}

	if (new_pos < 0 || new_pos > BUFFER_SIZE)
		return -EINVAL;

	// file->f_pos = new_pos;
	vfs_setpos(file, new_pos, BUFFER_SIZE);

	return new_pos;
}

/* Define file_operations */
static const struct file_operations vdev_fops = {
	.owner = THIS_MODULE,
	.open = vdev_open,
	.release = vdev_release,
	.write = vdev_write,
	.read = vdev_read,
	.llseek = vdev_llseek,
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

	/* 4. Create class */
	vdev_class = class_create("vdev_class");
	if (IS_ERR(vdev_class)) {
		ret = PTR_ERR(vdev_class);
		cdev_del(&vdev_cdev);
		unregister_chrdev_region(vdev_num, 1);

		return ret;
	}

	/* 5. Create device */
	vdev_device = device_create(vdev_class, NULL, vdev_num, NULL, DEVICE_NAME);
	if (IS_ERR(vdev_device)) {
		ret = PTR_ERR(vdev_device);
		class_destroy(vdev_class);
		cdev_del(&vdev_cdev);
		unregister_chrdev_region(vdev_num, 1);

		return ret;
	}

	pr_info("vdev: module initialized\n");

	return 0;
}

static void __exit vdev_exit(void)
{
	/* Destroy device */
	device_destroy(vdev_class, vdev_device->devt);

	/* Destroy class */
	class_destroy(vdev_class);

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
