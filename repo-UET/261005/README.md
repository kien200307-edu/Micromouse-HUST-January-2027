# Báo cáo 05/10/2026

## I. Mục tiêu
- chạy lại để show được cái đồ thị miền tần số của tín hiệu ( đồ thị phân bố phổ tín hiệu FFT/PSD ) 
- tìm hiểu cấu trúc file csv lưu dữ liệu để debug 
- tìm hiểu định lý lấy mẫu Nyquist-shannon để chọn được tần số lấy mẫu đúng . 
- tiến hành thu thập dữ liệu ở các khoảng cách 2cm , 4cm , 8cm , 10 cm , dữ liệu được thu thập qua uart usb ttl có cấu trúc csv như sau : 

sample_idx,timestamp_us,adc_on,adc_off,signal
0,0,2502,1603,899
1,1000,2507,1601,906
2,2000,2498,1605,893
3,3000,2504,1602,902


## II. Tìm hiểu cấu trúc file CSV lưu dữ liệu để debug

Dữ liệu từ cảm biến được lưu lại dưới dạng file `.csv` để thuận tiện cho việc kiểm tra và phân tích sau khi đo. Mỗi dòng trong file tương ứng với một lần lấy mẫu.

Các cột chính trong file gồm:

| Cột            | Ý nghĩa                         | Mục đích khi debug                                       |
| :------------- | :------------------------------ | :------------------------------------------------------- |
| `sample_idx`   | Số thứ tự của mẫu, bắt đầu từ 0 | Kiểm tra mẫu có bị thiếu hoặc bị lặp không               |
| `timestamp_us` | Thời gian lấy mẫu, tính bằng µs | Kiểm tra khoảng thời gian giữa các mẫu và tần số lấy mẫu |
| `adc_on`       | Giá trị ADC khi bật LED phát    | Theo dõi tín hiệu nhận được khi LED hoạt động            |
| `adc_off`      | Giá trị ADC khi tắt LED phát    | Theo dõi mức tín hiệu nền và ảnh hưởng của môi trường    |
| `signal`       | Tín hiệu sau khi xử lý          | Dùng để phân tích tín hiệu thực tế từ cảm biến           |

Trong đó, `signal` được tính bằng cách lấy hiệu giữa giá trị ADC khi LED bật và khi LED tắt:

```text
signal = adc_on - adc_off
```

Ví dụ:

```text
adc_on  = 2502
adc_off = 1603

signal = 2502 - 1603 = 899
```

Việc lưu riêng `adc_on` và `adc_off` khá hữu ích khi debug. Nếu tín hiệu `signal` bị giảm hoặc thay đổi bất thường thì có thể kiểm tra lại hai giá trị này để xem vấn đề đến từ tín hiệu của LED, tín hiệu nền hay cảm biến thu.

Ngoài giá trị ADC, `timestamp_us` cũng cần được kiểm tra. Ví dụ nếu các mẫu có timestamp:

```text
0
1000
2000
3000
```

thì thời gian giữa hai lần lấy mẫu liên tiếp là:

```text
1000 µs = 0,001 s
```

Từ đó có thể tính được tần số lấy mẫu:

```text
fs = 1 / 0,001 = 1000 Hz
```

Khi kiểm tra file CSV, cần chú ý `sample_idx` có tăng liên tục hay không và khoảng thời gian giữa các timestamp có ổn định không. Nếu khoảng thời gian này thay đổi nhiều thì quá trình lấy mẫu có thể bị jitter, từ đó ảnh hưởng đến kết quả phân tích FFT.

Trong quá trình thực nghiệm, dữ liệu được thu ở nhiều khoảng cách khác nhau như 2 cm, 4 cm, 8 cm và 10 cm. Vì vậy nên ghi rõ khoảng cách trong tên file, ví dụ:

```text
data_2cm.csv
data_4cm.csv
data_8cm.csv
data_10cm.csv
```

Việc này giúp tránh nhầm dữ liệu khi so sánh kết quả giữa các khoảng cách.

---

## III. Tìm hiểu định lý lấy mẫu Nyquist-Shannon để chọn tần số lấy mẫu

Định lý lấy mẫu Nyquist-Shannon cho biết để lấy mẫu một tín hiệu mà không bị mất thông tin do aliasing, tần số lấy mẫu cần lớn hơn hai lần tần số cao nhất mà ta muốn phân tích:

```text
fs > 2 × fmax
```

Trong đó:

* `fs`: tần số lấy mẫu.
* `fmax`: tần số cao nhất của tín hiệu cần quan tâm.
* `fs / 2`: tần số Nyquist.

Nếu tín hiệu có thành phần tần số cao hơn `fs / 2` nhưng vẫn được đưa vào ADC thì có thể xảy ra hiện tượng aliasing. Khi đó thành phần tần số cao có thể xuất hiện trong dữ liệu dưới dạng một tần số thấp hơn, làm cho kết quả FFT không còn phản ánh đúng tín hiệu ban đầu.

Ví dụ với dữ liệu có khoảng cách giữa hai mẫu là `1000 µs`:

```text
Ts = 1000 µs = 0,001 s
```

Tần số lấy mẫu:

```text
fs = 1 / Ts
   = 1 / 0,001
   = 1000 Hz
```

Do đó tần số Nyquist là:

```text
fNyquist = fs / 2
         = 500 Hz
```

Như vậy với tần số lấy mẫu 1 kHz, về lý thuyết có thể quan sát các thành phần tín hiệu đến khoảng 500 Hz.

Tuy nhiên, không thể chỉ dựa vào công thức trên để kết luận rằng 1 kHz là tần số lấy mẫu phù hợp. Cần xem tín hiệu thực tế của cảm biến có những thành phần tần số nào.

Một cách phù hợp là ban đầu lấy mẫu ở tần số tương đối cao, sau đó sử dụng FFT hoặc PSD để xem năng lượng của tín hiệu tập trung chủ yếu ở vùng tần số nào. Từ kết quả đó có thể xác định `fmax` cần quan tâm và lựa chọn lại tần số lấy mẫu.

Trong thực tế nên chọn `fs` lớn hơn một cách đáng kể so với `2 × fmax` thay vì chọn sát giới hạn. Việc này tạo thêm khoảng dự phòng cho nhiễu và các thành phần tần số cao có thể xuất hiện trong tín hiệu.

Ngoài ra, khi sử dụng FFT cần chú ý đến thời gian lấy mẫu. FFT thông thường giả sử các mẫu được lấy cách đều nhau. Vì vậy, nếu `timestamp_us` trong file CSV thay đổi không đều thì cần kiểm tra và xử lý jitter trước khi đưa dữ liệu vào FFT.

Trong thí nghiệm này, dữ liệu sẽ được thu ở các khoảng cách khác nhau như 2 cm, 4 cm và 8 cm. Sau đó có thể so sánh dạng tín hiệu và phổ FFT giữa các khoảng cách để đánh giá sự thay đổi của tín hiệu cảm biến và lựa chọn tần số lấy mẫu phù hợp cho hệ thống.

## IV. Thu thập dữ liệu ở các khoảng cách khác nhau

### 1. Setup
- STM32F411CE
- trở 10k ohm, trở 220 ohm
- LED thu 3mm
- LED hồng ngoại xanh
- USB TTL CH340

### 2. Sơ đồ mạch
- A0 nối tiếp trở 220 ohm nối tiếp led hồng ngoại nối tiếp gnd
- 3,3V nối tiếp led thu nối tiếp ( A1 song song (trở 10k ohm nối tiếp gnd))
- usb ttl tdx - A10 rdx - A9

### 3. Phần mềm
- VS Code
- Serial Debug Assistant

### 4. Code thực nghiệm
