obj-m += smart_med_buzzer.o
obj-m += smart_med_button.o
obj-m += smart_med_wdt.o
obj-m += smart_med_uart.o
obj-m += smart_med_lcd.o
KDIR := /home/cuong2004/buildroot/output/build/linux-custom 

all:
	make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- -C $(KDIR) M=$(PWD) modules

clean:
	make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- -C $(KDIR) M=$(PWD) clean
