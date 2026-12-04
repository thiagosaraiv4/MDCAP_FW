/**
 * @file usbd_cdc_if.c
 * @brief Porta serial virtual pela CN2, e o transporte do protocolo MAG.
 *
 * ⚠ ANDAIME DO KIT. Ver o cabecalho de usbd_conf.h.
 *
 * O que este arquivo entrega: ligando o cabo na CN2, o computador ve uma porta
 * serial comum, e tudo o que o modulo do MAG mandar sai por ela. E assim que
 * se ve a sequencia de comandos de um exame sem ter o analisador.
 *
 * Ele NAO interpreta nada do que chega. No build normal o que chega e
 * descartado: o MAG fala pela UART4 (mag_uart.c), e a CN2 so mostra copia.
 *
 * Com MAG_USB=1 (Makefile, so bancada, 27/11/2026) o que chega E o MAG: cada
 * byte vai para a fila do magRx, a mesma em que a UART4 o poria, e dali segue
 * pelo caminho de sempre (magProto, magSensor, tela). E assim que o emulador
 * do PC (tools/emulador-mag.py) fala com o kit sem adaptador. Neste modo a
 * UART4 fica desligada, entao esta interrupcao e a UNICA que escreve na fila
 * -- o magRx e de um produtor so.
 */

#include "main.h"

/* ⚠ FORA TAMBEM DO BINARIO DE DIAGNOSTICO.
 *
 * O DIAG=1 existe para ser o MENOR firmware possivel que ainda acende a tela:
 * sem LVGL, sem toque, sem GPU. Sem esta segunda condicao a pilha USB entrava
 * nele assim mesmo -- 33 simbolos USBD_ e 6 KB a mais --, porque a cola aqui
 * SOBREPOE simbolos fracos da HAL (HAL_PCD_MspInit e as callbacks), e o
 * --gc-sections nao descarta secao que resolve um simbolo fraco.
 *
 * O tamanho do binario 0 e o que prova o isolamento dele, e esta escrito na
 * pagina de gravacao. Deixar crescer por causa de andaime tiraria o valor da
 * unica medida que aquele binario oferece. */
#if HM_BL_USB_ANDAIME   /* placa.h (PEN-112) */

#include "usbd_cdc_if.h"
#include "usbd_desc.h"
#include "mag.h"
#if HM_BL_MAG_PELO_USB
#include "magRx.h"
#endif

static USBD_HandleTypeDef s_usbd;

/* Buffers de aplicacao. O tamanho de dados vem da classe; o de recepcao e o
 * pacote maximo de alta velocidade. */
static uint8_t s_rx[CDC_DATA_HS_OUT_PACKET_SIZE];
static uint8_t s_tx[CDC_DATA_HS_IN_PACKET_SIZE];

/**
 * Ha alguem escutando?
 *
 * Transmitir com a porta fechada enfileira e nunca esvazia: a proxima chamada
 * encontra a anterior pendente e falha, e o modulo do MAG passaria a achar que
 * o meio caiu. Perguntar antes evita isso.
 */
bool usbCdcPronto(void)
{
    return s_usbd.dev_state == USBD_STATE_CONFIGURED;
}

/**
 * O transporte que o modulo do MAG usa.
 *
 * Devolve false quando nao ha porta aberta -- e o modulo trata isso como falha
 * de envio, que e a verdade: ninguem recebeu.
 */
bool usbCdcEnvia(const uint8_t * dados, uint16_t n)
{
    USBD_CDC_HandleTypeDef * cdc;

    if(!usbCdcPronto() || n == 0u || n > sizeof(s_tx)) return false;

    cdc = (USBD_CDC_HandleTypeDef *)s_usbd.pClassData;
    /* Transmissao anterior ainda em curso: recusa em vez de sobrescrever o
     * buffer que o periferico esta lendo. As mensagens do MAG sao de dois
     * bytes e espacadas por segundos, entao isto nao deve acontecer -- se
     * acontecer, e sinal de que alguem esta chamando em rajada. */
    if(cdc == NULL || cdc->TxState != 0U) return false;

    USBD_memcpy(s_tx, dados, n);
    USBD_CDC_SetTxBuffer(&s_usbd, s_tx, n);
    return USBD_CDC_TransmitPacket(&s_usbd) == USBD_OK;
}

/* --------------------------- ganchos da classe --------------------------- */

static int8_t cdcInit(void)
{
    USBD_CDC_SetTxBuffer(&s_usbd, s_tx, 0);
    USBD_CDC_SetRxBuffer(&s_usbd, s_rx);
    return USBD_OK;
}

static int8_t cdcDeInit(void) { return USBD_OK; }

/**
 * Pedidos de configuracao de linha (baud, paridade, bits).
 *
 * Respondidos com OK e ignorados de proposito: do outro lado ha USB, nao um
 * fio serial -- nao existe taxa a programar. Recusar faria o terminal do
 * computador reclamar de porta invalida.
 */
static int8_t cdcControl(uint8_t cmd, uint8_t * pbuf, uint16_t length)
{
    (void)cmd; (void)pbuf; (void)length;
    return USBD_OK;
}

#if HM_BL_MAG_PELO_USB
/* Liga so DEPOIS do magRxReset (magUartInit): o USB sobe antes, e um byte que
 * chegasse no meio do reset disputaria os indices da fila com ele. */
static volatile bool s_magLigado;
void usbCdcLigaMag(void) { __DMB(); s_magLigado = true; }
#endif

static int8_t cdcReceive(uint8_t * buf, uint32_t * len)
{
#if HM_BL_MAG_PELO_USB
    if(s_magLigado && buf != NULL && len != NULL)
        for(uint32_t i = 0u; i < *len; i++) magRxPoe(buf[i]);
#else
    (void)buf; (void)len;
#endif
    /* No build normal nao ha o que fazer com o que chega -- ver o cabecalho. Rearmar a
     * recepcao e obrigatorio mesmo descartando: sem isto o endpoint fica
     * parado e o computador trava ao escrever na porta. */
    USBD_CDC_SetRxBuffer(&s_usbd, s_rx);
    USBD_CDC_ReceivePacket(&s_usbd);
    return USBD_OK;
}

static int8_t cdcTxComplete(uint8_t * buf, uint32_t * len, uint8_t epnum)
{
    (void)buf; (void)len; (void)epnum;
    return USBD_OK;
}

USBD_CDC_ItfTypeDef HM_BL_CDC_fops = {
    cdcInit, cdcDeInit, cdcControl, cdcReceive, cdcTxComplete
};

/* ------------------------------- arranque -------------------------------- */

void usbCdcInit(void)
{
    /* Cada passo e conferido, e a falha e SILENCIOSA de proposito.
     *
     * Isto e andaime de demonstracao: se o USB nao subir, o aparelho tem de
     * continuar medindo e desenhando. Chamar Error_Handler aqui apagaria a
     * tela por causa de uma porta de bancada -- exatamente o erro que o RTC
     * cometia ate 28/08. */
    if(USBD_Init(&s_usbd, &HM_BL_Desc, DEVICE_FS) != USBD_OK)          return;
    if(USBD_RegisterClass(&s_usbd, &USBD_CDC) != USBD_OK)              return;
    if(USBD_CDC_RegisterInterface(&s_usbd, &HM_BL_CDC_fops) != USBD_OK) return;
    if(USBD_Start(&s_usbd) != USBD_OK)                                 return;

    magSetTransport(usbCdcEnvia);
}

#endif /* HM_BL_BOARD_DK2 */
