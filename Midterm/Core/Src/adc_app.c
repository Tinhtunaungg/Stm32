#include "adc_app.h"
#include "adc.h"

uint16_t adc_dma_buffer[ADC_DMA_SIZE];

static uint16_t adc_raw = 0U;
static uint16_t adc_filtered = 0U;

static uint16_t adc_latest_index(void)
{
    uint32_t remaining = __HAL_DMA_GET_COUNTER(hadc1.DMA_Handle);
    uint32_t write_pos = ADC_DMA_SIZE - remaining;

    return (uint16_t)((write_pos == 0U) ? (ADC_DMA_SIZE - 1U) : (write_pos - 1U));
}

void adc_app_init(void)
{
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buffer, ADC_DMA_SIZE);
}

void adc_app_update(void)
{
    const uint16_t latest = adc_latest_index();
    uint32_t sum = 0U;

    adc_raw = adc_dma_buffer[latest];

    for (uint8_t i = 0U; i < ADC_FILTER_SIZE; i++)
    {
        const uint16_t idx = (uint16_t)((latest + ADC_DMA_SIZE - i) % ADC_DMA_SIZE);
        sum += adc_dma_buffer[idx];
    }

    adc_filtered = (uint16_t)(sum / ADC_FILTER_SIZE);
}

uint16_t adc_get_raw(void)
{
    return adc_raw;
}

uint16_t adc_get_filtered(void)
{
    return adc_filtered;
}
