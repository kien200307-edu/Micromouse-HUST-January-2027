# BÁO CÁO NGÀY 24/5/2026: CẢM BIẾN HỒNG NGOẠI
## I. Cấu tạo và cách hoạt động
### 1. Cấu tạo cơ bản
-	Cảm biến hồng ngoại gồm 1 đèn phát sáng (IR Emitter) và 1 mắt thu(IR reciever).
![alt text](image.png)

### 2. Nguyên lý hoạt động
-	Khi được cấp nguồn hoạt động, đèn phát sẽ liên tục phát ra ác tia sáng hồng ngoại vào môi tường xung quanh.

-	Nếu có vật thể trong phạm vi hoạt động, chum sáng hồng ngoại sẽ cham vào bề mặt vật và bị phản xạ ngược lại.

-	Mắt thu sẽ tiếp nhận lượng ánh sáng phản xạ và chuyển thành tín hiệu điện.

-	Tuỳ thuộc vào vị trí vật thể, lượng ánh sáng phản xạ thu được sẽ khác nhau. => Vi điều khiển (MCU) xác định được khoảng cách của vật thể.

-	VD: Vật thể ở gần: Lượng ánh sáng phản xạ thu được nhiều nhất => dòng điện qua mắt thu ở mức lớn => Mức MCU cao.

## II. Phân tích mạch
### 1. Mạch phát
![alt text](image-1.png)
-	Mạch phát hồng ngoại có nhiệm vụ tạo ra chùm tia hồng ngoại để chiếu về phía vật cản hoặc bề mặt cần phát hiện. Thành phần chính của mạch gồm một IR LED, điện trở và transistor MOSFET đóng vai trò công tắc điện tử.

-	Khi vi điều khiển xuất tín hiệu điều khiển ở mức logic cao, MOSFET được kích hoạt và chuyển sang trạng thái dẫn. Dòng điện sẽ chạy từ nguồn qua điện trở, đi qua IR LED và xuống mass thông qua MOSFET. Khi có dòng điện chạy qua, IR LED phát ra ánh sáng hồng ngoại có bước sóng khoảng 940 nm.


-	Điện trở có nhiệm vụ giới hạn dòng điện chạy qua LED nhằm đảm bảo LED hoạt động trong vùng an toàn và tránh hư hỏng do quá dòng. MOSFET được sử dụng vì dòng điện cần để LED phát sáng thường lớn hơn khả năng cung cấp trực tiếp của chân GPIO trên vi điều khiển. Nhờ đó, GPIO chỉ cần điều khiển MOSFET, còn dòng công suất lớn sẽ được cấp trực tiếp từ nguồn.

-	Ánh sáng hồng ngoại phát ra sẽ truyền đến vật cản. Nếu gặp bề mặt phản xạ, một phần năng lượng ánh sáng sẽ phản xạ trở lại và được mạch thu tiếp nhận.

### 2. Mạch thu
![alt text](image-2.png)
-	Mạch thu có nhiệm vụ tiếp nhận ánh sáng hồng ngoại phản xạ từ vật cản và chuyển đổi thành tín hiệu điện để vi điều khiển xử lý. Thành phần chính của mạch gồm một phototransistor và một điện trở.

-	Khi không có ánh sáng hồng ngoại phản xạ chiếu vào, phototransistor gần như ở trạng thái ngắt nên dòng điện qua cảm biến rất nhỏ. Khi đó điện áp tại đầu ra gần bằng điện áp nguồn và bộ chuyển đổi ADC của vi điều khiển sẽ đọc được giá trị điện áp cao.

-	Ngược lại, khi ánh sáng hồng ngoại phản xạ từ vật cản chiếu vào phototransistor, linh kiện này bắt đầu dẫn dòng. Dòng điện chạy qua điện trở kéo lên tạo ra sụt áp trên điện trở, làm điện áp đầu ra giảm xuống. Giá trị điện áp này được đưa vào bộ ADC của vi điều khiển để chuyển đổi thành tín hiệu số phục vụ quá trình xử lý.

-	Mức điện áp đầu ra phụ thuộc vào cường độ ánh sáng phản xạ. Vật cản càng gần hoặc có khả năng phản xạ tốt thì cường độ ánh sáng thu được càng lớn, phototransistor dẫn dòng mạnh hơn và điện áp đầu ra thay đổi rõ rệt. Ngược lại, khi khoảng cách tăng hoặc bề mặt hấp thụ ánh sáng nhiều, tín hiệu phản xạ giảm dẫn đến sự thay đổi điện áp nhỏ hơn.

## III. Phương pháp chống nhiễu môi trường
### 1. Vấn đề
-	Cảm biến hồng ngoại (IR) hoạt động bằng cách phát ra tia hồng ngoại và thu ánh sáng phản xạ thông qua phototransistor. Tuy nhiên, trong môi trường thực tế, tín hiệu thu thường bị ảnh hưởng bởi ánh sáng môi trường, làm giảm độ chính xác của phép đo.

-	Nguồn nhiễu chủ yếu đến từ ánh sáng mặt trời, đèn sợi đốt, đèn LED và đèn huỳnh quang. Các nguồn sáng này đều phát ra bức xạ hồng ngoại, khiến phototransistor không thể phân biệt được tín hiệu phản xạ từ LED phát và ánh sáng từ môi trường.
-	Nhiễu môi trường thường gồm hai dạng:
    -	Nhiễu DC: Do ánh sáng mặt trời hoặc đèn sợi đốt tạo ra, làm xuất hiện mức điện áp nền lớn, có thể gây bão hòa cảm biến và khiến giá trị ADC luôn ở mức cao. 
    -	Nhiễu AC: Do đèn huỳnh quang hoặc nguồn điện xoay chiều tạo ra, thường có tần số 50 Hz hoặc 100 Hz, làm tín hiệu ADC dao động liên tục và mất ổn định. 

-	Nếu tín hiệu analog từ cảm biến được đưa trực tiếp vào vi điều khiển mà không xử lý, hệ thống có thể nhận diện sai khoảng cách hoặc vật cản, dẫn đến các quyết định điều khiển không chính xác. Vì vậy, cần áp dụng các phương pháp lọc nhiễu để tách tín hiệu hữu ích khỏi nhiễu môi trường trước khi xử lý.

### 2. Phương pháp lọc nhiễu
#### 2.1. Lọc nhiễu bằng phần cứng
-	Phương pháp này sử dụng các linh kiện điện tử để giảm nhiễu ngay từ đầu vào của cảm biến trước khi tín hiệu được đưa vào bộ ADC.

-	Cách thực hiện:
    -	Sử dụng mạch RC để lọc nhiễu tần số cao. 
    -	Bổ sung tụ decoupling nhằm ổn định nguồn cấp. 
    -	Che chắn cảm biến bằng vỏ hoặc ống bảo vệ để hạn chế ánh sáng môi trường. 
    -	Thiết kế mạch PCB hợp lý nhằm giảm nhiễu điện từ (EMI).

-	Cấu trúc đơn giản, chi phí thấp nhưng hiệu quả hạn chế đối với nhiễu từ ánh sáng môi trường.

#### 2.2. Điều chế tín hiệu hồng ngoại (Modulation/Demodulation)
-	Phương pháp được sử dụng phổ biến:

-	Cách thực hiện:
    -	Điều khiển LED hồng ngoại phát theo chu kỳ bật/tắt. 
    -	Đo tín hiệu ADC khi LED tắt để thu ánh sáng môi trường. 
    -	Đo lại khi LED bật để thu tín hiệu phản xạ và ánh sáng môi trường. 
    -	Lấy hiệu giữa hai lần đo để thu được tín hiệu phản xạ thực tế. 
        V_IR= V_ON- V_OFF

-	Loại bỏ hiệu quả ảnh hưởng của ánh sáng môi trường, cần đồng bộ giữa quá trình phát và thu tín hiệu.

#### 2.3. Lọc nhiễu bằng xử lý tín hiệu số (Digital Filtering)
-	Sau khi tín hiệu analog được chuyển đổi sang tín hiệu số thông qua ADC, dữ liệu sẽ được xử lý bằng các thuật toán lọc số.

-	Cách thực hiện:
    -	Áp dụng bộ lọc trung bình trượt (Moving Average) để làm mượt tín hiệu. 
    -	Sử dụng bộ lọc trung vị (Median Filter) nhằm loại bỏ nhiễu xung. 
    -	Áp dụng bộ lọc EMA hoặc IIR để giảm dao động của tín hiệu. 
    -	Trong các hệ thống yêu cầu độ chính xác cao có thể sử dụng bộ lọc Kalman.

-	Dễ triển khai trên vi điều khiển và cải thiện đáng kể chất lượng tín hiệu, có thể tạo độ trễ nếu sử dụng cửa sổ lọc quá lớn.

#### 2.4. Lọc nhiễu trong miền tần số (Frequency-Domain Filtering)
-	Phương pháp này dựa trên việc phân tích tín hiệu trong miền tần số để xác định và loại bỏ các thành phần nhiễu.

-	Cách thực hiện:
    -	Thu tín hiệu analog từ cảm biến và chuyển đổi sang tín hiệu số bằng ADC. 
![alt text](image-3.png)

    ![alt text](image-4.png)

-	Thực hiện biến đổi Fourier nhanh (FFT) để chuyển tín hiệu từ miền thời gian sang miền tần số. 
X(f)=FFT(x(t))
![alt text](image-5.png)

-	Phân tích phổ tần số nhằm xác định các thành phần nhiễu (ví dụ: 50 Hz nhiễu lưới điện hoặc 100 Hz nhiễu PWM). 
-	Áp dụng bộ lọc thích hợp (Low-pass, High-pass, Band-pass hoặc Notch Filter) để loại bỏ nhiễu. 
-	Thực hiện biến đổi Fourier ngược (IFFT) để khôi phục tín hiệu trong miền thời gian.

![alt text](image-6.png)
![alt text](image-7.png)

-	Cho phép xác định chính xác dải tần chứa nhiễu và đạt hiệu quả lọc cao, Thuật toán phức tạp hơn và yêu cầu năng lực tính toán lớn.