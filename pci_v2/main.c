#include <linux/module.h>
#include <linux/init.h>
#include <linux/pci.h>

#define VENDOR_ID 0x1234
#define DEVICE_ID 0x11e8

static struct pci_device_id pci_id_table[] =
	{
	 { PCI_DEVICE(VENDOR_ID, DEVICE_ID) },
	 {0, }
	};

MODULE_DEVICE_TABLE(pci, pci_id_table);

static int probe_pci(struct pci_dev *pdev, const struct pci_device_id *pciid) {
	int ret = 0;
	void __iomem *reg;
	pr_info("Probing PCI driver\n");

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
	reg = pci_iomap(pdev, 0, 0);
	if (!reg) {
		return -ENOMEM;
	}

	/* Perform a RW operation in the register 0x00
	 * offset = 0x00
	 */
	u32 status = ioread32(reg + 0x00);
	pr_info("Hardware status = %x\n", status);

	
	//wriring a value to register
	iowrite32(5, reg + 0x08);

	while ((ioread32(reg + 0x20) & 0x01) != 0 ) {
		
	}
	status = ioread32(reg + 0x08);
	pr_info("2nd Hardware status = %x\n", status);

	return 0;
}



static void pci_remove(struct pci_dev *pdev) {
	void __iomem *reg = pci_get_drvdata(pdev);

	if (reg) {
		pci_iounmap(pdev, reg);
	}

	pci_release_regions(pdev);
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
