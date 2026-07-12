#include <linux/module.h>
#include <linux/init.h>
#include <linux/pci.h>
#include <linux/interrupt.h>

#define VENDOR_ID 0x1234
#define DEVICE_ID 0x11e8

struct pci_new {
	void __iomem *regs;
	struct pci_dev *pdev;
};

static struct pci_device_id pci_id_table[] =
	{
	 { PCI_DEVICE(VENDOR_ID, DEVICE_ID) },
	 {0, }
	};

MODULE_DEVICE_TABLE(pci, pci_id_table);

/*
 * my_pci_isr - this is Interrupt Service Routine(ISR).
 * @irq - The irq number assigned.
 * @dev_id - the custom data we passed to request_irq().
 */
static irqreturn_t my_pci_isr(int irq, void *dev_id) {
	struct pci_new *dev = (struct pci_new *)dev_id;
	u32 int_status;

	// Read the interrupt status register (0x24) available in spec.
	int_status = ioread32(dev->regs + 0x24);

	// if 0 is set, it means factorial is complete.
	if (int_status & 0x1) {
		u32 res = ioread32(dev->regs + 0x08);
		
		pr_info("pci_driver: Interrupt received! Factorial complete = %d\n", res);

		//once the operation is complete clear the interrupt on the hardware.
		// we write back the status to clear the bit.
		//if we don't clear this the IRQ line will high forever.
		iowrite32(int_status, dev->regs + 0x24);
	}

	return IRQ_HANDLED;
}

static int probe_pci(struct pci_dev *pdev, const struct pci_device_id *pciid) {
	int ret = 0;
	struct pci_new *dev;
	pr_info("Probing PCI driver\n");

	//First allocating the memory for our device state.
	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev) {
		pr_info("Failed to allocate memory\n");
		return -ENOMEM;
	}
	
	//claming the hardware
	ret = pci_enable_device(pdev);
	if (ret < 0) {
		pr_err("failed to enable device error %d\n", ret);
		return ret;
	}

	pci_set_master(pdev);
       	pr_info("Interrupt id = %d\n", pdev->irq);
	pr_info("pci device id = %d, vendor id = %d\n", DEVICE_ID, VENDOR_ID);

	ret = pci_request_regions(pdev, "my_pci_driver");
	if (ret < 0) {
		pr_err("Failed to request memory regions\n");
		return ret;
	}

	//Mapping the bars BAR0(index 0);
	dev->regs = pci_iomap(pdev, 0, 0);
	if (!dev->regs) {
		return -ENOMEM;
	}

	pci_set_drvdata(pdev, dev);

	ret = pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_MSI);
	if (ret < 0)
		return ret;

	ret = request_irq(pdev->irq, my_pci_isr, 0, "my_pci_driver", dev);
	if (ret)
		return ret;

	// Enable Interrrupt in Hardware Register
	iowrite32(1, dev->regs + 0x60);
	iowrite32(5, dev->regs + 0x08);

	pr_info("Hardware status = %x\n", ioread32(dev->regs + 0x00));
	pr_info("Factorial  = %d\n", ioread32(dev->regs + 0x08));
	/* Perform a RW operation in the register 0x00
	 * offset = 0x00
	 *
	
	u32 status = ioread32(reg + 0x00);
	pr_info("Hardware status = %x\n", status);

	
	//wriring a value to register
	iowrite32(5, reg + 0x08);

	while ((ioread32(reg + 0x20) & 0x01) != 0 ) {
		
	}
	status = ioread32(reg + 0x08);
	pr_info("2nd Hardware status = %x\n", status);
	*/
	return 0;
}

static void pci_remove(struct pci_dev *pdev) {
	//	void __iomem *reg = pci_get_drvdata(pdev);
	struct pci_new *dev = pci_get_drvdata(pdev);
	if (dev) {
		iowrite32(0, dev->regs + 0x60);
		iowrite32(0, dev->regs + 0x08);

		free_irq(pdev->irq, dev);
		pci_free_irq_vectors(pdev);

		pci_iounmap(pdev, dev->regs);
		pci_release_regions(pdev);
	}

	/*
	if (reg) {
		pci_iounmap(pdev, reg);
	}

	pci_release_regions(pdev);
	*/
	pci_disable_device(pdev);
	pr_info("PCI driver V2 Removed\n");
}

static struct pci_driver my_pci_drv = {
				       .name = "my_pci_driver",
				       .id_table = pci_id_table,
				       .probe = probe_pci,
				       .remove = pci_remove,
};

module_pci_driver(my_pci_drv);
MODULE_LICENSE("GPL");
