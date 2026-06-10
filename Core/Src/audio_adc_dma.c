#include "audio_adc_dma.h"

uint16_t g_audio_dma_buf[AUDIO_DMA_BUF_SIZE];

static volatile uint8_t s_half_ready = 0;
static volatile uint8_t s_full_ready = 0;

HAL_StatusTypeDef AudioADC_Start(ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim)
{
    HAL_StatusTypeDef status;

    status = HAL_ADCEx_Calibration_Start(hadc);
    if (status != HAL_OK) {
        return status;
    }

    status = HAL_ADC_Start_DMA(
        hadc,
        (uint32_t *)g_audio_dma_buf,
        AUDIO_DMA_BUF_SIZE
    );

    if (status != HAL_OK) {
        return status;
    }

    status = HAL_TIM_Base_Start(htim);
    if (status != HAL_OK) {
        return status;
    }

    return HAL_OK;
}

uint8_t AudioADC_HalfReady(void)
{
    return s_half_ready;
}

uint8_t AudioADC_FullReady(void)
{
    return s_full_ready;
}

void AudioADC_ClearHalfReady(void)
{
    s_half_ready = 0;
}

void AudioADC_ClearFullReady(void)
{
    s_full_ready = 0;
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        s_half_ready = 1;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        s_full_ready = 1;
    }
}