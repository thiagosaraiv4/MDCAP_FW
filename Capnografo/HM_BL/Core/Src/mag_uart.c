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
#if defined(HM_BL_BOARD_DK2) && !HM_BL_DIAG_LCD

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
#ifndef HM_BL_MAG_BAUD
#define HM_BL_MAG_BAUD 115200u
#endif

static UART_HandleTypeDef s_uart;
static bool               s_pronta;

/* ─── captura crua do que a MAG manda ──────────────────────────────────────
 *
 * "Entao a MAG pode mandar dados" -- foi o que veio em 31/08, e e tudo o que
 * se sabe. QUAIS bytes, QUANDO e em QUE formato, ninguem sabe: o documento do
 * protocolo ja errou os comandos, entao ler resposta nele seria construir
 * sobre areia. Isto aqui NAO INTERPRETA NADA. Captura e mostra, para a
 * pergunta virar medida -- do mesmo jeito que os comandos viraram.
 *
 * Por interrupcao, e nao por sondagem no laco: a 115200 chega um byte a cada
 * 87 us, e o laco principal com o LVGL desenhando passa dezenas de
 * milissegundos entre voltas. Sondando, perderia centenas de bytes. */
#define MAG_RX_TAM 1024u              /* potencia de dois: o resto vira mascara */

static volatile uint8_t  s_anel[MAG_RX_TAM];
static volatile uint16_t s_escreve;   /* so a ISR mexe  */
static volatile uint16_t s_le;        /* so o laco mexe */
static volatile uint32_t s_rxTotal;    /* tudo que entrou, mesmo o descartado */
static volatile uint32_t s_rxPerdidos; /* anel cheio    */
static volatile uint32_t s_rxErros;    /* ORE/FE/NE/PE  */

/**
 * CONTADOR DE DIAGNOSTICO NAO PODE DAR A VOLTA.
 *
 * Os tres eram uint16_t e subiam livres ate 02/09/2026. A 115200 8N1 entram
 * 11.520 B/s; com ninguem drenando, s_rxPerdidos completava uma volta de 65536
 * a cada 5,7 s -- e PASSAVA POR ZERO no caminho. Quem lesse por SWD no instante
 * errado veria "nenhuma perda" durante perda continua, que e exatamente o
 * oposto do que o mag_uart.h promete que a leitura significa.
 *
 * Saturar troca "nao sei" por "muitos". Num contador que existe para dizer SE
 * ha problema, e nao QUANTO, essa e a resposta util -- e e a unica que nao
 * mente.
 */
#define INCR_SAT(c) do { if((c) != UINT32_MAX) (c)++; } while(0)

uint32_t magUartRecebidos(void) { return s_rxTotal;    }
uint32_t magUartPerdidos(void)  { return s_rxPerdidos; }
uint32_t magUartErrosRx(void)   { return s_rxErros;    }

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
 * Chega byte da MAG.
 *
 * Escreve direto no registrador, sem passar pela HAL: a maquina de estados de
 * recepcao dela e feita para "receba N bytes e avise", e aqui a recepcao e
 * continua e de tamanho desconhecido.
 */
void UART4_IRQHandler(void)
{
    uint32_t isr = UART4->ISR;

    /* ⚠ LIMPAR OS ERROS PRIMEIRO, E ISTO NAO E ZELO.
     *
     * Com o ORE aceso o receptor PARA de entregar byte. Se ninguem apaga esse
     * sinalizador, a captura morre calada depois do primeiro atropelo -- e o
     * sintoma seria "a MAG parou de responder", que manda procurar defeito no
     * lado errado do cabo. */
    if(isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE))
    {
        UART4->ICR = USART_ICR_ORECF | USART_ICR_FECF
                   | USART_ICR_NECF  | USART_ICR_PECF;
        INCR_SAT(s_rxErros);
    }

    if(isr & USART_ISR_RXNE_RXFNE)
    {
        uint8_t  b    = (uint8_t)UART4->RDR;   /* ler o RDR ja limpa o RXNE */
        uint16_t prox = (uint16_t)((s_escreve + 1u) & (MAG_RX_TAM - 1u));

        /* Cheio: descarta o NOVO, nao o velho. Sobrescrever o antigo obrigaria
         * a mexer no indice de leitura aqui dentro, e ele e do laco -- dois
         * donos no mesmo indice e corrida. E, para descobrir o protocolo, os
         * PRIMEIROS bytes valem mais que os ultimos. */
        if(prox == s_le) INCR_SAT(s_rxPerdidos);
        else { s_anel[s_escreve] = b; s_escreve = prox; }

        INCR_SAT(s_rxTotal);
    }
}

/**
 * Leva para a CN2 o que a MAG mandou. Chamar do laco principal.
 *
 * So avanca o indice de leitura SE o espelho aceitou. Avancar antes de
 * conseguir mostrar apagaria justamente o que se quer ver.
 *
 * Sem porta virtual aberta nao drena nada: o anel enche, magUartPerdidos()
 * passa a contar, e por SWD ainda se leem os PRIMEIROS 1024 bytes que a MAG
 * mandou na vida -- que e o artefato util para descobrir o formato.
 *
 * ⚠ Se estiver rodando a ponte do PC (Docs/ponte-serial.py) COM o fio da UART
 * ligado ao mesmo tempo, isto vira laco: o que a MAG mandar volta para ela
 * pela ponte. Use um ou outro.
 */
void magUartDrena(void)
{
    uint8_t  lote[64];
    uint16_t n = 0u;

    if(!s_pronta || !usbCdcPronto()) return;

    uint16_t le = s_le;
    while(n < sizeof(lote) && le != s_escreve)
    {
        lote[n++] = s_anel[le];
        le = (uint16_t)((le + 1u) & (MAG_RX_TAM - 1u));
    }
    if(n == 0u) return;

    if(usbCdcEnvia(lote, n)) s_le = le;   /* so consome o que conseguiu mostrar */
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
    s_uart.Init.BaudRate     = HM_BL_MAG_BAUD;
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

    /* Prioridade 6: mais urgente que o USB (7), menos que a GPU2D (5). O USB
     * tem FIFO e aguenta espera; a UART tem UM registrador de recepcao, e o
     * byte perdido nao volta. Numero menor = mais urgente, no Cortex-M. */
    HAL_NVIC_SetPriority(UART4_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(UART4_IRQn);
    __HAL_UART_ENABLE_IT(&s_uart, UART_IT_RXNE);

    s_pronta = true;
    magSetTransport(magPelaSerial);
}

#endif /* HM_BL_BOARD_DK2 && !HM_BL_DIAG_LCD */
