Bảng Cấu Hình Chi Tiết Phần Cứng - ESP32 3.5 Inch (CYD)

Tài liệu này tổng hợp toàn bộ thông số kỹ thuật, cấu trúc linh kiện và sơ đồ kết nối chân (Pinout) của dòng màn hình tích hợp ESP32 3.5 inch (Mã phổ biến: ESP32-3248S035).

1. Thông số kỹ thuật tổng quan

Thành phần

Đặc tả kỹ thuật

Vi điều khiển (MCU)

ESP32-WROOM-32 (Tensilica Xtensa Dual-Core 32-bit LX6, 240 MHz)

Bộ nhớ Flash

4 MB

Bộ nhớ SRAM

520 KB

Kích thước màn hình

3.5 inch

Độ phân giải

320 x 480 pixels

IC điều khiển hiển thị

ST7796 (Giao tiếp qua SPI tốc độ cao)

Tấm cảm ứng

Cảm ứng điện trở tích hợp IC XPT2046

Đèn nền (Backlight)

Điều khiển độ sáng qua PWM (Chân GPIO 27)

Kết nối không dây

Wi-Fi 802.11 b/g/n & Bluetooth 4.2 / BLE

Ngoại vi trên bo mạch

• Khe thẻ nhớ MicroSD (Giao tiếp SPI)



• Buzzer (Còi báo âm thanh)



• Cảm biến ánh sáng quang trở (LDR)

2. Sơ đồ chân phần cứng (Pinout Mapping)

Toàn bộ các ngoại vi đều chia sẻ chung một bus SPI phần cứng nhưng được phân tách độc lập qua các chân chọn chip (CS):

📌 Bus SPI Phần Cứng Chung

MOSI (Master Out Slave In): GPIO 13

MISO (Master In Slave Out): GPIO 12

SCLK (Serial Clock): GPIO 14

🖼️ Màn Hình LCD (ST7796)

TFT_CS (Chip Select): GPIO 15

TFT_DC (Data/Command): GPIO 2

TFT_RST (Reset): GPIO -1 (Nối chung với chân EN của mạch)

TFT_BL (Backlight): GPIO 27

👆 Cảm Ứng (XPT2046)

TOUCH_CS (Chip Select): GPIO 33

TOUCH_IRQ (Interrupt): GPIO 36

💾 Thẻ Nhớ MicroSD (Tùy chọn)

SD_CS (Chip Select): GPIO 5