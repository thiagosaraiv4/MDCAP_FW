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

/* Tira da fila o que a MAG mandou, entrega ao magProto e copia na CN2 se a
 * porta estiver aberta. Chamar do laco principal, uma vez por volta. */
void magUartDrena(void);

/* Contadores da captura. Existem para serem lidos por SWD, como o s_estado do
 * mag.c: com o cabo da CN2 fora, sao a unica janela.
 *   recebidos > 0  a MAG esta falando, e o fio e o baud estao certos
 *   perdidos  > 0  a fila encheu -- o laco nao drenou a tempo
 *   errosRx   > 0  atropelo ou quadro malformado: suspeite do baud ou do fio
 *
 * SATURAM em UINT32_MAX, nao dao a volta. Eram uint16_t ate 02/09/2026, e a
 * 115200 sem drenagem o de perdidos voltava a zero a cada 5,7 s -- lendo
 * "nenhuma perda" no meio de uma perda continua. */
uint32_t magUartRecebidos(void);
uint32_t magUartPerdidos(void);
uint32_t magUartErrosRx(void);

/* Bytes que nao couberam na copia para a CN2 (o parser os recebeu). */
uint32_t magUartEspelhoPerdidos(void);

/* Onde o magUartInit desistiu: 0 = subiu (ou nao foi chamado), 1 = relogio
 * da UART4, 2 = HAL_UART_Init (PEN-109). Le-se pelo SWD ou pela tela de
 * servico quando ela existir (R-7). */
uint8_t  magUartFalhaInit(void);

#endif /* MAG_UART_H */
