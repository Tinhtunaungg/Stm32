/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>

#include "BME280.h"
#include "adc_app.h"
#include "button_app.h"
#include "control_app.h"
#include "display_app.h"
#include "pwm_app.h"
#include "scheduler.h"
#include "sensor_packet.h"
#include "ssd1306.h"
#include "uart_app.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define UART_LINK_TIMEOUT_MS 500U
#define MODE_SYNC_GUARD_MS   700U
#define STARTUP_SCREEN_MS    10000U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
float Temperature = 0.0f;
float Pressure = 0.0f;
float Humidity = 0.0f;

static uint8_t bme_init_ok = 0U;
static uint32_t startup_begin_tick = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  button_app_init();
  adc_app_init();
  pwm_app_init();
  uart_app_init(&huart1);
  scheduler_init();

  ssd1306_Init();
  startup_begin_tick = HAL_GetTick();
  display_app_show_starting(0U);

  bme_init_ok = (uint8_t)(BME280_Init(OSRS_2, OSRS_2, OSRS_2, MODE_NORMAL, T_SB_125, IIR_4) == 0);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
      if (scheduler_10hz())
      {
          const uint32_t now_tick = HAL_GetTick();
          uint8_t rx_mode = 0;
          const bool local_mode_changed = button_consume_local_press();

          adc_app_update();

          if (uart_app_consume_packet(&rx_mode, NULL))
          {
              const uint32_t last_local_press = button_get_last_local_press_tick();
              const bool mode_guard_active = ((now_tick - last_local_press) < MODE_SYNC_GUARD_MS);

              if (!local_mode_changed && !mode_guard_active)
              {
                  button_set_mode(rx_mode);
              }
          }

          const uint8_t mode = button_get_mode();

          if (bme_init_ok)
          {
              BME280_Measure();
          }

          const uint16_t stm32_raw = adc_get_raw();
          const uint16_t stm32_filt = adc_get_filtered();
          const bool link_ok = uart_app_link_ok(UART_LINK_TIMEOUT_MS);

          const uint16_t pwm_source_adc = control_app_select_pwm_source(mode,
                                                                        stm32_raw,
                                                                        stm32_filt,
                                                                        esp32_adc_raw,
                                                                        link_ok);

          pwm_set_from_adc(pwm_source_adc);
          SensorPacketData sensor_packet = {0};
          sensor_packet_build(Temperature, Humidity, Pressure, &sensor_packet);

          uart_app_send(mode, stm32_raw, stm32_filt, sensor_packet.temp_x10_i8);

          if ((now_tick - startup_begin_tick) < STARTUP_SCREEN_MS)
          {
              display_app_show_starting(now_tick - startup_begin_tick);
          }
          else
          {
              display_app_show_runtime(mode,
                                       stm32_raw,
                                       stm32_filt,
                                       esp32_adc_raw,
                                       link_ok,
                                       Temperature,
                                       Humidity,
                                       Pressure,
                                       (bme_init_ok != 0U));
          }
      }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
