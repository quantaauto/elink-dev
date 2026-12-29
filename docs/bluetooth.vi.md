# Bluetooth

Tên `eLink-Dev-XXXX`. Mỗi lúc chỉ một máy kết nối. Mọi số đều là little endian.

| | UUID | |
|---|---|---|
| Service | `a6da8000-9898-4869-b65a-1685d87968d4` | có trong gói quảng bá |
| Gói CAN | `a6da8001-9898-4869-b65a-1685d87968d4` | notify |
| Trạng thái | `a6da8002-9898-4869-b65a-1685d87968d4` | read |

Cả hai cần kết nối đã mã hoá. Điện thoại hoặc máy tính tự ghép ở lần đọc đầu tiên, không hỏi mã ("Just Works").

## Gói CAN

Mỗi thông báo chứa một hoặc nhiều bản ghi trọn vẹn, gửi ít nhất mỗi 50 ms khi có gói.

| Số byte | Nội dung |
|---|---|
| 4 | thời gian tính bằng ms từ lúc bo khởi động |
| 4 | mã gói; bit 31 bật: mã 29 bit; bit 30 bật: gói hỏi (remote frame) |
| 1 | độ dài, 0 đến 8 |
| theo độ dài | dữ liệu; gói hỏi thì không có |

Bit 29 của mã gói luôn là 0. Thời gian đếm lại từ 0 sau khoảng 49 ngày.

Với cỡ gói Bluetooth nhỏ nhất (MTU 23) thì vừa một bản ghi. Hệ điều hành cho phép thì hãy xin MTU 247.

## Trạng thái

| Số byte | Nội dung |
|---|---|
| 2 | phiên bản của định dạng này: 1 |
| 2 | điện 12 V của xe, tính bằng mV; 0 = không đo được |
| 4 | tốc độ CAN, bit/s |
| 4 | số gói đã nhận |
| 4 | số gói bị mất trong bo |
| 4 | số lỗi đường CAN |

Các số đếm tính từ lúc bo khởi động; riêng số lỗi đường CAN đếm lại khi đổi tốc độ. App gặp phiên bản lạ thì nên từ chối; bản
sau của phiên bản 1 có thể dài hơn.

Không đổi được tốc độ CAN qua Bluetooth, trừ khi chọn xe. Đặt một lần qua USB (`S0` .. `S8`), bo sẽ nhớ.

## Số liệu của xe

`a6da8003-9898-4869-b65a-1685d87968d4`, đọc và ghi, cần mã hoá.

**Ghi** một byte để chọn xe: 0 không chọn, 1 = tự nhận, 3 = VF 3, 7 = VF 6 hoặc VF 7. Bo nhớ lựa chọn, đặt tốc độ CAN 500 kbit/s và bắt
đầu hỏi xe. Trước khi ghi 1, 3 hoặc 7, app phải báo cho người dùng biết bo sẽ gửi câu hỏi vào xe. **Đọc**:

| Số byte | Nội dung |
|---|---|
| 2 | phiên bản của định dạng này: 1 |
| 1 | xe đang đọc: 0 chưa chọn, 1 chưa nhận ra, 3 = VF 3, 7 = VF 6 hoặc VF 7 |
| 1 | trạng thái: 0 tắt, 1 đang kiểm tra, 2 đang hỏi, 3 ngừng vì xe không bật, 4 ngừng vì xe không trả lời, 5 ngừng vì sai đường CAN, 6 đang nhận xe |
| 1 | nguồn xe: 0 tắt, 1 phụ kiện, 2 bật, 0xFF không biết |
| 1 | người dùng đã chọn gì: 0, 1, 3 hoặc 7 |
| 2 | pin, đơn vị 0,1 %, 0xFFFF không biết |
| 4 | số km, 0xFFFFFFFF không biết |

Ở trạng thái 3 đến 5, các số là số cũ lần cuối, không phải số hiện tại.
