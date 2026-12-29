# Nạp và cứu bo

Cách dễ nhất là nạp bằng web: xem [README](../README.md#2-nạp-firmware).

Chip có sẵn cổng USB: Linux, macOS và Windows 10 trở lên không cần cài driver.

**Máy không thấy bo**

1. Đổi cáp khác. Nhiều cáp USB-C chỉ sạc, không có dây dữ liệu.
2. Giữ nút BOOT trên module, cắm cáp, rồi thả ra. Lúc này chip chờ nạp và không chạy firmware nào, nên cách này dùng được dù
   trong bo đang có gì.

**Xoá sạch làm lại từ đầu**

```sh
cd firmware
idf.py -p /dev/ttyACM0 erase-flash
idf.py -p /dev/ttyACM0 flash
```

Cách này xoá luôn các máy đã ghép Bluetooth. Nhớ gỡ bo khỏi cài đặt Bluetooth của điện thoại nữa.

**Đừng lỡ tay khoá chip.** Hai tuỳ chọn "Secure Boot" và "flash encryption" của ESP-IDF đốt cầu chì trong chip vĩnh viễn. Bật
lên rồi thì bo không còn nạp tự do được nữa, và không ai gỡ lại được.
