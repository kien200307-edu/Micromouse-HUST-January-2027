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