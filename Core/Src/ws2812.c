#include "ws2812.h"

static WS2812_HandleTypeDef *g_ws2812 = NULL;
static uint16_t pwm_buf[WS2812_PWM_BUF_SIZE];

static uint8_t WS2812_ApplyBrightness(uint8_t value, uint8_t brightness)
{
    return (uint8_t)(((uint16_t)value * brightness) / 255);
}

void WS2812_Init(
    WS2812_HandleTypeDef *ws,
    TIM_HandleTypeDef *htim,
    uint32_t channel
) {
    if (ws == NULL) {
        return;
    }

    ws->htim = htim;
    ws->channel = channel;
    ws->brightness = 32;   // 先不要太亮，12 顆全亮電流不小
    ws->busy = false;

    for (uint16_t i = 0; i < WS2812_LED_COUNT; i++) {
        ws->r[i] = 0;
        ws->g[i] = 0;
        ws->b[i] = 0;
    }

    g_ws2812 = ws;
}

void WS2812_SetPixel(
    WS2812_HandleTypeDef *ws,
    uint16_t index,
    uint8_t r,
    uint8_t g,
    uint8_t b
) {
    if (ws == NULL || index >= WS2812_LED_COUNT) {
        return;
    }

    ws->r[index] = r>>4;
    ws->g[index] = g>>4;
    ws->b[index] = b>>4;
}

void WS2812_SetAll(
    WS2812_HandleTypeDef *ws,
    uint8_t r,
    uint8_t g,
    uint8_t b
) {
    if (ws == NULL) {
        return;
    }

    for (uint16_t i = 0; i < WS2812_LED_COUNT; i++) {
        WS2812_SetPixel(ws, i, r, g, b);
    }
}

void WS2812_Clear(WS2812_HandleTypeDef *ws)
{
    WS2812_SetAll(ws, 0, 0, 0);
}

void WS2812_SetBrightness(
    WS2812_HandleTypeDef *ws,
    uint8_t brightness
) {
    if (ws == NULL) {
        return;
    }

    ws->brightness = brightness;
}

static void WS2812_EncodeByte(uint8_t byte, uint16_t *buf, uint32_t *idx)
{
    for (int8_t bit = 7; bit >= 0; bit--) {
        if (byte & (1U << bit)) {
            buf[*idx] = WS2812_DUTY_1;
        } else {
            buf[*idx] = WS2812_DUTY_0;
        }

        (*idx)++;
    }
}

static void WS2812_BuildPwmBuffer(WS2812_HandleTypeDef *ws)
{
    uint32_t idx = 0;

    for (uint16_t i = 0; i < WS2812_LED_COUNT; i++) {
        uint8_t r = WS2812_ApplyBrightness(ws->r[i], ws->brightness);
        uint8_t g = WS2812_ApplyBrightness(ws->g[i], ws->brightness);
        uint8_t b = WS2812_ApplyBrightness(ws->b[i], ws->brightness);

        /*
         * WS2812 data order is usually GRB, not RGB.
         */
        WS2812_EncodeByte(g, pwm_buf, &idx);
        WS2812_EncodeByte(r, pwm_buf, &idx);
        WS2812_EncodeByte(b, pwm_buf, &idx);
    }

    /*
     * Reset/latch period.
     * Keep DIN low for > 50 us.
     */
    while (idx < WS2812_PWM_BUF_SIZE) {
        pwm_buf[idx++] = WS2812_DUTY_RESET;
    }
}

HAL_StatusTypeDef WS2812_Show(WS2812_HandleTypeDef *ws)
{
    if (ws == NULL || ws->htim == NULL) {
        return HAL_ERROR;
    }

    if (ws->busy) {
        return HAL_BUSY;
    }

    WS2812_BuildPwmBuffer(ws);

    ws->busy = true;

    return HAL_TIM_PWM_Start_DMA(
        ws->htim,
        ws->channel,
        (uint32_t *)pwm_buf,
        WS2812_PWM_BUF_SIZE
    );
}

void WS2812_OnDmaFinished(TIM_HandleTypeDef *htim)
{
    if (g_ws2812 == NULL) {
        return;
    }

    if (htim != g_ws2812->htim) {
        return;
    }

    HAL_TIM_PWM_Stop_DMA(g_ws2812->htim, g_ws2812->channel);
    g_ws2812->busy = false;
}