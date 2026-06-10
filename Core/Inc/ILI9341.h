#ifndef ILI9341_H
#define ILI9341_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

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

/* Display native size */
#define ILI9341_TFTWIDTH        240
#define ILI9341_TFTHEIGHT       320

/* RGB565 colors */
#define ILI9341_BLACK           0x0000
#define ILI9341_NAVY            0x000F
#define ILI9341_DARKGREEN       0x03E0
#define ILI9341_DARKCYAN        0x03EF
#define ILI9341_MAROON          0x7800
#define ILI9341_PURPLE          0x780F
#define ILI9341_OLIVE           0x7BE0
#define ILI9341_LIGHTGREY       0xC618
#define ILI9341_DARKGREY        0x7BEF
#define ILI9341_BLUE            0x001F
#define ILI9341_GREEN           0x07E0
#define ILI9341_CYAN            0x07FF
#define ILI9341_RED             0xF800
#define ILI9341_MAGENTA         0xF81F
#define ILI9341_YELLOW          0xFFE0
#define ILI9341_WHITE           0xFFFF
#define ILI9341_ORANGE          0xFD20

/*
 * Init / configuration
 */
HAL_StatusTypeDef ILI9341_Init(ILI9341_HandleTypeDef *lcd);
HAL_StatusTypeDef ILI9341_SetRotation(ILI9341_HandleTypeDef *lcd, uint8_t rotation);
void ILI9341_SetBacklight(ILI9341_HandleTypeDef *lcd, uint8_t on);

/*
 * Size query
 *
 * 先用 global rotation state。
 * 如果你只接一片螢幕，這樣夠用。
 * 若你之後要多片螢幕，width/height 應該放進 handle struct。
 */
uint16_t ILI9341_GetWidth(void);
uint16_t ILI9341_GetHeight(void);

/*
 * Drawing API
 */
HAL_StatusTypeDef ILI9341_FillScreen(ILI9341_HandleTypeDef *lcd, uint16_t color);
HAL_StatusTypeDef ILI9341_FillRect(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t h,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_DrawPixel(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_DrawLine(
    ILI9341_HandleTypeDef *lcd,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_DrawFastVLine(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t h,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_DrawFastHLine(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t color
);

#endif