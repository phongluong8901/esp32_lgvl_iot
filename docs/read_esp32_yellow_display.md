# --- ESP32-3248S035R
Ngoài các cụm ESP32, Reset/Boot, CH340C đã phân tích ở trên, dưới đây là chi tiết 7 cụm còn lại và 2 điểm lệch quan trọng giữa bảng pinout và mạch thật ông cần đặc biệt chú ý:

1. Dải linh kiện mặt trước (thanh ngang trên cùng ảnh c7_2.jpg)LED RGB (LED1): Đèn LED 3 màu tích hợp ở mặt trước màn hình, kích mức LOW để sáng, nối vào GPIO 4 (Đỏ), GPIO 16 và GPIO 17 (Xanh lá / Xanh dương).Quang trở (cds / R21 - mã GT36516): Cảm biến ánh sáng môi trường nối vào GPIO 34 (chân chỉ đọc ADC). Ông có thể đọc giá trị analog ở chân này để tự động tăng/giảm độ sáng màn hình ngày và đêm.   

2. Cụm Cảm ứng (U3 - XPT2046 và rắc TP-C)
Bản cảm ứng điện trở (R - có hàn U3): Chip XPT2046 nằm ngay dưới nút BOOT, kèm 4 tụ lọc C18–C21. Nhìn các ô màu xanh lá nhạt trong bảng c6.png, nó dùng chung bus SPI (SCLK=14, MOSI=13, MISO=12) với màn hình LCD, chỉ tách riêng chân chọn chip CS = IO33 và chân báo chạm INT(IRQ) = IO36.

Bản cảm ứng điện dung (C - rắc TP-C ở giữa mạch): Trên bản mạch của ông, rắc cáp nhỏ TP-C này bỏ trống. Nếu là bản điện dung (dùng chip GT911 qua I2C), nó sẽ chiếm SCL=32, SDA=33, RST=25 và INT=21 (trùng ô tím IO33 và ô cam IO21 trong bảng).   
c7.jpg
+ 1

3. Cụm Âm thanh (U5 - 8002A & Cổng P4 - SPEAK)
Nằm ở mép trái giữa mạch (vùng chữ Audio).

Tín hiệu analog từ GPIO 26 đi qua dàn điện trở và tụ lọc (R4, R7–R9, C7–C12) để chặn dòng DC và định độ lợi (Gain), sau đó vào IC khuếch đại công suất U5 (8002A / SC8002B).

Đầu ra là 2 chân vi sai VO1 và VO2 đưa ra rắc trắng 2 chân P4 (SPEAK) kéo thẳng loa 4Ω 3W.   
c7.jpg
+ 1

4. Cụm điều khiển đèn nền (Q2 - AO3402)
Nằm bên mép phải giữa mạch (LED Driver), gồm MOSFET kênh N AO3402 và cặp điện trở R10, R11.

Chân GPIO 27 (BLK) không cấp nguồn trực tiếp cho LED nền mà chỉ xuất tín hiệu PWM kích vào cực Gate của Q2 để đóng/ngắt dòng lớn cho đèn nền màn hình.

5. Cụm Khe thẻ nhớ MicroSD (TF)Nằm bên phải, phía dưới cổng CN1, kèm dãy điện trở kéo lên RN2 và tụ lọc C9.Chạy trên bus VSPI độc lập hoàn toàn với màn hình (CLK=18, MOSI=23, MISO=19, CS=5) nên ông có thể đọc ảnh/nhạc từ thẻ nhớ mà không bị xung đột bus SPI với ST7796.   

6. Cụm Nguồn kép (2x AMS1117, Q1 - AO3401, D1)
Nằm ở góc dưới bên trái. Điểm rất tốt của board 3.5 inch này là dùng 2 con IC ổn áp AMS1117-3.3V chạy độc lập: một nhánh cấp riêng 3.3V-ESP cho vi điều khiển, nhánh còn lại cấp 3.3V-TFT cho màn hình và ngoại vi, giúp giảm nhiễu và chống reset khi màn hình ăn dòng lớn.

Bên dưới là MOSFET AO3401 (Q1) và diode D1 (1N5819W) bảo vệ nguồn đầu vào 5V từ cổng USB (USB1) và cổng nguồn phụ P1 (VIN, TX, RX, GND).   
c7.jpg
+ 1

7. Cụm Chip nhớ phụ (U4 - 25Q32 4MB)
Nằm ở chính giữa, ngay dưới chân module ESP32 (25Q32JVS10). Trên ảnh tham khảo có vẽ chip nhớ 4MB nhưng trên một số lô mạch thực tế (như ảnh c5.jpg ông gửi trước đó) vị trí này nhà sản xuất để trống vì bên trong nắp sắt ESP-WROOM-32 đã có sẵn 4MB Flash.   
c5.jpg
+ 1