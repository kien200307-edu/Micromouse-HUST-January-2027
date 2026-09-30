# Báo cáo ngày 10/09/2026

## I. Mục tiêu
- Cùng 1 điều kiện trở, test bóng xanh và trắng, kiểm tra có bão hoà tín hiệu?
- chuyển dữ liệu ADC về dạng FFT.
- vẽ đồ thị histagram để phân tích tín hiệu.

## II. Setup
### 1. Chuẩn bị thiết bị
- STM32F411CE
- trở 10k ohm, trở 220 ohm
- LED thu 3mm
- LED hồng ngoại xanh, trắng
- USB TTL CH340
### 2. Sơ đồ mạch
- A0 nối tiếp trở 220 ohm nối tiếp led hồng ngoại nối tiếp gnd
- 3,3V nối tiếp led thu nối tiếp ( A1 song song (trở 10k ohm nối tiếp gnd))
- usb ttl tdx - A10 rdx - A9
### 3. Phần mềm
- VS Code
- Serial Debug Assistant

## III. Thực nghiệm
### 1. Vấn đề phát sinh
#### 1.1. Setup
- A0 nối tiếp trở 220 ohm nối tiếp led hồng ngoại nối tiếp gnd
- 3,3V nối tiếp led thu nối tiếp ( A1 song song (trở 10k ohm nối tiếp gnd)) (3,3V nối tiếp chân dương của )
- usb ttl tdx - A10 rdx - A9
#### 1.2. Code
```cpp
#include "stm32f4xx.h"
#include "uart.h"
#include <stdio.h>
#include <stdint.h>

/* =========================
   PIN
   ========================= */
#define LED_EMITTER_PIN    0       // PA0
#define ADC_PIN            1       // PA1 = ADC1_IN1

/* =========================
   FILTER
   ========================= */
#define FILTER_SIZE 8


/* =========================
   ADC INIT
   ========================= */
static void ADC1_Init(void)
{
    /* Enable GPIOA clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    /* PA1 -> Analog */
    GPIOA->MODER &= ~(3UL << (ADC_PIN * 2));
    GPIOA->MODER |=  (3UL << (ADC_PIN * 2));

    GPIOA->PUPDR &= ~(3UL << (ADC_PIN * 2));

    /* Enable ADC1 */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /*
     * ADC clock = PCLK2 / 4
     */
    ADC->CCR &= ~(3UL << 16);
    ADC->CCR |=  (1UL << 16);

    /* Disable ADC */
    ADC1->CR2 &= ~ADC_CR2_ADON;

    /*
     * One conversion
     */
    ADC1->SQR1 &= ~(0xFUL << 20);

    /*
     * Channel 1 = PA1
     */
    ADC1->SQR3 &= ~(0x1FUL);
    ADC1->SQR3 |= 1UL;

    /*
     * Sampling time = 84 cycles
     */
    ADC1->SMPR2 &= ~(7UL << 3);
    ADC1->SMPR2 |=  (4UL << 3);

    /*
     * 12-bit resolution
     */
    ADC1->CR1 &= ~(3UL << 24);

    /*
     * Right aligned
     */
    ADC1->CR2 &= ~ADC_CR2_ALIGN;

    /*
     * Single conversion
     */
    ADC1->CR2 &= ~ADC_CR2_CONT;

    /* Enable ADC */
    ADC1->CR2 |= ADC_CR2_ADON;
}


/* =========================
   ADC READ
   ========================= */
static uint16_t ADC1_Read(void)
{
    /* Start conversion */
    ADC1->CR2 |= ADC_CR2_SWSTART;

    /* Wait conversion complete */
    while (!(ADC1->SR & ADC_SR_EOC))
    {
    }

    return (uint16_t)(ADC1->DR & 0x0FFF);
}


/* =========================
   DELAY ms
   ========================= */
static void Delay_ms(uint32_t ms)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    uint32_t cycles = (SystemCoreClock / 1000U) * ms;

    uint32_t start = DWT->CYCCNT;

    while ((DWT->CYCCNT - start) < cycles)
    {
    }
}


/* =========================
   DELAY us
   ========================= */
static void Delay_us(uint32_t us)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    uint32_t cycles = (SystemCoreClock / 1000000U) * us;

    uint32_t start = DWT->CYCCNT;

    while ((DWT->CYCCNT - start) < cycles)
    {
    }
}


/* =========================
   EMITTER INIT
   ========================= */
static void Emitter_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    /*
     * PA0 = Output
     */
    GPIOA->MODER &= ~(3UL << (LED_EMITTER_PIN * 2));
    GPIOA->MODER |=  (1UL << (LED_EMITTER_PIN * 2));

    GPIOA->OTYPER &= ~(1UL << LED_EMITTER_PIN);

    GPIOA->OSPEEDR &= ~(3UL << (LED_EMITTER_PIN * 2));
    GPIOA->OSPEEDR |=  (2UL << (LED_EMITTER_PIN * 2));

    GPIOA->PUPDR &= ~(3UL << (LED_EMITTER_PIN * 2));

    /* LED OFF */
    GPIOA->BSRR = (1UL << (LED_EMITTER_PIN + 16));
}


/* =========================
   EMITTER ON
   ========================= */
static void Emitter_ON(void)
{
    GPIOA->BSRR = (1UL << LED_EMITTER_PIN);
}


/* =========================
   EMITTER OFF
   ========================= */
static void Emitter_OFF(void)
{
    GPIOA->BSRR = (1UL << (LED_EMITTER_PIN + 16));
}


/* =========================
   MOVING AVERAGE FILTER
   ========================= */
static uint16_t Filter_Update(uint16_t input)
{
    static uint16_t buffer[FILTER_SIZE] = {0};

    static uint32_t sum = 0;

    static uint8_t index = 0;

    static uint8_t count = 0;


    sum -= buffer[index];

    buffer[index] = input;

    sum += input;


    index++;

    if (index >= FILTER_SIZE)
    {
        index = 0;
    }


    if (count < FILTER_SIZE)
    {
        count++;
    }


    return (uint16_t)(sum / count);
}


/* =========================
   MAIN
   ========================= */
int main(void)
{
    char buffer[128];

    /*
     * UART
     */
    UART_Init();


    /*
     * PA0 -> IR emitter
     */
    Emitter_Init();


    /*
     * PA1 -> ADC
     */
    ADC1_Init();


    /*
     * DWT enable
     */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;


    /*
     * UART ổn định
     */
    Delay_ms(500);


    /*
     * Timestamp
     */
    uint32_t timestamp = 0;


    /*
     * Header
     */
    snprintf(buffer,
             sizeof(buffer),
             "TIME,ADC_ON,ADC_OFF,SIGNAL,FILTERED\r\n");

    UART_SendString_DMA(buffer);


    while (1)
    {
        uint16_t adc_on;
        uint16_t adc_off;

        int32_t signal;

        uint16_t filtered;


        /* =====================
           LED ON
           ===================== */

        Emitter_ON();

        Delay_us(100);

        adc_on = ADC1_Read();


        /* =====================
           LED OFF
           ===================== */

        Emitter_OFF();

        Delay_us(100);

        adc_off = ADC1_Read();


        /* =====================
           SIGNAL
           ===================== */

        signal = (int32_t)adc_on - (int32_t)adc_off;


        /*
         * Không cho âm
         */
        if (signal < 0)
        {
            signal = 0;
        }


        /* =====================
           FILTER
           ===================== */

        filtered = Filter_Update((uint16_t)signal);


        /* =====================
           SERIAL OUTPUT
           ===================== */

        snprintf(buffer,
                 sizeof(buffer),
                 "TIME=%lu, ADC_ON=%u, ADC_OFF=%u, SIGNAL=%ld, FILTERED=%u\r\n",
                 (unsigned long)timestamp,
                 adc_on,
                 adc_off,
                 (long)signal,
                 filtered);

        UART_SendString_DMA(buffer);


        /* =====================
           NEXT SAMPLE
           ===================== */

        timestamp += 10;

        Delay_ms(10);
    }


    return 0;
}
```

#### 1.3 Vấn đề
- Giá trị ADC trả về quá thấp, không có khả năng đo khoảng cách đối với cả led thu 3mm và 5mm.
![alt text](image.png)

#### 1.4 Nguyên nhân
- 3,3V nối tiếp led thu nối tiếp ( A1 song song (trở 10k ohm nối tiếp gnd)) (3,3V nối tiếp chân dương của ) => ngược chân âm và dương của led thu.

#### 1.5 Kết quả khi đổi chân
 - 3,3V nối tiếp led thu nối tiếp ( A1 song song (trở 10k ohm nối tiếp gnd)) (3,3V nối tiếp chân âm của led thu) => giá trị ADC trả về cao hơn, có khả năng đo khoảng cách đối với cả led thu 3mm và 5mm.

<div align="center">
  <img src="image-1.png" width="48%">
  <img src="image-2.png" width="48%">
</div>

### 2. Test hồng ngoại xanh và trắng, kiểm tra bão hoà tín hiệu

- Code thực nghiệm: giống code ở phần vấn đề phát sinh

#### 2.1 LED phát trắng

<table>
<tr>
<td align="center">
<img src="image-3.png" width="200"><br>
<b>10 mm</b>
</td>

<td align="center">
<img src="image-4.png" width="200"><br>
<b>5 mm</b>
</td>

<td align="center">
<img src="image-5.png" width="200"><br>
<b>3 mm</b>
</td>

<td align="center">
<img src="image-6.png" width="200"><br>
<b>1 mm</b>
</td>
</tr>
</table>

#### 2.2 LED phát xanh

<table>
<tr>
<td align="center">
<img src="image-7.png" width="200"><br>
<b>10 mm</b>
</td>

<td align="center">
<img src="image-8.png" width="200"><br>
<b>5 mm</b>
</td>

<td align="center">
<img src="image-9.png" width="200"><br>
<b>3 mm</b>
</td>

<td align="center">
<img src="image-10.png" width="200"><br>
<b>1 mm</b>
</td>
</tr>
</table>

#### 2.3. Phân tích kết quả

Dựa trên đường `FILTERED` trong các đồ thị, giá trị tín hiệu của LED phát xanh cao hơn LED phát trắng ở cả bốn khoảng cách được thử nghiệm. Các giá trị dưới đây được ước lượng theo trục ADC của từng đồ thị:

| Khoảng cách | LED trắng (ADC, xấp xỉ) | LED xanh (ADC, xấp xỉ) |
|---|---:|---:|
| 10 mm | 365 | 865 |
| 5 mm | 405 | 910 |
| 3 mm | 120 | 975 |
| 1 mm | 250 | 900 |

LED xanh cho tín hiệu mạnh và tương đối ổn định trong khoảng 850–1.000 ADC. LED trắng có tín hiệu thấp hơn và biến thiên nhiều hơn; riêng tại 3 mm, giá trị giảm rõ rệt so với các khoảng cách còn lại. Vì vậy, dữ liệu hiện tại chưa thể hiện quan hệ giảm đều theo khoảng cách, có thể do sai khác khi căn chỉnh cảm biến, góc chiếu hoặc điều kiện đo giữa các lần thử. Nên cố định vị trí và góc đặt linh kiện, sau đó đo lặp lại để xác nhận xu hướng.

Giá trị lớn nhất quan sát được vẫn thấp hơn nhiều so với giới hạn 4095 của ADC 12-bit, nên các đồ thị chưa cho thấy hiện tượng bão hòa. Trong điều kiện thử nghiệm này, LED xanh tạo tín hiệu thu thuận lợi hơn LED trắng; tuy nhiên, cần đo lặp lại trong cùng điều kiện trước khi dùng các giá trị trên để hiệu chuẩn khoảng cách.

### 3. Chuyển dữ liệu ADC về dạng FFT
- Code thực nghiệm:

```cpp

```