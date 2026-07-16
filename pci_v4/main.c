#include <linux/module.h>
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/list.h>
#include <linux/kernel.h>
#include <linux/sysfs.h>

#define VID 0x1234
#define DID 0x11e8

typedef struct pci_new {
	void __iomem *regs;
	struct pci_dev *pdev;
	void *dma_buf;
	dma_addr_t dma_handle;
	int cout;
} pci_t;

static irqreturn_t my_pci_isr(int irq, void *dev_id) {
	pci_t *dev = (pci_t *)dev_id;
	u32 status = ioread32(dev->regs + 0x24); // reading the status register

	if (status & 0x100) {
		iowrite32(status, dev->regs + 0x24); //clearing the status regiser
		dev->cout++;
		pr_info("PCI_DRIVER: DMA Transfer complete, data is now available in DMA_BUF cout = %d\n", dev->cout);
		return IRQ_HANDLED;
	}

	return IRQ_NONE;
}

static ssize_t dma_trigger_store(struct device *device, struct device_attribute *attr, const char *buf, size_t count) {
	struct pci_dev *pdev = to_pci_dev(device);
	pci_t *dev = pci_get_drvdata(pdev);

	memset(dev->dma_buf, 0x55, 1024);
	pr_info("PCI: Triggering DMA transfer via sysfs\n");
	iowrite32((u32)dev->dma_handle, dev->regs + 0x80); //SRC ADDR
	iowrite32(1024, dev->regs + 0x88); //SIZE
	//wmb(); //Memory barrier to ensure write reaches Hardware before trigger.
	iowrite32(0x1, dev->regs + 0x90);
	pr_info("PCI: DMA Transfer complete count = %ld\n", count);

	return count;
}

static DEVICE_ATTR(dma_trigger, 0200, NULL, dma_trigger_store);

static ssize_t dma_buf_show(struct device *device, struct device_attribute *attr, char *buf) {
	struct pci_dev *pdev = to_pci_dev(device);
	pci_t *dev = pci_get_drvdata(pdev);

	unsigned char *data  = (unsigned char  *)dev->dma_buf;
	return scnprintf(buf, PAGE_SIZE, "%02x %02x %02x %02x %02x %02x %02x %02x\n", 
			 data[0], data[1], data[2], data[3], data[4], data[5], data[6], data[7]);

}

static DEVICE_ATTR(dma_buf, 0444, dma_buf_show, NULL);

static int pci_probe(struct pci_dev *pdev, const struct pci_device_id *pci_id) {
	pci_t *dev;
	int ret;

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev) {
		pr_info("Failed to allocate memory\n");
		return -ENOMEM;
	}

	pci_set_drvdata(pdev, dev);
	dev->pdev = pdev;

	ret = pci_enable_device(pdev);
	if (ret < 0) {
		pr_info("failed to enable device\n");
		return ret;
	}
	pci_set_master(pdev);
	ret = pci_request_regions(pdev, "my_pci_driver");
	if (ret < 0) {
		pr_info("failed to request regions\n");
		return ret;
	}
	dev->regs = pci_iomap(pdev, 0, 0);

	//DMA_SETUP
	dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(32));
	dev->dma_buf = dma_alloc_coherent(&pdev->dev, 4096, &dev->dma_handle, GFP_KERNEL);

	pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_MSI);
	ret = request_irq(pci_irq_vector(pdev, 0), my_pci_isr, 0, "my_pci_driver", dev);
	if (ret < 0) {
		pr_info("failed to request IRQ\n");
		return ret;
	}

	device_create_file(&pdev->dev, &dev_attr_dma_trigger);
	device_create_file(&pdev->dev, &dev_attr_dma_buf);
	pr_info("PCI_DRIVER: Probe successful. Sysfs node created.\n");

	return 0;
}

static void pci_remove(struct pci_dev *pdev) {
	pci_t *dev = pci_get_drvdata(pdev);
	device_remove_file(&pdev->dev, &dev_attr_dma_buf);
	device_remove_file(&pdev->dev, &dev_attr_dma_trigger);
	dma_free_coherent(&pdev->dev, 4096, dev->dma_buf, dev->dma_handle);
	free_irq(pci_irq_vector(pdev, 0), dev);
	pci_free_irq_vectors(pdev);
	pci_iounmap(pdev, dev->regs);
	pci_release_regions(pdev);
	pci_disable_device(pdev);
	pr_info("PCI DEVICE V4 is removed\n");
}

static struct pci_device_id pci_driver_id[] = { {PCI_DEVICE(VID, DID) },
						{ 0, }};

MODULE_DEVICE_TABLE(pci, pci_driver_id);

static struct pci_driver pci_driver = {
				       .name = "my_pci_driver",
				       .id_table = pci_driver_id,
				       .probe = pci_probe,
				       .remove = pci_remove,
};

module_pci_driver(pci_driver);
MODULE_LICENSE("GPL");
