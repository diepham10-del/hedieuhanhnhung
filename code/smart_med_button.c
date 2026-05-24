#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include "am335x_regs.h"

void __iomem *btn_base;
static int btn_major;

/* --- Ham Doc: App se goi ham nay de hoi trang thai nut bam --- */
static ssize_t btn_read(struct file *filep, char __user *buf, size_t len, loff_t *off) {
    uint32_t reg_val;
    char status[2];

    // Doc toan bo thanh ghi DATAIN (trang thai dien ap cua tat ca cac chan GPIO1)
    reg_val = ioread32(btn_base + GPIO_DATAIN);

    // Kiem tra bit 13 (Nut 1 - P8_11) va bit 12 (Nut 2 - P8_12)
    // Neu bit = 0 la dang nhan (do noi dat), bit = 1 la dang tha
    status[0] = (reg_val & (1 << 13)) ? '0' : '1';
    status[1] = (reg_val & (1 << 12)) ? '0' : '1';

    // Gui mang 2 ky tu nay ve cho App
    if (copy_to_user(buf, status, 2)) return -EFAULT;

    return 2; // Tra ve 2 byte
}

/* --- Bang dieu phoi: Chi can ham read --- */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = btn_read,
};

/* --- Ham Khoi tao --- */
static int __init btn_init(void) {
    uint32_t reg_val;

    // 1. Dang ky ten thiet bi la "smart_med_button"
    btn_major = register_chrdev(0, "smart_med_button", &fops);
    if (btn_major < 0) return btn_major;

    // 2. Anh xa dia chi GPIO1 (Cung dia chi voi coi, nhung khong sao vi Linux cho phep)
    btn_base = ioremap(GPIO1_BASE, 0x1000);
    if (!btn_base) return -ENOMEM;

    // 3. Cau hinh P8_11 va P8_12 lam Input (Ghi 1 vao bit 12 va 13 cua OE)
    reg_val = ioread32(btn_base + GPIO_OE);
    reg_val |= (1 << 12) | (1 << 13); 
    iowrite32(reg_val, btn_base + GPIO_OE);

    printk(KERN_INFO "BUTTON: Da khoi tao. Major = %d\n", btn_major);
    return 0;
}

/* --- Ham Giai phong --- */
static void __exit btn_exit(void) {
    unregister_chrdev(btn_major, "smart_med_button");
    iounmap(btn_base);
    printk(KERN_INFO "BUTTON: Da rut driver.\n");
}

module_init(btn_init);
module_exit(btn_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Dang Cuong - PTIT");
