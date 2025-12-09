#include <linux/module.h>
#include <linux/pci.h>

#define DRIVER_NAME "my_pci_driver"

/* 
 * This table tells the kernel which devices we support.
 * PCI_ANY_ID means "match anything". 
 * In a real driver, you put specific Vendor/Device IDs.
 */
static struct pci_device_id pci_ids[] = {
    { PCI_DEVICE(PCI_ANY_ID, PCI_ANY_ID) },
    { 0, }
};
MODULE_DEVICE_TABLE(pci, pci_ids);

static int pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    printk(KERN_INFO "PCI Probe: Found device %04x:%04x\n", pdev->vendor, pdev->device);

    /* Enable the device */
    if (pci_enable_device(pdev)) {
        printk(KERN_ERR "Failed to enable PCI device\n");
        return -1;
    }

    /* Print BAR information */
    resource_size_t start = pci_resource_start(pdev, 0);
    resource_size_t len = pci_resource_len(pdev, 0);
    printk(KERN_INFO "BAR0: Start=%llx, Length=%llx\n", start, len);

    return 0; /* Success */
}

static void pci_remove(struct pci_dev *pdev)
{
    printk(KERN_INFO "PCI Remove\n");
    pci_disable_device(pdev);
}

static struct pci_driver pci_driver = {
    .name = DRIVER_NAME,
    .id_table = pci_ids,
    .probe = pci_probe,
    .remove = pci_remove,
};

static int __init my_init(void)
{
    printk(KERN_INFO "Registering PCI driver\n");
    return pci_register_driver(&pci_driver);
}

static void __exit my_exit(void)
{
    pci_unregister_driver(&pci_driver);
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
