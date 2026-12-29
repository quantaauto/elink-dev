# Dùng eLink Dev: đọc xe và xem qua USB

## Đọc vài số cơ bản trên VF 3, VF 6, VF 7

Chọn xe một lần bằng nút **Tự nhận xe** trên [trang eLink Dev](https://quanta.anyware.vn/dev/), bo sẽ nhớ. Hoặc gõ lệnh qua USB:

| Lệnh | Ý nghĩa |
|---|---|
| `Q1` | tự nhận: VF 3, hay VF 6 / VF 7 |
| `Q3` | xe VF 3 |
| `Q7` | xe VF 6 hoặc VF 7 |
| `Q0` | tắt, trở lại chỉ nghe |
| `q` | xem kết quả: % pin, số km đã đi, xe đang bật hay tắt |

- **Khi bật, bo có gửi gói vào xe**: mỗi giây một câu hỏi "đọc dữ liệu", chỉ vài câu cố định, không thay đổi gì trong xe.
- **Chỉ dùng khi xe đỗ và đang bật.** Xe không bật quá một phút, hoặc không trả lời, thì bo tự ngừng hỏi để khỏi giữ xe thức. Muốn
  hỏi lại thì rút bo ra cắm lại.
- Tự nhận dựa vào bộ phận nào của xe trả lời, không đọc số khung. Không phân biệt VF 6 với VF 7, và xe VinFast khác có thể bị
  nhận nhầm.
- Chọn đúng xe. Không bật trên xe hãng khác.
- % pin có thể lệch chút ít so với đồng hồ xe. Code: `firmware/main/car.c`.
- **Bản Dev này chưa chạy trên xe nào.** VF 6 dùng chung cách đọc với VF 7, cũng chưa đối chiếu với đồng hồ xe.

## Xem dữ liệu qua USB

Linux, dùng `can-utils` (500 kbit/s là `-s6`):

```sh
sudo slcand -o -c -s6 /dev/ttyACM0 can0
sudo ip link set can0 up
candump -t a can0
```

Máy nào cũng được, dùng Python:

```sh
pip install "python-can[serial,viewer]"
python -m can.viewer -i slcan -c /dev/ttyACM0 -b 500000
```

Gõ tay trong cửa sổ serial: `i` rồi Enter (gửi CR) để xem trạng thái bo, `O` để bắt đầu, `C` để dừng.

| Lệnh | Ý nghĩa |
|---|---|
| `S0` .. `S8` | tốc độ: 10, 20, 50, 100, 125, 250, 500, 800, 1000 kbit/s; chỉ đổi được khi đang dừng và chưa chọn xe; mất điện vẫn nhớ |
| `O`, `L` | bắt đầu; cả hai đều chỉ nghe |
| `C` | dừng |
| `Z0`, `Z1` | tắt, bật thời gian kèm theo mỗi gói: 4 số hex, tính bằng ms, mỗi phút đếm lại từ 0 |
| `V`, `N`, `F` | phiên bản, số serial, cờ lỗi (luôn là 0) |
| `i` | trạng thái: đã nhận, bị mất, lỗi đường CAN, điện 12 V |
| `t`, `T`, `r`, `R` | **bị từ chối** (trả về BEL): bo không gửi gói nào do máy tính đưa xuống |

## Giới hạn

- USB hoặc Bluetooth bị nghẽn thì mất gói. USB có đếm số gói mất (lệnh `i`), Bluetooth thì không.
- Chỉ đọc được CAN thường. ESP32-C3 không có CAN FD.
