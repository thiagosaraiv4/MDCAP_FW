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
/* Os LEDs: e por eles que FaltaFatal avisa que o firmware caiu. */
#include "stm32u5g9j_discovery.h"
#include <lvgl.h>
#if LV_USE_DRAW_DMA2D
#include "src/draw/dma2d/lv_draw_dma2d.h"
#endif

/**
 * O firmware CAIU -- e agora isso da para ver do outro lado da bancada.
 *
 * Os seis tratadores abaixo eram `while(1) { }` mudos. O problema nao era o
 * laco: era que uma falha de memoria DEPOIS do LCD produz exatamente o mesmo
 * quadro que "o LVGL ainda nao desenhou" -- tela preta, retroiluminador aceso,
 * nenhum LED, nenhuma mensagem. Foi por esse cano que o defeito do toque
 * (Ts_Drv nulo, corrigido em 28/08) ia se disfarcar de "nao arrancou".
 *
 * O padrao e ALTERNADO, vermelho e verde revezando, e isso e proposital: o
 * Error_Handler pisca SO O VERMELHO. Quem olha a placa distingue
 * "parou numa checagem de inicializacao" de "caiu por falha de memoria" sem
 * ferramenta nenhuma. E g_falta diz qual dos seis foi.
 *
 * Para o detalhe, nao precisa de firmware: os registradores de falha do
 * Cortex-M ficam em endereco FIXO de arquitetura e o ST-LINK le direto --
 * CFSR em 0xE000ED28, HFSR em 0xE000ED2C. Nao gastamos codigo com o que o
 * silicio ja guarda.
 *
 * Laco contado e nao HAL_Delay, pelo mesmo motivo do Error_Handler: as
 * interrupcoes estao desligadas e o SysTick nao vai chegar.
 */
static void FaltaFatal(uint32_t codigo)
{
    g_falta = codigo;
    __disable_irq();

    /* Contagem derivada do clock pelo mesmo motivo do Error_Handler: constante
     * fixa dava ~5 s por meia-onda se a queda acontecesse antes de o clock
     * subir, e "alternando devagar" vira "aceso fixo" para quem olha de
     * relance. */
    uint32_t voltas = SystemCoreClock / 88u;   /* ~125 ms em qualquer clock */
    if(voltas < 1000u) voltas = 1000u;

    for(;;) {
        BSP_LED_On(LED_RED);
        BSP_LED_Off(LED_GREEN);
        for(volatile uint32_t i = 0; i < voltas; i++) { __NOP(); }
        BSP_LED_Off(LED_RED);
        BSP_LED_On(LED_GREEN);
        for(volatile uint32_t i = 0; i < voltas; i++) { __NOP(); }
    }
}

void NMI_Handler(void)         { FaltaFatal(FALTA_NMI); }
void HardFault_Handler(void)   { FaltaFatal(FALTA_HARD); }
void MemManage_Handler(void)   { FaltaFatal(FALTA_MEM); }
void BusFault_Handler(void)    { FaltaFatal(FALTA_BARRAMENTO); }
void UsageFault_Handler(void)  { FaltaFatal(FALTA_USO); }
void SecureFault_Handler(void) { FaltaFatal(FALTA_SEGURA); }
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
#if LV_USE_NEMA_GFX
/**
 * NeoChrom: fim de lista de comandos, e erro.
 *
 * A HAL chama daqui a CommandListCpltCallback, e e ela que a cola do LVGL usa
 * para saber que a GPU terminou. Sem estes dois, os vetores 132 e 133 apontam
 * para o Default_Handler -- um while(1) -- e a tela congela na primeira
 * operacao acelerada, calada.
 */
void GPU2D_IRQHandler(void)
{
    HAL_GPU2D_IRQHandler(&hgpu2d);
}

void GPU2D_ER_IRQHandler(void)
{
    HAL_GPU2D_ER_IRQHandler(&hgpu2d);
}
#endif /* LV_USE_NEMA_GFX */

#if defined(MDCAP_BOARD_DK2) && !MDCAP_DIAG_LCD
/**
 * USB da CN2 -- andaime do kit.
 *
 * Sem este tratador o vetor cai no Default_Handler, que e um while(1): o
 * aparelho travaria no primeiro pacote que o computador mandasse, sem log e
 * sem LED. E o mesmo alcapao do DMA2D e do GPU2D, e ja custou explicacao duas
 * vezes neste arquivo.
 */
void OTG_HS_IRQHandler(void)
{
    extern PCD_HandleTypeDef hpcd_USB_OTG_HS;
    HAL_PCD_IRQHandler(&hpcd_USB_OTG_HS);
}
#endif

void DMA2D_IRQHandler(void)
{
    /* Limpa a bandeira de fim de transferencia antes de avisar o LVGL: deixar a
     * bandeira posta reentra na interrupcao para sempre. */
    DMA2D->IFCR = DMA2D_IFCR_CTCIF;
#if LV_USE_DRAW_DMA2D_INTERRUPT
    lv_draw_dma2d_transfer_complete_interrupt_handler();
#endif
}
