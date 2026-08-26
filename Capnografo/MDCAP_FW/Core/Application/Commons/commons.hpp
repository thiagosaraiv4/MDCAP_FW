/*
 * commons.hpp
 *
 *  Created on: May 19, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_COMMONS_HPP_
#define APPLICATION_COMMONS_HPP_

#include <stdalign.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <types.hpp>
#include <time.h>

/* A HAL sai da MACRO DE DISPOSITIVO (STM32H743xx, STM32U5G9xx...), e nao mais
 * de -DMCU=... .
 *
 * O mecanismo antigo montava o nome do header colando MCU + "_hal.h". Parecia
 * elegante e tinha um furo: A GRAFIA DE `MCU` NAO E UNICA. O projeto do CubeIDE
 * passa -DMCU=stm32h7 nos fontes e -DMCU=stm32h7xx no startup; o check-arm.sh
 * passava stm32h7xx. Com stm32h7, isto aqui procurava "stm32h7_hal.h" e o build
 * parava -- e a guarda nao acusava, porque rodava com a OUTRA grafia.
 *
 * A macro de dispositivo nao tem esse problema: e obrigatoria, e unica, e sem
 * ela o CMSIS nem escolhe o header do chip. Para um alvo novo, acrescente um
 * ramo -- ou defina HAL_INCLUDE por fora, que tem precedencia.
 *
 * As macros de colagem ficam: outros arquivos as usam. */
#define CONCAT(a, b) a##b
#define TARGET(_HAL) CONCAT(_HAL, _hal.h)
#define XSTR(x) #x
#define HAL_PATH(NAME) XSTR(NAME)

#ifndef QT_SIM
  #ifndef HAL_INCLUDE
    #if defined(STM32U5G9xx) || defined(STM32U5xx) || defined(STM32U5)
      #define HAL_INCLUDE "stm32u5xx_hal.h"
    #else
      #define HAL_INCLUDE "stm32h7xx_hal.h"
    #endif
  #endif
  #include HAL_INCLUDE
#endif

#endif /* APPLICATION_COMMONS_HPP_ */
