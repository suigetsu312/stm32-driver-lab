# 筆記一：12-bit RGB LED 與 MCU 顏色輸出

## 1. 核心概念

RGB LED 的本質是控制三個顏色通道：

```text
R = Red
G = Green
B = Blue
```

若每個 channel 使用 4-bit 表示，則整體是 12-bit RGB：

```text
R：4 bit，0 ~ 15
G：4 bit，0 ~ 15
B：4 bit，0 ~ 15

Total：12 bit
```

12-bit RGB 是 LED 顏色資料格式，不是 LCD pixel format。

---

## 2. 12-bit RGB 資料格式

12-bit RGB 可以表示成：

```text
RRRR GGGG BBBB
```

用 `uint16_t` 儲存：

```c
uint16_t rgb12 = (r << 8) | (g << 4) | b;
```

範例：

```c
uint8_t r = 0xF;
uint8_t g = 0x8;
uint8_t b = 0x2;

uint16_t rgb12 = (r << 8) | (g << 4) | b;
// rgb12 = 0xF82
```

---

## 3. Channel 亮度

4-bit channel 範圍：

```text
0 ~ 15
```

例如：

```text
R = 0xF, G = 0x0, B = 0x0 -> 紅色
R = 0x0, G = 0xF, B = 0x0 -> 綠色
R = 0x0, G = 0x0, B = 0xF -> 藍色
R = 0xF, G = 0xF, B = 0xF -> 白色
```

---

## 4. 一般 RGB LED：PWM 控制

普通 RGB LED 通常由三路 PWM 控制：

```text
MCU PWM_R -> Red channel
MCU PWM_G -> Green channel
MCU PWM_B -> Blue channel
```

亮度由 PWM duty cycle 決定。

若用 4-bit 顏色值，可映射到 timer compare value：

```c
uint16_t RGB4_To_PWM(uint8_t v4, uint16_t pwm_period)
{
    return (uint32_t)v4 * pwm_period / 15;
}
```

範例：

```c
void RGB12_SetPWM(uint8_t r4, uint8_t g4, uint8_t b4, uint16_t pwm_period)
{
    uint16_t duty_r = RGB4_To_PWM(r4, pwm_period);
    uint16_t duty_g = RGB4_To_PWM(g4, pwm_period);
    uint16_t duty_b = RGB4_To_PWM(b4, pwm_period);

    __HAL_TIM_SET_COMPARE(&htimX, TIM_CHANNEL_1, duty_r);
    __HAL_TIM_SET_COMPARE(&htimX, TIM_CHANNEL_2, duty_g);
    __HAL_TIM_SET_COMPARE(&htimX, TIM_CHANNEL_3, duty_b);
}
```

---

## 5. 智慧型 RGB LED：資料協定控制

如果是 WS2812 / NeoPixel 類型 LED，MCU 不是直接輸出 R/G/B PWM，而是送資料給 LED 內部控制 IC。

資料流：

```text
Color value
    ↓
Encode to LED protocol
    ↓
GPIO / Timer / DMA output waveform
    ↓
LED internal controller decode
```

這類 LED 的重點是 timing。

---

## 6. 12-bit RGB 拆成 bit stream

若 LED driver 或自定義協定使用 12-bit RGB，可以拆成 bit stream：

```c
void RGB12_To_Bits(uint16_t rgb12, uint8_t bits[12])
{
    for (uint8_t i = 0; i < 12; i++) {
        bits[i] = (rgb12 >> (11 - i)) & 0x01;
    }
}
```

例如：

```text
rgb12 = 0xF82
binary = 1111 1000 0010
```

拆成：

```text
1 1 1 1 1 0 0 0 0 0 1 0
```

---

## 7. Timer + DMA 輸出 LED waveform

對 timing 嚴格的 LED，可以用：

```text
Timer PWM + DMA
```

概念：

```text
顏色資料
    ↓
轉成一串 duty values
    ↓
DMA 搬 duty values 到 Timer CCR
    ↓
Timer 產生精準 waveform
```

資料流：

```text
rgb_buffer[]
    ↓
encoded_pwm_buffer[]
    ↓
DMA -> TIMx_CCR
    ↓
GPIO waveform
    ↓
LED decode
```

好處是 CPU 不需要 bit-bang 每個 bit，timing 會穩定很多。

---

## 8. 常見錯誤

### Channel 順序錯

有些 LED 使用：

```text
RGB
```

有些使用：

```text
GRB
```

若紅綠顛倒，通常是 channel order 錯。

### PWM scaling 錯

4-bit 亮度要映射到 timer period：

```text
0 ~ 15 -> 0 ~ PWM_PERIOD
```

如果比例錯，亮度範圍會不正常。

### Timing 不準

智慧型 RGB LED 對 timing 敏感。
若用 GPIO toggle，HAL overhead 或 interrupt 可能破壞 timing。
較穩的方式是：

```text
Timer PWM + DMA
```

---

## 9. 重點

```text
1. 12-bit RGB = R4 + G4 + B4。
2. 每個 channel 範圍是 0~15。
3. 一般 RGB LED 可用三路 PWM 控亮度。
4. 智慧型 RGB LED 要依照資料協定送 bit stream。
5. Timer + DMA 可用來產生精準 LED waveform。
6. 12-bit RGB LED 顏色格式不要和 LCD RGB565 混在一起。
```
