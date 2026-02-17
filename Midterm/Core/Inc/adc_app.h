#ifndef ADC_APP_H
#define ADC_APP_H

#include <stdint.h>

#define ADC_DMA_SIZE 64U
#define ADC_FILTER_SIZE 8U

void adc_app_init(void);
void adc_app_update(void);

uint16_t adc_get_raw(void);
uint16_t adc_get_filtered(void);

extern uint16_t adc_dma_buffer[ADC_DMA_SIZE];

#endif
