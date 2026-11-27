/**
 * @file magRx.h
 * @brief A fila de recepcao do MAG: um produtor (a interrupcao da UART4) e um
 *        consumidor (o laco principal).
 *
 * Ate 26/11/2026 a fila vivia dentro de mag_uart.c, so no firmware, e o unico
 * leitor era o espelho da CN2: sem o cabo USB o anel enchia com os primeiros
 * 1024 bytes e descartava o resto para sempre. Aqui ela e C puro, sem
 * periferico, para o simulador compilar e a bateria passar bytes por ela.
 *
 * CADA POSICAO TEM 16 BITS, e o nono bit e o CORTE. Byte com erro de quadro,
 * ruido ou paridade NAO entra (com o protocolo sem checksum, ele viraria numero
 * plausivel); no lugar dele entra a marca MAG_RX_CORTE, e quem le a fila
 * descarta o quadro em curso. Com 8 bits nao havia valor livre para a marca:
 * o MAG usa a faixa inteira (0x02/0x03 nos quadros, 0x80..0xFF nas respostas).
 */
#ifndef APPLICATION_APP_MAGRX_H_
#define APPLICATION_APP_MAGRX_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** Posicoes da fila. Potencia de dois: o resto vira mascara. */
#define MAG_RX_TAM   1024u

/** A marca de corte. Nunca e um byte valido: bytes vao de 0x000 a 0x0FF. */
#define MAG_RX_CORTE 0x100u

/** Esvazia a fila e zera o contador. So com a interrupcao parada (arranque,
 *  ou o simulador). */
void     magRxReset(void);

/** PRODUTOR: poe um byte bom. Chamar so da interrupcao. */
void     magRxPoe(uint8_t b);

/** PRODUTOR: houve byte perdido ou estragado entre o ultimo posto e o
 *  proximo. Chamar so da interrupcao. */
void     magRxCorta(void);

/** CONSUMIDOR: tira ate `max` posicoes (bytes ou MAG_RX_CORTE). Devolve
 *  quantas tirou. Chamar so do laco principal. */
uint16_t magRxTira(uint16_t * destino, uint16_t max);

/** Bytes descartados porque a fila estava cheia. Satura em UINT32_MAX. */
uint32_t magRxPerdidos(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_MAGRX_H_ */
