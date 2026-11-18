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
 *   PRH_EN / LTDC_EN  no kit caem em PD0 e PD1, que sao LCD_B4 e LCD_B5, e nao
 *                     pinos livres: ver BoardShim_GpioInit. No produto,
 *                     energizam o painel e os perifericos.
 *
 *   htim15            brilho do painel. NO KIT o brilho e do BSP
 *                     (BSP_LCD_SetBrightness). O timer aqui e real e roda,
 *                     mas nao chega a lampada nenhuma.
 *
 *   htim3             buzzer. O kit nao tem. ALARME SONORO NAO SOA NO KIT --
 *                     e isto importa: o alarme visual funciona e o audivel
 *                     nao, o que num teste de alarme parece defeito e nao e.
 *
 *   hi2c1 / hi2c4     I2C dos sensores e da carga. Ninguem os inicializa, e o
 *                     hi2c1 nem chega ao ELF: nao ha BQ24295 nem BQ27441 no
 *                     kit.
 *
 *   huart4 / huart7   sobra do H7: o linker descarta os dois. O MAG usa o
 *                     handle proprio de mag_uart.c, e o dado simulado da
 *                     demonstracao vem de demo_backends.c.
 *
 *   hrtc              ESTE E DE VERDADE e e inicializado. Sem ele todo exame
 *                     gravado nasce datado de 2106 -- ver 6-quater no
 *                     ESTADO_DO_PROJETO.md.
 */
#include "main.h"

/* ⚠ TIM3 NAO E LIVRE NESTE KIT: e o PWM do RETROILUMINADOR do LCD (canal 4,
 * pino PE6 -- ver LCD_TIMx no BSP). O produto usa o mesmo TIM3 no canal 2 para
 * o buzzer.
 *
 * CORRECAO DE 27/08/2026: eu tinha escrito aqui que essa colisao "JA APAGOU A
 * TELA", porque o HAL_TIM_PWM_Stop desligaria o contador inteiro. E FALSO -- a
 * macro __HAL_TIM_DISABLE testa o CCER e so limpa o CEN se TODOS os canais
 * estiverem parados, e o canal 4 do BSP fica ligado. A tela apagada tinha outra
 * causa, no main.c: a semeadura dos exames rodava antes de as telas existirem.
 *
 * Mesmo assim o beep() nao toca no TIM3 quando HM_BL_BOARD_DK2 esta definido, e
 * isso E PRECAUCAO CONSCIENTE: mudar periodo ou prescaler para gerar um tom
 * mexeria no PWM do retroiluminador, e o kit nao tem buzzer -- nao ha nada a
 * perder. Quem for usar este handle: no kit ele esta segurando a luz do
 * painel. */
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

    /* O par que a ST declara e que so estava ligado pela metade.
     *
     * Do proprio stm32u5xx_hal_rcc.h, no comentario do
     * __HAL_RCC_DCACHE2_CLK_ENABLE: "This clock should be enabled only when
     * GPU2D is in use, because DCACHE2 operates in conjunction with GPU2D."
     * Ligavamos o GPU2D e deixavamos a outra metade desligada.
     *
     * Nao muda a decisao de coerencia: a SRAM continua FORA do cache
     * (SRAMCACHED=0, ver main.c) e a DCACHE2 em si continua desabilitada. Isto
     * liga o CLOCK do bloco, nao o cache. Custo: um bit. Beneficio: sai da
     * lista de acoplamentos nao testados -- e o Cube 1.9.0 nao traz UM exemplo
     * de GPU2D para comparar, entao aqui a documentacao da ST e tudo que ha.
     *
     * Apontado por revisao independente em 28/08/2026. */
    __HAL_RCC_DCACHE2_CLK_ENABLE();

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

/**
 * ERRO DA GPU -- e a versao da HAL era um `for(;;)` DENTRO DA INTERRUPCAO.
 *
 * `HAL_GPU2D_ErrorCallback` e declarada __weak no stm32u5xx_hal_gpu2d.c com o
 * corpo `{ for (;;) { } }`. Ninguem a sobrepunha, e nos habilitamos a
 * GPU2D_ER_IRQn logo acima com prioridade 5 -- melhor que o SysTick, que roda
 * em 15.
 *
 * Preso la dentro, tres coisas aconteciam ao mesmo tempo:
 *   1. HAL_IncTick nunca mais roda -> uwTick congela -> TODO HAL_Delay e todo
 *      timeout da HAL viram espera eterna;
 *   2. o HAL_GPU2D_ER_IRQHandler nao limpa bandeira nenhuma, entao a fonte
 *      nunca e desasserida e a interrupcao reentra para sempre;
 *   3. o laco principal nunca mais chama lv_timer_handler.
 *
 * Resultado na bancada: tela preta com a luz acesa, NENHUM LED -- nao passa
 * pelo Error_Handler (so vermelho) nem pelo FaltaFatal (alternando) --, e
 * g_falta continua ZERO. Ou seja, cai na linha "nada" da tabela de triagem e
 * manda procurar no lugar errado.
 *
 * O que fazemos agora: carimba, DESARMA a interrupcao para nao reentrar, e
 * VOLTA. O SysTick sobrevive, os LEDs continuam obedecendo e o estado fica
 * legivel por SWD.
 *
 * ⚠ ISTO NAO CONSERTA A GPU. Se a lista de comandos nao terminar, o
 * nema_wait_irq_cl girava sem teto (ate 17/11/2026) -- mas em modo thread, com
 * g_gpu2dErro != 0 dizendo por que. Desde 17/11 a espera tem teto de 2 s:
 * estourando, liga o bit 31 de g_gpu2dErro e chama o Error_Handler (tela
 * vermelha). A espera por breakpoint (nema_wait_irq_brk) segue sem teto.
 *
 * Achado por revisao independente em 28/08/2026, conferido no opcode:
 * HAL_GPU2D_ErrorCallback compilava para `e7fe` -- desvio para si mesmo.
 */
void HAL_GPU2D_ErrorCallback(GPU2D_HandleTypeDef * hgpu2d_)
{
    (void)hgpu2d_;
    g_gpu2dErro++;
    HAL_NVIC_DisableIRQ(GPU2D_ER_IRQn);
}

/**
 * A GPU nao terminou a lista dentro do teto (nema_wait_irq_cl, na cola do LVGL).
 *
 * Ate 16/11/2026 a espera nao tinha teto: GPU presa era laco eterno em modo
 * thread, com a tela congelada no ultimo quadro e nenhum sinal. Agora para de
 * proposito, e da para ver: o bit 31 de g_gpu2dErro diz que foi a espera (os
 * bits de baixo seguem contando as interrupcoes de erro), e o Error_Handler
 * pisca o vermelho.
 *
 * Parar, e nao seguir: com a lista pela metade o quadro seguinte sairia
 * incompleto, e numero incompleto na tela e pior que tela parada. Recuperar a
 * GPU (reiniciar o bloco e a NemaGFX) so com a bancada.
 */
void HmblGpuNaoRespondeu(void)
{
    g_gpu2dErro |= 0x80000000u;
    Error_Handler();
}
#endif /* LV_USE_NEMA_GFX */

/**
 * Pinos livres para PRH_EN e LTDC_EN, so para as escritas da aplicacao terem
 * destino valido. Sem isto, HAL_GPIO_WritePin escreveria num periferico com o
 * clock desligado.
 */
void BoardShim_GpioInit(void)
{
    /* NAO configuramos mais PD0 e PD1 como saida. Eles NAO SAO PINOS LIVRES.
     *
     * O UM3223 (tabela de pinagem do conector do painel) diz o que eles sao de
     * verdade neste kit:
     *
     *     PD0 = LCD_B4      PD1 = LCD_B5
     *
     * Ou seja, bits 4 e 5 do canal AZUL do barramento de dados do LCD. O
     * comentario que estava aqui os chamava de "pinos livres do kit", o que era
     * simplesmente falso -- escrito antes de alguem ler o manual da placa.
     *
     * Ate agora nao deu problema por ACIDENTE DE ORDEM: este init roda antes do
     * BSP_LCD_InitEx, que reconfigura os dois como funcao alternativa do LTDC e
     * apaga o que fizemos. Quem invertesse a ordem -- coisa que ninguem
     * suspeitaria ser perigosa -- roubaria dois bits de azul do painel, e o
     * sintoma seria cor errada na tela inteira, sem nenhuma pista apontando
     * para "habilitar a bomba de perfusao".
     *
     * As escritas da aplicacao em PRH_EN e LTDC_EN continuam existindo e
     * continuam inofensivas: com o pino em modo de funcao alternativa, o
     * registrador de saida e ignorado pelo hardware. Elas caem no vazio, que e
     * exatamente o que se quer de um sinal que ESTA PLACA NAO TEM.
     *
     * O clock do GPIOD continua ligado aqui porque os LEDs de usuario tambem
     * vivem nele (LD2 = PD2, LD3 = PD4, pelo UM3223). */
    __HAL_RCC_GPIOD_CLK_ENABLE();
}

/**
 * TIM15 em PWM, sem saida fisica; o TIM3 so fora do kit (ver abaixo).
 *
 * Roda de verdade porque a aplicacao chama HAL_TIM_PWM_Start e le/escreve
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

#if defined(HM_BL_BOARD_DK2)
    /* NO KIT, O TIM3 E DO BSP -- e nao nosso.
     *
     * Aqui o TIM3 canal 4 (PE6) e o PWM do RETROILUMINADOR do painel, e quem o
     * configura e o TIMx_PWM_Init de dentro do BSP_LCD_InitEx, com PSC=27 e
     * ARR=199. Este bloco configurava o mesmo periferico com PSC=0 e ARR=999,
     * poucos microssegundos antes -- para o BSP sobrescrever tudo em seguida.
     *
     * Nao era defeito: o BSP chama HAL_TIM_PWM_DeInit antes de reconfigurar, e
     * a ordem (TimersInit -> BSP_LCD_InitEx) garantia que o BSP vencesse. Mas
     * era uma inicializacao duplicada do periferico que controla a LUZ DA
     * TELA, sustentada apenas pela ordem das chamadas -- exatamente o tipo de
     * dependencia invisivel que quebra quando alguem reordena o arranque.
     *
     * ⚠ E NAO DA PARA APAGAR OS DOIS. O htim15 e usado de verdade: o
     * main_app() chama HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1) fora do
     * simulador, e com o handle sem Instance isso e desreferencia de ponteiro
     * nulo -- HardFault. Ja o htim3, no kit, nao e usado: o beep() e no-op
     * sob HM_BL_BOARD_DK2, porque a placa nao tem buzzer, e o TIM3->CCR2 do
     * main_app() escreve num canal que ninguem habilitou.
     *
     * ⚠ GUARDA POR PLACA, NAO POR MICROCONTROLADOR. A placa do produto tambem
     * sera U5, e la o TIM3 E o buzzer e PRECISA desta configuracao.
     *
     * Apontado por revisao externa em 28/08/2026. */
#else
    __HAL_RCC_TIM3_CLK_ENABLE();
    htim3.Instance           = TIM3;
    htim3.Init.Prescaler     = 0;
    htim3.Init.CounterMode   = TIM_COUNTERMODE_UP;
    htim3.Init.Period        = 1000 - 1;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if(HAL_TIM_PWM_Init(&htim3) != HAL_OK) Error_Handler();
    if(HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_2) != HAL_OK) Error_Handler();
#endif /* HM_BL_BOARD_DK2 */
}

/**
 * RTC. Este nao e faz-de-conta -- mas TAMBEM NAO TEM PODER DE VETO SOBRE A TELA.
 *
 * A aplicacao data os exames por appNowEpoch(), que le o RTC. Sem RTC valido o
 * arquivo nasce com data errada e o CSV sai mentindo -- e o simulador nao ve
 * isso, porque la a data vem do PC.
 *
 * ⚠ ATE 28/08/2026 AS CINCO CHECAGENS ABAIXO CHAMAVAM Error_Handler().
 *
 * Isso era um defeito de ARQUITETURA, nao de codigo: esta funcao roda ANTES do
 * BSP_LCD_InitEx. Um relogio que nao parte -- e o timeout do LSE e de 5000 ms,
 * LSE_STARTUP_TIMEOUT no stm32u5xx_hal_conf.h -- desligava as interrupcoes e o
 * painel NUNCA era inicializado. Custo do relogio errado: datas erradas.
 * Custo do veto: aparelho inteiro escuro. Trocavamos o barato pelo caro.
 *
 * E o risco nao e teorico. O cristal existe (X1, 32,768 kHz, UM3223 secao
 * 7.6.1), mas NENHUM projeto da ST para o STM32U5G9J-DK2 no Cube 1.9.0 usa o
 * LSE: no exemplo PWR_LPMODE_RTC a ST trocou o LSE por LSI justamente nesta
 * placa, e o README diz "LSE (when available on board)". E o unico oscilador
 * da cadeia que nem o fabricante exercita aqui.
 *
 * Agora: falhou, o RTC fica AUSENTE e o arranque continua. hrtc.Instance volta
 * a NULL, e e ESSE ponteiro que o Rtc.hpp testa para nao tocar em registrador
 * de periferico com o clock RTCAPB desligado. As duas metades andam juntas --
 * mexer numa sem a outra troca uma tela apagada por uma queda de barramento.
 *
 * A degradacao ja e exercitada: o stub do simulador tem Rtc::failing(), que
 * reproduz o RTC sem hora e faz appNowEpoch() devolver 0.
 *
 * Achado por revisao independente em 28/08/2026. */
void BoardShim_RtcInit(void)
{
    RCC_PeriphCLKInitTypeDef pclk = {0};

    /* LSE do kit como fonte do RTC.
     *
     * ⚠ NAO MEXA NO PC13 ENQUANTO O LSE ESTIVER EM USO.
     *
     * Errata ES0595 rev 4, 2.2.1: em encapsulamento LQFP -- e este kit e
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
    /* O CLOCK DO PWR PRIMEIRO -- sem ele as duas linhas seguintes NAO FAZEM
     * NADA, e nao dao erro nenhum.
     *
     * HAL_PWR_EnableBkUpAccess() e um SET_BIT(PWR->DBPR, ...) sem guarda de
     * clock, e o SystemClock_Config termina com __HAL_RCC_PWR_CLK_DISABLE().
     * A escrita caia no vazio; e o BDCR, protegido pelo DBP que ficava zerado,
     * engolia calado o LSEDRIVE logo abaixo.
     *
     * Hoje isso nao quebra nada, porque RCC_LSEDRIVE_LOW vale 0x00000000 -- o
     * proprio valor de reset. Conferido no stm32u5xx_hal_rcc.h:597. Mas
     * significa que o UNICO parametro ajustavel para fazer o LSE partir nao
     * podia ser ajustado onde estava. E a ST usa MEDIUMHIGH nesta familia de
     * placas.
     *
     * Nao subimos o drive hoje: e mudanca de comportamento em caminho nao
     * exercitado, na vespera de uma gravacao. Fica ANOTADO, com a linha ja
     * funcionando para quem tiver a placa na mao. */
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_LSE;
    osc.LSEState       = RCC_LSE_ON;
    osc.PLL.PLLState   = RCC_PLL_NONE;
    if(HAL_RCC_OscConfig(&osc) != HAL_OK) { hrtc.Instance = NULL; return; }

    pclk.PeriphClockSelection = RCC_PERIPHCLK_RTC;
    pclk.RTCClockSelection    = RCC_RTCCLKSOURCE_LSE;
    if(HAL_RCCEx_PeriphCLKConfig(&pclk) != HAL_OK) { hrtc.Instance = NULL; return; }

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
    if(HAL_RTC_Init(&hrtc) != HAL_OK) { hrtc.Instance = NULL; return; }

    /* Depois do Init: a HAL destrava a escrita do RTC_CR la dentro. */
    if(HAL_RTCEx_EnableBypassShadow(&hrtc) != HAL_OK) { hrtc.Instance = NULL; return; }
}
