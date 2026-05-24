#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/i2c.h>

#define DEVICE_NAME "smart_med_lcd"

#define I2C_BUS_NUM     2
#define LCD_ADDR        0x27

#define LCD_RS          0x01
#define LCD_RW          0x02
#define LCD_EN          0x04
#define LCD_BL          0x08

static int lcd_major;
static struct i2c_adapter *lcd_adapter;
static struct i2c_client  *lcd_client;

static int lcd_i2c_write(unsigned char data)
{
    int ret;

    if (!lcd_client)
        return -ENODEV;

    ret = i2c_master_send(lcd_client, &data, 1);
    if (ret != 1) {
        printk(KERN_ERR "LCD_I2C: i2c_master_send failed, ret=%d\n", ret);
        return ret < 0 ? ret : -EIO;
    }

    udelay(1000);
    return 0;
}

static void lcd_pulse(unsigned char data)
{
    lcd_i2c_write(data | LCD_EN | LCD_BL);
    udelay(1000);

    lcd_i2c_write((data & ~LCD_EN) | LCD_BL);
    udelay(1000);
}

static void lcd_write4(unsigned char data)
{
    lcd_i2c_write(data | LCD_BL);
    lcd_pulse(data);
}

static void lcd_send(unsigned char value, unsigned char mode)
{
    unsigned char high;
    unsigned char low;

    high = value & 0xF0;
    low  = (value << 4) & 0xF0;

    lcd_write4(high | mode);
    lcd_write4(low  | mode);
}

static void lcd_cmd(unsigned char cmd)
{
    lcd_send(cmd, 0);
    mdelay(3);
}

static void lcd_data(unsigned char data)
{
    lcd_send(data, LCD_RS);
    udelay(1000);
}

static void lcd_clear(void)
{
    lcd_cmd(0x01);
    mdelay(5);
}

static void lcd_set_cursor(unsigned char row, unsigned char col)
{
    if (row == 0)
        lcd_cmd(0x80 + col);
    else
        lcd_cmd(0xC0 + col);
}

static void lcd_print(const char *s)
{
    int count = 0;

    while (*s && count < 16) {
        if (*s == '\n' || *s == '\r')
            break;

        lcd_data((unsigned char)*s);
        s++;
        count++;
    }
}

static void lcd_init_display(void)
{
    mdelay(50);

    lcd_write4(0x30);
    mdelay(5);

    lcd_write4(0x30);
    mdelay(5);

    lcd_write4(0x30);
    mdelay(5);

    lcd_write4(0x20);
    mdelay(5);

    lcd_cmd(0x28);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_clear();

    lcd_set_cursor(0, 0);
    lcd_print("SMART MED");

    lcd_set_cursor(1, 0);
    lcd_print("LCD READY");
}

static ssize_t lcd_write(struct file *filep,
                         const char __user *buf,
                         size_t len,
                         loff_t *off)
{
    char kbuf[33];
    size_t copy_len;

    if (len == 0)
        return 0;

    copy_len = len;
    if (copy_len > 32)
        copy_len = 32;

    if (copy_from_user(kbuf, buf, copy_len))
        return -EFAULT;

    kbuf[copy_len] = '\0';

    lcd_clear();

    lcd_set_cursor(0, 0);
    lcd_print(kbuf);

    if (copy_len > 16) {
        lcd_set_cursor(1, 0);
        lcd_print(kbuf + 16);
    }

    return len;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = lcd_write,
};

static int __init lcd_init(void)
{
    struct i2c_board_info info = {
        I2C_BOARD_INFO("smart_med_lcd", LCD_ADDR),
    };

    lcd_major = register_chrdev(0, DEVICE_NAME, &fops);
    if (lcd_major < 0) {
        printk(KERN_ERR "LCD_I2C: register_chrdev failed\n");
        return lcd_major;
    }

    lcd_adapter = i2c_get_adapter(I2C_BUS_NUM);
    if (!lcd_adapter) {
        unregister_chrdev(lcd_major, DEVICE_NAME);
        printk(KERN_ERR "LCD_I2C: cannot get i2c adapter %d\n", I2C_BUS_NUM);
        return -ENODEV;
    }

    lcd_client = i2c_new_client_device(lcd_adapter, &info);
    if (IS_ERR(lcd_client)) {
        int ret = PTR_ERR(lcd_client);
        lcd_client = NULL;
        i2c_put_adapter(lcd_adapter);
        unregister_chrdev(lcd_major, DEVICE_NAME);
        printk(KERN_ERR "LCD_I2C: cannot create i2c client, ret=%d\n", ret);
        return ret;
    }

    lcd_init_display();

    printk(KERN_INFO "LCD_I2C: Da khoi tao thanh cong. Major = %d\n", lcd_major);
    return 0;
}

static void __exit lcd_exit(void)
{
    if (lcd_client) {
        lcd_clear();
        i2c_unregister_device(lcd_client);
    }

    if (lcd_adapter)
        i2c_put_adapter(lcd_adapter);

    unregister_chrdev(lcd_major, DEVICE_NAME);

    printk(KERN_INFO "LCD_I2C: Da thoat driver\n");
}

module_init(lcd_init);
module_exit(lcd_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SmartMed Team");
MODULE_DESCRIPTION("SmartMed LCD1602 I2C PCF8574T Driver using Linux I2C API");
