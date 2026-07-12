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

