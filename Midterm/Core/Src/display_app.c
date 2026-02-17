#include "display_app.h"

#include <stdio.h>
#include <stdlib.h>

#include "ssd1306.h"
#include "ssd1306_fonts.h"

void display_app_show_starting(uint32_t elapsed_ms)
{
    char line[24];
    const uint8_t dots = (uint8_t)((elapsed_ms / 250U) % 4U);
    const char *suffix = (dots == 0U) ? "" : (dots == 1U) ? "." : (dots == 2U) ? ".." : "...";

    ssd1306_Fill(Black);

    snprintf(line, sizeof(line), "Starting%s", suffix);
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString(line, Font_16x26, White);
    ssd1306_SetCursor(0, 20);
    ssd1306_WriteString(suffix, Font_11x18, White);

    ssd1306_UpdateScreen();
}

void display_app_show_runtime(uint8_t mode,
                              uint16_t stm32_raw,
                              uint16_t stm32_filt,
                              uint16_t esp32_raw,
                              bool link_ok,
                              float temperature_c,
                              float humidity_pct,
                              float pressure_pa,
                              bool bme_ok)
{
    char line[24];
    const int32_t t10 = (int32_t)(temperature_c * 10.0f);
    const int32_t h10 = (int32_t)(humidity_pct * 10.0f);
    const uint32_t p_pa = (uint32_t)pressure_pa;

    ssd1306_Fill(Black);

    if (mode == 0U)
    {
        snprintf(line, sizeof(line), "MODE:0 NORMAL");
    }
    else if (mode == 1U)
    {
        snprintf(line, sizeof(line), "MODE:1 RAW");
    }
    else if (mode == 2U)
    {
        snprintf(line, sizeof(line), "MODE:2 FILT");
    }
    else
    {
        snprintf(line, sizeof(line), "MODE:INVALID");
    }
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString(line, Font_6x8, White);

    snprintf(line, sizeof(line), "UART:%s", link_ok ? "LINK OK" : "LINK LOST");
    ssd1306_SetCursor(0, 10);
    ssd1306_WriteString(line, Font_6x8, White);

    if (mode == 0U)
    {
        snprintf(line, sizeof(line), "ESP ADC:%4u", (unsigned int)esp32_raw);
        ssd1306_SetCursor(0, 20);
        ssd1306_WriteString(line, Font_6x8, White);

        if (bme_ok)
        {
            snprintf(line, sizeof(line), "TEMP:%ld.%01ldC", (long)(t10 / 10), (long)abs((int)(t10 % 10)));
            ssd1306_SetCursor(0, 30);
            ssd1306_WriteString(line, Font_6x8, White);

            snprintf(line, sizeof(line), "HUM:%ld.%01ld%%", (long)(h10 / 10), (long)abs((int)(h10 % 10)));
            ssd1306_SetCursor(0, 40);
            ssd1306_WriteString(line, Font_6x8, White);

            snprintf(line, sizeof(line), "PRES:%luPa", (unsigned long)p_pa);
            ssd1306_SetCursor(0, 50);
            ssd1306_WriteString(line, Font_6x8, White);
        }
        else
        {
            ssd1306_SetCursor(0, 30);
            ssd1306_WriteString("TEMP:N/A", Font_6x8, White);
            ssd1306_SetCursor(0, 40);
            ssd1306_WriteString("HUM:N/A", Font_6x8, White);
            ssd1306_SetCursor(0, 50);
            ssd1306_WriteString("PRES:N/A", Font_6x8, White);
        }

        ssd1306_SetCursor(0, 60);
        ssd1306_WriteString("INFO: FULL SENSOR", Font_6x8, White);
    }
    else if (mode == 1U)
    {
        snprintf(line, sizeof(line), "ADC RAW:%4u", (unsigned int)stm32_raw);
        ssd1306_SetCursor(0, 20);
        ssd1306_WriteString(line, Font_6x8, White);

        ssd1306_SetCursor(0, 30);
        ssd1306_WriteString("INFO: RAW ADC TO LED", Font_6x8, White);
    }
    else if (mode == 2U)
    {
        snprintf(line, sizeof(line), "ADC FIL:%4u", (unsigned int)stm32_filt);
        ssd1306_SetCursor(0, 20);
        ssd1306_WriteString(line, Font_6x8, White);

        ssd1306_SetCursor(0, 30);
        ssd1306_WriteString("INFO: FIL ADC TO LED", Font_6x8, White);
    }
    else
    {
        ssd1306_SetCursor(0, 20);
        ssd1306_WriteString("INFO: INVALID MODE", Font_6x8, White);
    }

    ssd1306_UpdateScreen();
}
