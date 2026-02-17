#ifndef CONTROL_APP_H
#define CONTROL_APP_H

#include <stdbool.h>
#include <stdint.h>

uint16_t control_app_select_pwm_source(uint8_t mode,
                                       uint16_t stm32_raw,
                                       uint16_t stm32_filt,
                                       uint16_t esp32_raw,
                                       bool esp32_valid);

#endif
