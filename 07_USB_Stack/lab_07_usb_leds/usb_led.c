#include <linux/module.h>
#include <linux/usb.h>
#include <linux/slab.h>

#define DRIVER_NAME "usb_led_ctrl"

/*
 * Lab: USB LED Controller
 * 
 * Goal: Send a Control Message to a USB Keyboard to toggle LEDs.
 * Note: This requires a real USB keyboard attached to QEMU/VM.
 */

static struct usb_device_id usb_kbd_id_table[] = {
    { USB_INTERFACE_INFO(USB_CLASS_HID, 1, 1) }, /* HID, Boot, Keyboard */
    { }
};
MODULE_DEVICE_TABLE(usb, usb_kbd_id_table);

static int usb_kbd_probe(struct usb_interface *interface, const struct usb_device_id *id)
{
    struct usb_device *udev = interface_to_usbdev(interface);
    int retval;
    char *buf;

    printk(KERN_INFO "USB LED: Keyboard connected\n");

    /* 
     * HID Set Report (0x09)
     * Report Type: Output (0x02)
     * Report ID: 0
     * Value: 0x02 (Caps Lock) | 0x01 (Num Lock)
     */
    
    buf = kmalloc(1, GFP_KERNEL);
    if (!buf) return -ENOMEM;
    
    *buf = 0x07; /* Turn on NumLock(1) + CapsLock(2) + ScrollLock(4) */

    /* Send Control Message */
    retval = usb_control_msg(udev, 
                             usb_sndctrlpipe(udev, 0),
                             0x09, /* SET_REPORT */
                             0x21, /* Request Type: Host to Device | Class | Interface */
                             0x0200, /* Value: Output Report, ID 0 */
                             interface->cur_altsetting->desc.bInterfaceNumber,
                             buf, 1, 5000);

    if (retval < 0)
        printk(KERN_ERR "USB LED: Failed to set LEDs (%d)\n", retval);
    else
        printk(KERN_INFO "USB LED: Lights should be ON!\n");

    kfree(buf);
    return 0;
}

static void usb_kbd_disconnect(struct usb_interface *interface)
{
    printk(KERN_INFO "USB LED: Disconnected\n");
}

static struct usb_driver usb_kbd_driver = {
    .name = DRIVER_NAME,
    .probe = usb_kbd_probe,
    .disconnect = usb_kbd_disconnect,
    .id_table = usb_kbd_id_table,
};

module_usb_driver(usb_kbd_driver);
MODULE_LICENSE("GPL");
