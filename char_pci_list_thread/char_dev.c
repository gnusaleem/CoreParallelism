#include <linux/module.h>
#include <linux/kthread.h>
#include <linux/cdev.h>
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#include <linux/uaccess.h>
#include <linux/fs.h>

#define MAX_BUF 100
#define DEVICE_NAME "my_dev"

static struct class *my_cls;
typedef struct my_drv {
	struct cdev my_cdev;
	struct device *my_dev;
	dev_t dev_num;
	char kbuf[MAX_BUF];
}drv_t;

struct my_drv *g_drv;

static int my_open(struct inode *inodep, struct file *fp) {
	pr_info("Device is opened\n");
	drv_t *drv = container_of(inodep->i_cdev, drv_t, my_cdev);
	fp->private_data = drv;
	return 0;
}

static int my_rel(struct inode *inodep, struct file *fp) {
	pr_info("Device is released\n");
	return 0;
}

static ssize_t my_read(struct file *fp, char __user *buf, size_t len, loff_t *off) {
	drv_t *drv = fp->private_data;
	if (len > MAX_BUF) {
		len = MAX_BUF;
	}

	if (copy_to_user(buf, drv->kbuf, len))
		return -EFAULT;

	return len;
}

static ssize_t my_write(struct file *fp, const char __user *buf, size_t len, loff_t *off) {
	drv_t *drv  = fp->private_data;;

	if (copy_from_user(drv->kbuf, buf, len)) {
		return -EFAULT;
	}

	return len;
}

static struct file_operations fops = {
				      .owner = THIS_MODULE,
				      .read = my_read,
				      .write = my_write,
				      .open = my_open,
				      .release = my_rel,
};

static int __init char_init(void) {
	int ret;
	// Allocate memory dynamically in kernel heap
	g_drv = kzalloc(sizeof(drv_t), GFP_KERNEL);
	if (!g_drv)
		return -ENOMEM;

	ret = alloc_chrdev_region(&g_drv->dev_num, 0, 1, DEVICE_NAME);
	if (ret < 0)
		goto free_drv;

	cdev_init(&g_drv->my_cdev, &fops);
	ret = cdev_add(&g_drv->my_cdev, g_drv->dev_num, 1);
	if (ret < 0)
		goto unreg_region;

	my_cls = class_create(THIS_MODULE, DEVICE_NAME);
	if (IS_ERR(my_cls)) {
		ret = PTR_ERR(my_cls);
		goto del_cdev;
	}

	g_drv->my_dev = device_create(my_cls, NULL, g_drv->dev_num, NULL, DEVICE_NAME);
	if (IS_ERR(g_drv->my_dev)) {
		ret = PTR_ERR(g_drv->my_dev);
		goto destroy_class;
	}

	pr_info("Character Driver Initialized MAJOR = %d, /dev/%s\n", MAJOR(g_drv->dev_num), DEVICE_NAME);
	return 0;

 destroy_class:
	class_destroy(my_cls);
 del_cdev:
	cdev_del(&g_drv->my_cdev);
 unreg_region:
	unregister_chrdev_region(g_drv->dev_num, 1);
 free_drv:
	kfree(g_drv);
	return ret;
}

static void __exit char_exit(void) {
        if (g_drv) {
		device_destroy(my_cls, g_drv->dev_num);
		class_destroy(my_cls);
		cdev_del(&g_drv->my_cdev);
		unregister_chrdev_region(g_drv->dev_num, 1);
		kfree(g_drv);
	}


	pr_info("Charecter driver is Removed Fully\n");
}

module_init(char_init);
module_exit(char_exit);
MODULE_LICENSE("GPL");

