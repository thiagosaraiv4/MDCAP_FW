/**
 * @file mag_uart.h
 * @brief Serial do MAG pela UART4 (PC10/PC11). Ver mag_uart.c.
 */
#ifndef MAG_UART_H
#define MAG_UART_H

#include <stdbool.h>
#include <stdint.h>

/* Sobe a UART4 e registra o transporte do MAG. Falha em silencio: o aparelho
 * continua funcionando sem serial. Chamar DEPOIS de usbCdcInit(), porque quem
 * registra por ultimo vence -- e o fio deve vencer a porta virtual. */
void magUartInit(void);

/* Leva para a CN2 o que a MAG mandou. Chamar do laco principal, uma vez por
 * volta. Sem isto o que chega fica so no anel, visivel por SWD. */
void magUartDrena(void);

/* Contadores da captura. Existem para serem lidos por SWD, como o s_estado do
 * mag.c: com o cabo da CN2 fora, sao a unica janela.
 *   recebidos > 0  a MAG esta falando, e o fio e o baud estao certos
 *   perdidos  > 0  o anel encheu -- ninguem estava drenando
 *   errosRx   > 0  atropelo ou quadro malformado: suspeite do baud ou do fio
 *
 * SATURAM em UINT32_MAX, nao dao a volta. Eram uint16_t ate 02/09/2026, e a
 * 115200 sem drenagem o de perdidos voltava a zero a cada 5,7 s -- lendo
 * "nenhuma perda" no meio de uma perda continua. */
uint32_t magUartRecebidos(void);
uint32_t magUartPerdidos(void);
uint32_t magUartErrosRx(void);

#endif /* MAG_UART_H */
