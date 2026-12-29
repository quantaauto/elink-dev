# Tự viết firmware cho eLink Dev

Dành cho người mới. Làm lần lượt từ trên xuống, mỗi bước thấy đúng kết quả rồi mới sang bước sau.

## Cách nhanh nhất: nhờ AI làm cùng

Repo có sẵn file [AGENTS.md](../AGENTS.md) để AI viết code (Claude Code, Codex, Cursor, Copilot…) hiểu bo này: chân nào, biên dịch
ra sao, sửa ở đâu, điều gì không được làm. Tải repo về, mở thư mục bằng công cụ AI của bạn rồi nói bằng tiếng Việt, ví dụ:

- *"Cài giúp tôi mọi thứ cần thiết, biên dịch rồi nạp vào bo đang cắm."*
- *"Chỉ gửi sang điện thoại những gói có mã 0x123."*
- *"Đèn xanh trên bo nháy mỗi khi nhận được gói CAN."*
- *"Tôi đo được trên xe của tôi: hỏi địa chỉ này, mã này, ra số km. Thêm xe này vào `car.c` và viết bài thử."*
- *"Bo không lên sau khi nạp, giúp tôi đưa về bản gốc."*

Dùng AI chat trên web thì dán nội dung `AGENTS.md` vào trước, rồi mới hỏi.

**AI không biết mã đọc của xe bạn.** Nó đưa ra một mã mà không nói đo ở đâu thì coi như đoán. Luôn so với đồng hồ xe. AI viết code
gửi gói vào xe thì bạn vẫn là người chịu trách nhiệm: đọc [SAFETY.vi.md](../SAFETY.vi.md).

Muốn tự làm từng bước thì theo phần dưới đây.

## 1. Cài công cụ

- Cài [VS Code](https://code.visualstudio.com/) và tiện ích **ESP-IDF** của Espressif, chọn ESP-IDF 6.1. Hoặc cài
  [bản dòng lệnh](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/get-started/).
- Chuẩn bị cáp USB-C **có dây dữ liệu**.

## 2. Tải code và biên dịch, chưa sửa gì

```sh
git clone https://github.com/quantaauto/elink-dev.git
cd elink-dev/firmware
idf.py build
```

Kết quả đúng: dòng cuối có `Project build complete`.

Muốn có một file `.bin` để [nạp bằng web](../README.md#2-nạp-firmware) hoặc gửi cho người khác:

```sh
idf.py merge-bin -o elink-dev.bin
```

File nằm ở `firmware/build/elink-dev.bin`.

## 3. Nạp vào bo

Rút bo khỏi xe, cắm vào máy tính:

```sh
idf.py -p /dev/ttyACM0 flash        # Windows: -p COM5, macOS: -p /dev/cu.usbmodem*
```

Máy không thấy bo: giữ nút BOOT, cắm cáp, rồi thả ra. Xem thêm [flashing.vi.md](flashing.vi.md).

## 4. Xem bo đã chạy chưa

```sh
python -m pip install pyserial
python -m serial.tools.miniterm --eol CR /dev/ttyACM0 115200
```

Gõ `i` rồi Enter. Kết quả đúng: một dòng bắt đầu bằng `# elink-dev`. Thoát bằng `Ctrl+]`.

## 5. Sửa thử: đèn đổi trạng thái khi thấy một gói

Mở `firmware/main/main.c`. Thêm vào đầu file, cạnh các dòng `#include`:

```c
#include "driver/gpio.h"

#define PIN_LED 8
#define MY_ID   0x123 /* mã gói bạn muốn theo dõi */
```

Trong `app_main`, thêm **trước** dòng `int64_t flushed = 0;`:

```c
    gpio_set_direction(PIN_LED, GPIO_MODE_OUTPUT);
    bool led = false;
```

Trong vòng lặp, thêm **ngay trước** dòng `ble_add(&frame);`:

```c
            if (frame.id == MY_ID && !frame.ext) {
                led = !led;
                gpio_set_level(PIN_LED, led);
            }
```

Biên dịch và nạp lại như bước 2 và 3. Mọi gói nhận được đều đi qua chỗ này, nên đây là nơi đặt code của bạn:

| Trường | Nội dung |
|---|---|
| `frame.id`, `frame.ext` | mã gói; `ext` là mã 29 bit |
| `frame.len`, `frame.data[0..7]` | độ dài và dữ liệu |
| `frame.time_ms` | thời gian từ lúc bo khởi động |

Đừng để code ở đây chờ lâu (`vTaskDelay`, gọi mạng): trong lúc chờ, gói mới sẽ bị mất.

## 6. Tìm ý nghĩa của một gói

1. Cho xe đỗ, mở bảng xem dữ liệu.
2. Đổi **một thứ duy nhất**, ví dụ bật đèn, rồi xem byte nào đổi theo.
3. Tắt đi, xem byte đó có về giá trị cũ không. Lặp lại vài lần cho chắc.

Bảng trống thì đọc mục "Hay gặp" trong [README](../README.md): nhiều xe không tự phát dữ liệu ra cổng
OBD-II.

## 7. Thử không cần xe

Dùng một bộ CAN USB làm "xe giả": nối CAN-H với CAN-H (chân 6), CAN-L với CAN-L (chân 14), nối chung mass (chân 4 hoặc 5), và
gắn điện trở 120 Ω ở hai đầu dây. Khi chỉ nghe, bo **không xác nhận gói**: trên dây phải có thêm một thiết bị CAN bình
thường khác, nếu không bên gửi sẽ báo lỗi và gửi lặp lại mãi.

## Trước khi thêm phần gửi

Đọc [SAFETY.vi.md](../SAFETY.vi.md). Firmware này cố ý chỉ gửi được một loại gói: câu hỏi "đọc dữ liệu"
(`can_send_read` trong `can.c`). Tự thêm loại khác là bạn tự chịu trách nhiệm.

## Góp code

Fork repo, tạo nhánh, sửa, rồi mở Pull Request. Ghi rõ bạn đã thử trên bo thật chưa và thấy gì. Đừng gửi bản ghi CAN có số
khung xe.
