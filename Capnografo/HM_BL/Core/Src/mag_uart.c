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
#if HM_BL_MAG_UART4   /* placa.h (PEN-112) */

#include "mag_uart.h"
#include "stm32u5xx_it.h"   /* UART4_IRQHandler */
#if HM_BL_USB_ANDAIME
#include "usbd_cdc_if.h"
#endif
#include "mag.h"
#include "magRx.h"
#include "magProto.h"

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

#if !HM_BL_MAG_PELO_USB
static UART_HandleTypeDef s_uart;
#endif
static bool               s_pronta;
/* Passo em que o magUartInit desistiu (PEN-109): 0 = subiu, 1 = relogio da
 * UART4, 2 = HAL_UART_Init. Sem isto a falha era so silencio. */
static uint8_t            s_falhaInit;

/* ─── recepcao ─────────────────────────────────────────────────────────────
 *
 * Desde 26/11/2026 ha protocolo (B01.40, mag.h) e quem o le e o magProto. Aqui
 * so se captura: a interrupcao poe cada byte na fila do magRx.c, e o laco
 * (magUartDrena) tira e entrega ao magProto. A fila saiu deste arquivo para o
 * App/ para o simulador compila-la e a bateria passar bytes por ela.
 *
 * Por interrupcao, e nao por sondagem no laco: a 115200 chega um byte a cada
 * 87 us, e o laco principal com o LVGL desenhando passa dezenas de
 * milissegundos entre voltas. Sondando, perderia centenas de bytes. */
static volatile uint32_t s_rxTotal;    /* tudo que entrou, mesmo o descartado */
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
uint32_t magUartPerdidos(void)  { return magRxPerdidos(); }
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
#if !HM_BL_MAG_PELO_USB
static bool magPelaSerial(const uint8_t * dados, uint16_t n)
{
    if(!s_pronta || dados == NULL || n == 0u) return false;

    bool ok = (HAL_UART_Transmit(&s_uart, (uint8_t *)dados, n, 20u) == HAL_OK);

#if HM_BL_USB_ANDAIME
    if(usbCdcPronto()) (void)usbCdcEnvia(dados, n);
#endif

    return ok;
}
#endif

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
    const bool estragado = (isr & (USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) != 0u;
    const bool atropelo  = (isr & USART_ISR_ORE) != 0u;

    if(estragado || atropelo)
    {
        UART4->ICR = USART_ICR_ORECF | USART_ICR_FECF
                   | USART_ICR_NECF  | USART_ICR_PECF;
        INCR_SAT(s_rxErros);
    }

    /* A MARCA DE CORTE VAI NO LUGAR DO BURACO (26/11/2026). O quadro em curso
     * perdeu um pedaco, e a marca faz o magProto joga-lo fora em vez de emendar
     * -- sem checksum no protocolo, e a unica defesa. Onde fica o buraco
     * depende do erro:
     *
     *   FE, NE, PE  o PROPRIO byte do RDR veio errado: corte, e o byte nao entra.
     *   ORE         o byte do RDR e BOM (com o FIFO desligado, o RM0456 diz que
     *               ele nao se perde); os perdidos sao os que vieram DEPOIS
     *               dele. O corte vai depois do byte.
     *
     * Ate a revisao de 26/11 o corte do ORE ia antes do byte bom: se esse byte
     * fosse um inicio de quadro (0x03), o magProto abria um quadro limpo SEM o
     * pedaco perdido e o aceitava -- um digito a menos vira numero plausivel. */
    if(estragado) magRxCorta();

    if(isr & USART_ISR_RXNE_RXFNE)
    {
        uint8_t b = (uint8_t)UART4->RDR;   /* ler o RDR ja limpa o RXNE */

        /* BYTE COM ERRO NAO ENTRA (R-7, 26/11/2026). Ate aqui ele entrava na
         * fila como bom: o `if` dos erros e o do RXNE eram independentes. */
        if(!estragado) magRxPoe(b);

        INCR_SAT(s_rxTotal);
    }

    if(atropelo) magRxCorta();
}

/**
 * Tira da fila o que a MAG mandou e entrega ao magProto. Chamar do laco
 * principal, a cada volta.
 *
 * O LEITOR E UM SO, e e este (26/11/2026). Ate aqui o unico leitor era o
 * espelho da CN2, que so lia com a porta virtual aberta: sem o cabo USB a fila
 * enchia com os primeiros 1024 bytes e descartava o resto para sempre, e um
 * parser que lesse em paralelo disputaria o indice com ele.
 *
 * A CN2 virou COPIA do que foi lido, por uma fila propria de 512 bytes (os
 * cortes nao vao, nao sao bytes). Um envio por volta: o USB fica ocupado ate o
 * PC recolher o pacote, e a revisao de 26/11 viu que mandar lote atras de lote
 * na mesma volta perdia tudo depois do primeiro. 64 bytes a cada volta de ate
 * 60 ms passam de 1 kB/s, contra ~50 bytes por respiracao do MAG. Se mesmo
 * assim a copia encher, perde-se na CN2 (magUartEspelhoPerdidos), nunca no
 * parser. Sem a porta aberta, a copia nao acumula.
 *
 * Esvazia a fila inteira, em lotes de 64: um quadro tem ~50 bytes e a fila
 * tem 1024, entao uma volta lenta do laco nao pode deixar sobra crescendo.
 *
 * ⚠ Se estiver rodando a ponte do PC (Docs/ponte-serial.py) COM o fio da UART
 * ligado ao mesmo tempo, isto vira laco: o que a MAG mandar volta para ela
 * pela ponte. Use um ou outro.
 */
#define ESPELHO_TAM 512u               /* potencia de dois */

static uint8_t  s_espelho[ESPELHO_TAM];   /* so o laco mexe */
static uint16_t s_espIni, s_espN;
static uint32_t s_espPerdidos;

uint32_t magUartEspelhoPerdidos(void) { return s_espPerdidos; }
uint8_t  magUartFalhaInit(void)       { return s_falhaInit; }

void magUartDrena(void)
{
    uint16_t lote[64];
    uint16_t n;
    uint16_t voltas = MAG_RX_TAM / 64u;   /* teto: nunca mais que a fila */
    /* MAG_USB=1: a CN2 E o MAG. Copiar para ela o que ele mandou devolveria
     * os quadros ao emulador como se fossem comandos. */
#if HM_BL_USB_ANDAIME
    const bool cn2 = !HM_BL_MAG_PELO_USB && usbCdcPronto();
#else
    const bool cn2 = false;   /* placa sem a CN2 */
#endif

    if(!s_pronta) return;

    if(!cn2) { s_espIni = 0u; s_espN = 0u; }

    while(voltas-- > 0u && (n = magRxTira(lote, 64u)) > 0u)
    {
        magProtoRecebe(lote, n);

        if(!cn2) continue;
        for(uint16_t i = 0u; i < n; i++) {
            if(lote[i] == MAG_RX_CORTE) continue;
            if(s_espN == ESPELHO_TAM) { INCR_SAT(s_espPerdidos); continue; }
            s_espelho[(s_espIni + s_espN) & (ESPELHO_TAM - 1u)] = (uint8_t)lote[i];
            s_espN++;
        }
    }

#if HM_BL_USB_ANDAIME
    /* Um envio, de um trecho continuo (a volta da fila fica para a proxima). */
    if(cn2 && s_espN > 0u)
    {
        uint16_t k = s_espN;
        if(k > 64u) k = 64u;
        if(k > ESPELHO_TAM - s_espIni) k = (uint16_t)(ESPELHO_TAM - s_espIni);
        if(usbCdcEnvia(&s_espelho[s_espIni], k)) {
            s_espIni = (uint16_t)((s_espIni + k) & (ESPELHO_TAM - 1u));
            s_espN   = (uint16_t)(s_espN - k);
        }
    }
#endif
}

/**
 * Sobe a UART4 e assume o transporte do MAG.
 *
 * Falha em SILENCIO, como a cola do USB: se a serial nao subir, o aparelho tem
 * de continuar medindo e desenhando. O modulo do MAG anda de estado mesmo sem
 * transporte nenhum -- foi feito assim justamente para isto -- e magFalhasEnvio()
 * conta o que nao saiu. Onde parou fica em magUartFalhaInit() (PEN-109).
 */
void magUartInit(void)
{
#if HM_BL_MAG_PELO_USB
    /* Bancada (Makefile, MAG_USB=1): o MAG e o emulador do PC, pela CN2. A
     * UART4 nem sobe -- uma interrupcao dela escrevendo na mesma fila faria o
     * magRx ter dois produtores, e ele foi feito para um. Os comandos saem
     * direto pela porta virtual (usbCdcEnvia, sem espelho). */
    magRxReset();
    usbCdcLigaMag();
    s_pronta = true;
    magSetTransport(usbCdcEnvia);
    return;
#else
    RCC_PeriphCLKInitTypeDef clk = {0};
    GPIO_InitTypeDef         gpio = {0};

    /* PCLK1 e a fonte no reset; escolher explicitamente evita depender disso. */
    clk.PeriphClockSelection = RCC_PERIPHCLK_UART4;
    clk.Uart4ClockSelection  = RCC_UART4CLKSOURCE_PCLK1;
    if(HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) { s_falhaInit = 1u; return; }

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
     * os sinalizadores de erro do receptor. Desde 26/11/2026 o RX E LIDO: byte
     * com erro vira corte e nao entra (UART4_IRQHandler), mas ruido que chegue
     * sem erro de quadro entra como byte e o magProto o descarta por nao ser
     * protocolo. O MAG do B01.40 e de 3,3 V (documento, secao 2), entao o
     * certo e um resistor EXTERNO de 10k para 3,3 V no conector (R16-35).
     *
     * E O TX TAMBEM PRECISA (26/11/2026, na placa do produto): enquanto este
     * pino nao e configurado -- no reset, no arranque, gravando --, ele flutua,
     * e o MAG pode ler lixo como comando. 'X' (0x58) poe o MAG no bootloader
     * (secao 9). Um resistor para 3,3 V no TX segura a linha em repouso. */
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF8_UART4;
    HAL_GPIO_Init(GPIOC, &gpio);

    s_uart.Instance          = UART4;
    s_uart.Init.BaudRate     = HM_BL_MAG_BAUD;
    s_uart.Init.WordLength   = UART_WORDLENGTH_8B;
    s_uart.Init.StopBits     = UART_STOPBITS_1;
    s_uart.Init.Parity       = UART_PARITY_NONE;
    /* TX_RX: desde 26/11/2026 a recepcao e lida pela interrupcao, que limpa
     * os sinalizadores de erro (ORE incluido) antes de ler o RDR. */
    s_uart.Init.Mode         = UART_MODE_TX_RX;
    s_uart.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    s_uart.Init.OverSampling = UART_OVERSAMPLING_16;

    /* ⚠ ES0595 (errata do U5F/U5G): com ONEBIT ligado -- amostra unica -- o sinal
     * de erro de ruido nao e confiavel. Fica na amostragem de tres, que e o
     * padrao, e por isso esta linha existe: para nao ser "otimizada" depois. */
    s_uart.Init.OneBitSampling      = UART_ONE_BIT_SAMPLE_DISABLE;
    s_uart.Init.ClockPrescaler      = UART_PRESCALER_DIV1;
    s_uart.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    if(HAL_UART_Init(&s_uart) != HAL_OK) { s_falhaInit = 2u; return; }

    /* Prioridade 6: mais urgente que o USB (7), menos que a GPU2D (5). O USB
     * tem FIFO e aguenta espera; a UART tem UM registrador de recepcao, e o
     * byte perdido nao volta. Numero menor = mais urgente, no Cortex-M. */
    magRxReset();   /* antes da interrupcao: depois, a fila e dela */
    HAL_NVIC_SetPriority(UART4_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(UART4_IRQn);
    __HAL_UART_ENABLE_IT(&s_uart, UART_IT_RXNE);

    s_pronta = true;
    magSetTransport(magPelaSerial);
#endif
}

#endif /* HM_BL_MAG_UART4 */
