# Dự Án SmartMed - Môn Học Hệ Điều Hành Nhúng 🚀

Kho lưu trữ này chứa mã nguồn dự án **SmartMed (Hệ thống nhắc nhở uống thuốc thông minh)** thuộc môn học **Hệ điều hành nhúng**.

---

## 📂 Cấu Trúc Thư Mục Dự Án

*   📁 **`SmartMed_Nop_BaoCao/SmartMed_Nop_BaoCao/`**: Thư mục bài nộp chính của dự án SmartMed (Chứa mã nguồn và các file driver đã biên dịch `.ko` chạy trên board nhúng).
    *   `Makefile`: File biên dịch chéo mã nguồn driver.
    *   `load_drivers.sh`: Script tự động chèn (`insmod`) driver và cấu hình các file thiết bị trong `/dev/`.
    *   `smart_med_app.c`: Mã nguồn ứng dụng chính nhắc nhở uống thuốc (User space).
    *   `smart_med_app`: File chạy ứng dụng sau khi đã biên dịch.
    *   Các driver điều khiển thiết bị:
        *   `smart_med_buzzer.c` / `smart_med_buzzer.ko`: Điều khiển còi báo (Buzzer).
        *   `smart_med_button.c` / `smart_med_button.ko`: Nhận tín hiệu nút bấm xác nhận từ người dùng.
        *   `smart_med_lcd.c` / `smart_med_lcd.ko`: Hiển thị thông tin lên LCD.
        *   `smart_med_wdt.c` / `smart_med_wdt.ko`: Module Watchdog Timer giám sát hoạt động hệ thống.

---

## 🛠️ Chi Tiết Dự Án SmartMed

Dự án phát triển một hệ thống nhúng tự động nhắc nhở uống thuốc theo giờ hẹn, hiển thị thông tin lên màn hình LCD, phát còi báo buzzer, và cho phép người dùng bấm nút button để xác nhận đã uống thuốc.

### 1. Các thành phần Driver (Kernel Space)
Hệ thống sử dụng các device driver tùy biến (custom kernel modules):
*   `smart_med_buzzer.ko`: Driver điều khiển còi báo (Buzzer) phát tín hiệu cảnh báo.
*   `smart_med_button.ko`: Driver đọc trạng thái nút bấm (Button) xác nhận của người dùng.
*   `smart_med_wdt.ko`: Driver điều khiển Watchdog Timer chống treo hệ thống.
*   `smart_med_lcd.ko`: Driver điều khiển hiển thị màn hình LCD 16x2.
*   `smart_med_uart.ko`: Driver truyền thông điệp cảnh báo qua UART.

### 2. Ứng dụng User Space (`smart_med_app.c`)
Ứng dụng đa luồng (multi-threaded C application) thực hiện các tác vụ:
*   **Luồng chính (Main thread)**: Cập nhật thời gian thực, hiển thị trạng thái lên LCD và kiểm tra giờ hẹn uống thuốc.
*   **Luồng Button (Button thread)**: Liên tục giám sát trạng thái nút bấm thông qua driver `/dev/smart_med_button` để nhận tín hiệu xác nhận từ người dùng.
*   **Luồng Watchdog (Watchdog thread)**: Định kỳ gửi tín hiệu "kick" (feed watchdog) sau mỗi 5 giây qua `/dev/smart_med_wdt` để duy trì sự hoạt động ổn định của hệ thống.

---

## 🚀 Hướng Dẫn Sử Dụng & Biên Dịch

### Bước 1: Biên dịch mã nguồn (Nếu biên dịch lại)
Để biên dịch chéo mã nguồn driver cho kiến trúc ARM (ví dụ board BeagleBone Black):
```bash
cd SmartMed_Nop_BaoCao/SmartMed_Nop_BaoCao
# Chạy make sử dụng trình biên dịch chéo arm-linux-gnueabihf-
make
```

### Bước 2: Nạp Drivers vào nhân Linux
Sử dụng script `load_drivers.sh` để tự động chèn (`insmod`) các module vào nhân, tạo các file thiết bị tương ứng trong thư mục `/dev/` và phân quyền truy cập:
```bash
sh ./load_drivers.sh
```

### Bước 3: Chạy ứng dụng nhắc nhở
```bash
./smart_med_app
```
1.  **Nhập giờ hiện tại**: Nhập định dạng `HH:MM` (ví dụ: `09:14`).
2.  **Nhập giờ hẹn uống thuốc**: Nhập định dạng `HH:MM` (ví dụ: `09:15`).
3.  **Nhập tên thuốc**: Nhập tên thuốc cần nhắc nhở.
4.  Khi đến giờ hẹn, còi báo **Buzzer** sẽ kêu và **LCD** hiển thị thông tin thuốc.
5.  Ấn nút **Button** để xác nhận uống thuốc. Hệ thống sẽ tắt còi báo và yêu cầu nhập lịch tiếp theo.
6.  Nếu sau **30 giây** không có lịch hẹn mới được nhập, hệ thống sẽ tạm dừng cho đến khi người dùng bấm Button để kích hoạt lại.
