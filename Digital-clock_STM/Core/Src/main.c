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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
RTC_HandleTypeDef hrtc;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_RTC_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* A, B, C, D, E, F, G; digit 1 is assumed leftmost. */
typedef struct { GPIO_TypeDef *port; uint16_t pin; } Segment;
static const Segment segments[4][7] = {
 {{GPIOB,GPIO_PIN_7},{GPIOB,GPIO_PIN_6},{GPIOB,GPIO_PIN_5},{GPIOB,GPIO_PIN_4},{GPIOB,GPIO_PIN_3},{GPIOA,GPIO_PIN_12},{GPIOA,GPIO_PIN_11}},
 {{GPIOA,GPIO_PIN_10},{GPIOA,GPIO_PIN_9},{GPIOB,GPIO_PIN_14},{GPIOB,GPIO_PIN_15},{GPIOA,GPIO_PIN_8},{GPIOB,GPIO_PIN_13},{GPIOB,GPIO_PIN_12}},
 {{GPIOB,GPIO_PIN_11},{GPIOB,GPIO_PIN_10},{GPIOB,GPIO_PIN_1},{GPIOB,GPIO_PIN_0},{GPIOA,GPIO_PIN_7},{GPIOA,GPIO_PIN_6},{GPIOA,GPIO_PIN_5}},
 {{GPIOA,GPIO_PIN_4},{GPIOA,GPIO_PIN_3},{GPIOA,GPIO_PIN_2},{GPIOA,GPIO_PIN_1},{GPIOA,GPIO_PIN_0},{GPIOB,GPIO_PIN_8},{GPIOB,GPIO_PIN_9}}
};
static void Clock_WriteDigit(uint8_t pos, uint8_t value)
{
  static const uint8_t pattern[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
  };

  if (pos >= 4 || value >= 10)
    return;

  for (uint8_t i = 0; i < 7; i++)
  {
    HAL_GPIO_WritePin(
        segments[pos][i].port,
        segments[pos][i].pin,
        (pattern[value] & (1U << i))
            ? GPIO_PIN_SET
            : GPIO_PIN_RESET);
  }
}

/* Touch input: momentary, active LOW as in the original configuration. */
#define TOUCH_ACTIVE_STATE GPIO_PIN_RESET
#define TOUCH_DEBOUNCE_MS  80U
#define TOUCH_HOLD_MS      2000U
#define TOUCH_IDLE_MS      2000U
#define TOUCH_STARTUP_MS   2000U
#define TOUCH_SCROLL_HOLD_MS 3000U
#define TOUCH_SCROLL_STEP_MS 100U

typedef enum { CLOCK_RUN, CLOCK_SET_HOURS, CLOCK_SET_MINUTES } ClockMode;
static ClockMode clockMode = CLOCK_RUN;
static uint8_t editHours, editMinutes;
static uint32_t editActivityTick;

static void Clock_BlankDigit(uint8_t pos)
{
  for (uint8_t i = 0; i < 7; i++)
    HAL_GPIO_WritePin(segments[pos][i].port,
                      segments[pos][i].pin, GPIO_PIN_RESET);
}

static void Touch_Update(const RTC_TimeTypeDef *current, uint32_t now)
{
  static uint8_t rawPrevious, stablePressed, initialized, armed;
  static uint8_t ignoreEntryRelease, repeatStarted;
  static uint32_t rawChangedTick, pressedTick, startupTick, repeatTick;
  uint8_t raw = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == TOUCH_ACTIVE_STATE);

  if (!initialized) {
    initialized = 1;
    startupTick = now;
    rawChangedTick = now;
    rawPrevious = raw;
    return;
  }

  if (raw != rawPrevious) {
    rawPrevious = raw;
    rawChangedTick = now;
  }

  /* Allow sensor startup; require a stable release before accepting touches. */
  if (!armed) {
    if ((uint32_t)(now - startupTick) >= TOUCH_STARTUP_MS &&
        !raw && (uint32_t)(now - rawChangedTick) >= TOUCH_DEBOUNCE_MS) {
      armed = 1;
      stablePressed = 0;
    }
    return;
  }

  if (raw != stablePressed &&
      (uint32_t)(now - rawChangedTick) >= TOUCH_DEBOUNCE_MS) {
    stablePressed = raw;
    if (stablePressed) {
      pressedTick = now;
      repeatStarted = 0;
    } else if (clockMode != CLOCK_RUN) {
      /* Entry hold must not also count as an increment. */
      if (ignoreEntryRelease) {
        ignoreEntryRelease = 0;
      } else if (repeatStarted) {
        /* No extra increment after scrolling. */
        repeatStarted = 0;
      } else if (clockMode == CLOCK_SET_HOURS) {
        editHours = (uint8_t)((editHours + 1U) % 24U);
      } else {
        editMinutes = (uint8_t)((editMinutes + 1U) % 60U);
      }
      editActivityTick = now;
    }
  }

  if (clockMode == CLOCK_RUN) {
    if (stablePressed && raw &&
        (uint32_t)(now - pressedTick) >= TOUCH_HOLD_MS) {
      editHours = current->Hours;
      editMinutes = current->Minutes;
      clockMode = CLOCK_SET_HOURS;
      ignoreEntryRelease = 1;
      editActivityTick = now;
    }
    return;
  }

  /* Release the entry hold before using a fresh hold to scroll. */
  if (stablePressed && raw && !ignoreEntryRelease &&
      (uint32_t)(now - pressedTick) >= TOUCH_SCROLL_HOLD_MS) {
    if (!repeatStarted ||
        (uint32_t)(now - repeatTick) >= TOUCH_SCROLL_STEP_MS) {
      repeatStarted = 1;
      repeatTick = now;
      if (clockMode == CLOCK_SET_HOURS)
        editHours = (uint8_t)((editHours + 1U) % 24U);
      else
        editMinutes = (uint8_t)((editMinutes + 1U) % 60U);
      editActivityTick = now;
    }
  }

  /* Never advance/save while a finger is held or a transition is debouncing. */
  if (!stablePressed && !raw && !ignoreEntryRelease &&
      (uint32_t)(now - rawChangedTick) >= TOUCH_DEBOUNCE_MS &&
      (uint32_t)(now - editActivityTick) >= TOUCH_IDLE_MS) {
    if (clockMode == CLOCK_SET_HOURS) {
      clockMode = CLOCK_SET_MINUTES;
      editActivityTick = now;
    } else {
      RTC_TimeTypeDef newTime = {0};
      newTime.Hours = editHours;
      newTime.Minutes = editMinutes;
      newTime.Seconds = 0;
      if (HAL_RTC_SetTime(&hrtc, &newTime, RTC_FORMAT_BIN) != HAL_OK)
        Error_Handler();
      clockMode = CLOCK_RUN;
    }
  }
}

static void Clock_Update(void)
{
  RTC_TimeTypeDef t = {0};
  RTC_DateTypeDef d = {0};
  uint32_t now = HAL_GetTick();
  if (HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN) != HAL_OK)
    Error_Handler();
  if (HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN) != HAL_OK)
    Error_Handler();

  ClockMode oldMode = clockMode;
  Touch_Update(&t, now);
  if (oldMode != CLOCK_RUN && clockMode == CLOCK_RUN) {
    /* Show freshly saved time immediately. */
    t.Hours = editHours;
    t.Minutes = editMinutes;
  }

  uint8_t hours = (clockMode == CLOCK_RUN) ? t.Hours : editHours;
  uint8_t minutes = (clockMode == CLOCK_RUN) ? t.Minutes : editMinutes;
  uint8_t visible = (((uint32_t)(now - editActivityTick) / 500U) % 2U) == 0U;

  if (clockMode == CLOCK_SET_HOURS && !visible) {
    Clock_BlankDigit(0);
    Clock_BlankDigit(1);
  } else {
    Clock_WriteDigit(0, hours / 10U);
    Clock_WriteDigit(1, hours % 10U);
  }
  if (clockMode == CLOCK_SET_MINUTES && !visible) {
    Clock_BlankDigit(2);
    Clock_BlankDigit(3);
  } else {
    Clock_WriteDigit(2, minutes / 10U);
    Clock_WriteDigit(3, minutes % 10U);
  }
  /* Colon blinks at 1 Hz normally and remains ON while setting. */
  HAL_GPIO_WritePin(SEC_BLINK_GPIO_Port, SEC_BLINK_Pin,
      (clockMode != CLOCK_RUN || ((now / 500U) % 2U) == 0U)
      ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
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
  MX_RTC_Init();
  /* USER CODE BEGIN 2 */
  /* Example: set time to 15:45:00 (24-hour format) */
//  RTC_TimeTypeDef setTime = {0};
//
//  setTime.Hours   = 17;
//  setTime.Minutes = 23;
//  setTime.Seconds = 0;
//
//  if (HAL_RTC_SetTime(&hrtc, &setTime, RTC_FORMAT_BIN) != HAL_OK)
//  {
//    Error_Handler();
//  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    Clock_Update();


//    HAL_Delay(5);
      /* Display 11:11 continuously */
//      Clock_WriteDigit(0, 1);
//      Clock_WriteDigit(1, 1);
//      Clock_WriteDigit(2, 1);
//      Clock_WriteDigit(3, 1);
//
//      HAL_Delay(100);


      /* Show 0000, 1111, 2222 ... 9999, then repeat */
//      for (uint8_t number = 0; number < 10; number++)
//      {
//        for (uint8_t digit = 0; digit < 4; digit++)
//        {
//          Clock_WriteDigit(digit, number);
//        }
//
//        HAL_Delay(1000);
//      }
//    HAL_GPIO_TogglePin(SEC_BLINK_GPIO_Port, SEC_BLINK_Pin);
//    HAL_Delay(500);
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_RTC;
  PeriphClkInit.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef DateToUpdate = {0};

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
  hrtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN Check_RTC_BKUP */
  /* PC13 is an ordinary GPIO input, not the tamper input. */
  CLEAR_BIT(BKP->CR, BKP_CR_TPE);
  if (HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1) == 0x434C) return;

  /* USER CODE END Check_RTC_BKUP */

  /** Initialize RTC and set the Time and Date
  */
  sTime.Hours = 0x0;
  sTime.Minutes = 0x0;
  sTime.Seconds = 0x0;

  if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BCD) != HAL_OK)
  {
    Error_Handler();
  }
  DateToUpdate.WeekDay = RTC_WEEKDAY_MONDAY;
  DateToUpdate.Month = RTC_MONTH_JANUARY;
  DateToUpdate.Date = 0x1;
  DateToUpdate.Year = 0x0;

  if (HAL_RTC_SetDate(&hrtc, &DateToUpdate, RTC_FORMAT_BCD) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RTC_Init 2 */
  HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, 0x434C);

  /* USER CODE END RTC_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, SEG_4_Pin|SEG_4A1_Pin|SEG_4A2_Pin|SEG_4A3_Pin
                          |SEG_4A4_Pin|SEG_3_Pin|SEG_3A6_Pin|SEG_3A7_Pin
                          |SEG_2A8_Pin|SEG_2A9_Pin|SEG_2A10_Pin|SEG_1_Pin
                          |SEG_1A12_Pin|SEC_BLINK_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, SEG_3B0_Pin|SEG_3B1_Pin|SEG_3B10_Pin|SEG_3B11_Pin
                          |SEG_2_Pin|SEG_2B13_Pin|SEG_2B14_Pin|SEG_2B15_Pin
                          |SEG_1B3_Pin|SEG_1B4_Pin|SEG_1B5_Pin|SEG_1B6_Pin
                          |SEG_1B7_Pin|SEG_4B8_Pin|SEG_4B9_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : Time_Set_Pin */
  GPIO_InitStruct.Pin = Time_Set_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(Time_Set_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SEG_4_Pin SEG_4A1_Pin SEG_4A2_Pin SEG_4A3_Pin
                           SEG_4A4_Pin SEG_3_Pin SEG_3A6_Pin SEG_3A7_Pin
                           SEG_2A8_Pin SEG_2A9_Pin SEG_2A10_Pin SEG_1_Pin
                           SEG_1A12_Pin SEC_BLINK_Pin */
  GPIO_InitStruct.Pin = SEG_4_Pin|SEG_4A1_Pin|SEG_4A2_Pin|SEG_4A3_Pin
                          |SEG_4A4_Pin|SEG_3_Pin|SEG_3A6_Pin|SEG_3A7_Pin
                          |SEG_2A8_Pin|SEG_2A9_Pin|SEG_2A10_Pin|SEG_1_Pin
                          |SEG_1A12_Pin|SEC_BLINK_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : SEG_3B0_Pin SEG_3B1_Pin SEG_3B10_Pin SEG_3B11_Pin
                           SEG_2_Pin SEG_2B13_Pin SEG_2B14_Pin SEG_2B15_Pin
                           SEG_1B3_Pin SEG_1B4_Pin SEG_1B5_Pin SEG_1B6_Pin
                           SEG_1B7_Pin SEG_4B8_Pin SEG_4B9_Pin */
  GPIO_InitStruct.Pin = SEG_3B0_Pin|SEG_3B1_Pin|SEG_3B10_Pin|SEG_3B11_Pin
                          |SEG_2_Pin|SEG_2B13_Pin|SEG_2B14_Pin|SEG_2B15_Pin
                          |SEG_1B3_Pin|SEG_1B4_Pin|SEG_1B5_Pin|SEG_1B6_Pin
                          |SEG_1B7_Pin|SEG_4B8_Pin|SEG_4B9_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* TTP223 OUT -> PC13. RTC output must stay disabled. */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
//  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE END MX_GPIO_Init_2 */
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

