#include "pwm_app.h"
#include "tim.h"

void pwm_app_init(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

void pwm_set_from_adc(uint16_t adc_value)
{
    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim3);
    uint32_t duty = (adc_value * arr) / 4095;

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
}
