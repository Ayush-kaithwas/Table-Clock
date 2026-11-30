/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Time_Set_Pin GPIO_PIN_13
#define Time_Set_GPIO_Port GPIOC
#define SEG_4_Pin GPIO_PIN_0
#define SEG_4_GPIO_Port GPIOA
#define SEG_4A1_Pin GPIO_PIN_1
#define SEG_4A1_GPIO_Port GPIOA
#define SEG_4A2_Pin GPIO_PIN_2
#define SEG_4A2_GPIO_Port GPIOA
#define SEG_4A3_Pin GPIO_PIN_3
#define SEG_4A3_GPIO_Port GPIOA
#define SEG_4A4_Pin GPIO_PIN_4
#define SEG_4A4_GPIO_Port GPIOA
#define SEG_3_Pin GPIO_PIN_5
#define SEG_3_GPIO_Port GPIOA
#define SEG_3A6_Pin GPIO_PIN_6
#define SEG_3A6_GPIO_Port GPIOA
#define SEG_3A7_Pin GPIO_PIN_7
#define SEG_3A7_GPIO_Port GPIOA
#define SEG_3B0_Pin GPIO_PIN_0
#define SEG_3B0_GPIO_Port GPIOB
#define SEG_3B1_Pin GPIO_PIN_1
#define SEG_3B1_GPIO_Port GPIOB
#define SEG_3B10_Pin GPIO_PIN_10
#define SEG_3B10_GPIO_Port GPIOB
#define SEG_3B11_Pin GPIO_PIN_11
#define SEG_3B11_GPIO_Port GPIOB
#define SEG_2_Pin GPIO_PIN_12
#define SEG_2_GPIO_Port GPIOB
#define SEG_2B13_Pin GPIO_PIN_13
#define SEG_2B13_GPIO_Port GPIOB
#define SEG_2B14_Pin GPIO_PIN_14
#define SEG_2B14_GPIO_Port GPIOB
#define SEG_2B15_Pin GPIO_PIN_15
#define SEG_2B15_GPIO_Port GPIOB
#define SEG_2A8_Pin GPIO_PIN_8
#define SEG_2A8_GPIO_Port GPIOA
#define SEG_2A9_Pin GPIO_PIN_9
#define SEG_2A9_GPIO_Port GPIOA
#define SEG_2A10_Pin GPIO_PIN_10
#define SEG_2A10_GPIO_Port GPIOA
#define SEG_1_Pin GPIO_PIN_11
#define SEG_1_GPIO_Port GPIOA
#define SEG_1A12_Pin GPIO_PIN_12
#define SEG_1A12_GPIO_Port GPIOA
#define SEC_BLINK_Pin GPIO_PIN_15
#define SEC_BLINK_GPIO_Port GPIOA
#define SEG_1B3_Pin GPIO_PIN_3
#define SEG_1B3_GPIO_Port GPIOB
#define SEG_1B4_Pin GPIO_PIN_4
#define SEG_1B4_GPIO_Port GPIOB
#define SEG_1B5_Pin GPIO_PIN_5
#define SEG_1B5_GPIO_Port GPIOB
#define SEG_1B6_Pin GPIO_PIN_6
#define SEG_1B6_GPIO_Port GPIOB
#define SEG_1B7_Pin GPIO_PIN_7
#define SEG_1B7_GPIO_Port GPIOB
#define SEG_4B8_Pin GPIO_PIN_8
#define SEG_4B8_GPIO_Port GPIOB
#define SEG_4B9_Pin GPIO_PIN_9
#define SEG_4B9_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
