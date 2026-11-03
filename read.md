# --- cau hinh phan cung
Bảng Cấu Hình Chi Tiết Phần Cứng - ESP32 3.5 Inch (CYD)

Tài liệu này tổng hợp toàn bộ thông số kỹ thuật, cấu trúc linh kiện và sơ đồ kết nối chân (Pinout) của dòng màn hình tích hợp ESP32 3.5 inch (Mã phổ biến: ESP32-3248S035).

ật tổng quan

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

viet tieng viet co dau d

# --- cac chan con lai
1. Các chân GPIO còn trống trên board mà ông có thể dùng:
Các chân Digital / Analog: GPIO 4, GPIO 16, GPIO 17, GPIO 21, GPIO 22, GPIO 23, GPIO 25, GPIO 26, GPIO 32, GPIO 34, GPIO 35, GPIO 39.

Giao tiếp I2C: Ông hoàn toàn có thể tận dụng các chân digital trống (ví dụ lấy GPIO 21 làm SDA và GPIO 22 làm SCL) để cắm các loại cảm biến I2C phổ biến.

Vì nó mang trong mình bộ não ESP32 mạnh mẽ (có Wi-Fi, Bluetooth, chip lõi kép 240MHz), nó không chỉ là một cái màn hình hiển thị thụ động mà hoàn toàn là một Smart Hub / IoT Controller thu nhỏ:

Làm bảng điều khiển nhà thông minh (Smart Home Controller): Tạo giao diện nút bấm LVGL trên màn hình cảm ứng để điều khiển đèn, quạt, máy lạnh trong nhà thông qua Wi-Fi (gửi lệnh qua MQTT hoặc HTTP).

Hiển thị dữ liệu IoT thời gian thực: Kết nối Wi-Fi để kéo dữ liệu thời tiết, nhiệt độ phòng, giá vàng/chứng khoán, hoặc đọc thông số từ các cảm biến gắn ngoài rồi vẽ biểu đồ trực quan ngay trên màn hình 3.5 inch.

Tận dụng linh kiện tích hợp sẵn:

Còi báo (Buzzer): Phát âm thanh tít tít cảnh báo hoặc phản hồi khi chạm nút.

Khe thẻ nhớ MicroSD: Lưu trữ file log dữ liệu cảm biến hoặc chứa hình ảnh, icon giao diện để load ra màn hình.

# --- tai lieu
https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md
https://www.espboards.dev/esp32/cyd-esp32-3248s035/
https://github.com/chacuavip10/CYD-3.5inch_ESP32-3248S035

# --- design
https://lvgl.espboards.dev/