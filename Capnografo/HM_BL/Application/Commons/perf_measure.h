/**
 * @file perf_measure.h
 * @brief High-precision hardware performance instrumentation using the DWT cycle counter of the Cortex-M33 (STM32U5G9, 160 MHz).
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

    /* PARA A BANCADA 2 (11/11/2026).
     *
     * A bancada 1 deixou tres perguntas que os contadores de cima nao
     * respondem: (1) na monitoracao o pior quadro foi 91-93 ms e o pior
     * desenho 49-50 ms -- o que ha entre os dois? (2) quantas areas a tela
     * invalida por quadro, e alguma vez passa de LV_INV_BUF_SIZE e vira tela
     * inteira? (3) quanto do quadro a CPU passa parada esperando a GPU?
     * E, do lado do aplicativo, quanto dura cada tarefa pesada das telas.
     *
     * Tambem NO FIM, pelo mesmo motivo. Quem escreve: perfDisplayAttach()
     * (perf_measure.c, vale no firmware e no simulador), perfGpuWait() e as
     * tarefas das telas, por perf_note(). */
    uint32_t layout_us;      /**< REFR_START ao fim do leiaute da tela ativa, no ultimo quadro desenhado */
    uint32_t layout_max_us;  /**< O pior */
    uint32_t pre_us;         /**< REFR_START a RENDER_START: leiaute, juncao de areas e copia entre os buffers */
    uint32_t pre_max_us;     /**< O pior */
    uint32_t sync_px;        /**< Pixels a copiar do outro buffer no ultimo quadro desenhado */
    uint32_t sync_px_max;    /**< O maior */
    uint32_t inv_calls;      /**< Invalidacoes pedidas (soma): cada lv_obj_invalidate que chega ao display */
    uint32_t inv_areas;      /**< Areas guardadas no ultimo quadro desenhado, antes da juncao */
    uint32_t inv_areas_max;  /**< O maior numero delas */
    uint32_t inv_overflow;   /**< Vezes em que nao coube mais area e o LVGL trocou tudo pela tela inteira (soma) */
    uint32_t full_frames;    /**< Quadros com uma area do tamanho da tela (soma) */
    uint32_t draw_px_sum;    /**< Pixels das areas desenhadas (soma; da a volta, o script desconta) */
    uint32_t gpu_waits;      /**< Esperas pela GPU: chamadas de nema_wait_irq_cl (soma) */
    uint32_t gpu_wait_us_sum; /**< Tempo somado dessas esperas */
    uint32_t gpu_wait_max_us; /**< A pior */
    uint32_t charts_max_us;  /**< O pior espelho dos graficos ampliados (o ultimo fica em charts_us) */
    uint32_t cal_us;         /**< O ultimo tique da tela de monitoracao */
    uint32_t cal_max_us;     /**< O pior */
    uint32_t best_us;        /**< A ultima busca dos melhores minutos */
    uint32_t best_max_us;    /**< A pior */
} perf_metrics_t;

/** Quantos campos de 32 bits tem perf_metrics_t; o script da bancada confere. */
#define PERF_METRICS_WORDS 37u

extern perf_metrics_t g_perf;

/** Anota uma duracao e guarda a pior. */
static inline void perf_note(uint32_t * ultimo, uint32_t * pior, uint32_t us)
{
    *ultimo = us;
    if(us > *pior) *pior = us;
}

/**
 * Liga os contadores de quadro da bancada 2 a um display. Chamado depois de
 * lv_display_create(), no firmware e no simulador: e por estar nos dois que a
 * bateria consegue conferir o que a tela pede para desenhar.
 */
struct _lv_display_t;
void perfDisplayAttach(struct _lv_display_t * disp);

/** Uma espera pela GPU que durou `ciclos` do contador do nucleo (so no firmware). */
void perfGpuWait(uint32_t ciclos);

#ifndef QT_SIM

/**
 * @brief Initialize DWT hardware cycle counter (conta no clock do nucleo, 160 MHz
 *        no U5G9; as contas usam SystemCoreClock, entao nao dependem deste numero).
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
