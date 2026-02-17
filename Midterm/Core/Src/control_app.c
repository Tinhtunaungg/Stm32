#include "control_app.h"

uint16_t control_app_select_pwm_source(uint8_t mode,
                                       uint16_t stm32_raw,
                                       uint16_t stm32_filt,
                                       uint16_t esp32_raw,
                                       bool esp32_valid)
{
    if (mode == 0U)
    {
        /* In mode 0, follow latest valid ESP32 ADC sample. */
        return esp32_valid ? esp32_raw : 0U;
    }

    if (mode == 1U)
    {
        return stm32_raw;
    }

    return stm32_filt;
}
