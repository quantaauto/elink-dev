# An toàn và trách nhiệm

**QUANTA chỉ bán phần cứng.** Firmware trong repo này là bản mẫu, cho miễn phí, dùng sao cũng được và **không kèm bảo đảm
nào**. Cắm bo vào xe, bật phần hỏi xe, nạp hay sửa firmware là quyết định của bạn, và **bạn tự chịu trách nhiệm** về kết quả:
hư hỏng, lỗi xe, tai nạn, mất bảo hành xe.

QUANTA chịu trách nhiệm về lỗi phần cứng của bo khi giao tới tay bạn. Bo hỏng do firmware bạn tự viết, đấu sai dây hay tự sửa
mạch thì không thuộc phần này.

Đường CAN nối các bộ phận lái, phanh và chạy của xe. Một gói sai vào lúc sai có thể làm người bị thương.

**Mặc định firmware này làm gì.** Nó chạy bộ CAN ở chế độ chỉ nghe và không nối bộ CAN với chân gửi. Chân gửi luôn được giữ ở mức
cao, là mức mà chip CAN để yên đường truyền. Các lệnh SLCAN dùng để gửi đều bị từ chối.

**Khi đã chọn xe** (`Q1`, `Q3`, `Q7`, hoặc trong app) thì bo không còn chỉ nghe: mỗi giây nó gửi cho xe một câu hỏi "đọc dữ liệu", chỉ vài câu cố định. Các
câu này không dùng để thay đổi gì, nhưng vẫn là gửi gói vào xe và không được hãng xe duyệt. Chỉ dùng khi xe đỗ và đã chọn đúng
xe. `Q0` để tắt.

**Điều nó không bảo đảm được.** Bản thân bo không có khoá chặn việc gửi. Sửa firmware là gửi được. "Chỉ nghe" là do code này,
không phải do phần cứng.

**Nếu bạn sửa code:**

- Thử hết trên bàn trước, với mạch CAN của riêng bạn.
- Không gửi gì vào xe đang chạy, hoặc xe không phải của bạn.
- Bạn tự chịu trách nhiệm về phần mình sửa: hư hỏng, lỗi xe, và việc bảo hành xe.

**Trên xe:**

- Chỉ cắm và xem khi xe đang đỗ. Không dùng khi đang lái.
- Rời xe thì rút bo ra: bo không tự ngủ và rút ắc quy 12 V từ từ.
- Rút bo ra trước khi đưa xe vào xưởng.
- Bảng đồng hồ hiện cảnh báo thì rút bo ra ngay.

**Riêng tư.** Bản ghi CAN có thể chứa số khung xe, và xe đã đi thế nào. Xem lại trước khi gửi cho người khác. Ghép Bluetooth
không cần mã: ai ở gần bo đang có điện cũng ghép được,
xem được dữ liệu và chọn được xe. Thêm một lý do để rút bo khi rời xe.
