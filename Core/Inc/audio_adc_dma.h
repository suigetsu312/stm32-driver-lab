#ifndef AUDIO_ADC_DMA_H
#define AUDIO_ADC_DMA_H

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include "app_config.h"

extern uint16_t g_audio_dma_buf[AUDIO_DMA_BUF_SIZE];

HAL_StatusTypeDef AudioADC_Start(ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim);

uint8_t AudioADC_HalfReady(void);
uint8_t AudioADC_FullReady(void);
void AudioADC_ClearHalfReady(void);
void AudioADC_ClearFullReady(void);

#endif