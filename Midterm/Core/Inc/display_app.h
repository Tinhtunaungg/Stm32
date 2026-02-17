#ifndef DISPLAY_APP_H
#define DISPLAY_APP_H

#include <stdbool.h>
#include <stdint.h>

void display_app_show_starting(uint32_t elapsed_ms);

void display_app_show_runtime(uint8_t mode,
                              uint16_t stm32_raw,
                              uint16_t stm32_filt,
                              uint16_t esp32_raw,
                              bool link_ok,
                              float temperature_c,
                              float humidity_pct,
                              float pressure_pa,
                              bool bme_ok);

#endif
