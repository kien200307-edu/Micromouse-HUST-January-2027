# BÁO CÁO NGÀY 19/07/2026
## I. Giới thiệu về micromouse
- Micromouse là một cuộc thi robotics quốc tế, trong đó một robot phải tìm đường đến đích trong mê cung có kích thước 16x16 hoặc 32x32 ô, tùy theo điều kiện thi đấu. Robot hoạt động hoàn toàn tự động, có khả năng tự xác định vị trí, phát hiện tường, lưu trữ bản đồ mê cung và nhận biết khi đã đến đích.
## II. Cảm biến hồng ngoại
### 2.1 Nguyên lý hoạt động
![alt text](image.png)
- Khi được cấp nguồn hoạt động, đèn phát sẽ liên tục phát ra ác tia sáng hồng ngoại vào môi tường xung quanh.
- Nếu có vật thể trong phạm vi hoạt động, chùm sáng hồng ngoại sẽ chạm vào bề mặt vật và bị phản xạ ngược lại.
- Mắt thu sẽ tiếp nhận lượng ánh sáng phản xạ và chuyển thành tín hiệu điện.
- Tuỳ thuộc vào vị trí vật thể, lượng ánh sáng phản xạ thu được sẽ khác nhau. => Vi điều khiển (MCU) xác định được khoảng cách của vật thể.
- VD: Vật thể ở gần: Lượng ánh sáng phản xạ thu được sẽ khắc nhất => dòng điện qua mắt thu ở mức lớn => Mức MCU cao.

### 2.2 Phương pháp hiệu chuẩn cảm biến & Xử lý nhiễu
- Trừ nhiễu ánh sáng môi trường: $V_{\text{Sensor}} = V_{\text{Transmitter\_On}} - V_{\text{Transmitter\_Off}}$.
  => MCU lấy hiệu số giữa hai lần đọc (khi bật LED phát và khi tắt LED phát) loại bỏ ảnh hưởng của ánh sáng môi trường.
![alt text](image-1.png)
- Thứ tự kích hoạt cảm biến (quét 1-4-2-5-3-6 thay vì 1-2-3-4-5-6):
  => Khắc phục độ trễ bật/tắt của LED hồng ngoại, tránh nhiễu phản xạ chéo giữa các kênh kế cận trong quá trình lấy mẫu ADC (VD: ánh sáng từ cảm biến 1 bị cảm biến 2 đọc được).
- Chuyển đổi ADC 12-bit sang 8-bit (dịch phải 4 bit, bỏ 4 bit LSB) do đầu ra của ADC là 12-bit trong khi của MCU là 8-bit (Dễ gây nhiễu):
  => Loại bỏ nhiễu hạt nhỏ ở các bit thấp, tối ưu tốc độ tính toán trên vi điều khiển (VD: ADC 12-bit có dải 0 - 4095 nhưng 4 bit cuối thường bị nhảy số thất thường do nhiễu điện/nhiễu nguồn. Bỏ 4 bit giúp giá trị ổn định ở dải 0 - 255 và MCU xử lý nhanh hơn).

## III. Điều hướng đường thẳng
### 3.1 Điều hướng theo tường bên
![alt text](image-2.png)
- So sánh tín hiệu từ cảm biến bên (V23, V24) với các ngưỡng tham chiếu trung tâm để giữ xe đi giữa ô.
  => Khi lệch sang bên nào, MCU điều khiển xe điều chỉnh hướng nghiêng về bên ngược lại.
![alt text](image-3.png)
- Trường hợp chỉ có 1 bên tường: So sánh giá trị cảm biến bên đó với giá trị tham chiếu trung tâm đã hiệu chuẩn
  => Nếu tín hiệu nhỏ hơn ngưỡng tham chiếu => Xe đang ở xa tường bên.

### 3.2 Bù sai lệch khoảng cách
![alt text](image-4.png)
- Nhận biết chuyển trạng thái High-to-Low (khi đi từ ô có tường sang ô trống):
  => MCU ghi nhận vị trí thực tế và đặt lại mốc khoảng cách, loại bỏ sai số khoảng cách tích lũy do trượt bánh trên đường thẳng dài.

### 3.3 Điều hướng đường chéo
- Rút ngắn quãng đường di chuyển bằng cách chạy chéo qua các góc rẽ 90° liên tiếp.
- Dùng 2 cảm biến phía trước để phát hiện góc lệch khi đi chéo:
![alt text](image-5.png)

  => Khi 1 trong 2 cảm biến trước phản hồi giá trị cao hơn ngưỡng => Xe lệch hướng => MCU thực hiện hiệu chỉnh hướng đi.
![alt text](image-6.png)

  => Khi cả 2 cảm biến trước đều vượt ngưỡng => Xe đã đến cuối đường chéo (gặp tường trước) => Kết thúc chế độ chạy đường chéo.
## IV. Các kỹ thuật bù & xử lý đặc biệt
### 4.1 Bù khoảng cách tường trước
![alt text](image-7.png)
- Đo khoảng cách tường trước để cập nhật chính xác mốc khoảng cách trước khi thực hiện rẽ trái/phải.

### 4.2 Hiệu chỉnh đỗ xe bằng tường trước
![alt text](image-8.png)
- Ngắt độc lập từng bánh dựa trên tín hiệu từ cảm biến trước (V19H, V19L) giúp xe đỗ thẳng hướng.

### 4.3 Xử lý đường cụt
![alt text](image-9.png)
- Nhận biết đường cụt khi tổng tín hiệu cảm biến trước đạt ngưỡng.
![alt text](image-10.png)
- Thực hiện quay 180° tại chỗ, kết hợp nhích lùi/tiến từng bánh độc lập để đưa xe về lại đúng tâm ô.