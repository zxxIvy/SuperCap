/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "arm_math.h"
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
#define CCMRAM_ENABLE (1)
#if CCMRAM_ENABLE == 1
#define CCMRAM __attribute__((section("ccmram")))
#endif
#if CCMRAM_ENABLE == 0
#define CCMRAM /**/
#endif
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_B_Pin GPIO_PIN_1
#define LED_B_GPIO_Port GPIOC
#define LEB_G_Pin GPIO_PIN_2
#define LEB_G_GPIO_Port GPIOC
#define LED_R_Pin GPIO_PIN_3
#define LED_R_GPIO_Port GPIOC
#define IN_C_Pin GPIO_PIN_7
#define IN_C_GPIO_Port GPIOA
#define OUT_C_Pin GPIO_PIN_0
#define OUT_C_GPIO_Port GPIOB
#define CAP_V_Pin GPIO_PIN_11
#define CAP_V_GPIO_Port GPIOB
#define IN_V_Pin GPIO_PIN_12
#define IN_V_GPIO_Port GPIOB
#define CAP_C_Pin GPIO_PIN_14
#define CAP_C_GPIO_Port GPIOB
#define CapSwitch_Pin GPIO_PIN_12
#define CapSwitch_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */
extern int16_t b[10];
extern int16_t a;
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
