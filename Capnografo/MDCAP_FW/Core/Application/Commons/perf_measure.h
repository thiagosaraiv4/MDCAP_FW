/**
 * @file perf_measure.h
 * @brief High-precision hardware performance instrumentation using Cortex-M7 DWT cycle counter.
 */

#ifndef PERF_MEASURE_H
#define PERF_MEASURE_H

#ifndef QT_SIM
/* A HAL vem de -DMCU=..., como em commons.hpp, e nao cravada numa familia:
 * com "stm32h7xx_hal.h" escrito aqui, este header sozinho impedia a
 * instrumentacao de compilar para qualquer outro alvo. */
#define PERF_CONCAT(a, b)   a##b
#define PERF_TARGET(_HAL)   PERF_CONCAT(_HAL, _hal.h)
#define PERF_XSTR(x)        #x
#define PERF_HAL_PATH(NAME) PERF_XSTR(NAME)
#include PERF_HAL_PATH(PERF_TARGET(MCU))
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
    uint32_t frame_count;    /**< Total rendered frames */
} perf_metrics_t;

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
