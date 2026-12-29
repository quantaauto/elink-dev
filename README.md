![QUANTA eLink Dev: cắm vào xe, xem dữ liệu, viết firmware của bạn](docs/images/banner.png)

# QUANTA eLink Dev

Cắm vào xe, xem dữ liệu xe trên điện thoại hoặc máy tính. Thích thì tự viết phần mềm cho nó.

### 👉 [Bắt đầu: quanta.anyware.vn/dev](https://quanta.anyware.vn/dev/)

Chưa có bo cũng xem được: bấm **Chạy thử không cần bo**. · [English](README.en.md)

> **Bản nháp:** chưa thử trên bo thật và trên xe.

## 1. Xem dữ liệu xe

1. Đỗ xe. Cắm bo vào cổng OBD-II dưới táp-lô, bên người lái. Bật xe.
2. Mở [trang eLink Dev](https://quanta.anyware.vn/dev/) bằng **Chrome**, trên máy tính hoặc điện thoại Android.
3. Bấm **Kết nối Bluetooth**, chọn **eLink-Dev**.
4. Bấm **Tự nhận xe** để xem % pin và số km (VF 3, VF 6, VF 7).

![Trang xem dữ liệu](docs/images/viewer.png)

*Số trong hình là số giả để chạy thử.*

## 2. Nạp firmware

Firmware là phần mềm chạy trong bo. Nạp ngay trên web, **không cần cài gì**.

1. Rút bo khỏi xe, cắm vào **máy tính** bằng cáp USB.
2. Mở [trang nạp](https://quanta.anyware.vn/dev/flash) bằng **Chrome**.
3. Bấm **Nạp file của tôi**, chọn file `.bin`.
4. Đánh dấu **Bo của tôi là eLink Dev**, bấm **Nạp file này**, chọn cổng **USB JTAG/serial**.

![Trang nạp firmware](docs/images/flash.png)

## 3. Tự viết firmware

Không cần giỏi lập trình. Tải repo về, mở bằng công cụ AI (Claude Code, Cursor, Copilot…) rồi nói điều bạn muốn, ví dụ:

> *"Cài giúp tôi mọi thứ cần thiết, rồi làm cho đèn trên bo nháy mỗi khi có dữ liệu."*

Repo có sẵn hướng dẫn cho AI. Muốn tự làm từng bước: [xem ở đây](docs/develop.vi.md).

## Hay gặp

| Chuyện gì | Làm gì |
|---|---|
| Kết nối được mà bảng trống | bình thường, nhiều xe chỉ trả lời khi được hỏi; bấm **Tự nhận xe** |
| Máy tính không thấy bo | đổi cáp USB khác, nhiều cáp chỉ để sạc |
| Vẫn không thấy | rút cáp, giữ nút **BOOT** trên bo, cắm lại rồi thả |
| Nạp nhầm file | nạp lại file khác là được |
| Dùng iPhone | trang web chỉ chạy thử được, hãy dùng máy khác |

## Nhớ ba điều

1. **Rời xe thì rút bo ra**, để lâu sẽ yếu ắc quy.
2. **Chỉ dùng khi xe đang đỗ.**
3. **QUANTA chỉ bán phần cứng.** Phần mềm là bản mẫu miễn phí, bạn tự chịu trách nhiệm khi dùng trên xe. [Đọc thêm](SAFETY.vi.md)

---

**Cho người rành kỹ thuật:** [dùng qua USB và bảng lệnh](docs/usage.vi.md) · [Bluetooth](docs/bluetooth.vi.md) ·
[phần cứng](docs/hardware.vi.md) · [cứu bo](docs/flashing.vi.md) · [hướng dẫn cho AI](AGENTS.md)

Đây không phải eLink thường: eLink thường đã khoá, không nạp được firmware này. Code theo giấy phép [Apache-2.0](LICENSE); tên, logo và
hình ảnh thuộc về QUANTA. Không phải sản phẩm của VinFast.
