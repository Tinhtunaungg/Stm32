#ifndef PWM_APP_H
#define PWM_APP_H

#include <stdint.h>

void pwm_app_init(void);
void pwm_set_from_adc(uint16_t adc_value);

#endif
