#ifndef ILI9341_H
#define ILI9341_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stddef.h>

#define LCD_CS_Pin GPIO_PIN_4
#define LCD_CS_GPIO_Port GPIOA

#define LCD_DC_Pin GPIO_PIN_0
#define LCD_DC_GPIO_Port GPIOB

#define LCD_RST_Pin GPIO_PIN_1
#define LCD_RST_GPIO_Port GPIOB


#define ILI9341_WIDTH   240
#define ILI9341_HEIGHT  320

#define ILI9341_BLACK   0x0000
#define ILI9341_WHITE   0xFFFF
#define ILI9341_RED     0xF800
#define ILI9341_GREEN   0x07E0
#define ILI9341_BLUE    0x001F
#define ILI9341_YELLOW  0xFFE0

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

/* public API */
HAL_StatusTypeDef ILI9341_Init(ILI9341_HandleTypeDef *lcd);

HAL_StatusTypeDef ILI9341_FillScreen(
    ILI9341_HandleTypeDef *lcd,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_DrawPixel(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_FillRect(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t h,
    uint16_t color
);

HAL_StatusTypeDef ILI9341_DrawRGB565Image(
    ILI9341_HandleTypeDef *lcd,
    uint16_t x,
    uint16_t y,
    uint16_t w,
    uint16_t h,
    const uint16_t *image
);

#ifdef __cplusplus
}
#endif

#endif