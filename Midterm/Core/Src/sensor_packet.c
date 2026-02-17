#include "sensor_packet.h"

#include <stddef.h>

#define SENSOR_PACKET_TEMP_BIAS_X10 250

static int8_t sensor_packet_temp_to_i8(float temp_c)
{
    int32_t temp_x10;

    if (temp_c >= 0.0f)
    {
        temp_x10 = (int32_t)(temp_c * 10.0f + 0.5f);
    }
    else
    {
        temp_x10 = (int32_t)(temp_c * 10.0f - 0.5f);
    }

    /* Keep 1-byte payload by shifting the temperature window for demo range. */
    temp_x10 -= SENSOR_PACKET_TEMP_BIAS_X10;

    if (temp_x10 > 127)
    {
        temp_x10 = 127;
    }
    else if (temp_x10 < -128)
    {
        temp_x10 = -128;
    }

    return (int8_t)temp_x10;
}

void sensor_packet_build(float temperature_c, float humidity_pct, float pressure_pa, SensorPacketData *out)
{
    (void)humidity_pct;
    (void)pressure_pa;

    if (out == NULL)
    {
        return;
    }

    out->temp_x10_i8 = sensor_packet_temp_to_i8(temperature_c);
}
