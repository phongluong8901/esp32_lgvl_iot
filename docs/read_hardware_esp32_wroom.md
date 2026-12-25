# --- 
Đây là sơ đồ mạch tham chiếu tối thiểu (Peripheral Schematics) trích từ datasheet của module ESP32-WROOM-32 (U1), cho thấy cách nối các linh kiện bắt buộc để con chip có thể cấp nguồn ổn định, nạp code và debug. Sơ đồ này được chia thành 6 cụm chức năng chính:   

1. Cụm nguồn & Lọc nhiễu (VDD33, C1, C2)
Chân số 2 (3V3) nhận nguồn 3.3V, còn các chân 1 (GND1), 15 (GND2), 38 (GND3) và 39 (P_GND - miếng đồng tản nhiệt ở bụng module) đều nối xuống mass (GND).

Tụ C1 (10uF): Tụ lọc nguồn tần số thấp, đóng vai trò như một "bình tích điện" nhỏ để bù dòng tức thời khi Wi-Fi/Bluetooth phát xung mạnh, tránh sụt áp đột ngột.

Tụ C2 (0.1uF / 100nF): Tụ lọc nhiễu cao tần (decoupling), đặt càng sát chân 3V3 của module càng tốt để triệt tiêu nhiễu xung từ mạch số bên trong chip.   
image_a2e504.png

2. Cụm khởi động trễ / Reset (EN, R1, C3)
Chân số 3 (EN - Chip Enable) hoạt động ở mức cao (kéo lên 3.3V để chạy, kéo xuống GND để reset chip).

Mạch trễ RC (R1 kéo lên VDD33, C3 nối xuống GND): Ký hiệu TBD nghĩa là chọn giá trị tùy mạch (thực tế chuẩn của Espressif là R1 = 10kΩ, C3 = 0.1uF hoặc 1uF).

Cơ chế hoạt động: Ngay khoảnh khắc mới cấp điện, tụ C3 đang rỗng nên giữ chân EN ở mức thấp trong vài mili-giây. Khi nguồn 3.3V đã lên đủ và ổn định, tụ C3 nạp đầy qua R1 làm điện áp tại EN tăng lên mức cao -> ESP32 lúc này mới chính thức khởi động, tránh tình trạng treo chip lúc mới cắm điện.   
image_a2e504.png

3. Cụm nạp code (J1 - UART DOWNLOAD)
Gồm 3 chân: chân 1 (GND), chân 2 nối RXD0 (chân 34 của U1), chân 3 nối TXD0 (chân 35 của U1).

Đây là cổng giao tiếp nối tiếp để cắm mạch chuyển đổi USB-to-UART (như CH340, CP2102) dùng cho việc nạp firmware và xem log trên Serial Monitor.   
image_a2e504.

4. Cụm chọn chế độ khởi động (J2 - BOOT OPTION)
Nối giữa chân 25 (IO0) và GND.

IO0 là chân cấu hình khởi động (strapping pin):

Để hở J2 (mức CAO mặc định): Khi cấp nguồn/reset, ESP32 chạy chương trình đã lưu trong Flash.

Nối tắt J2 (kéo IO0 xuống GND): Khi reset, ESP32 nhảy vào chế độ Download Boot để chờ nhận firmware mới qua cổng J1.

5. Cụm Debug phần cứng (U2 - JTAG & R2–R5)Cổng U2 đưa ra 4 dây chuẩn JTAG để gắn mạch debug chuyên dụng (như ESP-Prog, J-Link) cho phép đặt breakpoint, soi thanh ghi theo thời gian thực:MTMS -> qua R2 -> IO14 (chân 13)MTDI -> qua R3 -> IO12 (chân 14)MTCK -> qua R4 -> IO13 (chân 16)MTDO -> qua R5 -> IO15 (chân 23)4 điện trở R2, R3, R4, R5 (100R = 100Ω): Là điện trở đệm nối tiếp (series damping), giúp giảm dội sóng tín hiệu xung vuông tốc độ cao (ringing) và hạn chế dòng sự cố bảo vệ chân GPIO.Ý nghĩa dòng cảnh báo dưới cùng ("MTDI should be kept at a low electric level when powering up the module"): Chân MTDI chính là IO12. Lúc vừa cấp nguồn, ESP32 kiểm tra IO12 để chọn điện áp nuôi chip Flash nội bộ (VDD_SDIO): mức THẤP (0V) chọn 3.3V (chuẩn của WROOM-32), còn nếu bị kéo lên CAO (3.3V) thì chip sẽ hạ áp Flash xuống 1.8V, làm Flash không đọc được và ESP32 bị treo/reset liên tục. (Lưu ý: trên board CYD của ông, IO12, IO13, IO14, IO15 đang được dùng làm bus HSPI cho màn hình ST7796 nên không dùng song song với JTAG được).   

- 
1. U1 (ESP-WROOM-32)	Khối hộp kim loại lớn ở góc trên bên trái (ESP-WROOM-32)	Vi xử lý trung tâm; các chân IO12, IO13, IO14, IO15 (cụm JTAG U2 trên sơ đồ) đã được nối thẳng vào bus SPI của màn hình ST7796 nên trên

2. Cụm EN / R1 / C3	Nút nhấn RESET cùng cụm điện trở, tụ dán (R1, C4, C5) ngay sát bên trái module ESP32	Tạo mạch trễ khởi động RC và cho p

3. J2 (BOOT OPTION)	Nút nhấn BOOT ngay dưới nút RESET	Nối chân IO0 xuống GND để đưa chip vào chế độ nạp firmware thủ công.

4. J1 (UART DOWNLOAD)	IC CH340C (16 chân) + cặp transistor T1, T2 (S8050/S9013) ở góc dưới bên phải gần cổng USB	Chuyển đổi USB sang TXD0/RXD0 và tự động kích EN/IO0 (Auto-Reset) để nạp code không cần bấm nút.

5. Nguồn VDD33 / C1 / C2	Cặp IC ổn áp AMS1117 + các tụ lọc dán (10uF, 0.1uF) ở góc dưới bên trái	
Hạ áp từ 5V USB xuống 3.3V cấp riêng cho ESP32 (3.3V-ESP) và màn hình (3.3V-TFT). 
image_a2e504.png
+ 2

# ---
Đây là sơ đồ mạch bên trong nắp sắt của module ESP32-WROOM-32 (tức là ruột gan nằm ẩn bên dưới khối hộp kim loại U1 ở sơ đồ trước). Nếu gắp nắp chống nhiễu của module ra, ông sẽ thấy 7 cụm mạch cốt lõi sau:

1. Chip vi xử lý trung tâm (U2 - ESP32-D0WDQ6)
Đây là con chip silicon lõi kép QFN48 (48 chân xung quanh + chân 49 là miếng đồng GND tản nhiệt dưới bụng chip).

Chân số 9 (CHIP_PU) chính là chân EN được đưa ra ngoài để reset/bật chip.

Các chân GPIO, U0TXD/U0RXD, MTMS/MTDI/MTCK/MTDO được kéo thẳng ra hàng chân hàn viền ngoài của module.   
c2.png

2. Cụm thạch anh tạo xung nhịp (U1, C1, C2)U1 là thạch anh 40MHz (độ sai số +/- 10ppm), nối vào 2 chân XTAL_P (45) và XTAL_N (44) để tạo xung nhịp gốc cho CPU và đồng bộ tần số sóng Wi-Fi/Bluetooth.Hai tụ tải C1, C2 (22pF) nối xuống GND giúp mạch dao động khởi động ổn định và giữ chuẩn tần số (giá trị tụ này có thể thay đổi tùy thông số tụ tải của hãng thạch anh).   

3. Cụm Ăng-ten RF & Phối hợp trở kháng (ANT1, C14, C15, L4)
ANT1 (PCB ANT) chính là phần đường đồng ngoằn ngoèo lòi ra ở đầu module WROOM-32.

Cụm C14, C15, L4 (ghi TBD - cân chỉnh theo thiết kế PCB thực tế) tạo thành mạch phối hợp trở kháng 50Ω (Pi-network) nối vào chân LNA_IN (chân 2).

Tác dụng của cụm này là tối ưu công suất phát sóng 2.4GHz, lọc sóng hài bậc cao và ngăn sóng RF phản xạ ngược lại làm suy hao tín hiệu hoặc nóng chip.   
c2.p

4. Cụm bộ nhớ ngoài SPI Flash (U3 - FLASH)
Chip nhớ Flash 8 chân (trên mạch của ông là loại 4MB) dùng để lưu toàn bộ firmware, giao diện LVGL, font chữ.

Giao tiếp với U2 theo chuẩn Quad-SPI (4 đường dữ liệu) qua 6 chân: SCS/CMD, SCK/CLK, SDI/SD1, SDO/SD0, SWP/SD3, SHD/SD2. Vì 6 chân này đã bị chiếm dụng cứng cho Flash bên trong nên bên ngoài ta không được dùng làm GPIO thường.

Nguồn VCC (chân 8 của U3) lấy trực tiếp từ chân 26 (VDD_SDIO) của ESP32 (kèm tụ lọc C18 = 1uF). Đây chính là lý do ở sơ đồ trước có cảnh báo chân MTDI (GPIO12): chân MTDI quyết định điện áp VDD_SDIO xuất ra là 3.3V hay 1.8V để nuôi con Flash U3 này.   
c2.png

5. Cụm lọc nội bộ cho khối Analog/RF (CAP1, CAP2, R1, C5, C6)Chân 48 (CAP1) và 47 (CAP2) nối với mạng RC gồm R1 = 20kΩ, C5 = 10nF và C6 = 3.3nF.Đây là bộ lọc ngoài cho mạch vòng khóa pha (PLL) và bộ ổn áp nội bộ nuôi phần cao tần, giúp giảm nhiễu pha (phase noise) để kết nối Wi-Fi ổn định hơn.   

6. Cụm tụ cho bộ khuếch đại cảm biến (C16, C17)
Hai tụ 270pF nối giữa cặp SENSOR_VP / SENSOR_CAPP và SENSOR_VN / SENSOR_CAPN.

Cụm này phục vụ cho mạch tiền khuếch đại độ nhiễu thấp (Low-Noise Amplifier) tích hợp sẵn ở đầu vào ADC1 khi đo các tín hiệu analog rất nhỏ.

7. Hệ thống phân chia nhánh nguồn & Tụ lọc nhiễu (VDD33)
Chip ESP32 tách riêng nguồn 3.3V thành nhiều nhánh độc lập kèm dàn tụ lọc sát chân để tránh nhiễu xung từ khối này đánh sập khối kia:

Nhánh công suất RF (VDD3P3 - chân 3, 4): Dùng tới 4 tụ mắc song song (C11 = 1uF, C12 = 10uF, C13 = 10uF, C10 = 0.1uF) để trữ điện gánh dòng đỉnh tức thời rất lớn khi phát Wi-Fi.

Nhánh nguồn Analog (VDDA - chân 1, 43, 46): Lọc bằng C3 (100pF), C20 (1uF) và C9 (0.1uF). Tụ 100pF chuyên triệt nhiễu siêu cao tần GHz.

Nhánh CPU & Digital (VDD3P3_CPU - chân 37): Lọc bằng C4 (0.1uF).

Nhánh RTC (VDD3P3_RTC - chân 19): Lọc bằng C19 (0.1uF), cấp nguồn cho khối đồng hồ thời gian thực và bộ nhớ duy trì khi chip vào chế độ ngủ sâu (Deep Sleep).   
c2.png