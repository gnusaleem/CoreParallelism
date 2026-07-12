## PCI Driver API Explanation for reference.

# Probe API Arguments
```c
- int pci_probe(struct pci_dev *pdev, const struct pci_device_id *pcitable);
```

```c
- int pci_enable_device(struct pci_dev *pdev);
- initialize device before it is used by the driver.
```

```c
- void pci_disable_device(struct pci_dev *pdev);
- disable the device
```


```c
- int pci_request_regions(struct pci_dev *pdev);
- To reserve the PCI I/O and memory resources.
```

```c
- void pci_release_regions(struct pci_dev *pdev);
- to free the reserved PCI I/o and memory_regions.
```

# To Enable the DMA Controller
```c
- int pci_set_master(struct pci_dev *pdev);
- THis will enable the BUSMaster+ in pci which
  means enabling the DMA.
```

## Interrupt API's
```c
- static irqreturn_t my_intr(int irq, void *dev_id); -> irqreturn_t must return the IRQHANDLED or IRQ_NONE
- int pci_alloc_irq_vectors(struct pci_dev *dev, unsigned int min_vecs,
		unsigned int max_vecs, unsigned int flags);
- request_irq(unsigned int irq, irq_handler_t handler, unsigned long flags, const char *name, void *dev);

- free_irq(struct pci_dev *dev, void *dev);
- pci_free_irq_vectors(struct pci_dev *pdev);
```
## MMIO
```c
- void __iomem *pci_iomap(struct pci_dev *pdev, int bar, unsigned long maxlen);
- pci_iounmap(struct pci_dev *pdev, void __iomem *addr);
```