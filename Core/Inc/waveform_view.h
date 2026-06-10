#ifndef WAVEFORM_VIEW_H
#define WAVEFORM_VIEW_H

#include <stdint.h>
#include "ili9341.h"

void Waveform_Draw(
    ILI9341_HandleTypeDef *lcd,
    const uint16_t *buf,
    uint16_t len
);
void Waveform_DrawLineCentered(
    ILI9341_HandleTypeDef *lcd,
    const uint16_t *buf,
    uint16_t len
);
#endif