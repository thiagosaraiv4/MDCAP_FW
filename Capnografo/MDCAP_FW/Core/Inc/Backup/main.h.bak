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
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <fmc.h>
#include <gpio.h>
#include <i2c.h>
#include <ltdc.h>
#include <tim.h>
#include <usart.h>
#include <rtc.h>
#include <dma2d.h>
#include <lvgl.h>
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
#define ENABLE_LTDC
#define ENABLE_I2C4
/**
 * @brief Horizontal resolution of the display.
 */
#define MY_DISP_HOR_RES 800

/**
 * @brief Vertical resolution of the display.
 */
#define MY_DISP_VER_RES 480
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
extern lv_indev_t * indev_keypad;

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SDRAM_BANK_ADDR ((uint32_t)0xC0000000)
#define ESP_RST_Pin GPIO_PIN_2
#define ESP_RST_GPIO_Port GPIOE
#define BT_LEFT_Pin GPIO_PIN_3
#define BT_LEFT_GPIO_Port GPIOE
#define BT_LEFT_EXTI_IRQn EXTI3_IRQn
#define BT_SILENT_Pin GPIO_PIN_4
#define BT_SILENT_GPIO_Port GPIOE
#define BT_SILENT_EXTI_IRQn EXTI4_IRQn
#define LTDC_PWM_Pin GPIO_PIN_5
#define LTDC_PWM_GPIO_Port GPIOE
#define HDMI_NRST_Pin GPIO_PIN_6
#define HDMI_NRST_GPIO_Port GPIOE
#define HDMI_INT_Pin GPIO_PIN_13
#define HDMI_INT_GPIO_Port GPIOC
#define CTP_RESET_Pin GPIO_PIN_6
#define CTP_RESET_GPIO_Port GPIOF
#define CLICK_CS_Pin GPIO_PIN_1
#define CLICK_CS_GPIO_Port GPIOC
#define BT_POWER_Pin GPIO_PIN_2
#define BT_POWER_GPIO_Port GPIOA
#define BT_POWER_EXTI_IRQn EXTI2_IRQn
#define MEM_CS_Pin GPIO_PIN_4
#define MEM_CS_GPIO_Port GPIOC
#define CTP_INT_Pin GPIO_PIN_5
#define CTP_INT_GPIO_Port GPIOC
#define BOOT1_Pin GPIO_PIN_2
#define BOOT1_GPIO_Port GPIOB
#define CH_INT_Pin GPIO_PIN_11
#define CH_INT_GPIO_Port GPIOD
#define PRH_EN_Pin GPIO_PIN_2
#define PRH_EN_GPIO_Port GPIOG
#define CLICK_RST_Pin GPIO_PIN_3
#define CLICK_RST_GPIO_Port GPIOG
#define HDMI_CEC_Pin GPIO_PIN_15
#define HDMI_CEC_GPIO_Port GPIOA
#define BATT_EVENT_Pin GPIO_PIN_4
#define BATT_EVENT_GPIO_Port GPIOD
#define BT_MENU_Pin GPIO_PIN_5
#define BT_MENU_GPIO_Port GPIOD
#define BT_MENU_EXTI_IRQn EXTI9_5_IRQn
#define BT_ENTER_Pin GPIO_PIN_6
#define BT_ENTER_GPIO_Port GPIOD
#define BT_ENTER_EXTI_IRQn EXTI9_5_IRQn
#define BT_RIGHT_Pin GPIO_PIN_7
#define BT_RIGHT_GPIO_Port GPIOD
#define BT_RIGHT_EXTI_IRQn EXTI9_5_IRQn
#define SD_DET_Pin GPIO_PIN_9
#define SD_DET_GPIO_Port GPIOG
#define BT_UP_Pin GPIO_PIN_11
#define BT_UP_GPIO_Port GPIOG
#define BT_UP_EXTI_IRQn EXTI15_10_IRQn
#define LTDC_EN_Pin GPIO_PIN_13
#define LTDC_EN_GPIO_Port GPIOG
#define BT_DOWN_Pin GPIO_PIN_14
#define BT_DOWN_GPIO_Port GPIOG
#define BT_DOWN_EXTI_IRQn EXTI15_10_IRQn
#define BUZZER_Pin GPIO_PIN_5
#define BUZZER_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
