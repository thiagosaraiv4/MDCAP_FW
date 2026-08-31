/**
 * @file mag_uart.h
 * @brief Serial do MAG pela UART4 (PC10/PC11). Ver mag_uart.c.
 */
#ifndef MAG_UART_H
#define MAG_UART_H

#include <stdbool.h>

/* Sobe a UART4 e registra o transporte do MAG. Falha em silencio: o aparelho
 * continua funcionando sem serial. Chamar DEPOIS de usbCdcInit(), porque quem
 * registra por ultimo vence -- e o fio deve vencer a porta virtual. */
void magUartInit(void);

#endif /* MAG_UART_H */
