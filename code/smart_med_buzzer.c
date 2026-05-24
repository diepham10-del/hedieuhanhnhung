#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include "am335x_regs.h"

void __iomem *buz_base;
static int buz_major;

/* Ham Ghi: Nhan lenh tu App de bat/tat coi */
static ssize_t buz_write(struct file *filep, const char __user *buf, size_t len, loff_t *off) {
    char user_cmd;
    
    if (copy_from_user(&user_cmd, buf, 1)) return -EFAULT;

    if (user_cmd == '1') {
        iowrite32((1 << 14), buz_base + GPIO_SETDATAOUT);
        printk(KERN_INFO "BUZZER: Da bat coi!\n");
    } 
    else if (user_cmd == '0') {
        iowrite32((1 << 14), buz_base + GPIO_CLEARDATAOUT);
        printk(KERN_INFO "BUZZER: Da tat coi!\n");
    }
    return len;
}

/* Bang dieu phoi */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = buz_write,
};

/* Ham Khoi tao */
static int __init buz_init(void) {
    uint32_t reg_val;

    // 1. Dang ky ten la "smart_med_buzzer"
    buz_major = register_chrdev(0, "smart_med_buzzer", &fops);
    if (buz_major < 0) return buz_major;

    // 2. Anh xa dia chi GPIO1
    buz_base = ioremap(GPIO1_BASE, 0x1000);
    if (!buz_base) return -ENOMEM;

    // 3. Set chan P8_16 (Bit 14) la Output
    reg_val = ioread32(buz_base + GPIO_OE);
    reg_val &= ~(1 << 14); 
    iowrite32(reg_val, buz_base + GPIO_OE);

    printk(KERN_INFO "BUZZER: Da khoi tao. Major = %d\n", buz_major);
    return 0;
}

/* Ham Giai phong */
static void __exit buz_exit(void) {
    unregister_chrdev(buz_major, "smart_med_buzzer");
    iounmap(buz_base);
    printk(KERN_INFO "BUZZER: Da rut driver.\n");
}

module_init(buz_init);
module_exit(buz_exit);
MODULE_LICENSE("GPL");
