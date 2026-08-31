/**
 * @file mag_uart.c
 * @brief Serial de verdade para o MAG: UART4 em PC10/PC11.
 *
 * ESTE E O CAMINHO DO PRODUTO. A porta virtual da CN2 (usbd_cdc_if.c) e
 * andaime de bancada: serve para VER os comandos num terminal. O aparelho
 * final fala com o analisador por fio, e o fio e este.
 *
 * ─── por que PC10/PC11, conferido no datasheet DS14102 Rev 5 ───────────────
 *
 *   PC10 = UART4_TX (AF8)   PC11 = UART4_RX (AF8)          -- p.144
 *   os dois sao FT_ha, e a legenda de FT e "5V-tolerant I/O"  -- p.105, p.124
 *   o painel NAO os usa: o LTDC fica em PC6..PC9   -- LTDC_MspInit, no BSP
 *
 * ─── ONDE ENCOSTAR O FIO, pelo manual da placa UM3223 Rev 2, Tabela 12 ─────
 *
 * Saem no CN1, a barra SAMTEC TSW-120-07-G-D de 2,54 mm que o manual chama de
 * "general extension connector". O manual os lista como "Spare GPIOs", sem
 * funcao secundaria e sem uso -- livres de fabrica, nao livres por sorte.
 *
 *   CN1 pino 16 = PC10 = TX  (sai daqui, entra no RX do MAG)
 *   CN1 pino 18 = PC11 = RX  (entra aqui, sai do TX do MAG)
 *   CN1 pinos IMPARES = GND, todos. Os vizinhos 15 e 17 servem.
 *
 * ⚠ Sao os pinos PARES. A coluna do meio da tabela e uma celula MESCLADA de
 * GND que atravessa as 20 linhas, e lida de corrido ela empurra cada sinal uma
 * linha para cima -- da 15 e 17, que sao terra. Conferido pela coordenada x da
 * coluna, nao pela ordem do texto.
 *
 * O terra NAO e opcional: sem referencia comum os dois lados nao concordam
 * sobre o que e zero e o que e um.
 *
 * ─── e se o parceiro for de 5 V: os dois sentidos NAO sao iguais ───────────
 *
 * ELE -> NOS  seguro. FT_ha aguenta min(VDD+3,6 ; 5,5) = 5,5 V, e o resistor
 *             interno ja esta desligado, que era a condicao (p.156, nota 5).
 *
 * NOS -> ELE  pode ficar MUDO, mas nao danifica. Nosso VOH e VDDIOx - 0,4
 *             (p.238), ou seja 2,9 V no pior caso. Entrada TTL, que decide em
 *             2,0 V, escuta. Entrada CMOS de 5 V decide em 0,7*5 = 3,5 V e
 *             NAO escuta. Se a MAG nao reagir aos comandos e o fio estiver
 *             certo, e isto -- e a cura e um 74HCT alimentado com 5 V, que tem
 *             limiar TTL na entrada e entrega 5 V na saida.
 *
 * Vale lembrar que o ATxmega e familia de 1,6 a 3,6 V: ele NAO produz 5 V. Se
 * a medida der 5 V, ha um buffer no meio ou a ponta esta no pino errado.
 *
 * A serial do ST-LINK nao serve para isto: ela e UART4 tambem, mas em PD1/PD0,
 * que sao LCD_B4/LCD_B5. Ligar as duas coisas e escolher entre a tela e a
 * serial. Ja PA11/PA12, da CN2, sao TT -- "3.6V-tolerant" --, e por isso o USB
 * nao aceitaria um parceiro de 5 V nem se quisessemos.
 *
 * ⚠ 5 V TOLERANTE NAO E RS-232 TOLERANTE.
 *
 * Estes pinos aguentam um parceiro de 5 V ligado direto. NAO aguentam RS-232
 * de verdade, que e +-5 a +-15 V e com a logica invertida: a tensao negativa
 * polariza o diodo de substrato e o pino morre. Se o MAG entregar RS-232 num
 * DB9, tem de haver um MAX3232 no meio. Se ele entregar serial no nivel do
 * proprio microcontrolador (3,3 V, que e o caso de "direto do Nordic"), liga
 * fio a fio. Esta diferenca esta em ESPEC_INTERFACE_MAG4.md, item 6.1.
 */

#include "main.h"

/* Mesma condicao da cola do USB, e pelo mesmo motivo: o binario de DIAGNOSTICO
 * existe para ser o MENOR firmware que ainda acende a tela. Ver usbd_cdc_if.c. */
#if defined(MDCAP_BOARD_DK2) && !MDCAP_DIAG_LCD

#include "mag_uart.h"
#include "usbd_cdc_if.h"
#include "mag.h"

/**
 * ✅ INFORMADO EM 31/08/2026, com foto da tela do terminal: "Port: 4 115200
 * 8N1 Non". Ou seja 115200 bps, 8 bits, sem paridade, 1 bit de parada, e
 * "Non" = sem controle de fluxo -- que e o que UART_HWCONTROL_NONE faz abaixo.
 *
 * Antes daqui isto era chute (9600). Nao e mais: fecha o item 6.2 de
 * ESPEC_INTERFACE_MAG4.md, que estava em branco desde que foi enviado.
 */
#ifndef MDCAP_MAG_BAUD
#define MDCAP_MAG_BAUD 115200u
#endif

static UART_HandleTypeDef s_uart;
static bool               s_pronta;

/**
 * O transporte que o modulo do MAG passa a usar.
 *
 * Bloqueia de proposito. Uma mensagem tem DOIS bytes; a 115200 bps isso e
 * 0,17 ms -- um centesimo de quadro --, e comando de MAG e raro de todo modo:
 * inicio de calibracao, inicio e fim de exame. Trocar
 * isso por interrupcao ou DMA compraria um problema de concorrencia (a HAL ja
 * nos deu um, o DIEPEMPMSK do USB) para economizar um quadro que ninguem ve.
 *
 * O espelho na CN2 e BEST-EFFORT e nao entra no resultado: quem manda no valor
 * de retorno e o fio que vai ao analisador. Sem isso, uma porta virtual fechada
 * faria o MAG contar falha de um envio que saiu pelo cobre.
 */
static bool magPelaSerial(const uint8_t * dados, uint16_t n)
{
    if(!s_pronta || dados == NULL || n == 0u) return false;

    bool ok = (HAL_UART_Transmit(&s_uart, (uint8_t *)dados, n, 20u) == HAL_OK);

    if(usbCdcPronto()) (void)usbCdcEnvia(dados, n);

    return ok;
}

/**
 * Sobe a UART4 e assume o transporte do MAG.
 *
 * Falha em SILENCIO, como a cola do USB: se a serial nao subir, o aparelho tem
 * de continuar medindo e desenhando. O modulo do MAG anda de estado mesmo sem
 * transporte nenhum -- foi feito assim justamente para isto -- e magFalhasEnvio()
 * conta o que nao saiu.
 */
void magUartInit(void)
{
    RCC_PeriphCLKInitTypeDef clk = {0};
    GPIO_InitTypeDef         gpio = {0};

    /* PCLK1 e a fonte no reset; escolher explicitamente evita depender disso. */
    clk.PeriphClockSelection = RCC_PERIPHCLK_UART4;
    clk.Uart4ClockSelection  = RCC_UART4CLKSOURCE_PCLK1;
    if(HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) return;

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_UART4_CLK_ENABLE();

    gpio.Pin       = GPIO_PIN_10 | GPIO_PIN_11;
    gpio.Mode      = GPIO_MODE_AF_PP;
    /* ⚠ SEM RESISTOR INTERNO, e isto e imposicao do datasheet, nao gosto.
     *
     * DS14102 Rev 5, p.156, Tabela 30, nota 5: "To sustain a voltage higher
     * than 4 V, the internal pull-up/pull-down resistors must be disabled."
     *
     * Estes pinos sao FT_ha e aguentam min(VDD+3,6 ; 5,5) = 5,5 V com VDD de
     * 3,3 V -- ou seja, um parceiro de 5 V e legal. Mas SO com o resistor
     * interno desligado. Aqui estava GPIO_PULLUP, e isso tornava o firmware
     * calado-e-fora-da-especificacao se alguem ligasse um MAG de 5 V.
     *
     * O que se perde: com o cabo solto o RX flutua e pega ruido, o que acende
     * os sinalizadores de erro do receptor. Hoje isso nao custa nada porque
     * NINGUEM LE o RX. Quando a leitura existir, e com o nivel do parceiro ja
     * medido, o certo e um resistor EXTERNO de 10k para 3,3 V no conector --
     * que segura a linha sem prender a tensao de entrada a 4 V. */
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF8_UART4;
    HAL_GPIO_Init(GPIOC, &gpio);

    s_uart.Instance          = UART4;
    s_uart.Init.BaudRate     = MDCAP_MAG_BAUD;
    s_uart.Init.WordLength   = UART_WORDLENGTH_8B;
    s_uart.Init.StopBits     = UART_STOPBITS_1;
    s_uart.Init.Parity       = UART_PARITY_NONE;
    /* TX_RX, e nao so TX: o pino de recepcao fica ELETRICAMENTE pronto, para
     * que ligar o fio de volta seja so escrever a leitura. Ninguem le ainda --
     * a metade de leitura do protocolo so faz sentido com o analisador
     * respondendo --, entao o sinalizador de estouro (ORE) vai acender e ficar
     * aceso. E inofensivo: em envio por espera, quem manda e o gState, e nada
     * consulta o ORE. Quando a leitura existir, limpa-lo e a primeira linha. */
    s_uart.Init.Mode         = UART_MODE_TX_RX;
    s_uart.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    s_uart.Init.OverSampling = UART_OVERSAMPLING_16;

    /* ⚠ ES0595 (errata do U5F/U5G): com ONEBIT ligado -- amostra unica -- o sinal
     * de erro de ruido nao e confiavel. Fica na amostragem de tres, que e o
     * padrao, e por isso esta linha existe: para nao ser "otimizada" depois. */
    s_uart.Init.OneBitSampling      = UART_ONE_BIT_SAMPLE_DISABLE;
    s_uart.Init.ClockPrescaler      = UART_PRESCALER_DIV1;
    s_uart.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    if(HAL_UART_Init(&s_uart) != HAL_OK) return;

    s_pronta = true;
    magSetTransport(magPelaSerial);
}

#endif /* MDCAP_BOARD_DK2 && !MDCAP_DIAG_LCD */
