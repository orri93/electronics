/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Potentiometer-controlled sine-wave PWM LED fading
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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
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
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  const uint32_t DEBOUNCE_MS = 20U;
  /* Match experiment01's full on/off cycle, not its individual toggle interval. */
  const uint32_t BLINK_MIN_MS = 200U;
  const uint32_t BLINK_MAX_MS = 2000U;
  const uint32_t POT_SAMPLE_MS = 20U;
  const uint32_t ADC_TIMEOUT_MS = 5U;
  const uint32_t ADC_MAX_VALUE = 4095U;
  const uint32_t PWM_UPDATE_MS = 1U;
  const uint32_t RED_CHANNEL = TIM_CHANNEL_3;
  const uint32_t GREEN_CHANNEL = TIM_CHANNEL_1;
  const uint32_t pwmFullScale = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1U;
  const float TWO_PI = 6.28318530718f;

  uint32_t blinkPeriodMs = 1000U;
  bool adcPending = false;
  bool redSelected = true;
  float phase = 0.0f;

  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
    Error_Handler();
  }

  __HAL_TIM_SET_COMPARE(&htim3, RED_CHANNEL, pwmFullScale);
  __HAL_TIM_SET_COMPARE(&htim3, GREEN_CHANNEL, 0U);
  if (HAL_TIM_PWM_Start(&htim3, RED_CHANNEL) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Start(&htim3, GREEN_CHANNEL) != HAL_OK) {
    Error_Handler();
  }

  GPIO_PinState rawButton = GPIO_PIN_SET;
  GPIO_PinState stableButton = GPIO_PIN_SET;
  uint32_t rawChangedAt = HAL_GetTick();
  uint32_t lastPwmAt = rawChangedAt;
  uint32_t lastPotAt = rawChangedAt;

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
        __HAL_TIM_SET_COMPARE(&htim3, RED_CHANNEL, 0U);
        __HAL_TIM_SET_COMPARE(&htim3, GREEN_CHANNEL, 0U);
        redSelected = !redSelected;
        phase = 0.0f;
        lastPwmAt = now;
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
        uint32_t potValue = HAL_ADC_GetValue(&hadc1);

        if (HAL_ADC_Stop(&hadc1) != HAL_OK) {
          Error_Handler();
        }

        adcPending = false;
        blinkPeriodMs = BLINK_MIN_MS
          + potValue * (BLINK_MAX_MS - BLINK_MIN_MS) / ADC_MAX_VALUE;
      } else if (adcStatus != HAL_TIMEOUT
                 || now - lastPotAt >= ADC_TIMEOUT_MS) {
        Error_Handler();
      }
    }

    uint32_t elapsedMs = now - lastPwmAt;
    if (ledChanged || elapsedMs >= PWM_UPDATE_MS) {
      /* Accumulate phase so turning the pot changes speed without a brightness jump. */
      phase += (float)(elapsedMs % blinkPeriodMs) / (float)blinkPeriodMs;
      if (phase >= 1.0f) {
        phase -= 1.0f;
      }
      lastPwmAt = now;

      float brightness = 0.5f * (1.0f + cosf(TWO_PI * phase));
      uint32_t pulse = (uint32_t)(brightness * (float)pwmFullScale + 0.5f);
      uint32_t channel = redSelected ? RED_CHANNEL : GREEN_CHANNEL;
      __HAL_TIM_SET_COMPARE(&htim3, channel, pulse);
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
