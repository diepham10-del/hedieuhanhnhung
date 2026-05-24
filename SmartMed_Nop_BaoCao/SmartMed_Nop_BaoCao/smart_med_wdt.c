#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include "am335x_regs.h"

void __iomem *wdt_base;
static int wdt_major;

/* --- Ham Ghi: App se goi ham nay de "da cho" --- */
static ssize_t wdt_write(struct file *filep, const char __user *buf, size_t len, loff_t *off) {
    // Quy trinh bat buoc cua chip AM335x de reset bo dem Watchdog
    iowrite32(0xAAAA, wdt_base + WDT_WSPR);
    iowrite32(0x5555, wdt_base + WDT_WSPR);
    
    printk(KERN_INFO "WATCHDOG: Da da cho (Kicked)!\n");
    return len;
}

/* --- Bang dieu phoi --- */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = wdt_write,
};

/* --- Ham Khoi tao --- */
static int __init wdt_init(void) {
    // Dang ky thiet bi voi ten "smart_med_wdt"
    wdt_major = register_chrdev(0, "smart_med_wdt", &fops);
    if (wdt_major < 0) return wdt_major;

    // Anh xa dia chi WDT1 (0x44E35000 da dinh nghia trong header)
    wdt_base = ioremap(WDT1_BASE, 0x1000);
    if (!wdt_base) return -ENOMEM;

    printk(KERN_INFO "WATCHDOG: Da khoi tao. Major = %d\n", wdt_major);
    return 0;
}

/* --- Ham Giai phong --- */
static void __exit wdt_exit(void) {
    unregister_chrdev(wdt_major, "smart_med_wdt");
    iounmap(wdt_base);
    printk(KERN_INFO "WATCHDOG: Da rut driver.\n");
}

module_init(wdt_init);
module_exit(wdt_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Dang Cuong - PTIT");
