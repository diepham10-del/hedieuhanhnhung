#!/bin/sh

echo "=== KHOI DONG HE THONG SMART MED ==="

# 1. Nap 5 file Driver (.ko) vao Kernel
echo "[1/3] Dang nap cac module vao nhan Linux..."
insmod smart_med_buzzer.ko
insmod smart_med_button.ko
insmod smart_med_wdt.ko
insmod smart_med_uart.ko
insmod smart_med_lcd.ko

# Xoa cac cong ket noi cu (neu co) de tranh loi
rm -f /dev/smart_med_*

# 2. Tu dong tim Major Number va tao file trong /dev/
echo "[2/3] Dang tao cac cong giao tiep /dev/..."

major_buzzer=$(awk '$2=="smart_med_buzzer" {print $1}' /proc/devices)
mknod /dev/smart_med_buzzer c $major_buzzer 0

major_button=$(awk '$2=="smart_med_button" {print $1}' /proc/devices)
mknod /dev/smart_med_button c $major_button 0

major_wdt=$(awk '$2=="smart_med_wdt" {print $1}' /proc/devices)
mknod /dev/smart_med_wdt c $major_wdt 0

major_uart=$(awk '$2=="smart_med_uart" {print $1}' /proc/devices)
mknod /dev/smart_med_uart c $major_uart 0

major_lcd=$(awk '$2=="smart_med_lcd" {print $1}' /proc/devices)
mknod /dev/smart_med_lcd c $major_lcd 0

# 3. Cap quyen cho phep User App duoc doc/ghi
echo "[3/3] Cap quyen truy cap cho App..."
chmod 666 /dev/smart_med_*

echo "=== HOAN TAT! Moi ban chay ./smart_med_app ==="
