#ifndef BUTTON_APP_H
#define BUTTON_APP_H

#include <stdbool.h>
#include <stdint.h>

void button_app_init(void);
void button_exti_callback(uint16_t gpio_pin);

uint8_t button_get_mode(void);
void button_set_mode(uint8_t new_mode);
bool button_consume_local_press(void);
uint32_t button_get_last_local_press_tick(void);

#endif
