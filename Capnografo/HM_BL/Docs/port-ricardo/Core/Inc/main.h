/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32u5xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <lvgl.h>   /* a costura abaixo declara lv_indev_t */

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
#define LCD_DISP_EN_Pin GPIO_PIN_4
#define LCD_DISP_EN_GPIO_Port GPIOE
#define TP_IRQ_Pin GPIO_PIN_5
#define TP_IRQ_GPIO_Port GPIOE
#define TP_IRQ_EXTI_IRQn EXTI5_IRQn
#define LCD_BL_CTRL_Pin GPIO_PIN_6
#define LCD_BL_CTRL_GPIO_Port GPIOE
#define USER_BUTTON_Pin GPIO_PIN_13
#define USER_BUTTON_GPIO_Port GPIOC
#define VSYNC_FREQ_Pin GPIO_PIN_0
#define VSYNC_FREQ_GPIO_Port GPIOC
#define RENDER_TIME_Pin GPIO_PIN_10
#define RENDER_TIME_GPIO_Port GPIOC
#define FRAME_RATE_Pin GPIO_PIN_11
#define FRAME_RATE_GPIO_Port GPIOC
#define MCU_ACTIVE_Pin GPIO_PIN_12
#define MCU_ACTIVE_GPIO_Port GPIOC
#define USER_LD2_RED_Pin GPIO_PIN_2
#define USER_LD2_RED_GPIO_Port GPIOD
#define USER_LD3_GREEN_Pin GPIO_PIN_4
#define USER_LD3_GREEN_GPIO_Port GPIOD

/* USER CODE BEGIN Private defines */

/* =====================================================================
 * COSTURA DA APLICACAO HM_BL  (07/09/2026)
 *
 * O main.h e o ponto onde a aplicacao toca a plataforma. O port original
 * declarava so os pinos gerados pelo CubeMX; o que segue e o que a camada de
 * aplicacao e o board_shim.c esperam encontrar aqui. Tudo acrescimo -- nada
 * sobrepoe o que ja existia acima.
 * ===================================================================== */

/* Resolucao do painel do kit (RK050HR18, 5", 800x480). E a mesma para a qual a
 * interface foi desenhada -- por isso este kit serve. */
#define MY_DISP_HOR_RES 800
#define MY_DISP_VER_RES 480

/* Marcador de arranque: diz ATE ONDE o boot chegou, para leitura por SWD.
 * Existe porque "a tela nao acendeu" cobre uma dezena de causas, e sem ele a
 * primeira gravacao vira adivinhacao. */
typedef enum {
    BOOT_INICIO = 0,
    BOOT_CLOCK,
    BOOT_CACHE,
    BOOT_SHIM,
    BOOT_LCD,
    BOOT_LVGL,
    BOOT_APP,
    BOOT_LOOP
} bootStep_t;
extern volatile uint32_t g_bootStep;

/* Marcador de QUEDA. Zero enquanto o firmware vive. */
typedef enum {
    FALTA_NENHUMA = 0,
    FALTA_HARD,
    FALTA_MEMMANAGE,
    FALTA_BUS,
    FALTA_USAGE,
    FALTA_SECURE,
    FALTA_NMI
} falta_t;
extern volatile uint32_t g_falta;

/* Erros da GPU2D. Ver HAL_GPU2D_ErrorCallback em board_shim.c. */
extern volatile uint32_t g_gpu2dErro;

/* Handles que o board_shim.c cria e a aplicacao usa. */
extern TIM_HandleTypeDef   htim15;   /* PWM: brilho do painel no produto */
extern RTC_HandleTypeDef   hrtc;
extern GPU2D_HandleTypeDef hgpu2d;
extern I2C_HandleTypeDef   hi2c1;
extern I2C_HandleTypeDef   hi2c4;
extern UART_HandleTypeDef  huart4;   /* MAG, quando houver */
extern UART_HandleTypeDef  huart7;
extern lv_indev_t * indev_keypad;

/* Linhas de habilitacao do PRODUTO. No kit apontam para pinos que a
 * aplicacao escreve mas o board_shim NAO configura -- e isso e deliberado.
 *
 * ⚠ PD0 e PD1 NAO sao pinos livres: o UM3223 diz que sao LCD_B4 e LCD_B5,
 * bits do canal azul do painel. Os defines ficam porque a aplicacao os usa;
 * configura-los como saida comum apagaria dois bits de azul da tela.
 *
 * Precisando de GPIO de verdade neste kit, os livres estao no CN1, rotulado
 * "Spare GPIO" na serigrafia da MB1918C: PG15, PG12, PG10, PG9, PF2, PE3,
 * PE1, PD5, PC12, PC11, PC10, PC0, PB8 e PB7. PD0 e PD1 nunca estiveram. */
#define PRH_EN_GPIO_Port   GPIOD
#define PRH_EN_Pin         GPIO_PIN_0
#define LTDC_EN_GPIO_Port  GPIOD
#define LTDC_EN_Pin        GPIO_PIN_1

/* Camada de placa -- Core/Src/board_shim.c */
void BoardShim_GpioInit(void);
void BoardShim_TimersInit(void);
void BoardShim_RtcInit(void);
void BoardShim_Gpu2dInit(void);

/* Dados de demonstracao -- Core/Src/demo_backends.c */
void demoInstallBackends(void);
void demoSeedExams(void);
void demoPumpSensors(void);


/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
