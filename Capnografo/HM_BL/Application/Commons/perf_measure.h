/**
 * @file perf_measure.h
 * @brief High-precision hardware performance instrumentation using Cortex-M7 DWT cycle counter.
 */

#ifndef PERF_MEASURE_H
#define PERF_MEASURE_H

#ifndef QT_SIM
/* A HAL sai da MACRO DE DISPOSITIVO (STM32H743xx, STM32U5G9xx...), e nao de
 * -DMCU=... .
 *
 * Por que nao MCU: porque a grafia dele nao e unica. O projeto do CubeIDE passa
 * -DMCU=stm32h7 nos fontes e -DMCU=stm32h7xx no startup; o check-arm.sh passava
 * stm32h7xx. Montar o nome do header a partir dai produziu "stm32h7_hal.h" no
 * CubeIDE -- e o check-arm.sh nao pegou, porque usava a OUTRA grafia. Guarda que
 * usa flag diferente da do build de verdade nao guarda nada.
 *
 * A macro de dispositivo, ao contrario, e obrigatoria e unica nos dois builds:
 * sem ela o CMSIS nem escolhe o header do chip.
 *
 * Para um alvo novo, acrescente um ramo aqui -- ou defina PERF_HAL_INCLUDE por
 * fora, que tem precedencia. */
#ifndef PERF_HAL_INCLUDE
  #if defined(STM32U5G9xx) || defined(STM32U5xx) || defined(STM32U5)
    #define PERF_HAL_INCLUDE "stm32u5xx_hal.h"
  #else
    #define PERF_HAL_INCLUDE "stm32h7xx_hal.h"
  #endif
#endif
#include PERF_HAL_INCLUDE
#else
#include <time.h>
#endif
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t render_us;      /**< Microseconds spent in lv_timer_handler() */
    uint32_t flush_us;       /**< Microseconds spent in flush_cb() */
    uint32_t charts_us;      /**< Microseconds spent updating chart data */
    uint32_t font_us;        /**< Microseconds spent in TT font rasterizer */
    uint32_t max_render_us;  /**< Worst-case render time */
    uint32_t frame_count;    /**< Voltas do laco principal, e NAO quadros: ver `frames` */

    /* PARA A BANCADA (24/10/2026, HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md).
     *
     * Os seis de cima nao respondem "quantos quadros por segundo": o
     * frame_count conta voltas do laco, e o render_us mede o lv_timer_handler()
     * inteiro, com os timers das telas dentro. Os de baixo sao lidos por SWD
     * (tools/bancada-desempenho.py), sem desenhar nada na tela: o contador
     * desenhado do pacote B de 10/09 custava quadro ele mesmo.
     *
     * Acrescentados NO FIM, para os seis antigos nao mudarem de lugar. Todos
     * uint32_t, sem buraco: o script le de 4 em 4 bytes, e o perf_measure.c
     * para o build se o tamanho mudar. */
    uint32_t tick_ms;        /**< HAL_GetTick() da ultima volta: o relogio da propria leitura */
    uint32_t frames;         /**< Quadros entregues ao LTDC (flush_cb com o ultimo pedaco) */
    uint32_t draw_us;        /**< RENDER_START a RENDER_READY do ultimo quadro desenhado */
    uint32_t draw_max_us;    /**< O pior deles; zera-se escrevendo 0 por SWD */
    uint32_t refr_us;        /**< REFR_START a REFR_READY: layout, copia entre buffers, desenho e entrega */
    uint32_t refr_max_us;    /**< O pior deles */
    uint32_t glyphs;         /**< Letras rasterizadas pela fonte TrueType */
    uint32_t font_us_sum;    /**< Tempo somado dessas letras */
    uint32_t touch_us;       /**< A ultima leitura do GT911 */
    uint32_t touch_max_us;   /**< A pior */
    volatile uint32_t stress; /**< Escrito por SWD: com 1, a tela inteira e invalidada a cada volta (so no build de demonstracao) */
} perf_metrics_t;

/** Quantos campos de 32 bits tem perf_metrics_t; o script da bancada confere. */
#define PERF_METRICS_WORDS 17u

extern perf_metrics_t g_perf;

#ifndef QT_SIM

/**
 * @brief Initialize DWT hardware cycle counter (480 MHz).
 */
static inline void perf_init(void)
{
    /* ARMv8-M (Cortex-M33) renomeou CoreDebug para DCB. Sem esta guarda o
     * header compila no M7 e nao no M33, e o erro aparece longe daqui. */
#ifdef CoreDebug
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
#else
    DCB->DEMCR |= DCB_DEMCR_TRCENA_Msk;
#endif
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
 * @brief Start measuring a section.
 * @return Start cycle count
 */
static inline uint32_t perf_start(void)
{
    return DWT->CYCCNT;
}

/**
 * @brief Stop measuring a section and return elapsed microseconds.
 * @param start_cycles Return value of perf_start()
 * @return Elapsed time in microseconds
 */
static inline uint32_t perf_stop_us(uint32_t start_cycles)
{
    uint32_t elapsed = DWT->CYCCNT - start_cycles;
    return elapsed / (SystemCoreClock / 1000000U);
}

#else /* QT_SIM */

/* No simulador nao existe DWT. Usamos clock() da libc, que da a mesma unidade
 * (microssegundos) com resolucao bem menor (~1 ms no Windows). Serve para ver
 * a instrumentacao rodando na tela, nao para comparar com o numero do MCU. */

static inline void perf_init(void)
{
}

static inline uint32_t perf_start(void)
{
    return (uint32_t)((clock() * 1000000ULL) / CLOCKS_PER_SEC);
}

static inline uint32_t perf_stop_us(uint32_t start_us)
{
    return (uint32_t)((clock() * 1000000ULL) / CLOCKS_PER_SEC) - start_us;
}

#endif /* QT_SIM */

#ifdef __cplusplus
}
#endif

#endif /* PERF_MEASURE_H */
