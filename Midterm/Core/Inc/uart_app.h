#ifndef UART_APP_H
#define UART_APP_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

/* STM32 -> ESP32 */
#define STM32_HDR1    0xAA
#define STM32_HDR2    0x55
#define STM32_PKT_LEN 9

/* ESP32 -> STM32 */
#define ESP32_HDR1    0xCC
#define ESP32_HDR2    0x33
#define ESP32_PKT_LEN 6

void uart_app_init(UART_HandleTypeDef *huart);
void uart_app_send(uint8_t mode, uint16_t adc_raw, uint16_t adc_filt, int8_t temp_x10);

void uart_app_on_rx_cplt(UART_HandleTypeDef *huart);
void uart_app_on_error(UART_HandleTypeDef *huart);

bool uart_app_consume_packet(uint8_t *mode, uint16_t *adc_raw);
bool uart_app_link_ok(uint32_t timeout_ms);

extern volatile uint8_t esp32_mode;
extern volatile uint16_t esp32_adc_raw;
extern volatile uint8_t esp32_rx_ok;
extern volatile uint32_t esp32_last_rx_tick;

#endif
