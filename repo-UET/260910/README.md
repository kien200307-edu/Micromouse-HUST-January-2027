# Báo cáo ngày 27/09/2026

## I. SETUP PHẦN CỨNG THỰC NGHIỆM

### 1. Phần cứng
- **Vi điều khiển**: STM32F411CEU6 (WeAct Black Pill, ARM Cortex-M4 100MHz, 12-bit ADC).
- **Cảm biến hồng ngoại**:
  - **Phát (IR LED Emitter)**: LED phát hồng ngoại bước sóng ~940nm điều khiển qua chân GPIO `PA0`.
  - **Thu (Phototransistor / Photodiode)**: Cảm biến quang thu tín hiệu phản xạ, kết nối với chân analog `PA1` (ADC1_IN1). Mạch thu kéo xuống GND qua điện trở 2kΩ.
- **Thiết bị điều khiển & hiển thị**:
  - **LED xanh onboard (`PC13`)**: Báo trạng thái mode (OFF = NO FILTER, ON = FILTER ENABLED).
  - **Nút bấm KEY (`PC15`)**: Nút nhấn bắt đầu đo / chuyển mode (Active LOW).

> **Lưu ý**: Đã gỡ bỏ toàn bộ logic và linh kiện cũ gồm Buzzer (`PB0`), nút `CALIB LOW` (`PC13` nút bấm cũ) và nút `CALIB HIGH` (`PC14`).

### 2. Sơ đồ kết nối

![alt text](image-1.png)

```text
           STM32F411CEU6
        ┌──────────────────┐
        │                  │
        │   PA0 (Output)  ─┼───► IR LED (Qua điện trở 220Ω -> GND)
        │   PA1 (ADC In)  ─┼───◄ Phototransistor Out (Kéo xuống GND qua 2kΩ)
        │   PC13 (Output) ─┼───► Onboard Green LED (Active LOW)
        │   PC15 (Input)  ─┼───◄ Nút KEY (Nhấn nối GND)
        │                  │
        └──────────────────┘
```

---

## II. QUY TRÌNH THỰC NGHIỆM VÀ KHỬ NHIỄU

### 1. Phương pháp đo LED ON/OFF (Tách nhiễu môi trường)
```text
IR LED ON  -> đọc ADC (adcOn)
IR LED OFF -> đọc ADC (adcOff)
irSignal   = adcOn - adcOff
```

### 2. Chế độ Lọc (Filter Modes)
- **MODE 0 – KHÔNG LỌC (NO FILTER)**:
  - Green LED (`PC13`): `OFF`.
  - Tín hiệu: `filtered = irSignal`.
- **MODE 1 – CÓ LỌC NHIỄU (FILTER ENABLED)**:
  - Green LED (`PC13`): `ON`.
  - Bộ lọc Moving Average với cửa sổ lọc `#define FILTER_WINDOW 10`.

---

## III. QUY TRÌNH THỰC HIỆN VÀ SERIAL LOG

1. Khởi động hệ thống ở trạng thái **STANDBY**.
2. **Nhấn nút KEY (`PC15`)**: LED xanh nháy **3 lần** (ON - OFF - ON - OFF - ON - OFF) báo chuẩn bị đo.
3. Hệ thống in thông tin cấu hình và tiêu đề bảng CSV ra Serial (115200 baud).
4. Hệ thống liên tục gửi dữ liệu CSV theo chu kỳ 10ms:
   ```csv
   time_ms,adc_on,adc_off,ir_signal,filtered
   0,815,191,624,624
   10,821,193,628,628
   ```
5. Khi đang đo, có thể nhấn nút **KEY** (`PC15`) để chuyển đổi nhanh giữa 2 chế độ **NO FILTER** và **FILTER ENABLED**.

---

## IV. BẢNG MẪU KHẢO SÁT DỮ LIỆU THỰC NGHIỆM

### BẢNG 1 — RECEIVER 5 mm

| Khoảng cách | ADC ON | ADC OFF | IR Signal | Filtered - NO FILTER | Filtered - FILTER ENABLED |
| ----------: | -----: | ------: | --------: | -------------------: | ------------------------: |
|        2 cm |        |         |           |                      |                           |
|        3 cm |        |         |           |                      |                           |
|        4 cm |        |         |           |                      |                           |
|        5 cm |        |         |           |                      |                           |
|        6 cm |        |         |           |                      |                           |
|        8 cm |        |         |           |                      |                           |
|       10 cm |        |         |           |                      |                           |
|       15 cm |        |         |           |                      |                           |
|       20 cm |        |         |           |                      |                           |

---

### BẢNG 2 — RECEIVER 3 mm

| Khoảng cách | ADC ON | ADC OFF | IR Signal | Filtered - NO FILTER | Filtered - FILTER ENABLED |
| ----------: | -----: | ------: | --------: | -------------------: | ------------------------: |
|        2 cm |        |         |           |                      |                           |
|        3 cm |        |         |           |                      |                           |
|        4 cm |        |         |           |                      |                           |
|        5 cm |        |         |           |                      |                           |
|        6 cm |        |         |           |                      |                           |
|        8 cm |        |         |           |                      |                           |
|       10 cm |        |         |           |                      |                           |
|       15 cm |        |         |           |                      |                           |
|       20 cm |        |         |           |                      |                           |

---

## V. CHƯƠNG TRÌNH NGUỒN C++ THỰC NGHIỆM (SẴN SÀNG COPY SANG MAIN)

Dưới đây là toàn bộ code C++ thực nghiệm hoàn chỉnh. Khi cần nạp hoặc kiểm tra, bạn chỉ cần sao chép đoạn code dưới đây dán đè vào `src/main.cpp`:

```cpp
#include <Arduino.h>

// ============================================================================
// CHƯƠNG TRÌNH THỰC NGHIỆM MẠCH CẢM BIẾN HỒNG NGOẠI IR (REPO 260910)
// ============================================================================
// Bo mạch: STM32F411CEU6 (WeAct Black Pill, ARM Cortex-M4 100MHz)
// Cấu hình chân GPIO:
//   - PA0  : IR LED Emitter (Phát hồng ngoại qua điện trở 220Ω)
//   - PA1  : IR Receiver (Phototransistor/Photodiode, ADC1_IN1, 12-bit, pull-down 2kΩ)
//   - PC13 : Onboard Green LED (Active LOW: LOW = ON, HIGH = OFF)
//   - PC15 : KEY Button (Active LOW: Nhấn = LOW, INPUT_PULLUP)
// ============================================================================

// ----------------------------------------------------------------------------
// 1. CẤU HÌNH THAM SỐ HỆ THỐNG
// ----------------------------------------------------------------------------
constexpr uint8_t PIN_IR_LED     = PA0;   // IR LED Emitter
constexpr uint8_t PIN_IR_ADC     = PA1;   // IR Receiver (ADC 12-bit)
constexpr uint8_t PIN_LED_GREEN  = PC13;  // Onboard Green LED
constexpr uint8_t PIN_KEY        = PC15;  // KEY Button

#define FILTER_WINDOW 10                    // Số mẫu lọc Moving Average
constexpr uint32_t IR_SETTLE_TIME_US = 200; // Thời gian chờ ổn định tín hiệu IR LED (microseconds)
constexpr uint32_t SAMPLE_PERIOD_MS  = 10;  // Chu kỳ lấy mẫu thực nghiệm (10ms = 100 Hz)
constexpr uint32_t SERIAL_BAUD       = 115200; // Tốc độ Serial

// ----------------------------------------------------------------------------
// 2. TRẠNG THÁI VÀ CHẾ ĐỘ
// ----------------------------------------------------------------------------
enum SystemState {
    STATE_STANDBY,   // Khởi động ở trạng thái chờ
    STATE_MEASURING  // Đang lấy mẫu và xuất dữ liệu CSV
};

enum FilterMode {
    MODE_NO_FILTER = 0,     // MODE 0: Không lọc (Green LED OFF)
    MODE_FILTER_ENABLED = 1 // MODE 1: Có lọc Moving Average (Green LED ON)
};

struct IrSample {
    int32_t adcOn;     // ADC khi IR LED ON
    int32_t adcOff;    // ADC khi IR LED OFF
    int32_t irSignal;  // irSignal = adcOn - adcOff
    int32_t filtered;  // Giá trị sau lọc (hoặc bằng irSignal ở Mode NO FILTER)
};

// ----------------------------------------------------------------------------
// 3. BIẾN TOÀN CỤC
// ----------------------------------------------------------------------------
SystemState currentState = STATE_STANDBY;
FilterMode currentMode   = MODE_NO_FILTER;

// Đệm bộ lọc Moving Average
int32_t maBuffer[FILTER_WINDOW] = {0};
uint8_t maIndex = 0;
uint32_t sampleCount = 0;
int64_t maSum = 0;

// Biến quản lý thời gian (Non-blocking)
uint32_t experimentStartMs = 0;
uint32_t lastSampleMs      = 0;

// Biến chống dội phím nhấn KEY (Debounce non-blocking)
uint32_t lastDebounceMs = 0;
bool lastRawKeyState    = HIGH;
bool stableKeyState     = HIGH;

// ----------------------------------------------------------------------------
// 4. HÀM ĐIỀU KHIỂN LED XANH (PC13 ACTIVE LOW)
// ----------------------------------------------------------------------------
inline void setGreenLedRaw(bool turnOn) {
    digitalWrite(PIN_LED_GREEN, turnOn ? LOW : HIGH);
}

// ----------------------------------------------------------------------------
// 5. CHỚP LED XANH 3 LẦN BÁO KHỞI ĐỘNG ĐO (GREEN LED BLINK 3 TIMES)
// ----------------------------------------------------------------------------
void blinkStart() {
    for (uint8_t i = 0; i < 3; i++) {
        setGreenLedRaw(true);  // ON
        delay(150);
        setGreenLedRaw(false); // OFF
        delay(150);
    }
}

// ----------------------------------------------------------------------------
// 6. THIẾT LẬP CHẾ ĐỘ LỌC VÀ CẬP NHẬT LED XANH
// ----------------------------------------------------------------------------
void setFilterMode(FilterMode mode) {
    currentMode = mode;
    if (currentMode == MODE_FILTER_ENABLED) {
        setGreenLedRaw(true); // GREEN LED ON = FILTER ENABLED
        Serial.println("MODE: FILTER ENABLED");
    } else {
        setGreenLedRaw(false); // GREEN LED OFF = NO FILTER
        Serial.println("MODE: NO FILTER");
    }
}

// ----------------------------------------------------------------------------
// 7. ĐỌC MẪU CẢM BIẾN IR PHƯƠNG PHÁP ON/OFF SUBTRACTION
// ----------------------------------------------------------------------------
void readIRSample(IrSample &sample) {
    // 1. IR LED ON -> Đọc adcOn
    digitalWrite(PIN_IR_LED, HIGH);
    delayMicroseconds(IR_SETTLE_TIME_US);
    sample.adcOn = analogRead(PIN_IR_ADC);

    // 2. IR LED OFF -> Đọc adcOff
    digitalWrite(PIN_IR_LED, LOW);
    delayMicroseconds(IR_SETTLE_TIME_US);
    sample.adcOff = analogRead(PIN_IR_ADC);

    // 3. Phép trừ tách nhiễu môi trường: irSignal = adcOn - adcOff
    sample.irSignal = sample.adcOn - sample.adcOff;
}

// ----------------------------------------------------------------------------
// 8. CẬP NHẬT BỘ LỌC MOVING AVERAGE
// ----------------------------------------------------------------------------
void updateFilter(IrSample &sample) {
    maSum -= maBuffer[maIndex];
    maBuffer[maIndex] = sample.irSignal;
    maSum += sample.irSignal;

    maIndex = (maIndex + 1) % FILTER_WINDOW;
    sampleCount++;

    if (currentMode == MODE_FILTER_ENABLED) {
        uint32_t windowSize = (sampleCount < FILTER_WINDOW) ? sampleCount : FILTER_WINDOW;
        if (windowSize == 0) windowSize = 1;
        sample.filtered = (int32_t)(maSum / windowSize);
    } else {
        // MODE 0: NO FILTER -> filtered = irSignal
        sample.filtered = sample.irSignal;
    }
}

// ----------------------------------------------------------------------------
// 9. XUẤT DỮ LIỆU CSV RA SERIAL (115200 BAUD)
// ----------------------------------------------------------------------------
void printCSV(uint32_t timeMs, const IrSample &sample) {
    Serial.print(timeMs);
    Serial.print(",");
    Serial.print(sample.adcOn);
    Serial.print(",");
    Serial.print(sample.adcOff);
    Serial.print(",");
    Serial.print(sample.irSignal);
    Serial.print(",");
    Serial.println(sample.filtered);
}

// ----------------------------------------------------------------------------
// 10. ĐỌC VÀ KHỬ DỘI NÚT KEY (KEY DEBOUNCE NON-BLOCKING)
// ----------------------------------------------------------------------------
void handleKey() {
    uint32_t now = millis();
    bool rawState = digitalRead(PIN_KEY);

    if (rawState != lastRawKeyState) {
        lastDebounceMs = now;
        lastRawKeyState = rawState;
    }

    if ((now - lastDebounceMs) > 50) { // Đợi phím ổn định trong 50ms
        if (rawState != stableKeyState) {
            stableKeyState = rawState;

            // Phát hiện sự kiện nhấn phím (Chuyển từ HIGH sang LOW)
            if (stableKeyState == LOW) {
                if (currentState == STATE_STANDBY) {
                    // Nhấn lần đầu ở STANDBY -> Nháy 3 lần & Bắt đầu đo
                    blinkStart();

                    currentState = STATE_MEASURING;
                    experimentStartMs = millis();
                    lastSampleMs = experimentStartMs;

                    // Khởi động ở MODE 0 (NO FILTER)
                    setFilterMode(MODE_NO_FILTER);

                    // In tiêu đề cột CSV
                    Serial.println("time_ms,adc_on,adc_off,ir_signal,filtered");

                } else if (currentState == STATE_MEASURING) {
                    // Nhấn khi đang MEASURING -> Toggle giữa NO FILTER và FILTER ENABLED
                    if (currentMode == MODE_NO_FILTER) {
                        setFilterMode(MODE_FILTER_ENABLED);
                    } else {
                        setFilterMode(MODE_NO_FILTER);
                    }
                }
            }
        }
    }
}

// ============================================================================
// SETUP - KHỞI TẠO PHẦN CỨNG
// ============================================================================
void setup() {
    Serial.begin(SERIAL_BAUD);

    pinMode(PIN_IR_LED, OUTPUT);
    digitalWrite(PIN_IR_LED, LOW);

    pinMode(PIN_IR_ADC, INPUT);
    analogReadResolution(12); // Độ phân giải ADC 12-bit (0 - 4095)

    pinMode(PIN_LED_GREEN, OUTPUT);
    setGreenLedRaw(false); // Ban đầu GREEN LED OFF

    pinMode(PIN_KEY, INPUT_PULLUP);

    delay(500);

    // In thông điệp trạng thái STANDBY ban đầu
    Serial.println();
    Serial.println("================================");
    Serial.println("IR SENSOR EXPERIMENT");
    Serial.println("STM32F411CEU6");
    Serial.println("================================");
    Serial.println("PA0 = IR EMITTER");
    Serial.println("PA1 = IR RECEIVER");
    Serial.println("PC13 = GREEN LED");
    Serial.println("PC15 = KEY");
    Serial.println("BAUD = 115200");
    Serial.println("SAMPLE PERIOD = 10 ms");
    Serial.println();
    Serial.println("Press KEY to start...");
}

// ============================================================================
// LOOP - VÒNG LẶP CHÍNH
// ============================================================================
void loop() {
    // 1. Quản lý sự kiện nút bấm KEY
    handleKey();

    // 2. Lấy mẫu liên tục khi đang ở trạng thái MEASURING
    if (currentState == STATE_MEASURING) {
        uint32_t now = millis();

        if (now - lastSampleMs >= SAMPLE_PERIOD_MS) {
            lastSampleMs = now;

            IrSample sample;
            readIRSample(sample);
            updateFilter(sample);

            uint32_t timeMs = now - experimentStartMs;
            printCSV(timeMs, sample);
        }
    }
}
```
