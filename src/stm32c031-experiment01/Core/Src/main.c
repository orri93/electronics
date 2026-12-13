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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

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
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  const uint32_t DEBOUNCE_MS = 20U;
  const uint32_t BLINK_MIN_MS = 100U;
  const uint32_t BLINK_MAX_MS = 1000U;
  const uint32_t POT_SAMPLE_MS = 20U;
  const uint32_t ADC_TIMEOUT_MS = 5U;
  const uint32_t ADC_MAX_VALUE = 4095U;

  uint32_t blinkIntervalMs = 500U;
  uint32_t potValue = 0U;
  bool adcPending = false;

  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
    Error_Handler();
  }

  GPIO_PinState rawButton = GPIO_PIN_SET;
  GPIO_PinState stableButton = GPIO_PIN_SET;
  uint32_t rawChangedAt = HAL_GetTick();

  bool redSelected = true;
  HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
  uint32_t lastBlinkAt = HAL_GetTick();
  uint32_t lastPotAt = lastBlinkAt;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    uint32_t now = HAL_GetTick();
    GPIO_PinState sample = HAL_GPIO_ReadPin(PUSH_GPIO_Port, PUSH_Pin);
    bool ledChanged = false;

    if (sample != rawButton) {
      rawButton = sample;
      rawChangedAt = now;
    }

    if (rawButton != stableButton && now - rawChangedAt >= DEBOUNCE_MS) {
      stableButton = rawButton;

      if (stableButton == GPIO_PIN_RESET) {
        HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
        redSelected = !redSelected;
        ledChanged = true;
      }
    }

    if (!adcPending && now - lastPotAt >= POT_SAMPLE_MS) {
      if (HAL_ADC_Start(&hadc1) != HAL_OK) {
        Error_Handler();
      }
      lastPotAt = now;
      adcPending = true;
    }

    if (adcPending) {
      HAL_StatusTypeDef adcStatus = HAL_ADC_PollForConversion(&hadc1, 0U);

      if (adcStatus == HAL_OK) {
        potValue = HAL_ADC_GetValue(&hadc1);

        if (HAL_ADC_Stop(&hadc1) != HAL_OK) {
          Error_Handler();
        }

        adcPending = false;
        blinkIntervalMs = BLINK_MIN_MS
          + potValue * (BLINK_MAX_MS - BLINK_MIN_MS) / ADC_MAX_VALUE;
      } else if (adcStatus != HAL_TIMEOUT
                 || now - lastPotAt >= ADC_TIMEOUT_MS) {
        Error_Handler();
      }
    }

    if (ledChanged || now - lastBlinkAt >= blinkIntervalMs) {
      if (redSelected) {
        HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
      } else {
        HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
      }
      lastBlinkAt = now;
    }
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

  __HAL_FLASH_SET_LATENCY(FLASH_LATENCY_1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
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
