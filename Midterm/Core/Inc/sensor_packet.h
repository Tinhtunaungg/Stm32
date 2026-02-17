#ifndef SENSOR_PACKET_H
#define SENSOR_PACKET_H

#include <stdint.h>

typedef struct
{
    int8_t temp_x10_i8;
} SensorPacketData;

void sensor_packet_build(float temperature_c, float humidity_pct, float pressure_pa, SensorPacketData *out);

#endif
