# Nghiên cứu STM32F411CEU6

## 1. Tổng quan

STM32F411CEU6 là dòng vi điều khiển 32-bit hiệu năng cao với bộ xử lý số thực FPU (Floating Point Unit).

- **CPU**: 32-bit tích hợp FPU, bộ lệnh DSP, cho phép truy xuất bộ nhớ Flash với 0 trạng thái chờ (0-wait state) tại tần số tối đa.
- **Flash**: 512 KB bộ nhớ Flash lập trình được.
- **SRAM**: 128 KB SRAM bộ nhớ truy xuất ngẫu nhiên.
- **ADC**: 1 bộ ADC 12-bit với tốc độ lấy mẫu lên tới 2.4 MSPS, hỗ trợ tối đa 16 kênh đầu vào analog.
- **Timer**: Tổng cộng 11 Timer bao gồm:
  - 1x Advanced-control Timer (TIM1) 16-bit điều khiển động cơ.
  - 2x General-purpose Timers 32-bit (TIM2, TIM5) hỗ trợ Quadrature Encoder Interface.
  - 5x General-purpose Timers 16-bit (TIM3, TIM4, TIM9, TIM10, TIM11).
  - 2x Watchdog Timers (Independent & Window Watchdog) và 1x SysTick Timer.
- **UART/USART**: 3 bộ USART (USART1, USART2, USART6) hỗ trợ truyền nối tiếp bất đồng bộ tốc độ cao (tối đa 12.5 Mbit/s).
- **SPI/I2C**: 
  - 5x giao diện SPI (tối đa 50 Mbit/s), trong đó có hỗ trợ multiplexing I2S âm thanh số.
  - 3x giao diện I2C (I2C1, I2C2, I2C3) hỗ trợ chế độ Fast Mode (400 kHz) và SMBus/PMBus.

| Thông số | Giá trị / Đặc tính |
|---|---|
| Kiến trúc CPU | ARM® Cortex®-M4 32-bit + FPU (DSP instructions) |
| Tần số xung nhịp | Tối đa 100 MHz (125 DMIPS) |
| Bộ nhớ Flash | 512 KB |
| Bộ nhớ SRAM | 128 KB |
| Điện áp hoạt động | 1.7 V đến 3.6 V |
| ADC | 1x 12-bit ADC (tối đa 16 kênh), 2.4 MSPS |
| Timer | 11 Timers (1x Advanced TIM1, 2x 32-bit TIM2/TIM5, 5x 16-bit TIM3/TIM4/TIM9/TIM10/TIM11, 2x WDG, SysTick) |
| Ngoại vi giao tiếp | 3x USART, 5x SPI/I2S, 3x I2C, 1x USB 2.0 OTG FS |
| Đóng gói phần cứng | UFQFPN48 (48 chân) / Bo mạch Black Pill |- **Timer**: Tổng cộng 11 Timer bao gồm:
  - 1x Advanced-control Timer (TIM1) 16-bit điều khiển động cơ.
  - 2x General-purpose Timers 32-bit (TIM2, TIM5) hỗ trợ Quadrature Encoder Interface.
  - 5x General-purpose Timers 16-bit (TIM3, TIM4, TIM9, TIM10, TIM11).
  - 2x Watchdog Timers (Independent & Window Watchdog) và 1x SysTick Timer.
- **UART/USART**: 3 bộ USART (USART1, USART2, USART6) hỗ trợ truyền nối tiếp bất đồng bộ tốc độ cao (tối đa 12.5 Mbit/s).
- **SPI/I2C**: 
  - 5x giao diện SPI (tối đa 50 Mbit/s), trong đó có hỗ trợ multiplexing I2S âm thanh số.
  - 3x giao diện I2C (I2C1, I2C2, I2C3) hỗ trợ chế độ Fast Mode (400 kHz) và SMBus/PMBus.
- **USB**: 1 giao diện USB 2.0 OTG Full Speed (12 Mbit/s) tích hợp PHY phần cứng.

## 2. Hệ thống chân
![alt text](image.png)

Vi điều khiển STM32F411CEU6 sở hữu hệ thống chân vào/ra tổng quát (GPIO) linh hoạt chia thành các Port chính: Port A (PA0–PA15), Port B (PB0–PB15), Port C (PC13–PC15) và PH0/PH1.

GPIO (General Purpose Input/Output) là các chân ngoại vi có thể lập trình điều khiển mức logic hoặc đọc tín hiệu số. Trên STM32F411, một chân vật lý có thể đảm nhiệm nhiều chức năng khác nhau nhờ bộ chuyển mạch Multiplexer nội bộ (Alternate Function - AF). Các chế độ hoạt động chính gồm:
- **Input**: Nhận tín hiệu số (Floating, Pull-up, Pull-down).
- **Output**: Xuất tín hiệu số (Push-Pull hoặc Open-Drain).
- **Analog**: Ngắt kết nối đệm đầu vào số để đọc tín hiệu điện áp tương tự qua ADC.
- **Alternate Function (AF)**: Kết nối chân với các ngoại vi phần cứng bên trong (UART, SPI, I2C, TIM PWM/Encoder, USB).

| Nhóm chân | Chân tiêu biểu | Tác dụng | Ứng dụng |
|---|---|---|---|
| GPIO | PA0 - PA15, PB0 - PB15, PC13 - PC15 | Vào/ra số linh hoạt | Đọc nút nhấn, xuất tín hiệu điều khiển LED, chân Enable cầu H |
| ADC | PA0 - PA7, PB0 - PB1 | Chuyển đổi tín hiệu Analog sang Digital (12-bit) | Đọc tín hiệu điện áp từ các cảm biến khoảng cách hồng ngoại |
| Timer/PWM | PA0 - PA3, PA8 - PA11, PB0 - PB1, PB6 - PB9 | Định thời, tạo xung PWM, đọc Encoder | Phát xung PWM điều khiển động cơ DC, đọc Encoder bánh xe |
| UART/USART | PA9 (TX1), PA10 (RX1), PA2 (TX2), PA3 (RX2) | Truyền nhận dữ liệu nối tiếp bất đồng bộ | Truyền dữ liệu Debug / Telemetry tới máy tính hoặc module Bluetooth |
| SPI/I2S | PA5 (SCK1), PA6 (MISO1), PA7 (MOSI1), PB13 - PB15 (SPI2) | Truyền dữ liệu đồng bộ tốc độ cao | Giao tiếp cảm biến IMU (Gia tốc / Con quay hồi chuyển), màn hình OLED |
| I2C | PB6 (SCL1), PB7 (SDA1), PB8 (SCL1/SDA1), PB10 (SCL2), PB3 (SDA2) | Truyền dữ liệu nối tiếp 2 dây | Giao tiếp cảm biến đo khoảng cách Laser (ToF VL53L0X), IMU MPU6050 |
| USB | PA11 (USB_DM), PA12 (USB_DP) | Giao tiếp USB 2.0 Full Speed | Nạp chương trình và giao tiếp dữ liệu qua cổng USB-C |
| Debug/SWD | PA13 (SWDIO), PA14 (SWCLK) | Nạp code và gỡ lỗi phần cứng (SWD) | Kết nối với mạch nạp ST-Link V2 / J-Link |
| Clock | PH0/OSC_IN, PH1/OSC_OUT, PC14/OSC32_IN, PC15/OSC32_OUT | Cấp xung nhịp thạch anh ngoại | Kết nối thạch anh chính (25 MHz) và thạch anh RTC (32.768 kHz) |
| Power/GND/Reset/Boot | VDD, VSS (GND), NRST, BOOT0, VBAT | Cấp nguồn, reset và cấu hình Boot | Cấp nguồn 3.3V/5V, nút reset phần cứng, chọn chế độ nạp Bootloader |

**Liên hệ với Micromouse**:
- **GPIO**: Sensor / Button / LED báo trạng thái.
- **ADC**: Cảm biến khoảng cách hồng ngoại analog.
- **PWM**: Điều khiển tốc độ động cơ DC qua mạch cầu H.
- **Timer/EXTI**: Đọc xung Encoder từ bánh xe.
- **UART**: Truyền dữ liệu Debug / Telemetry.
- **I2C/SPI**: Đọc cảm biến IMU và cảm biến khoảng cách Laser.

## 3. Thực nghiệm GPIO

### 3.1. Mục tiêu
- Thực nghiệm bật/tắt LED tích hợp trên stm32 mạch dựa theo trạng thái đọc từ nút nhấn.

### 3.2. Cấu hình
- Bo mạch: WeAct STM32F411CEU6 Black Pill.
- Môi trường phát triển: PlatformIO với Framework Arduino (`genericSTM32F411CE`).
- Gán chân phần cứng:
  - `PC13`: Digital Output điều khiển LED xanh dương tích hợp trên bo (nguyên lý Active LOW: mức `LOW` bật LED, mức `HIGH` tắt LED).
  - `PA0`: Digital Input kết nối nút nhấn ngoài với điện trở kéo lên nội bộ (`INPUT_PULLUP`).

### 3.3. Code thực nghiệm

Các đoạn code quan trọng:
1. **Khởi tạo và cấu hình chế độ chân trong `setup()`**:
   ```cpp
   pinMode(LED_PIN, OUTPUT);
   digitalWrite(LED_PIN, HIGH); // Tắt LED ban đầu (Active LOW)
   pinMode(BUTTON_PIN, INPUT_PULLUP); // Kéo lên nội bộ cho chân nút nhấn
   ```
2. **Đọc tín hiệu và xử lý logic trong `loop()`**:
   ```cpp
   int buttonState = digitalRead(BUTTON_PIN);
   if (buttonState == LOW) {
     digitalWrite(LED_PIN, LOW);  // Bật LED khi nhấn nút
   } else {
     digitalWrite(LED_PIN, HIGH); // Tắt LED khi không nhấn
   }
   ```
