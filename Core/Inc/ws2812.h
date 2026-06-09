#ifndef WS2812_H
#define WS2812_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define WS2812_LED_COUNT      12
#define WS2812_BITS_PER_LED   24
#define WS2812_RESET_SLOTS    100

#define WS2812_PWM_BUF_SIZE \
    (WS2812_LED_COUNT * WS2812_BITS_PER_LED + WS2812_RESET_SLOTS)
    
#define WS2812_DUTY_0         13
#define WS2812_DUTY_1         26
#define WS2812_DUTY_RESET     0

typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t channel;

    uint8_t r[WS2812_LED_COUNT];
    uint8_t g[WS2812_LED_COUNT];
    uint8_t b[WS2812_LED_COUNT];

    uint8_t brightness;   // 0~255
    volatile bool busy;
} WS2812_HandleTypeDef;

void WS2812_Init(
    WS2812_HandleTypeDef *ws,
    TIM_HandleTypeDef *htim,
    uint32_t channel
);

void WS2812_SetPixel(
    WS2812_HandleTypeDef *ws,
    uint16_t index,
    uint8_t r,
    uint8_t g,
    uint8_t b
);

void WS2812_SetAll(
    WS2812_HandleTypeDef *ws,
    uint8_t r,
    uint8_t g,
    uint8_t b
);

void WS2812_Clear(WS2812_HandleTypeDef *ws);

void WS2812_SetBrightness(
    WS2812_HandleTypeDef *ws,
    uint8_t brightness
);

HAL_StatusTypeDef WS2812_Show(WS2812_HandleTypeDef *ws);

void WS2812_OnDmaFinished(TIM_HandleTypeDef *htim);

#ifdef __cplusplus
}
#endif

#endif