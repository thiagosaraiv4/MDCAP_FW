/**
 * @file stm32u5xx_it.c
 * @brief Tratadores de interrupcao.
 *
 * ⚠ NAO CHAME O LVGL DE DENTRO DAQUI. Foi um dos dois achados de corrupcao de
 * memoria da revisao do H743 (secao 6-bis do ESTADO_DO_PROJETO.md): o LVGL nao
 * e reentrante, e chama-lo de uma ISR corrompe o heap dele. O sintoma e
 * travamento aleatorio sem log, que se procura em qualquer lugar menos aqui.
 *
 * Estado partilhado com o laco principal: `volatile`, sempre.
 */
#include "main.h"
#include "stm32u5xx_it.h"
#include <lvgl.h>
#if LV_USE_DRAW_DMA2D
#include "src/draw/dma2d/lv_draw_dma2d.h"
#endif

void NMI_Handler(void)         { while(1) { } }
void HardFault_Handler(void)   { while(1) { } }
void MemManage_Handler(void)   { while(1) { } }
void BusFault_Handler(void)    { while(1) { } }
void UsageFault_Handler(void)  { while(1) { } }
void SecureFault_Handler(void) { while(1) { } }
void DebugMon_Handler(void)    { }
void SVC_Handler(void)         { }
void PendSV_Handler(void)      { }

void SysTick_Handler(void)
{
    HAL_IncTick();
}

/**
 * Chrom-ART (DMA2D).
 *
 * Hoje esta interrupcao NAO DISPARA: o LVGL so arma o TCIE quando
 * LV_USE_DRAW_DMA2D_INTERRUPT vale 1, e o padrao e 0. Mas ele chama
 * NVIC_EnableIRQ(DMA2D_IRQn) INCONDICIONALMENTE em lv_draw_dma2d_init().
 *
 * Ou seja: no dia em que alguem ligar aquele define, sem este tratador o vetor
 * cairia no Default_Handler do startup, que e um while(1) -- o aparelho travaria
 * na primeira operacao acelerada, sem log e sem pista. Custa tres linhas evitar.
 */
void DMA2D_IRQHandler(void)
{
    /* Limpa a bandeira de fim de transferencia antes de avisar o LVGL: deixar a
     * bandeira posta reentra na interrupcao para sempre. */
    DMA2D->IFCR = DMA2D_IFCR_CTCIF;
#if LV_USE_DRAW_DMA2D_INTERRUPT
    lv_draw_dma2d_transfer_complete_interrupt_handler();
#endif
}
