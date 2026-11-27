/**
 * @file magRx.c
 * @brief Fila de recepcao do MAG, um produtor e um consumidor. Ver magRx.h.
 *
 * DOIS DONOS, UM INDICE CADA. A interrupcao so escreve s_escreve e s_corteDevido;
 * o laco so escreve s_le. Num Cortex-M33 de um nucleo, ler e escrever um
 * uint16_t alinhado e atomico, e o `volatile` impede o compilador de trocar a
 * ordem "grava a posicao, depois anda o indice". E isso que dispensa desligar
 * interrupcao no laco.
 *
 * FILA CHEIA DESCARTA O NOVO, como antes em mag_uart.c: sobrescrever o velho
 * obrigaria a interrupcao a mexer em s_le, que e do laco. O que mudou e que o
 * buraco agora e MARCADO: o proximo byte que couber entra precedido de um
 * corte, e o leitor joga fora o quadro que ficou sem pedaco no meio, em vez de
 * emendar o comeco de um com o fim de outro.
 */
#include "magRx.h"

static volatile uint16_t s_fila[MAG_RX_TAM];
static volatile uint16_t s_escreve;      /* so o produtor  */
static volatile uint16_t s_le;           /* so o consumidor */
static volatile uint8_t  s_corteDevido;  /* so o produtor: corte que nao coube */
static volatile uint32_t s_perdidos;     /* so o produtor  */

#define PROXIMA(i) ((uint16_t)(((i) + 1u) & (MAG_RX_TAM - 1u)))

void magRxReset(void)
{
    s_escreve     = 0u;
    s_le          = 0u;
    s_corteDevido = 0u;
    s_perdidos    = 0u;
}

/* Poe uma posicao se couber. Devolve 0 se a fila estava cheia. */
static int poe(uint16_t v)
{
    uint16_t e    = s_escreve;
    uint16_t prox = PROXIMA(e);
    if(prox == s_le) return 0;
    s_fila[e] = v;
    s_escreve = prox;
    return 1;
}

void magRxCorta(void)
{
    if(!poe(MAG_RX_CORTE)) s_corteDevido = 1u;
}

void magRxPoe(uint8_t b)
{
    /* O corte que nao coube vai antes do byte: se nem ele couber agora, o byte
     * tambem nao cabe, e os dois ficam para depois. */
    if(s_corteDevido) {
        if(!poe(MAG_RX_CORTE)) {
            if(s_perdidos != UINT32_MAX) s_perdidos++;
            return;
        }
        s_corteDevido = 0u;
    }

    if(!poe(b)) {
        if(s_perdidos != UINT32_MAX) s_perdidos++;
        s_corteDevido = 1u;
    }
}

uint16_t magRxTira(uint16_t * destino, uint16_t max)
{
    uint16_t n  = 0u;
    uint16_t le = s_le;
    uint16_t e  = s_escreve;   /* uma leitura so: o que chegar depois fica */

    if(destino == 0) return 0u;

    while(n < max && le != e) {
        destino[n++] = s_fila[le];
        le = PROXIMA(le);
    }
    s_le = le;
    return n;
}

uint32_t magRxPerdidos(void) { return s_perdidos; }
