#include "button_app.h"
#include "stm32f1xx_hal.h"

#define DEBOUNCE_MS 200U

static volatile uint8_t mode = 0U;
static volatile uint8_t local_press_pending = 0U;
static volatile uint32_t last_press_tick = 0U;

void button_app_init(void)
{
    mode = 0U;
    local_press_pending = 0U;
    last_press_tick = 0U;
}

void button_exti_callback(uint16_t gpio_pin)
{
    if (gpio_pin != GPIO_PIN_1)
    {
        return;
    }

    const uint32_t now = HAL_GetTick();
    if ((now - last_press_tick) < DEBOUNCE_MS)
    {
        return;
    }

    last_press_tick = now;
    mode = (uint8_t)((mode + 1U) % 3U);
    local_press_pending = 1U;
}

uint8_t button_get_mode(void)
{
    return mode;
}

void button_set_mode(uint8_t new_mode)
{
    mode = new_mode;
}

bool button_consume_local_press(void)
{
    bool pressed;

    __disable_irq();
    pressed = (local_press_pending != 0U);
    local_press_pending = 0U;
    __enable_irq();

    return pressed;
}

uint32_t button_get_last_local_press_tick(void)
{
    return last_press_tick;
}
