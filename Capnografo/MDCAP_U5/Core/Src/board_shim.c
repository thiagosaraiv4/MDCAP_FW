/**
 * @file board_shim.c
 * @brief Os simbolos de placa que a aplicacao usa, aterrados no kit.
 *
 * ------------------------------------------------------------------------
 * LEIA ISTO ANTES DE ACREDITAR NO QUE ESTA TELA FIZER.
 * ------------------------------------------------------------------------
 *
 * A aplicacao foi escrita para a placa do produto, que tem linha de
 * alimentacao dos perifericos (PRH_EN), habilitacao do painel (LTDC_EN), PWM
 * de brilho (TIM15) e buzzer (TIM3). O STM32U5G9J-DK2 nao tem nada disso
 * ligado nesses pinos.
 *
 * Este arquivo existe para o projeto LINKAR e RODAR no kit sem que a
 * aplicacao precise de #ifdef espalhado. Cada simbolo aqui e uma DIVIDA
 * anotada, nao uma implementacao:
 *
 *   PRH_EN / LTDC_EN  pinos livres do kit. Escrever neles nao faz nada e nao
 *                     faz mal. No produto, energizam o painel e os
 *                     perifericos.
 *
 *   htim15            brilho do painel. NO KIT o brilho e do BSP
 *                     (BSP_LCD_SetBrightness). O timer aqui e real e roda,
 *                     mas nao chega a lampada nenhuma.
 *
 *   htim3             buzzer. O kit nao tem. ALARME SONORO NAO SOA NO KIT --
 *                     e isto importa: o alarme visual funciona e o audivel
 *                     nao, o que num teste de alarme parece defeito e nao e.
 *
 *   hi2c1 / hi2c4     I2C dos sensores e da carga. Inicializados vazios: nao
 *                     ha BQ24295 nem BQ27441 no kit.
 *
 *   huart4 / huart7   sensores de gas. O protocolo do MAG4 ainda nao chegou;
 *                     a aplicacao gera dado simulado (App/sensors.c).
 *
 *   hrtc              ESTE E DE VERDADE e e inicializado. Sem ele todo exame
 *                     gravado nasce datado de 2106 -- ver 6-quater no
 *                     ESTADO_DO_PROJETO.md.
 */
#include "main.h"

TIM_HandleTypeDef  htim3;
TIM_HandleTypeDef  htim15;
I2C_HandleTypeDef  hi2c1;
I2C_HandleTypeDef  hi2c4;
UART_HandleTypeDef huart4;
UART_HandleTypeDef huart7;
RTC_HandleTypeDef  hrtc;

lv_indev_t * indev_keypad;

#if LV_USE_NEMA_GFX
/**
 * O handle do NeoChrom.
 *
 * A cola do LVGL (lv_draw_nema_gfx_stm32_hal.c) declara `extern
 * GPU2D_HandleTypeDef hgpu2d;` e usa ESSE NOME. Quem define e inicializa somos
 * nos -- a cola nao faz isso, e sem o handle inicializado a primeira operacao
 * acelerada escreve em periferico sem clock.
 */
GPU2D_HandleTypeDef hgpu2d;

void BoardShim_Gpu2dInit(void)
{
    __HAL_RCC_GPU2D_CLK_ENABLE();
    hgpu2d.Instance = GPU2D;
    if(HAL_GPU2D_Init(&hgpu2d) != HAL_OK) Error_Handler();

    /* A INTERRUPCAO, que ninguem liga por nos.
     *
     * A cola do LVGL espera a lista de comandos terminar por
     * HAL_GPU2D_CommandListCpltCallback, que so e chamada de dentro de
     * HAL_GPU2D_IRQHandler. Sem o NVIC armado, a callback nunca vem e o
     * lv_thread_sync_wait do dispatch espera para sempre: a tela congela na
     * PRIMEIRA operacao acelerada, sem erro e sem mensagem.
     *
     * Nao da erro de compilacao nem de link. E o mesmo alcapao do DMA2D, que
     * ja custou um comentario em stm32u5xx_it.c. */
    HAL_NVIC_SetPriority(GPU2D_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPU2D_IRQn);
    HAL_NVIC_SetPriority(GPU2D_ER_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPU2D_ER_IRQn);
}
#endif /* LV_USE_NEMA_GFX */

/**
 * Pinos livres para PRH_EN e LTDC_EN, so para as escritas da aplicacao terem
 * destino valido. Sem isto, HAL_GPIO_WritePin escreveria num periferico com o
 * clock desligado.
 */
void BoardShim_GpioInit(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();

    g.Pin   = PRH_EN_Pin | LTDC_EN_Pin;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOD, &g);
}

/**
 * TIM15 e TIM3 em PWM, sem saida fisica.
 *
 * Rodam de verdade porque a aplicacao chama HAL_TIM_PWM_Start e le/escreve
 * CCR; se os handles estivessem zerados, a HAL devolveria erro a cada quadro e
 * o log encheria de falha que nao e falha.
 */
void BoardShim_TimersInit(void)
{
    TIM_OC_InitTypeDef oc = {0};

    __HAL_RCC_TIM15_CLK_ENABLE();
    htim15.Instance           = TIM15;
    htim15.Init.Prescaler     = 0;
    htim15.Init.CounterMode   = TIM_COUNTERMODE_UP;
    htim15.Init.Period        = 1000 - 1;
    htim15.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim15.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if(HAL_TIM_PWM_Init(&htim15) != HAL_OK) Error_Handler();

    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    if(HAL_TIM_PWM_ConfigChannel(&htim15, &oc, TIM_CHANNEL_1) != HAL_OK) Error_Handler();

    __HAL_RCC_TIM3_CLK_ENABLE();
    htim3.Instance           = TIM3;
    htim3.Init.Prescaler     = 0;
    htim3.Init.CounterMode   = TIM_COUNTERMODE_UP;
    htim3.Init.Period        = 1000 - 1;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if(HAL_TIM_PWM_Init(&htim3) != HAL_OK) Error_Handler();
    if(HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_2) != HAL_OK) Error_Handler();
}

/**
 * RTC. Este nao e faz-de-conta.
 *
 * A aplicacao data os exames por appNowEpoch(), que le o RTC. Sem RTC valido o
 * arquivo nasce com data errada e o CSV sai mentindo -- e o simulador nao ve
 * isso, porque la a data vem do PC.
 */
void BoardShim_RtcInit(void)
{
    RCC_PeriphCLKInitTypeDef pclk = {0};

    /* LSE do kit como fonte do RTC.
     *
     * ⚠ NAO MEXA NO PC13 ENQUANTO O LSE ESTIVER EM USO.
     *
     * Errata ES0595 rev 4, 2.2.3: em encapsulamento LQFP -- e este kit e
     * LQFP144 --, "the LSE crystal oscillator clock frequency can be incorrect
     * when PC13 is toggling in input or output". CONTORNO: NENHUM. A errata so
     * diz para evitar.
     *
     * E o PC13 e justamente o BOTAO DE USUARIO do kit
     * (BUTTON_USER_PIN = GPIO_PIN_13, BUTTON_USER_GPIO_PORT = GPIOC, no BSP).
     * Por isso NAO chamamos BSP_PB_Init em lugar nenhum, e por isso o RTC_OUT
     * fica desabilitado (RTC_OUTPUT_DISABLE, logo abaixo): RTC_OUT1 sai no
     * PC13.
     *
     * Quem for usar o botao para navegar -- que e a primeira ideia de qualquer
     * um num kit de desenvolvimento -- vai fazer o relogio do RTC derivar, e o
     * sintoma sera a HORA DOS EXAMES errada. Ninguem liga uma coisa na outra. */
    HAL_PWR_EnableBkUpAccess();
    __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_LSE;
    osc.LSEState       = RCC_LSE_ON;
    osc.PLL.PLLState   = RCC_PLL_NONE;
    if(HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    pclk.PeriphClockSelection = RCC_PERIPHCLK_RTC;
    pclk.RTCClockSelection    = RCC_RTCCLKSOURCE_LSE;
    if(HAL_RCCEx_PeriphCLKConfig(&pclk) != HAL_OK) Error_Handler();

    __HAL_RCC_RTC_ENABLE();
    __HAL_RCC_RTCAPB_CLK_ENABLE();

    hrtc.Instance            = RTC;
    hrtc.Init.HourFormat     = RTC_HOURFORMAT_24;
    hrtc.Init.AsynchPrediv   = 127;
    hrtc.Init.SynchPrediv    = 255;
    hrtc.Init.OutPut         = RTC_OUTPUT_DISABLE;
    hrtc.Init.OutPutRemap    = RTC_OUTPUT_REMAP_NONE;
    hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
    hrtc.Init.OutPutType     = RTC_OUTPUT_TYPE_OPENDRAIN;
    hrtc.Init.OutPutPullUp   = RTC_OUTPUT_PULLUP_NONE;
    /* BYPSHAD: le o calendario direto, sem passar pelos registradores sombra.
     *
     * E metade do contorno que a errata ES0595 rev 4 manda aplicar -- "RTC
     * calendar read may return transient incorrect value when BYPSHAD = 0". Os
     * registradores de calendario podem ser copiados para o sombra bem no meio
     * de uma transicao, e a leitura sai errada por um ciclo do relogio do RTC.
     *
     * A outra metade e a DUPLA LEITURA com comparacao, que esta no
     * Application/Drivers/Rtc/Rtc.hpp. A errata pede as duas: o bit sozinho nao
     * resolve, e a dupla leitura sem o bit tambem nao.
     *
     * Aqui isso carimba a data do EXAME. Uma hora errada num exame nao tem como
     * ser detectada depois -- o numero e plausivel. */
    hrtc.Init.BinMode        = RTC_BINARY_NONE;
    if(HAL_RTC_Init(&hrtc) != HAL_OK) Error_Handler();

    /* Depois do Init: a HAL destrava a escrita do RTC_CR la dentro. */
    if(HAL_RTCEx_EnableBypassShadow(&hrtc) != HAL_OK) Error_Handler();
}
