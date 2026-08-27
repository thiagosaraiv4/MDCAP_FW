/**
 * @file main.h
 * @brief A costura de plataforma do alvo, para o STM32U5G9J-DK2.
 *
 * A camada de aplicacao inclui <main.h> e espera encontrar aqui a HAL e os
 * simbolos de placa. O simulador tem o seu (QtLvgl/main.h); este e o do alvo.
 *
 * A lista abaixo NAO e arbitraria: e o que sobrou de acoplamento de plataforma
 * na aplicacao, medido em 21/08/2026 com check-arm-u5.sh. Ver PORTE_U5.md.
 */
#ifndef MAIN_H
#define MAIN_H

#include "stm32u5xx_hal.h"
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resolucao do painel do kit (RK050HR18, 5", 800x480). E a mesma para a qual a
 * interface foi desenhada -- por isso este kit serve. */
#define MY_DISP_HOR_RES 800
#define MY_DISP_VER_RES 480

void Error_Handler(void);

extern lv_indev_t * indev_keypad;

/* --- perifericos que a aplicacao referencia -------------------------------
 *
 * Definidos em board_shim.c. LEIA aquele arquivo antes de confiar neles: no
 * kit de avaliacao nem todos tem para onde ir, e alguns sao inertes de
 * proposito. */
extern TIM_HandleTypeDef  htim3;    /* PWM: buzzer no produto               */
extern TIM_HandleTypeDef  htim15;   /* PWM: brilho do painel no produto     */
extern I2C_HandleTypeDef  hi2c1;
extern I2C_HandleTypeDef  hi2c4;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart7;
extern RTC_HandleTypeDef  hrtc;

#if MDCAP_DEMO
/* Firmware de DEMONSTRACAO -- ver Core/Src/demo_backends.c. Dados sinteticos e
 * memoria volatil, para a primeira gravacao nao mostrar uma interface vazia.
 * Desliga com: make DEMO=0 */
void demoInstallBackends(void);
void demoSeedExams(void);
void demoPumpSensors(void);
#endif

#if LV_USE_NEMA_GFX
/* O NeoChrom. A cola do LVGL declara este mesmo nome por conta propria; aqui
 * ele existe para stm32u5xx_it.c poder passar o handle aos tratadores. */
extern GPU2D_HandleTypeDef hgpu2d;
void BoardShim_Gpu2dInit(void);
#endif

/* Linhas de habilitacao do produto. No kit apontam para pinos livres: ver
 * board_shim.c. */
#define PRH_EN_GPIO_Port   GPIOD
#define PRH_EN_Pin         GPIO_PIN_0
#define LTDC_EN_GPIO_Port  GPIOD
#define LTDC_EN_Pin        GPIO_PIN_1

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
