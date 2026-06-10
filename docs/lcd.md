# 筆記二：ILI9341 LCD、RGB565 與 SPI 顯示控制

## 1. 核心概念

ILI9341 是 TFT LCD controller。
MCU 透過 SPI 傳送 command 和 pixel data 給 ILI9341。

資料流：

```text
MCU framebuffer / drawing command
    ↓
RGB565 pixel data
    ↓
SPI
    ↓
ILI9341 display RAM
    ↓
LCD panel
```

ILI9341 不直接理解「畫線」、「畫矩形」。
driver 需要把高階繪圖操作轉成：

```text
設定繪圖區域
    ↓
寫入 pixel data
```

---

## 2. RGB565 是 LCD pixel format

ILI9341 常用：

```text
RGB565
16-bit / pixel
```

bit layout：

```text
bit 15 ~ 11：Red   5 bits
bit 10 ~ 5 ：Green 6 bits
bit 4  ~ 0 ：Blue  5 bits
```

常用顏色：

```c
#define ILI9341_BLACK   0x0000
#define ILI9341_WHITE   0xFFFF
#define ILI9341_RED     0xF800
#define ILI9341_GREEN   0x07E0
#define ILI9341_BLUE    0x001F
#define ILI9341_YELLOW  0xFFE0
#define ILI9341_CYAN    0x07FF
#define ILI9341_MAGENTA 0xF81F
```

RGB565 是 ILI9341 的 pixel format。
它跟 RGB LED 的 12-bit RGB 是不同主題。

---

## 3. RGB565 寫入順序

每個 pixel 是 16-bit。
SPI 傳輸時通常 high byte 先送：

```c
void ILI9341_WriteColor(uint16_t color)
{
    uint8_t data[2];

    data[0] = color >> 8;
    data[1] = color & 0xFF;

    SPI_Write(data, 2);
}
```

例如紅色：

```text
ILI9341_RED = 0xF800
```

實際送出：

```text
0xF8, 0x00
```

---

## 4. ILI9341 SPI 腳位

常見腳位：

```text
SCK  -> SPI clock
MOSI -> SPI data to LCD
MISO -> 可不接
CS   -> Chip Select
DC   -> Data / Command select
RST  -> Reset
BL   -> Backlight，可接 3.3V 或 GPIO
```

其中 DC 很重要：

```text
DC = 0：SPI 傳 command
DC = 1：SPI 傳 data
```

所以底層 driver 通常有：

```c
WriteCommand(uint8_t cmd);
WriteData(uint8_t *data, uint16_t len);
```

---

## 5. Command / Data 模型

ILI9341 的基本寫入流程：

```text
1. 設定 X 範圍
2. 設定 Y 範圍
3. 開始寫 display RAM
4. 傳送 RGB565 pixel data
```

對應 command：

```text
0x2A CASET：Column Address Set
0x2B PASET：Page Address Set
0x2C RAMWR：Memory Write
```

---

## 6. CASET：設定 X 範圍

```text
Command: 0x2A
Data:
    x_start high byte
    x_start low byte
    x_end high byte
    x_end low byte
```

例如設定 x = 0 ~ 319：

```text
00 00 01 3F
```

因為：

```text
319 = 0x013F
```

---

## 7. PASET：設定 Y 範圍

```text
Command: 0x2B
Data:
    y_start high byte
    y_start low byte
    y_end high byte
    y_end low byte
```

例如設定 y = 0 ~ 239：

```text
00 00 00 EF
```

因為：

```text
239 = 0x00EF
```

---

## 8. RAMWR：開始寫 pixel

```text
Command: 0x2C
```

送出 RAMWR 後，後續 data 會被當成 RGB565 pixel 寫入剛剛設定的 address window。

---

## 9. SetAddressWindow

典型函式：

```c
void ILI9341_SetAddressWindow(uint16_t x0, uint16_t y0,
                              uint16_t x1, uint16_t y1)
{
    uint8_t data[4];

    WriteCommand(0x2A); // CASET
    data[0] = x0 >> 8;
    data[1] = x0 & 0xFF;
    data[2] = x1 >> 8;
    data[3] = x1 & 0xFF;
    WriteData(data, 4);

    WriteCommand(0x2B); // PASET
    data[0] = y0 >> 8;
    data[1] = y0 & 0xFF;
    data[2] = y1 >> 8;
    data[3] = y1 & 0xFF;
    WriteData(data, 4);

    WriteCommand(0x2C); // RAMWR
}
```

之後連續送 pixel data 即可。

---

## 10. 常見初始化 command

### `0x01 SWRESET`

```text
Software Reset
```

重置 LCD controller。
送出後需要 delay。

### `0x11 SLPOUT`

```text
Sleep Out
```

讓 LCD 離開 sleep mode。
初始化時必須送，之後通常 delay 約 120ms。

### `0x3A PIXFMT`

```text
Pixel Format Set
```

設定 pixel format：

```text
0x55 = 16-bit RGB565
```

### `0x36 MADCTL`

```text
Memory Access Control
```

設定顯示方向、X/Y 軸方向、RGB/BGR 順序。

### `0x29 DISPON`

```text
Display ON
```

開啟顯示輸出。

---

## 11. MADCTL：LCD 方向控制

常用 bit：

```c
#define MADCTL_MY   0x80
#define MADCTL_MX   0x40
#define MADCTL_MV   0x20
#define MADCTL_BGR  0x08
```

功能：

```text
MX：反轉 X 方向
MY：反轉 Y 方向
MV：交換 X/Y
BGR：BGR 色彩順序
```

若使用 landscape，邏輯座標通常是：

```text
width  = 320
height = 240
```

常見 landscape 設定：

```c
MADCTL_MV | MADCTL_BGR
```

若方向上下左右反了，可以改 rotation 組合。

---

## 12. 繪圖 primitive

### DrawPixel

```text
SetAddressWindow(x, y, x, y)
WriteColor(color)
```

缺點：每畫一點都要送 command，速度慢。

### FillRect

```text
SetAddressWindow(x, y, x + w - 1, y + h - 1)
連續送 w * h 個 RGB565 pixel
```

比 DrawPixel 快很多，因為 address window 只設一次。

### DrawLine

通常用 Bresenham algorithm。
但若每個 pixel 都呼叫 DrawPixel，長線會慢。

可對水平線、垂直線做加速：

```text
DrawFastHLine -> FillRect(x, y, w, 1)
DrawFastVLine -> FillRect(x, y, 1, h)
```

---

## 13. SPI throughput 與閃爍

ILI9341 用 SPI 傳 pixel。
若每次都清整個區域再重畫，可能閃爍。

例如清 320x120 區域：

```text
320 * 120 * 2 = 76800 bytes
```

F103 使用 SPI polling 時，這不是很快。

改善方式：

```text
1. 降低 FPS
2. 只更新局部區域
3. 使用 SPI DMA
4. 避免整塊清畫面
5. 不使用全螢幕 framebuffer
```

F103 不適合全螢幕 framebuffer：

```text
320 * 240 * 2 = 153600 bytes
```

遠超過 F103C8T6 約 20KB SRAM。

---

## 14. Handle-based driver 設計

不要把 driver 寫死成 `hspi1`、固定 GPIO。
可用 handle 注入硬體資源：

```c
typedef struct {
    SPI_HandleTypeDef *hspi;

    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;

    GPIO_TypeDef *dc_port;
    uint16_t dc_pin;

    GPIO_TypeDef *rst_port;
    uint16_t rst_pin;

    GPIO_TypeDef *bl_port;
    uint16_t bl_pin;
} ILI9341_HandleTypeDef;
```

優點：

```text
1. 可換 SPI
2. 可換 GPIO
3. driver 比較乾淨
4. 之後可擴充多螢幕
```

若 BL 沒接，可以：

```c
.bl_port = NULL;
.bl_pin = 0;
```

driver 不應因 BL 沒接而初始化失敗。

---

## 15. 重點

```text
1. RGB565 是 ILI9341 的 pixel format。
2. 每個 pixel 是 16-bit，通常 high byte 先送。
3. DC = 0 是 command，DC = 1 是 data。
4. CASET 設 X 範圍。
5. PASET 設 Y 範圍。
6. RAMWR 開始寫 pixel。
7. MADCTL 控制橫向、直向、顏色順序。
8. FillRect 比 DrawPixel 快很多。
9. F103 不適合全螢幕 framebuffer。
10. Driver 用 handle 比寫死 hspi1/GPIO 更好。
```
