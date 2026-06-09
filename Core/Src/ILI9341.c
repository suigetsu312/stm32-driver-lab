#include "ili9341.h"

#define ILI9341_SWRESET  0x01
#define ILI9341_SLPOUT   0x11
#define ILI9341_DISPON   0x29
#define ILI9341_CASET    0x2A
#define ILI9341_PASET    0x2B
#define ILI9341_RAMWR    0x2C
#define ILI9341_MADCTL   0x36
#define ILI9341_PIXFMT   0x3A

static void ILI9341_Select(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->cs_port, lcd->cs_pin, GPIO_PIN_RESET);
}

static void ILI9341_Unselect(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->cs_port, lcd->cs_pin, GPIO_PIN_SET);
}

static void ILI9341_CommandMode(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->dc_port, lcd->dc_pin, GPIO_PIN_RESET);
}

static void ILI9341_DataMode(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->dc_port, lcd->dc_pin, GPIO_PIN_SET);
}

static HAL_StatusTypeDef ILI9341_WriteCommand(
    ILI9341_HandleTypeDef *lcd,
    uint8_t cmd
) {
    HAL_StatusTypeDef status;

    ILI9341_Select(lcd);
    ILI9341_CommandMode(lcd);

    status = HAL_SPI_Transmit(lcd->hspi, &cmd, 1, HAL_MAX_DELAY);

    ILI9341_Unselect(lcd);
    return status;
}

static HAL_StatusTypeDef ILI9341_WriteData(
    ILI9341_HandleTypeDef *lcd,
    const uint8_t *data,
    uint16_t len
) {
    HAL_StatusTypeDef status;

    ILI9341_Select(lcd);
    ILI9341_DataMode(lcd);

    status = HAL_SPI_Transmit(lcd->hspi, (uint8_t *)data, len, HAL_MAX_DELAY);

    ILI9341_Unselect(lcd);
    return status;
}

static void ILI9341_Reset(ILI9341_HandleTypeDef *lcd)
{
    HAL_GPIO_WritePin(lcd->rst_port, lcd->rst_pin, GPIO_PIN_SET);
    HAL_Delay(5);

    HAL_GPIO_WritePin(lcd->rst_port, lcd->rst_pin, GPIO_PIN_RESET);
    HAL_Delay(20);

    HAL_GPIO_WritePin(lcd->rst_port, lcd->rst_pin, GPIO_PIN_SET);
    HAL_Delay(150);
}

static HAL_StatusTypeDef ILI9341_SetAddressWindow(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x0,
    uint16_t y0,
    uint16_t x1,
    uint16_t y1
) {
    HAL_StatusTypeDef status;
    uint8_t data[4];

    status = ILI9341_WriteCommand(lcd, ILI9341_CASET);
    if (status != HAL_OK) return status;

    data[0] = (uint8_t)(x0 >> 8);
    data[1] = (uint8_t)(x0 & 0xFF);
    data[2] = (uint8_t)(x1 >> 8);
    data[3] = (uint8_t)(x1 & 0xFF);

    status = ILI9341_WriteData(lcd, data, 4);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, ILI9341_PASET);
    if (status != HAL_OK) return status;

    data[0] = (uint8_t)(y0 >> 8);
    data[1] = (uint8_t)(y0 & 0xFF);
    data[2] = (uint8_t)(y1 >> 8);
    data[3] = (uint8_t)(y1 & 0xFF);

    status = ILI9341_WriteData(lcd, data, 4);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, ILI9341_RAMWR);
    if (status != HAL_OK) return status;

    return HAL_OK;
}

HAL_StatusTypeDef ILI9341_Init(ILI9341_HandleTypeDef *lcd)
{
    HAL_StatusTypeDef status;
    uint8_t data[15];

    ILI9341_Unselect(lcd);

    if (lcd->bl_port != NULL) {
        HAL_GPIO_WritePin(lcd->bl_port, lcd->bl_pin, GPIO_PIN_SET);
    }

    ILI9341_Reset(lcd);

    status = ILI9341_WriteCommand(lcd, 0x01); // Software reset
    if (status != HAL_OK) return status;
    HAL_Delay(150);

    status = ILI9341_WriteCommand(lcd, 0xEF);
    if (status != HAL_OK) return status;
    data[0] = 0x03; data[1] = 0x80; data[2] = 0x02;
    status = ILI9341_WriteData(lcd, data, 3);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xCF);
    if (status != HAL_OK) return status;
    data[0] = 0x00; data[1] = 0xC1; data[2] = 0x30;
    status = ILI9341_WriteData(lcd, data, 3);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xED);
    if (status != HAL_OK) return status;
    data[0] = 0x64; data[1] = 0x03; data[2] = 0x12; data[3] = 0x81;
    status = ILI9341_WriteData(lcd, data, 4);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xE8);
    if (status != HAL_OK) return status;
    data[0] = 0x85; data[1] = 0x00; data[2] = 0x78;
    status = ILI9341_WriteData(lcd, data, 3);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xCB);
    if (status != HAL_OK) return status;
    data[0] = 0x39; data[1] = 0x2C; data[2] = 0x00; data[3] = 0x34; data[4] = 0x02;
    status = ILI9341_WriteData(lcd, data, 5);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xF7);
    if (status != HAL_OK) return status;
    data[0] = 0x20;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xEA);
    if (status != HAL_OK) return status;
    data[0] = 0x00; data[1] = 0x00;
    status = ILI9341_WriteData(lcd, data, 2);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xC0); // Power control
    if (status != HAL_OK) return status;
    data[0] = 0x23;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xC1); // Power control
    if (status != HAL_OK) return status;
    data[0] = 0x10;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xC5); // VCOM
    if (status != HAL_OK) return status;
    data[0] = 0x3E; data[1] = 0x28;
    status = ILI9341_WriteData(lcd, data, 2);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xC7); // VCOM
    if (status != HAL_OK) return status;
    data[0] = 0x86;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0x36); // MADCTL
    if (status != HAL_OK) return status;
    data[0] = 0x48;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0x3A); // Pixel format
    if (status != HAL_OK) return status;
    data[0] = 0x55; // 16-bit RGB565
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xB1); // Frame rate
    if (status != HAL_OK) return status;
    data[0] = 0x00; data[1] = 0x18;
    status = ILI9341_WriteData(lcd, data, 2);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xB6); // Display function control
    if (status != HAL_OK) return status;
    data[0] = 0x08; data[1] = 0x82; data[2] = 0x27;
    status = ILI9341_WriteData(lcd, data, 3);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0xF2); // 3Gamma function disable
    if (status != HAL_OK) return status;
    data[0] = 0x00;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0x26); // Gamma curve
    if (status != HAL_OK) return status;
    data[0] = 0x01;
    status = ILI9341_WriteData(lcd, data, 1);
    if (status != HAL_OK) return status;

    status = ILI9341_WriteCommand(lcd, 0x11); // Sleep out
    if (status != HAL_OK) return status;
    HAL_Delay(120);

    status = ILI9341_WriteCommand(lcd, 0x29); // Display on
    if (status != HAL_OK) return status;
    HAL_Delay(20);

    return HAL_OK;
}

HAL_StatusTypeDef ILI9341_FillRect(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t h,
    uint16_t color
) {
    HAL_StatusTypeDef status;

    if (x >= ILI9341_WIDTH || y >= ILI9341_HEIGHT) {
        return HAL_OK;
    }

    if ((x + w) > ILI9341_WIDTH) {
        w = ILI9341_WIDTH - x;
    }

    if ((y + h) > ILI9341_HEIGHT) {
        h = ILI9341_HEIGHT - y;
    }

    status = ILI9341_SetAddressWindow(lcd, x, y, x + w - 1, y + h - 1);
    if (status != HAL_OK) return status;

    uint8_t data[2];
    data[0] = (uint8_t)(color >> 8);
    data[1] = (uint8_t)(color & 0xFF);

    ILI9341_Select(lcd);
    ILI9341_DataMode(lcd);

    for (uint32_t i = 0; i < (uint32_t)w * h; i++) {
        status = HAL_SPI_Transmit(lcd->hspi, data, 2, HAL_MAX_DELAY);
        if (status != HAL_OK) {
            ILI9341_Unselect(lcd);
            return status;
        }
    }

    ILI9341_Unselect(lcd);
    return HAL_OK;
}

HAL_StatusTypeDef ILI9341_FillScreen(
    ILI9341_HandleTypeDef *lcd,
    uint16_t color
) {
    return ILI9341_FillRect(lcd, 0, 0, ILI9341_WIDTH, ILI9341_HEIGHT, color);
}

HAL_StatusTypeDef ILI9341_DrawPixel(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t color
) {
    if (x >= ILI9341_WIDTH || y >= ILI9341_HEIGHT) {
        return HAL_OK;
    }

    HAL_StatusTypeDef status;

    status = ILI9341_SetAddressWindow(lcd, x, y, x, y);
    if (status != HAL_OK) return status;

    uint8_t data[2];
    data[0] = (uint8_t)(color >> 8);
    data[1] = (uint8_t)(color & 0xFF);

    return ILI9341_WriteData(lcd, data, 2);
}

HAL_StatusTypeDef ILI9341_DrawRGB565Image(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t h,
    const uint16_t *image
) {
    HAL_StatusTypeDef status;

    if (x >= ILI9341_WIDTH || y >= ILI9341_HEIGHT) {
        return HAL_OK;
    }

    if ((x + w) > ILI9341_WIDTH) {
        w = ILI9341_WIDTH - x;
    }

    if ((y + h) > ILI9341_HEIGHT) {
        h = ILI9341_HEIGHT - y;
    }

    status = ILI9341_SetAddressWindow(lcd, x, y, x + w - 1, y + h - 1);
    if (status != HAL_OK) return status;

    ILI9341_Select(lcd);
    ILI9341_DataMode(lcd);

    for (uint32_t i = 0; i < (uint32_t)w * h; i++) {
        uint16_t color = image[i];

        uint8_t data[2];
        data[0] = (uint8_t)(color >> 8);
        data[1] = (uint8_t)(color & 0xFF);

        status = HAL_SPI_Transmit(lcd->hspi, data, 2, HAL_MAX_DELAY);
        if (status != HAL_OK) {
            ILI9341_Unselect(lcd);
            return status;
        }
    }

    ILI9341_Unselect(lcd);

    return HAL_OK;
}