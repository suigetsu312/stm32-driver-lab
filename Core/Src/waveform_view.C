#include "waveform_view.h"
#include "app_config.h"

static int16_t clamp_i16(int16_t v, int16_t min_v, int16_t max_v)
{
    if (v < min_v) return min_v;
    if (v > max_v) return max_v;
    return v;
}

static uint16_t calc_mean_u16(const uint16_t *buf, uint16_t len)
{
    uint32_t sum = 0;

    for (uint16_t i = 0; i < len; i++) {
        sum += buf[i];
    }

    return (uint16_t)(sum / len);
}

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Waveform_Draw(
    ILI9341_HandleTypeDef *lcd,
    const uint16_t *buf,
    uint16_t len
)
{
    if (lcd == NULL || buf == NULL || len == 0) {
        return;
    }

    const uint16_t center_adc = calc_mean_u16(buf, len);

    /*
     * gain 越大，波形越高。
     * 如果一叫就頂到上下邊界，改小。
     * 如果太平，改大。
     */
    const int32_t gain = 2;

    ILI9341_FillRect(lcd, WAVE_X, WAVE_Y, WAVE_W, WAVE_H, ILI9341_BLACK);

    /*
     * 中心線
     */
    ILI9341_DrawFastHLine(
        lcd,
        WAVE_X,
        WAVE_CENTER_Y,
        WAVE_W,
        ILI9341_DARKGREY
    );

    for (uint16_t x = 0; x < WAVE_W; x++) {
        uint16_t start = (uint32_t)x * len / WAVE_W;
        uint16_t end   = (uint32_t)(x + 1) * len / WAVE_W;

        if (end <= start) {
            end = start + 1;
        }

        if (end > len) {
            end = len;
        }

        uint16_t min_v = 4095;
        uint16_t max_v = 0;

        for (uint16_t i = start; i < end; i++) {
            uint16_t v = buf[i];

            if (v < min_v) min_v = v;
            if (v > max_v) max_v = v;
        }

        /*
         * 扣掉 mean，讓波形以螢幕中心為基準。
         */
        int32_t v_min = (int32_t)min_v - (int32_t)center_adc;
        int32_t v_max = (int32_t)max_v - (int32_t)center_adc;

        /*
         * ADC 值越大，電壓越高。
         * 螢幕 y 越小越上面，所以要減。
         */
        int32_t y_top = WAVE_CENTER_Y - v_max * gain;
        int32_t y_bot = WAVE_CENTER_Y - v_min * gain;

        y_top = clamp_i32(y_top, WAVE_Y, WAVE_Y + WAVE_H - 1);
        y_bot = clamp_i32(y_bot, WAVE_Y, WAVE_Y + WAVE_H - 1);

        if (y_bot < y_top) {
            int32_t tmp = y_top;
            y_top = y_bot;
            y_bot = tmp;
        }

        /*
         * 至少畫 1 pixel。
         */
        ILI9341_DrawFastVLine(
            lcd,
            WAVE_X + x,
            (uint16_t)y_top,
            (uint16_t)(y_bot - y_top + 1),
            ILI9341_GREEN
        );
    }
}

void Waveform_DrawLineCentered(
    ILI9341_HandleTypeDef *lcd,
    const uint16_t *buf,
    uint16_t len
)
{
    if (lcd == NULL || buf == NULL || len == 0) {
        return;
    }

    uint32_t sum = 0;
    for (uint16_t i = 0; i < len; i++) {
        sum += buf[i];
    }

    uint16_t center_adc = sum / len;

    const int32_t gain = 2;  // 太大會炸，先用 1 或 2

    ILI9341_FillRect(lcd, WAVE_X, WAVE_Y, WAVE_W, WAVE_H, ILI9341_BLACK);

    ILI9341_DrawFastHLine(
        lcd,
        WAVE_X,
        WAVE_CENTER_Y,
        WAVE_W,
        ILI9341_DARKGREY
    );

    int16_t prev_x = WAVE_X;
    int16_t prev_y = WAVE_CENTER_Y;

    for (uint16_t x = 0; x < WAVE_W; x++) {
        uint16_t idx = (uint32_t)x * len / WAVE_W;

        int32_t v = (int32_t)buf[idx] - (int32_t)center_adc;

        int32_t y = WAVE_CENTER_Y - v * gain;

        if (y < WAVE_Y) {
            y = WAVE_Y;
        }

        if (y > WAVE_Y + WAVE_H - 1) {
            y = WAVE_Y + WAVE_H - 1;
        }

        if (x > 0) {
            ILI9341_DrawLine(
                lcd,
                prev_x,
                prev_y,
                WAVE_X + x,
                (int16_t)y,
                ILI9341_GREEN
            );
        }

        prev_x = WAVE_X + x;
        prev_y = (int16_t)y;
    }
}