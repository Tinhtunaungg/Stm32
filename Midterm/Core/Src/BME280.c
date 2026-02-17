#include "BME280.h"

extern I2C_HandleTypeDef hi2c1;

#define BME280_I2C (&hi2c1)
#define BME280_ADDR_PRIMARY   (0x76 << 1)
#define BME280_ADDR_SECONDARY (0x77 << 1)

#define SUPPORT_64BIT 1

extern float Temperature, Pressure, Humidity;

static uint16_t bme280_address = BME280_ADDR_PRIMARY;

static uint8_t chipID;
static int32_t tRaw, pRaw, hRaw;

static uint16_t dig_T1, dig_P1, dig_H1, dig_H3;

static int16_t dig_T2, dig_T3,
               dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9,
               dig_H2, dig_H4, dig_H5, dig_H6;

static int bme280_select_address(void)
{
    uint8_t id = 0;

    if (HAL_I2C_Mem_Read(BME280_I2C, BME280_ADDR_PRIMARY, ID_REG, 1, &id, 1, HAL_MAX_DELAY) == HAL_OK && id == 0x60)
    {
        bme280_address = BME280_ADDR_PRIMARY;
        return 0;
    }

    if (HAL_I2C_Mem_Read(BME280_I2C, BME280_ADDR_SECONDARY, ID_REG, 1, &id, 1, HAL_MAX_DELAY) == HAL_OK && id == 0x60)
    {
        bme280_address = BME280_ADDR_SECONDARY;
        return 0;
    }

    return -1;
}

void TrimRead(void)
{
    uint8_t trimdata[32] = {0};

    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, 0x88, 1, trimdata, 25, HAL_MAX_DELAY);
    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, 0xE1, 1, (uint8_t *)(trimdata + 25), 7, HAL_MAX_DELAY);

    dig_T1 = (uint16_t)((trimdata[1] << 8) | trimdata[0]);
    dig_T2 = (int16_t)((trimdata[3] << 8) | trimdata[2]);
    dig_T3 = (int16_t)((trimdata[5] << 8) | trimdata[4]);

    dig_P1 = (uint16_t)((trimdata[7] << 8) | trimdata[6]);
    dig_P2 = (int16_t)((trimdata[9] << 8) | trimdata[8]);
    dig_P3 = (int16_t)((trimdata[11] << 8) | trimdata[10]);
    dig_P4 = (int16_t)((trimdata[13] << 8) | trimdata[12]);
    dig_P5 = (int16_t)((trimdata[15] << 8) | trimdata[14]);
    dig_P6 = (int16_t)((trimdata[17] << 8) | trimdata[16]);
    dig_P7 = (int16_t)((trimdata[19] << 8) | trimdata[18]);
    dig_P8 = (int16_t)((trimdata[21] << 8) | trimdata[20]);
    dig_P9 = (int16_t)((trimdata[23] << 8) | trimdata[22]);

    dig_H1 = trimdata[24];
    dig_H2 = (int16_t)((trimdata[26] << 8) | trimdata[25]);
    dig_H3 = trimdata[27];
    dig_H4 = (int16_t)((trimdata[28] << 4) | (trimdata[29] & 0x0F));
    dig_H5 = (int16_t)((trimdata[30] << 4) | (trimdata[29] >> 4));
    dig_H6 = (int16_t)(int8_t)trimdata[31];
}

int BME280_Init(uint8_t osrs_t, uint8_t osrs_p, uint8_t osrs_h, uint8_t mode, uint8_t sb_time, uint8_t filter)
{
    uint8_t datatoWrite;
    uint8_t datatoRecheck;

    if (bme280_select_address() != 0)
    {
        return -1;
    }

    TrimRead();

    datatoWrite = 0xB6;
    if (HAL_I2C_Mem_Write(BME280_I2C, bme280_address, RESET_REG, 1, &datatoWrite, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        return -1;
    }
    HAL_Delay(20);

    datatoWrite = osrs_h;
    if (HAL_I2C_Mem_Write(BME280_I2C, bme280_address, CTRL_HUM_REG, 1, &datatoWrite, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        return -1;
    }
    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, CTRL_HUM_REG, 1, &datatoRecheck, 1, HAL_MAX_DELAY);
    if (datatoRecheck != datatoWrite)
    {
        return -1;
    }

    datatoWrite = (uint8_t)((sb_time << 5) | (filter << 2));
    if (HAL_I2C_Mem_Write(BME280_I2C, bme280_address, CONFIG_REG, 1, &datatoWrite, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        return -1;
    }
    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, CONFIG_REG, 1, &datatoRecheck, 1, HAL_MAX_DELAY);
    if (datatoRecheck != datatoWrite)
    {
        return -1;
    }

    datatoWrite = (uint8_t)((osrs_t << 5) | (osrs_p << 2) | mode);
    if (HAL_I2C_Mem_Write(BME280_I2C, bme280_address, CTRL_MEAS_REG, 1, &datatoWrite, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        return -1;
    }
    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, CTRL_MEAS_REG, 1, &datatoRecheck, 1, HAL_MAX_DELAY);
    if (datatoRecheck != datatoWrite)
    {
        return -1;
    }

    return 0;
}

static int BME280ReadRaw(void)
{
    uint8_t rawData[8] = {0};

    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, ID_REG, 1, &chipID, 1, HAL_MAX_DELAY);

    if (chipID != 0x60)
    {
        return -1;
    }

    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, PRESS_MSB_REG, 1, rawData, 8, HAL_MAX_DELAY);

    pRaw = ((int32_t)rawData[0] << 12) | ((int32_t)rawData[1] << 4) | (rawData[2] >> 4);
    tRaw = ((int32_t)rawData[3] << 12) | ((int32_t)rawData[4] << 4) | (rawData[5] >> 4);
    hRaw = ((int32_t)rawData[6] << 8) | rawData[7];

    return 0;
}

void BME280_WakeUP(void)
{
    uint8_t datatoWrite = 0;

    HAL_I2C_Mem_Read(BME280_I2C, bme280_address, CTRL_MEAS_REG, 1, &datatoWrite, 1, HAL_MAX_DELAY);
    datatoWrite |= MODE_FORCED;
    HAL_I2C_Mem_Write(BME280_I2C, bme280_address, CTRL_MEAS_REG, 1, &datatoWrite, 1, HAL_MAX_DELAY);

    HAL_Delay(20);
}

static int32_t t_fine;

static int32_t BME280_compensate_T_int32(int32_t adc_T)
{
    int32_t var1, var2, T;
    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

static uint32_t BME280_compensate_P_int64(int32_t adc_P)
{
    int64_t var1, var2, p;
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)dig_P6;
    var2 = var2 + ((var1 * (int64_t)dig_P5) << 17);
    var2 = var2 + (((int64_t)dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)dig_P3) >> 8) + ((var1 * (int64_t)dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)dig_P1) >> 33;

    if (var1 == 0)
    {
        return 0;
    }

    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)dig_P7) << 4);

    return (uint32_t)p;
}

static uint32_t BME280_compensate_H_int32(int32_t adc_H)
{
    int32_t v_x1_u32r;

    v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)dig_H4) << 20) - (((int32_t)dig_H5) * v_x1_u32r)) + ((int32_t)16384)) >> 15) *
                 (((((((v_x1_u32r * ((int32_t)dig_H6)) >> 10) * (((v_x1_u32r * ((int32_t)dig_H3)) >> 11) + ((int32_t)32768))) >> 10) +
                    ((int32_t)2097152)) *
                       ((int32_t)dig_H2) +
                   8192) >>
                  14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    return (uint32_t)(v_x1_u32r >> 12);
}

void BME280_Measure(void)
{
    if (BME280ReadRaw() != 0)
    {
        Temperature = 0.0f;
        Pressure = 0.0f;
        Humidity = 0.0f;
        return;
    }

    if (tRaw == 0x800000)
    {
        Temperature = 0.0f;
    }
    else
    {
        Temperature = BME280_compensate_T_int32(tRaw) / 100.0f;
    }

    if (pRaw == 0x800000)
    {
        Pressure = 0.0f;
    }
    else
    {
#if SUPPORT_64BIT
        Pressure = BME280_compensate_P_int64(pRaw) / 256.0f;
#else
        Pressure = 0.0f;
#endif
    }

    if (hRaw == 0x8000)
    {
        Humidity = 0.0f;
    }
    else
    {
        Humidity = BME280_compensate_H_int32(hRaw) / 1024.0f;
    }
}
