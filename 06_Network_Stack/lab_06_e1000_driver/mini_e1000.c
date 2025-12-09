#include <linux/module.h>
#include <linux/pci.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>

#define DRIVER_NAME "mini_e1000"

/* 
 * A minimal skeleton for an E1000 driver.
 * Real E1000 has complex register setup (TCTL, RCTL, Ring setup).
 * This shows the Linux Net Device registration flow.
 */

struct mini_adapter {
    struct pci_dev *pdev;
    void __iomem *hw_addr;
};

static int mini_open(struct net_device *netdev)
{
    printk(KERN_INFO "MiniE1000: Interface up\n");
    netif_start_queue(netdev);
    return 0;
}

static int mini_stop(struct net_device *netdev)
{
    printk(KERN_INFO "MiniE1000: Interface down\n");
    netif_stop_queue(netdev);
    return 0;
}

static netdev_tx_t mini_start_xmit(struct sk_buff *skb, struct net_device *netdev)
{
    /* 
     * In a real driver:
     * 1. Get next TX Descriptor from Ring.
     * 2. Map skb->data to DMA address.
     * 3. Write DMA address to Descriptor.
     * 4. Bump Tail Pointer.
     */
    printk(KERN_INFO "MiniE1000: Transmitting packet of length %d\n", skb->len);
    
    /* Fake success */
    dev_kfree_skb(skb);
    netdev->stats.tx_packets++;
    return NETDEV_TX_OK;
}

static const struct net_device_ops mini_netdev_ops = {
    .ndo_open = mini_open,
    .ndo_stop = mini_stop,
    .ndo_start_xmit = mini_start_xmit,
};

static int mini_probe(struct pci_dev *pdev, const struct pci_device_id *ent)
{
    struct net_device *netdev;
    struct mini_adapter *adapter;
    int err;

    /* Allocate Etherdev */
    netdev = alloc_etherdev(sizeof(struct mini_adapter));
    if (!netdev) return -ENOMEM;

    SET_NETDEV_DEV(netdev, &pdev->dev);
    adapter = netdev_priv(netdev);
    adapter->pdev = pdev;

    /* Enable PCI */
    pci_enable_device(pdev);
    pci_set_master(pdev);

    /* Map MMIO */
    adapter->hw_addr = pci_ioremap_bar(pdev, 0);

    /* Register Netdev */
    netdev->netdev_ops = &mini_netdev_ops;
    strcpy(netdev->name, "eth%d");
    
    err = register_netdev(netdev);
    if (err) goto err_register;

    printk(KERN_INFO "MiniE1000: Probed successfully\n");
    return 0;

err_register:
    free_netdev(netdev);
    return err;
}

static void mini_remove(struct pci_dev *pdev)
{
    struct net_device *netdev = pci_get_drvdata(pdev);
    unregister_netdev(netdev);
    free_netdev(netdev);
}

static struct pci_device_id mini_pci_tbl[] = {
    { PCI_DEVICE(0x8086, 0x100E) }, /* Intel E1000 (82540EM) - QEMU default */
    { 0, }
};
MODULE_DEVICE_TABLE(pci, mini_pci_tbl);

static struct pci_driver mini_driver = {
    .name = DRIVER_NAME,
    .id_table = mini_pci_tbl,
    .probe = mini_probe,
    .remove = mini_remove,
};

module_pci_driver(mini_driver);
MODULE_LICENSE("GPL");
