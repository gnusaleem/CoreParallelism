#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/pci.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/interrupt.h>
#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/completion.h>

#define VENDOR_ID 0x1234
#define DEVICE_ID 0x11e8
#define MAGIC 'e'

#define CALC_FAC _IOWR(MAGIC, 1, uint32_t)

typedef struct pci_new {
	void __iomem *regs;
	struct pci_dev *pdev;
	struct completion done;
	struct cdev cdev;
	struct class *my_cls;
	struct device *my_dev;
	dev_t dev_num;
	u32 fac_res;
}pci_t;

static struct pci_device_id pci_id_table[] = {
					      { PCI_DEVICE(VENDOR_ID, DEVICE_ID) },
					      {0, }
};

MODULE_DEVICE_TABLE(pci, pci_id_table);

static irqreturn_t my_pci_isr(int isr, void *dev_id) {
    pci_t *dev = (pci_t *)dev_id;
    
    // 1. Read the status register
    u32 status = ioread32(dev->regs + 0x24);

    // 2. Check if the interrupt bit (0x01) is actually set
    if (status & 0x01) {
	    iowrite32(status, dev->regs + 0x24);
	    dev->fac_res = ioread32(dev->regs + 0x08);
	    pr_info("pci_driver: ISR calling complete(), fac_res=%u\n", dev->fac_res); // Add this
	    complete(&dev->done);
	    return IRQ_HANDLED;
    }

    // 6. IMPORTANT: If bit 0x01 wasn't set, it's not our interrupt.
    // Returning IRQ_NONE tells the kernel to ignore this interrupt.
    return IRQ_NONE;
}

static int pci_open(struct inode *inodep, struct file *filep) {
	pci_t *dev = container_of(inodep->i_cdev, pci_t, cdev);
	filep->private_data = dev;

	return 0;
}

static int pci_release(struct inode *inodep, struct file *filep) {
	pr_info("pci device is released\n");

	return 0;
}

static long my_ioctl(struct file *filep, unsigned int cmd, unsigned long arg) {
    pci_t *dev = filep->private_data;
    u32 user_val;

    switch(cmd) {
    case CALC_FAC:
        if (copy_from_user(&user_val, (u32 __user *)arg, sizeof(user_val)))
            return -EFAULT;

        reinit_completion(&dev->done);

	iowrite32(0xffffffff, dev->regs + 0x24); 
        // Trigger the hardware calculation
        iowrite32(user_val, dev->regs + 0x08);
        
        // --- ADD THE TIMEOUT LOGIC HERE ---
        // Wait for the interrupt for up to 2 seconds (2000 milliseconds)
        if (!wait_for_completion_timeout(&dev->done, msecs_to_jiffies(5000))) {
            pr_err("PCI driver: Timed out waiting for interrupt!\n");
            return -ETIMEDOUT; // Returns error to user_app, preventing hang
        }
        // ----------------------------------

        if (copy_to_user((u32 __user *)arg, &dev->fac_res, sizeof(u32)))
            return -EFAULT;
        break;
    default:
        return -ENOTTY;
    }
    return 0;
}

static struct file_operations fops = {
				      .open = pci_open,
				      .release = pci_release,
				      .unlocked_ioctl = my_ioctl,
};

static int pci_probe(struct pci_dev *pdev, const struct pci_device_id *pciid) {
	pci_t *dev;
	int ret;

	pr_info("PCI Device Probing started\n");
	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev) {
		pr_info("Failed to allocate memory\n");
		return -ENOMEM;
	}

	init_completion(&dev->done);

	pci_set_drvdata(pdev, dev);

	ret = pci_enable_device(pdev);
	if (ret < 0) {
		pr_info("failef to enable device\n");
		return ret;
	}


	pci_set_master(pdev);

	ret = pci_request_regions(pdev, "my_pci_driver");
	if (ret < 0) {
		pr_info("failef to allocate request region\n");
		return ret;
	}

	dev->regs = pci_iomap(pdev, 0, 0);

	iowrite32(1, dev->regs + 0x60);

	iowrite32(0x01, dev->regs + 0x64);

	ret = pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_MSI);
	//	ret = pci_alloc_irq_vectors(pdev,)
	if (ret < 0)
		return ret;
	
	ret = request_irq(pci_irq_vector(pdev, 0), my_pci_isr, 0, "my_pci_driver", dev);
	//ret = request_irq(pdev->irq, my_pci_isr, 0, "my_pci_driver", dev);
	if (ret < 0)
		return ret;

	alloc_chrdev_region(&dev->dev_num, 0, 1, "my_pci_device");
	cdev_init(&dev->cdev, &fops);
	cdev_add(&dev->cdev, dev->dev_num, 1);

	/*create class for this sysfs entry */
	dev->my_cls = class_create(THIS_MODULE, "my_pci_class");
	if (IS_ERR(dev->my_cls)) {
		cdev_del(&dev->cdev);
		unregister_chrdev_region(dev->dev_num, 1);
		return PTR_ERR(dev->my_cls);
	}

	dev->my_dev = device_create(dev->my_cls, &pdev->dev, dev->dev_num, NULL, "my_pci_dev");
	if (IS_ERR(dev->my_dev)) {
		class_destroy(dev->my_cls);
		cdev_del(&dev->cdev);
		unregister_chrdev_region(dev->dev_num, 1);
		return PTR_ERR(dev->my_dev);
	}

	iowrite32(0, dev->regs + 0x08);
	iowrite32(0xffffffff, dev->regs + 0x24);

	pr_info("PCI_DRIVER V3: Driver Loaded, char created /dev/my_pci_dev");

	return 0;
}

static void pci_remove(struct pci_dev *pdev) {
	pci_t *dev = pci_get_drvdata(pdev);

	device_destroy(dev->my_cls, dev->dev_num);
	class_destroy(dev->my_cls);
	cdev_del(&dev->cdev);
	unregister_chrdev_region(dev->dev_num, 1);

	iowrite32(0, dev->regs + 0x60);
	
	free_irq(pdev->irq, dev);
	pci_free_irq_vectors(pdev);
	pci_iounmap(pdev, dev->regs);
	pci_release_regions(pdev);
	pci_disable_device(pdev);

	pr_info("PCI Device successfully cleaned\n");
}

static struct pci_driver pci_dev = {
				    .name = "my_pci_driver",
				    .id_table = pci_id_table,
				    .probe = pci_probe,
				    .remove = pci_remove,
};

module_pci_driver(pci_dev);
MODULE_LICENSE("GPL");
