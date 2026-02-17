#include "uart_app.h"

static UART_HandleTypeDef *uart = NULL;
static uint8_t rx_buf[ESP32_PKT_LEN];
static uint8_t rx_index = 0;
static uint8_t rx_byte = 0;
static volatile uint8_t packet_pending = 0;

volatile uint8_t esp32_mode = 0;
volatile uint16_t esp32_adc_raw = 0;
volatile uint8_t esp32_rx_ok = 0;
volatile uint32_t esp32_last_rx_tick = 0;

static void uart_app_restart_rx(void)
{
    if (uart != NULL)
    {
        (void)HAL_UART_Receive_IT(uart, &rx_byte, 1);
    }
}

static void uart_app_rx_process_byte(uint8_t byte)
{
    rx_buf[rx_index++] = byte;

    if (rx_index == 1U && rx_buf[0] != ESP32_HDR1)
    {
        rx_index = 0;
        return;
    }

    if (rx_index == 2U && rx_buf[1] != ESP32_HDR2)
    {
        rx_index = 0;
        return;
    }

    if (rx_index < ESP32_PKT_LEN)
    {
        return;
    }

    const uint8_t checksum = (uint8_t)(rx_buf[2] ^ rx_buf[3] ^ rx_buf[4]);
    if (checksum == rx_buf[5])
    {
        esp32_mode = (uint8_t)(rx_buf[2] % 3U);
        esp32_adc_raw = (uint16_t)(((uint16_t)rx_buf[3] << 8) | rx_buf[4]);
        esp32_rx_ok = 1U;
        esp32_last_rx_tick = HAL_GetTick();
        packet_pending = 1U;
    }

    rx_index = 0;
}

void uart_app_init(UART_HandleTypeDef *huart)
{
    uart = huart;
    rx_index = 0;
    packet_pending = 0;
    esp32_rx_ok = 0;
    esp32_last_rx_tick = 0;
    uart_app_restart_rx();
}

void uart_app_send(uint8_t mode, uint16_t adc_raw, uint16_t adc_filt, int8_t temp_x10)
{
    if (uart == NULL)
    {
        return;
    }

    uint8_t tx_buf[STM32_PKT_LEN];
    tx_buf[0] = STM32_HDR1;
    tx_buf[1] = STM32_HDR2;
    tx_buf[2] = (uint8_t)(mode % 3U);
    tx_buf[3] = (uint8_t)(adc_raw >> 8);
    tx_buf[4] = (uint8_t)(adc_raw & 0xFFU);
    tx_buf[5] = (uint8_t)(adc_filt >> 8);
    tx_buf[6] = (uint8_t)(adc_filt & 0xFFU);
    tx_buf[7] = (uint8_t)temp_x10;
    tx_buf[8] = (uint8_t)(tx_buf[2] ^ tx_buf[3] ^ tx_buf[4] ^ tx_buf[5] ^ tx_buf[6] ^ tx_buf[7]);

    (void)HAL_UART_Transmit(uart, tx_buf, STM32_PKT_LEN, 10);
}

void uart_app_on_rx_cplt(UART_HandleTypeDef *huart)
{
    if (huart != uart)
    {
        return;
    }

    uart_app_rx_process_byte(rx_byte);
    uart_app_restart_rx();
}

void uart_app_on_error(UART_HandleTypeDef *huart)
{
    if (huart != uart)
    {
        return;
    }

    __HAL_UART_CLEAR_OREFLAG(huart);
    uart_app_restart_rx();
}

bool uart_app_consume_packet(uint8_t *mode, uint16_t *adc_raw)
{
    if (packet_pending == 0U)
    {
        return false;
    }

    __disable_irq();
    packet_pending = 0U;
    const uint8_t local_mode = esp32_mode;
    const uint16_t local_adc = esp32_adc_raw;
    __enable_irq();

    if (mode != NULL)
    {
        *mode = local_mode;
    }

    if (adc_raw != NULL)
    {
        *adc_raw = local_adc;
    }

    return true;
}

bool uart_app_link_ok(uint32_t timeout_ms)
{
    const uint32_t now_tick = HAL_GetTick();

    if (esp32_rx_ok == 0U)
    {
        return false;
    }

    if ((now_tick - esp32_last_rx_tick) <= timeout_ms)
    {
        return true;
    }

    /* Mark stale link invalid so other modules do not use latched-old data. */
    esp32_rx_ok = 0U;
    return false;
}
