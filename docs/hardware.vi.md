# Phần cứng

Bo eLink bản 0.1. Module ESP32-C3 SuperMini, flash 4 MB, không có PSRAM.

## Chân

| GPIO | Tên | Nối với |
|---|---|---|
| 0 | VBAT_SENSE | điện 12 V qua 1 MΩ / 100 kΩ (chia 11), ADC1 kênh 0 |
| 3 | CAN_TXD | chân 1 của TJA1042T/3 |
| 4 | CAN_RXD | chân 4 của TJA1042T/3 |
| 20 | CAN_STB | chân 8 của TJA1042T/3: cao = nghỉ, thấp = chạy |
| 8 | LED | đèn xanh trên module; cũng là chân chọn chế độ khởi động |
| 9 | BOOT | nút trên module: giữ thấp lúc khởi động = chế độ nạp |
| 18, 19 | USB | cổng USB-C trên module |

GPIO20 cũng là chân nhận mặc định của cổng UART in log. Hãy để cổng đó tắt như trong `sdkconfig.defaults`, nếu không chip CAN
sẽ vào chế độ nghỉ lúc nào không biết. Các chân còn lại của module không nối đi đâu.

## CAN

- CAN tốc độ cao, chân 6 (CAN-H) và 14 (CAN-L) của cổng OBD-II.
- **Không có điện trở 120 Ω**, vì trên xe đã có sẵn. Thử trên bàn thì tự gắn mỗi đầu dây một con.
- Khi nghỉ, chip CAN kéo RXD xuống thấp lúc đường CAN hoạt động lại. GPIO4 đánh thức được ESP32 từ chế độ ngủ sâu, nên bạn
  có thể tự viết firmware biết ngủ. Bản này thì không ngủ.

## Nguồn

- Lấy 12 V từ chân 16 của cổng OBD-II, có điện cả khi tắt xe. Dùng được từ 9 đến 16 V, có cầu chì tự phục hồi, chống xung
  điện và chống ngược cực.
- Chỉ cắm USB-C bo cũng chạy. Cắm cả hai cùng lúc được.
- Số đo thấp hơn ắc quy thật một chút, vì điện đi qua cầu chì và một diode trước khi đo. Chỉ cắm USB thì firmware báo 0.
