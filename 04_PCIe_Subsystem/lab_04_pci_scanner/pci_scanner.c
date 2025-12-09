#include <linux/module.h>
#include <linux/pci.h>

#define DRIVER_NAME "pci_scanner"

/*
 * Lab: PCI Scanner
 * 
 * Goal: Iterate over all PCI devices and print their details.
 * This mimics what 'lspci' does, but inside the kernel.
 */

static int __init pci_scanner_init(void)
{
    struct pci_dev *pdev = NULL;

    printk(KERN_INFO "PCI Scanner: Starting scan...\n");

    /* Iterate over all PCI devices */
    for_each_pci_dev(pdev) {
        printk(KERN_INFO "Found Device: %04x:%02x:%02x.%d\n", 
               pci_domain_nr(pdev->bus),
               pdev->bus->number,
               PCI_SLOT(pdev->devfn),
               PCI_FUNC(pdev->devfn));
        
        printk(KERN_INFO "    Vendor: %04x, Device: %04x\n", pdev->vendor, pdev->device);
        printk(KERN_INFO "    Class: %04x\n", pdev->class);
        
        /* Print BARs */
        int i;
        for (i = 0; i < 6; i++) {
            if (pci_resource_start(pdev, i)) {
                printk(KERN_INFO "    BAR%d: %llx - %llx (Flags: %lx)\n", 
                       i,
                       pci_resource_start(pdev, i),
                       pci_resource_end(pdev, i),
                       pci_resource_flags(pdev, i));
            }
        }
    }

    return 0;
}

static void __exit pci_scanner_exit(void)
{
    printk(KERN_INFO "PCI Scanner: Unloaded\n");
}

module_init(pci_scanner_init);
module_exit(pci_scanner_exit);

MODULE_LICENSE("GPL");
