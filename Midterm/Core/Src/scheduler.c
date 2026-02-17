#include "scheduler.h"
#include "stm32f1xx_hal.h"

#define SCHED_10HZ_PERIOD_MS 100

static uint32_t last_tick = 0;

void scheduler_init(void)
{
    last_tick = HAL_GetTick();
}

bool scheduler_10hz(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - last_tick) >= SCHED_10HZ_PERIOD_MS)
    {
        last_tick = now;
        return true;
    }
    return false;
}
