# ---
Dưới đây là tài liệu tổng hợp về kiến trúc phần cứng, luồng đi của dòng điện trên board ESP32-3248S035 (CYD 3.5 inch) và danh sách các thư viện (library) tốt nhất hiện nay cho dòng ESP32 tích hợp sẵn màn hình.

1. Sơ đồ các khối thành phần trên board ESP32-3248S035
Trên mặt sau của board mạch thường được chia thành 6 khối chức năng chính:

Khối vi xử lý trung tâm (ESP32-WROOM-32): Chứa chip lõi kép 240MHz, 520KB SRAM, 4MB Flash, Wi-Fi và Bluetooth BLE. Toàn bộ việc xử lý logic, đọc cảm biến, xuất dữ liệu SPI ra màn hình và phát DAC ra loa đều nằm ở đây.

Khối nguồn & Nạp code (USB-C / Micro-USB):

IC chuyển đổi USB-to-UART (CH340C): Nhận tín hiệu USB từ máy tính, chuyển thành giao tiếp Serial (TX/RX qua GPIO 1, GPIO 3) để nạp firmware và đọc Serial Monitor.

Cặp transistor NPN (thường là S8050 hoặc UMH3N): Tạo mạch Auto-Reset (DTR/RTS nối EN và GPIO 0) để PlatformIO tự đưa chip vào chế độ nạp mà không cần bấm nút BOOT.

IC ổn áp tuyến tính (AMS1117-3.3 hoặc ME6211): Hạ áp từ 5V USB xuống 3.3V (dòng tối đa khoảng 500–800mA) cấp cho ESP32, IC màn hình, cảm ứng và thẻ nhớ.

Khối màn hình & Đèn nền (ST7796 320x480):

Giao tiếp qua bus HSPI (MOSI: 13, MISO: 12, SCLK: 14, CS: 15, DC: 2).

Transistor/MOSFET điều khiển đèn nền (BL: GPIO 27): Do đèn nền LED tiêu thụ dòng lớn (~60–120mA), chân GPIO 27 của ESP32 không kéo trực tiếp mà kích vào cực B/G của transistor để đóng/ngắt (hoặc băm xung PWM chỉnh độ sáng).

Khối cảm ứng điện trở (XPT2046): Chạy chung đường truyền SPI hoặc chân CS riêng (TOUCH_CS: 33), đọc điện áp phân áp trên 2 lớp màng điện trở khi có ngón tay nhấn xuống rồi chuyển đổi ADC 12-bit gửi tọa độ X, Y về ESP32.

Khối âm thanh (SC8002B / FM8002E):

Là IC khuếch đại công suất âm thanh Class-AB (~1.5W–3W ở tải 4Ω).

Nhận tín hiệu analog từ chân DAC (GPIO 26) qua tụ chặn DC, sau đó khuếch đại vi sai (BTL - Bridge-Tied Load) đẩy thẳng ra 2 chân cổng SPEAK cho loa ngoài.

Khối mở rộng & Ngoại vi phụ:

Khe thẻ nhớ MicroSD (TF Card): Dùng chuẩn SPI (thường chung bus hoặc dùng VSPI riêng ở các chân 5, 18, 19, 23).

LED RGB tích hợp (Active LOW): Thường nối vào GPIO 4 (Đỏ), GPIO 16 (Xanh lá), GPIO 17 (Xanh dương) — xuất mức LOW (0V) để sáng.

Cảm biến ánh sáng (LDR / Quang trở): Nối qua cầu phân áp vào chân ADC GPIO 34 để tự động chỉnh độ sáng màn hình.

Các cổng JST 4-pin trắng (CN1, P3, EXT): Lôi sẵn 3.3V, GND, và các chân I/O trống (GPIO 21, GPIO 22, GPIO 35) để cắm cảm biến ngoài như SHT3x/SHT4x qua I2C.

# ---
3. Các thư viện (Library) tốt nhất cho ESP32 có sẵn màn hình
Tùy vào mục đích dự án và việc board dùng chip gì (ESP32 thường hay ESP32-S3), ông có thể chọn 1 trong các nhóm thư viện sau:

TFT_eSPI (Bodmer)	Nhanh, tối ưu thanh ghi SPI cho ESP32, hỗ trợ tốt ST7796 + XPT2046 trong cùng 1 config.	Làm UI thuần (native), vẽ biểu đồ/text đơn giản tốc độ cao, tiết kiệm RAM.

LovyanGFX	Nhanh hơn hoặc ngang TFT_eSPI, hỗ trợ DMA tốt, tự cấu hình bằng code C++ (LGFX class) mà không phải sửa file User_Setup.h hay nhồi build_flags phức tạp.	Quản lý nhiều màn hình khác nhau hoặc muốn đổi từ ESP32 sang ESP32-S3 mượt mà, hỗ trợ Sprite/Double-buffer tốt.

Arduino_GFX	Hỗ trợ rất nhiều driver màn hình mới (RGB Parallel, QSPI, SPI tròn GC9A01, chữ nhật ST7796...), code gọn.	Dùng các board màn hình lạ hoặc màn hình độ phân giải cao.

LVGL (8.3 / 8.4 / 9.x)	Thư viện UI đầy đủ widget (nút bấm, slider, chart, keyboard, animation, theme tối/sáng).	Làm giao diện dạng App Launcher / Smart Home phức tạp. Trên ESP32 thường nên tắt shadow/animation để nhẹ CPU.

ESP32_Display_Panel + esp_lcd (Espressif)	Thư viện chính chủ của Espressif chạy trên nền ESP-IDF (hoặc Arduino), tối ưu riêng cho DMA và giao tiếp tốc độ cao.	Làm sản phẩm thương mại trên ESP-IDF hoặc dùng board ESP32-S3 có PSRAM.

ESP-WHO / ESPHome	Firmware/framework sẵn cho Smart Home (YAML -> tự biên dịch chạy màn hình + cảm biến + WiFi + MQTT/Home Assistant).	Muốn tích hợp nhanh với Home Assistant mà không phải tự viết từng màn hình bằng C++.


# ---
1. Sơ đồ mạch, PCB & Pinout của board ESP32-3248S035 (CYD 3.5")
Kho tài liệu đầy đủ cho bản 3.5 inch (Type-C & MicroUSB, có sẵn PCB layout, GPIO pinout, phần mod phần cứng): GitHub - chacuavip10/CYD-3.5inch_ESP32-3248S035

Tài liệu bảng chân GPIO chi tiết & Board Support Package (Sunton ESP32-3248S035): GitHub - ardnew/ESP32-3248S035

Kho tài liệu cộng đồng CYD (tham khảo thêm về mạch, add-on, troubleshooting và các thư viện hiển thị): GitHub - witnessmenow/ESP32-Cheap-Yellow-Display

# ---
2. Datasheet gốc (PDF) của từng IC & Cảm biến
Vi điều khiển ESP32-WROOM-32 (Espressif): ESP32-WROOM-32 Datasheet (PDF)

IC điều khiển màn hình ST7796S (Sitronix): ST7796S Datasheet (PDF)

IC cảm ứng điện trở XPT2046: XPT2046 Datasheet (PDF)

IC khuếch đại loa SC8002B (3W Audio Amplifier): SC8002B Datasheet (AllDatasheet)

Cảm biến nhiệt độ/độ ẩm SHT3x-DIS (Sensirion): Datasheet SHT3x-DIS (PDF)