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
 * ferramenta nenhuma. E g_falta diz qual foi (os codigos estao em main.h).
 *
 * Para o detalhe, nao precisa de firmware: os registradores de falha do
 * Cortex-M ficam em endereco FIXO de arquitetura e o ST-LINK le direto --
 * CFSR em 0xE000ED28, HFSR em 0xE000ED2C. Nao gastamos codigo com o que o
 * silicio ja guarda.
 *
 * Laco contado e nao HAL_Delay, pelo mesmo motivo do Error_Handler: as
 * interrupcoes estao desligadas e o SysTick nao vai chegar.
 */
/**
 * Tira da tela o ultimo quadro (auditoria de 16/11/2026).
 *
 * Parado o laco, o LTDC continua varrendo o framebuffer sozinho: os numeros do
 * ultimo quadro ficam na tela com cara de medida, e nada diz que pararam. E o
 * pior modo de falha deste aparelho, e nao precisa de watchdog para sair dele:
 * desligada a camada, o LTDC mostra so a cor de fundo, e a tela inteira
 * vermelha nao se confunde com medida nem com aparelho desligado.
 *
 * Tres escritas de registrador, sem tocar em memoria: o framebuffer fica como
 * estava, e ainda pode ser baixado por SWD para ver o que havia na tela.
 *
 * O teste do clock e para as chamadas do Error_Handler de antes do painel
 * (clock, LSE): ali o LTDC ainda nao tem clock e nao ha o que escrever.
 *
 * A COR e decisao do Thiago; vermelho e a proposta.
 */
void HmblPainelDeFalta(void)
{
    if(__HAL_RCC_LTDC_IS_CLK_ENABLED()) {
        LTDC_Layer1->CR &= ~LTDC_LxCR_LEN;   /* camada fora: sobra o fundo  */
        LTDC->BCCR = 0x00FF0000u;            /* fundo vermelho (RGB888)     */
        LTDC->SRCR = LTDC_SRCR_IMR;          /* vale ja, sem esperar o VBR  */
    }
}

static void FaltaFatal(uint32_t codigo)
{
    g_falta = codigo;
    __disable_irq();
    HmblPainelDeFalta();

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

/* O NMI pode vir do vigia do cristal (CSS, ligado em SystemClock_Config desde
 * 03/12/2026). Nesse caso o hardware ja tirou o SYSCLK do PLL1 e o passou para
 * o MSIS ou o HSI16 (RM0456, CSS), mas SystemCoreClock continua em 160 MHz.
 * Sem esta releitura do RCC, a meia-onda do LED duraria segundos e pareceria
 * aceso fixo: e o unico sinal visivel, porque o PLL3 do LTDC tambem vem do HSE. */
void NMI_Handler(void)         { SystemCoreClockUpdate(); FaltaFatal(FALTA_NMI); }
void HardFault_Handler(void)   { FaltaFatal(FALTA_HARD); }
void MemManage_Handler(void)   { FaltaFatal(FALTA_MEM); }
void BusFault_Handler(void)    { FaltaFatal(FALTA_BARRAMENTO); }
void UsageFault_Handler(void)  { FaltaFatal(FALTA_USO); }
void SecureFault_Handler(void) { FaltaFatal(FALTA_SEGURA); }

/**
 * O LV_ASSERT do LVGL chega aqui (lv_conf.h, LV_ASSERT_HANDLER).
 *
 * Era `while(1);` no lugar: heap do LVGL esgotado ou ponteiro nulo paravam o
 * laco sem LED e com g_falta em zero, a linha "nada" da tabela de triagem. E a
 * parada mais provavel deste firmware (a folga do heap e curta, DOC-SW-10).
 * Agora carimba e pisca como as outras quedas.
 *
 * Sem `noreturn`, de proposito: a chamada fica um `bl`, e o depurador ainda
 * mostra na pilha o ponto do LVGL que chamou (auditoria de 16/11/2026).
 */
void HmblLvAssertFalhou(void) { FaltaFatal(FALTA_ASSERT); }

/**
 * O _sbrk de syscalls.c chega aqui (26/11/2026): alguem pediu memoria ao
 * `malloc` da newlib, que este firmware nao usa. Mesmo carimbo visivel das
 * outras quedas, com codigo proprio (8). Sem `noreturn` pelo mesmo motivo do
 * assert: o depurador mostra quem chamou.
 */
void HmblSbrkRecusado(void)  { FaltaFatal(FALTA_HEAP_LIBC); }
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

#if HM_BL_USB_ANDAIME   /* placa.h (PEN-112) */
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
#if defined(LV_USE_DRAW_DMA2D_INTERRUPT) && LV_USE_DRAW_DMA2D_INTERRUPT   /* MISRA 20.9 */
    lv_draw_dma2d_transfer_complete_interrupt_handler();
#endif
}
