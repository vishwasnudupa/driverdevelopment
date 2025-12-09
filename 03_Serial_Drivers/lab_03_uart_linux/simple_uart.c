#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#define DRIVER_NAME "simple_uart"

/* 
 * Note: This is a dummy driver that acts LIKE a UART.
 * Real hardware access in Linux requires mapping memory with ioremap(),
 * requesting IRQs, etc., which is complex for a single file.
 */

static int major_number;
static char buffer[256];
static int buffer_ptr = 0;

static int dev_open(struct inode *inodep, struct file *filep) {
    printk(KERN_INFO "SimpleUART: Device opened\n");
    return 0;
}

static ssize_t dev_read(struct file *filep, char *buffer_user, size_t len, loff_t *offset) {
    int errors = 0;
    char *message = "Hello from Kernel!\n";
    int message_len = strlen(message);

    errors = copy_to_user(buffer_user, message, message_len);
    if (errors == 0) {
        return message_len;
    } else {
        return -EFAULT;
    }
}

static ssize_t dev_write(struct file *filep, const char *buffer_user, size_t len, loff_t *offset) {
    printk(KERN_INFO "SimpleUART: User wrote %zu bytes\n", len);
    return len;
}

static struct file_operations fops = {
    .open = dev_open,
    .read = dev_read,
    .write = dev_write,
};

static int __init uart_driver_init(void) {
    printk(KERN_INFO "SimpleUART: Initializing...\n");
    major_number = register_chrdev(0, DRIVER_NAME, &fops);
    if (major_number < 0) {
        printk(KERN_ALERT "SimpleUART: Failed to register a major number\n");
        return major_number;
    }
    printk(KERN_INFO "SimpleUART: Registered correctly with major number %d\n", major_number);
    return 0;
}

static void __exit uart_driver_exit(void) {
    unregister_chrdev(major_number, DRIVER_NAME);
    printk(KERN_INFO "SimpleUART: Goodbye!\n");
}

module_init(uart_driver_init);
module_exit(uart_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Driver Course");
MODULE_DESCRIPTION("A simple character driver");
