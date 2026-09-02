/**
 * @file usbd_conf.h
 * @brief Configuracao da pilha USB Device da ST.
 *
 * ⚠ ISTO E ANDAIME DO KIT, e nao do produto.
 *
 * A placa do produto nao tem a porta CN2. Nela o MAG entra por serial de
 * verdade, e nada deste diretorio existe. Todo o conjunto e guardado por
 * HM_BL_BOARD_DK2 pelo mesmo motivo que o buzzer do TIM3: guardar por
 * microcontrolador estaria errado, porque a placa definitiva tambem sera U5.
 *
 * De onde veio: a ST nao empacota a pilha classica para o U5 -- so a USBX, que
 * exige o ThreadX. Um sistema operacional inteiro debaixo de um LVGL
 * bare-metal que acabou de comecar a funcionar seria troca de arquitetura, nao
 * funcionalidade. Entao a biblioteca veio do pacote do H7 (1.11.2), que traz a
 * versao sem RTOS. Ela e independente de familia; o que muda e a cola sobre
 * HAL_PCD, e a HAL do U5 tem o driver.
 */

#ifndef USBD_CONF_H_
#define USBD_CONF_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32u5xx_hal.h"

/* Indice do dispositivo. Ha um so, entao e sempre zero -- a pilha aceita mais
 * de um controlador USB no mesmo firmware, que nao e o nosso caso. */
#define DEVICE_FS                   0U

/* Uma interface de dados e uma de controle: e o que a classe CDC pede. */
#define USBD_MAX_NUM_INTERFACES     2U
#define USBD_MAX_NUM_CONFIGURATION  1U
#define USBD_MAX_STR_DESC_SIZ       512U
#define USBD_DEBUG_LEVEL            0U
#define USBD_LPM_ENABLED            0U
#define USBD_SELF_POWERED           1U

/* ALOCACAO ESTATICA, e nao malloc.
 *
 * A pilha da ST pede um alocador. O padrao dela e malloc/free da libc, e aqui
 * isso seria a unica coisa no firmware a usar o heap da libc num caminho que
 * roda no arranque -- o _sbrk do nosso linker nao tem teto e cresce contra a
 * pilha. Um vetor estatico do tamanho da classe resolve, e o consumo passa a
 * ser conhecido em tempo de link em vez de descoberto em campo. */
void * USBD_static_malloc(uint32_t size);
void   USBD_static_free(void * p);

#define USBD_malloc                 USBD_static_malloc
#define USBD_free                   USBD_static_free
#define USBD_memset                 memset
#define USBD_memcpy                 memcpy
#define USBD_Delay                  HAL_Delay

/* Sem log: LV_USE_LOG e 0 no projeto inteiro, e a serial que imprimiria isto
 * e justamente a que estamos tentando levantar. */
#define USBD_UsrLog(...)
#define USBD_ErrLog(...)
#define USBD_DbgLog(...)

#endif /* USBD_CONF_H_ */
