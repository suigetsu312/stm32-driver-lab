#include "ili9341.h"

/*
 * ============================================================
 * ILI9341 command definitions
 * ============================================================
 */

#define ILI9341_SWRESET         0x01
/* Software Reset：軟體重置 controller。 */

#define ILI9341_SLPOUT          0x11
/* Sleep Out：離開 sleep mode，初始化時必須送。 */

#define ILI9341_NORON           0x13
/* Normal Display Mode ON：切回正常顯示模式。 */

#define ILI9341_DISPON          0x29
/* Display ON：開啟顯示輸出。 */

#define ILI9341_CASET           0x2A
/* Column Address Set：設定 X 寫入範圍。 */

#define ILI9341_PASET           0x2B
/* Page Address Set：設定 Y 寫入範圍。 */

#define ILI9341_RAMWR           0x2C
/* Memory Write：開始寫入 pixel data 到 display RAM。 */

#define ILI9341_MADCTL          0x36
/* Memory Access Control：控制 X/Y 方向、是否交換 X/Y、RGB/BGR。 */

#define ILI9341_PIXFMT          0x3A
/* Pixel Format Set：設定 pixel format。0x55 = RGB565。 */

#define ILI9341_FRMCTR1         0xB1
/* Frame Rate Control, Normal Mode：設定 normal mode frame timing。 */

#define ILI9341_INVCTR          0xB4
/* Display Inversion Control：控制 inversion mode。 */

#define ILI9341_DFUNCTR         0xB6
/* Display Function Control：控制 scan mode、line inversion 等顯示行為。 */

#define ILI9341_PWCTR1          0xC0
/* Power Control 1：設定 GVDD / panel driving voltage 相關參數。 */

#define ILI9341_PWCTR2          0xC1
/* Power Control 2：設定 step-up circuit 相關參數。 */

#define ILI9341_VMCTR1          0xC5
/* VCOM Control 1：設定 VCOMH/VCOML，影響對比與穩定度。 */

#define ILI9341_VMCTR2          0xC7
/* VCOM Control 2：設定 VCOM offset。 */

#define ILI9341_GAMMASET        0x26
/* Gamma Set：選擇 gamma curve。 */

#define ILI9341_GMCTRP1         0xE0
/* Positive Gamma Correction：正向 gamma curve。 */

#define ILI9341_GMCTRN1         0xE1
/* Negative Gamma Correction：負向 gamma curve。 */

/*
 * MADCTL bits
 */
#define MADCTL_MY               0x80
#define MADCTL_MX               0x40
#define MADCTL_MV               0x20
#define MADCTL_ML               0x10
#define MADCTL_BGR              0x08
#define MADCTL_MH               0x04

static uint16_t s_width = 240;
static uint16_t s_height = 320;

#define ILI9341_FILL_CHUNK_PIXELS 64
static uint8_t s_fill_buffer[ILI9341_FILL_CHUNK_PIXELS * 2];

/*
 * ============================================================
 * Basic validation
 * ============================================================
 */

static uint8_t ILI9341_IsValidHandle(const ILI9341_HandleTypeDef *lcd)
{
    if (lcd == NULL) return 0;
    if (lcd->hspi == NULL) return 0;
    if (lcd->cs_port == NULL) return 0;
    if (lcd->dc_port == NULL) return 0;
    if (lcd->rst_port == NULL) return 0;

    /*
     * bl_port 可以是 NULL。
     * 有些模組 BL 直接接 3.3V，不一定用 GPIO 控制。
     */
    return 1;
}

/*
 * ============================================================
 * GPIO helpers
 * ============================================================
 */

static inline void ILI9341_CS_LOW(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->cs_port, lcd->cs_pin, GPIO_PIN_RESET);
}

static inline void ILI9341_CS_HIGH(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->cs_port, lcd->cs_pin, GPIO_PIN_SET);
}

static inline void ILI9341_DC_COMMAND(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->dc_port, lcd->dc_pin, GPIO_PIN_RESET);
}

static inline void ILI9341_DC_DATA(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->dc_port, lcd->dc_pin, GPIO_PIN_SET);
}

static inline void ILI9341_RST_LOW(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->rst_port, lcd->rst_pin, GPIO_PIN_RESET);
}

static inline void ILI9341_RST_HIGH(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->rst_port, lcd->rst_pin, GPIO_PIN_SET);
}

/*
 * ============================================================
 * SPI write helpers
 * ============================================================
 */

static HAL_StatusTypeDef ILI9341_WriteCommand(ILI9341_HandleTypeDef *lcd, uint8_t cmd)
{
    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    ILI9341_DC_COMMAND(lcd);
    ILI9341_CS_LOW(lcd);

    HAL_StatusTypeDef status =
        HAL_SPI_Transmit(lcd->hspi, &cmd, 1, HAL_MAX_DELAY);

    ILI9341_CS_HIGH(lcd);

    return status;
}

static HAL_StatusTypeDef ILI9341_WriteData(
    ILI9341_HandleTypeDef *lcd,
    const uint8_t *data,
    uint16_t len
)
{
    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    if (data == NULL || len == 0) {
        return HAL_OK;
    }

    ILI9341_DC_DATA(lcd);
    ILI9341_CS_LOW(lcd);

    HAL_StatusTypeDef status =
        HAL_SPI_Transmit(lcd->hspi, (uint8_t *)data, len, HAL_MAX_DELAY);

    ILI9341_CS_HIGH(lcd);

    return status;
}

static HAL_StatusTypeDef ILI9341_WriteData8(ILI9341_HandleTypeDef *lcd, uint8_t data)
{
    return ILI9341_WriteData(lcd, &data, 1);
}

static HAL_StatusTypeDef ILI9341_WriteData16(ILI9341_HandleTypeDef *lcd, uint16_t data)
{
    uint8_t buf[2];

    /*
     * RGB565 pixel data 要先送 high byte，再送 low byte。
     */
    buf[0] = (uint8_t)(data >> 8);
    buf[1] = (uint8_t)(data & 0xFF);

    return ILI9341_WriteData(lcd, buf, 2);
}

/*
 * ============================================================
 * Reset / address window
 * ============================================================
 */

static void ILI9341_Reset(ILI9341_HandleTypeDef *lcd)
{
    ILI9341_CS_HIGH(lcd);
    ILI9341_DC_DATA(lcd);

    ILI9341_RST_HIGH(lcd);
    HAL_Delay(5);

    ILI9341_RST_LOW(lcd);
    HAL_Delay(20);

    ILI9341_RST_HIGH(lcd);
    HAL_Delay(150);
}

static HAL_StatusTypeDef ILI9341_SetAddressWindow(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x0,
    uint16_t y0,
    uint16_t x1,
    uint16_t y1
)
{
    uint8_t data[4];
    HAL_StatusTypeDef status;

    /*
     * CASET = Column Address Set
     * 設定 X 座標範圍。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_CASET);
    if (status != HAL_OK) return status;

    data[0] = (uint8_t)(x0 >> 8);
    data[1] = (uint8_t)(x0 & 0xFF);
    data[2] = (uint8_t)(x1 >> 8);
    data[3] = (uint8_t)(x1 & 0xFF);

    status = ILI9341_WriteData(lcd, data, 4);
    if (status != HAL_OK) return status;

    /*
     * PASET = Page Address Set
     * 設定 Y 座標範圍。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_PASET);
    if (status != HAL_OK) return status;

    data[0] = (uint8_t)(y0 >> 8);
    data[1] = (uint8_t)(y0 & 0xFF);
    data[2] = (uint8_t)(y1 >> 8);
    data[3] = (uint8_t)(y1 & 0xFF);

    status = ILI9341_WriteData(lcd, data, 4);
    if (status != HAL_OK) return status;

    /*
     * RAMWR = Memory Write
     * 後續 data 會被當成 RGB565 pixel 寫進 display RAM。
     */
    return ILI9341_WriteCommand(lcd, ILI9341_RAMWR);
}

/*
 * ============================================================
 * Public API
 * ============================================================
 */

uint16_t ILI9341_GetWidth(void)
{
    return s_width;
}

uint16_t ILI9341_GetHeight(void)
{
    return s_height;
}

void ILI9341_SetBacklight(ILI9341_HandleTypeDef *lcd, uint8_t on)
{
    if (lcd == NULL || lcd->bl_port == NULL) {
        return;
    }

    HAL_GPIO_WritePin(
        lcd->bl_port,
        lcd->bl_pin,
        on ? GPIO_PIN_SET : GPIO_PIN_RESET
    );
}

HAL_StatusTypeDef ILI9341_SetRotation(ILI9341_HandleTypeDef *lcd, uint8_t rotation)
{
    uint8_t madctl;

    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    rotation %= 4;

    switch (rotation) {
    case 0:
        /*
         * Portrait: 240 x 320
         */
        madctl = MADCTL_MX | MADCTL_BGR;
        s_width = 240;
        s_height = 320;
        break;

    case 1:
        /*
         * Landscape: 320 x 240
         */
        madctl = MADCTL_MV | MADCTL_BGR;
        s_width = 320;
        s_height = 240;
        break;

    case 2:
        /*
         * Portrait inverted: 240 x 320
         */
        madctl = MADCTL_MY | MADCTL_BGR;
        s_width = 240;
        s_height = 320;
        break;

    case 3:
    default:
        /*
         * Landscape inverted: 320 x 240
         */
        madctl = MADCTL_MX | MADCTL_MY | MADCTL_MV | MADCTL_BGR;
        s_width = 320;
        s_height = 240;
        break;
    }

    /*
     * MADCTL = Memory Access Control
     * 控制：
     *   - X 方向
     *   - Y 方向
     *   - 是否交換 X/Y
     *   - RGB/BGR 色彩順序
     */
    HAL_StatusTypeDef status = ILI9341_WriteCommand(lcd, ILI9341_MADCTL);
    if (status != HAL_OK) return status;

    return ILI9341_WriteData8(lcd, madctl);
}

HAL_StatusTypeDef ILI9341_Init(ILI9341_HandleTypeDef *lcd)
{
    HAL_StatusTypeDef status;

    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    ILI9341_SetBacklight(lcd, 1);
    ILI9341_Reset(lcd);

    /*
     * SWRESET = Software Reset
     * 重置 controller 內部狀態。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_SWRESET);
    if (status != HAL_OK) return status;
    HAL_Delay(150);

    /*
     * SLPOUT = Sleep Out
     * 離開睡眠模式。這步後需要等待面板電源穩定。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_SLPOUT);
    if (status != HAL_OK) return status;
    HAL_Delay(150);

    /*
     * PWCTR1 = Power Control 1
     * 設定 panel driving voltage / GVDD 相關參數。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_PWCTR1);
    if (status != HAL_OK) return status;
    status = ILI9341_WriteData8(lcd, 0x23);
    if (status != HAL_OK) return status;

    /*
     * PWCTR2 = Power Control 2
     * 設定 step-up circuit 相關電源參數。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_PWCTR2);
    if (status != HAL_OK) return status;
    status = ILI9341_WriteData8(lcd, 0x10);
    if (status != HAL_OK) return status;

    /*
     * VMCTR1 = VCOM Control 1
     * 設定 VCOMH / VCOML，影響對比和閃爍。
     */
    {
        uint8_t data[] = {0x3E, 0x28};
        status = ILI9341_WriteCommand(lcd, ILI9341_VMCTR1);
        if (status != HAL_OK) return status;
        status = ILI9341_WriteData(lcd, data, sizeof(data));
        if (status != HAL_OK) return status;
    }

    /*
     * VMCTR2 = VCOM Control 2
     * VCOM offset 設定。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_VMCTR2);
    if (status != HAL_OK) return status;
    status = ILI9341_WriteData8(lcd, 0x86);
    if (status != HAL_OK) return status;

    /*
     * PIXFMT = Pixel Format Set
     * 0x55 = 16-bit RGB565。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_PIXFMT);
    if (status != HAL_OK) return status;
    status = ILI9341_WriteData8(lcd, 0x55);
    if (status != HAL_OK) return status;

    /*
     * FRMCTR1 = Frame Rate Control, Normal Mode
     * 設定 normal mode frame timing。
     */
    {
        uint8_t data[] = {0x00, 0x18};
        status = ILI9341_WriteCommand(lcd, ILI9341_FRMCTR1);
        if (status != HAL_OK) return status;
        status = ILI9341_WriteData(lcd, data, sizeof(data));
        if (status != HAL_OK) return status;
    }

    /*
     * DFUNCTR = Display Function Control
     * 控制 scan mode、display operation mode、line inversion 等。
     */
    {
        uint8_t data[] = {0x08, 0x82, 0x27};
        status = ILI9341_WriteCommand(lcd, ILI9341_DFUNCTR);
        if (status != HAL_OK) return status;
        status = ILI9341_WriteData(lcd, data, sizeof(data));
        if (status != HAL_OK) return status;
    }

    /*
     * INVCTR = Display Inversion Control
     * 0x00 使用常見 inversion 設定。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_INVCTR);
    if (status != HAL_OK) return status;
    status = ILI9341_WriteData8(lcd, 0x00);
    if (status != HAL_OK) return status;

    /*
     * GAMMASET = Gamma Set
     * 0x01 選擇 gamma curve 1。
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_GAMMASET);
    if (status != HAL_OK) return status;
    status = ILI9341_WriteData8(lcd, 0x01);
    if (status != HAL_OK) return status;

    /*
     * GMCTRP1 = Positive Gamma Correction
     * 正向 gamma curve。
     */
    {
        uint8_t data[] = {
            0x0F, 0x31, 0x2B, 0x0C, 0x0E,
            0x08, 0x4E, 0xF1, 0x37, 0x07,
            0x10, 0x03, 0x0E, 0x09, 0x00
        };

        status = ILI9341_WriteCommand(lcd, ILI9341_GMCTRP1);
        if (status != HAL_OK) return status;
        status = ILI9341_WriteData(lcd, data, sizeof(data));
        if (status != HAL_OK) return status;
    }

    /*
     * GMCTRN1 = Negative Gamma Correction
     * 負向 gamma curve。
     */
    {
        uint8_t data[] = {
            0x00, 0x0E, 0x14, 0x03, 0x11,
            0x07, 0x31, 0xC1, 0x48, 0x08,
            0x0F, 0x0C, 0x31, 0x36, 0x0F
        };

        status = ILI9341_WriteCommand(lcd, ILI9341_GMCTRN1);
        if (status != HAL_OK) return status;
        status = ILI9341_WriteData(lcd, data, sizeof(data));
        if (status != HAL_OK) return status;
    }

    /*
     * NORON = Normal Display Mode ON
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_NORON);
    if (status != HAL_OK) return status;
    HAL_Delay(10);

    /*
     * DISPON = Display ON
     */
    status = ILI9341_WriteCommand(lcd, ILI9341_DISPON);
    if (status != HAL_OK) return status;
    HAL_Delay(100);

    /*
     * 設成橫向 320x240。
     * 方向反了就改成 rotation = 3。
     */
    status = ILI9341_SetRotation(lcd, 1);
    if (status != HAL_OK) return status;

    return ILI9341_FillScreen(lcd, ILI9341_BLACK);
}

HAL_StatusTypeDef ILI9341_DrawPixel(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t color
)
{
    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    if (x >= s_width || y >= s_height) {
        return HAL_OK;
    }

    HAL_StatusTypeDef status = ILI9341_SetAddressWindow(lcd, x, y, x, y);
    if (status != HAL_OK) return status;

    return ILI9341_WriteData16(lcd, color);
}

HAL_StatusTypeDef ILI9341_FillRect(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t h,
    uint16_t color
)
{
    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    if (x >= s_width || y >= s_height || w == 0 || h == 0) {
        return HAL_OK;
    }

    if ((x + w) > s_width) {
        w = s_width - x;
    }

    if ((y + h) > s_height) {
        h = s_height - y;
    }

    HAL_StatusTypeDef status =
        ILI9341_SetAddressWindow(lcd, x, y, x + w - 1, y + h - 1);

    if (status != HAL_OK) {
        return status;
    }

    for (uint16_t i = 0; i < ILI9341_FILL_CHUNK_PIXELS; i++) {
        s_fill_buffer[i * 2]     = (uint8_t)(color >> 8);
        s_fill_buffer[i * 2 + 1] = (uint8_t)(color & 0xFF);
    }

    uint32_t total_pixels = (uint32_t)w * h;

    ILI9341_DC_DATA(lcd);
    ILI9341_CS_LOW(lcd);

    while (total_pixels > 0) {
        uint16_t chunk_pixels;

        if (total_pixels > ILI9341_FILL_CHUNK_PIXELS) {
            chunk_pixels = ILI9341_FILL_CHUNK_PIXELS;
        } else {
            chunk_pixels = (uint16_t)total_pixels;
        }

        status = HAL_SPI_Transmit(
            lcd->hspi,
            s_fill_buffer,
            chunk_pixels * 2,
            HAL_MAX_DELAY
        );

        if (status != HAL_OK) {
            ILI9341_CS_HIGH(lcd);
            return status;
        }

        total_pixels -= chunk_pixels;
    }

    ILI9341_CS_HIGH(lcd);

    return HAL_OK;
}

HAL_StatusTypeDef ILI9341_FillScreen(ILI9341_HandleTypeDef *lcd, uint16_t color)
{
    return ILI9341_FillRect(lcd, 0, 0, s_width, s_height, color);
}

HAL_StatusTypeDef ILI9341_DrawFastVLine(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t h,
    uint16_t color
)
{
    return ILI9341_FillRect(lcd, x, y, 1, h, color);
}

HAL_StatusTypeDef ILI9341_DrawFastHLine(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t color
)
{
    return ILI9341_FillRect(lcd, x, y, w, 1, color);
}

static int16_t ILI9341_AbsI16(int16_t v)
{
    return (v < 0) ? -v : v;
}

HAL_StatusTypeDef ILI9341_DrawLine(
    ILI9341_HandleTypeDef *lcd,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    uint16_t color
)
{
    if (!ILI9341_IsValidHandle(lcd)) {
        return HAL_ERROR;
    }

    if (x0 == x1) {
        if (y1 < y0) {
            int16_t tmp = y0;
            y0 = y1;
            y1 = tmp;
        }

        if (x0 < 0 || x0 >= (int16_t)s_width) {
            return HAL_OK;
        }

        if (y1 < 0 || y0 >= (int16_t)s_height) {
            return HAL_OK;
        }

        if (y0 < 0) y0 = 0;
        if (y1 >= (int16_t)s_height) y1 = (int16_t)s_height - 1;

        return ILI9341_DrawFastVLine(
            lcd,
            (uint16_t)x0,
            (uint16_t)y0,
            (uint16_t)(y1 - y0 + 1),
            color
        );
    }

    if (y0 == y1) {
        if (x1 < x0) {
            int16_t tmp = x0;
            x0 = x1;
            x1 = tmp;
        }

        if (y0 < 0 || y0 >= (int16_t)s_height) {
            return HAL_OK;
        }

        if (x1 < 0 || x0 >= (int16_t)s_width) {
            return HAL_OK;
        }

        if (x0 < 0) x0 = 0;
        if (x1 >= (int16_t)s_width) x1 = (int16_t)s_width - 1;

        return ILI9341_DrawFastHLine(
            lcd,
            (uint16_t)x0,
            (uint16_t)y0,
            (uint16_t)(x1 - x0 + 1),
            color
        );
    }

    int16_t dx = ILI9341_AbsI16((int16_t)(x1 - x0));
    int16_t sx = (x0 < x1) ? 1 : -1;

    int16_t dy = (int16_t)(-ILI9341_AbsI16((int16_t)(y1 - y0)));
    int16_t sy = (y0 < y1) ? 1 : -1;

    int16_t err = (int16_t)(dx + dy);

    while (1) {
        if (x0 >= 0 && x0 < (int16_t)s_width &&
            y0 >= 0 && y0 < (int16_t)s_height) {
            HAL_StatusTypeDef status =
                ILI9341_DrawPixel(lcd, (uint16_t)x0, (uint16_t)y0, color);

            if (status != HAL_OK) {
                return status;
            }
        }

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int16_t e2 = (int16_t)(2 * err);

        if (e2 >= dy) {
            err = (int16_t)(err + dy);
            x0 = (int16_t)(x0 + sx);
        }

        if (e2 <= dx) {
            err = (int16_t)(err + dx);
            y0 = (int16_t)(y0 + sy);
        }
    }

    return HAL_OK;
}