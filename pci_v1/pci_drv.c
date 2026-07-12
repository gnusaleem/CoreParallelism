#include <linux/module.h>
#include <linux/pci.h>

#define VENDOR_ID 0x1234
#define DEVICE_ID 0x11e8

static struct pci_device_id pci_id_table[] = {
					      { PCI_DEVICE(VENDOR_ID, DEVICE_ID) },
					      {0, }
};

MODULE_DEVICE_TABLE(pci, pci_id_table);

static int probe_pci(struct pci_dev *pdev, const struct pci_device_id *pci_id) {
	pr_info("Probe Function is invoked %s\n", __func__);

	if (pci_enable_device(pdev) < 0) {
		pr_err("failed to enable device\n");
		return -EIO;	
	}

	pr_info("Interrupt id = %d\n", pdev->irq);
	pr_info("pci device id = %d, vendor id = %d\n", DEVICE_ID, VENDOR_ID);
	pci_set_master(pdev);

	if (pci_request_regions(pdev, "my_pci_driver") < 0) {
		pr_err("failed to enable MMIO regions\n");
		return -EIO;
	}

	pr_info("PCI probed Successfully\n");

	return 0;
}


static void remove_pci(struct pci_dev *pdev) {
	pci_release_regions(pdev);

	pci_disable_device(pdev);

	pr_info("Removed PCI Device\n");
}

static struct pci_driver my_pci_drv = {
				       .name  = "my_pci_driver",
				       .id_table = pci_id_table,
				       .probe = probe_pci,
				       .remove = remove_pci,
};

module_pci_driver(my_pci_drv);
MODULE_LICENSE("GPL");
