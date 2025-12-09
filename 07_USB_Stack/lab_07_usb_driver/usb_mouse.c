#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/usb.h>
#include <linux/input.h>

#define DRIVER_NAME "usb_mouse_driver"

/* 
 * A simple USB driver that claims a mouse interface.
 * It reads interrupt data and prints it.
 */

static struct usb_device_id usb_mouse_id_table[] = {
    { USB_INTERFACE_INFO(USB_CLASS_HID, 1, 2) }, /* HID, Boot Interface, Mouse */
    { }
};
MODULE_DEVICE_TABLE(usb, usb_mouse_id_table);

static void usb_mouse_irq(struct urb *urb)
{
    unsigned char *data = urb->transfer_buffer;
    int status = urb->status;

    if (status) {
        printk(KERN_INFO "URB failed with status %d\n", status);
        return;
    }

    /* Print mouse movement (usually 3 or 4 bytes: Buttons, X, Y) */
    printk(KERN_INFO "Mouse data: %02x %02x %02x\n", data[0], data[1], data[2]);

    /* Resubmit URB to keep receiving data */
    usb_submit_urb(urb, GFP_ATOMIC);
}

static int usb_mouse_probe(struct usb_interface *interface, const struct usb_device_id *id)
{
    struct usb_device *dev = interface_to_usbdev(interface);
    struct usb_endpoint_descriptor *endpoint;
    struct urb *urb;
    void *buf;
    int pipe, maxp;

    printk(KERN_INFO "USB Mouse Probed: Vendor=%04x, Product=%04x\n", 
           dev->descriptor.idVendor, dev->descriptor.idProduct);

    /* Find the Interrupt IN endpoint */
    endpoint = &interface->cur_altsetting->endpoint[0].desc;
    if (!usb_endpoint_is_int_in(endpoint)) {
        printk(KERN_ERR "Endpoint is not Interrupt IN\n");
        return -ENODEV;
    }

    /* Allocate URB and Buffer */
    pipe = usb_rcvintpipe(dev, endpoint->bEndpointAddress);
    maxp = usb_maxpacket(dev, pipe, usb_pipeout(pipe));
    buf = usb_alloc_coherent(dev, maxp, GFP_KERNEL, &urb->transfer_dma);
    urb = usb_alloc_urb(0, GFP_KERNEL);

    /* Initialize URB */
    usb_fill_int_urb(urb, dev, pipe, buf, maxp, usb_mouse_irq, NULL, endpoint->bInterval);
    urb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;

    /* Submit URB */
    if (usb_submit_urb(urb, GFP_KERNEL)) {
        printk(KERN_ERR "Failed to submit URB\n");
        return -EIO;
    }

    usb_set_intfdata(interface, urb);
    return 0;
}

static void usb_mouse_disconnect(struct usb_interface *interface)
{
    struct urb *urb = usb_get_intfdata(interface);
    usb_kill_urb(urb);
    usb_free_urb(urb);
    usb_free_coherent(interface_to_usbdev(interface), urb->transfer_buffer_length, 
                      urb->transfer_buffer, urb->transfer_dma);
    printk(KERN_INFO "USB Mouse Disconnected\n");
}

static struct usb_driver usb_mouse_driver = {
    .name = DRIVER_NAME,
    .probe = usb_mouse_probe,
    .disconnect = usb_mouse_disconnect,
    .id_table = usb_mouse_id_table,
};

module_usb_driver(usb_mouse_driver);
MODULE_LICENSE("GPL");
