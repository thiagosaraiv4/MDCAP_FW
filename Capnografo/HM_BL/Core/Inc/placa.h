/**
 * @file placa.h
 * @brief O que a placa tem: duas perguntas que a HM_BL_BOARD_DK2 respondia juntas.
 *
 * PEN-112 (AUD-CORE-APP-023, 03/12/2026). Ate aqui `HM_BL_BOARD_DK2` ligava
 * de uma vez a porta virtual da CN2 (andaime do kit) e o transporte do MAG
 * (UART4 no CN1). Na placa do produto, que NAO define HM_BL_BOARD_DK2, o
 * mag_uart.c compilava para nada: o firmware nao falava com o analisador e
 * nao dizia isso. Agora sao duas chaves, e a falta de transporte nao compila.
 *
 *  - HM_BL_USB_ANDAIME: a porta serial virtual da CN2 (usbd_*, a copia dos
 *    bytes do MAG para o PC, e o MAG_USB=1 da bancada). So existe no kit.
 *  - HM_BL_MAG_UART4: o MAG pela UART4, PC10/PC11, no CN1 do kit. Na placa
 *    do produto quem a desenhar diz se e a mesma UART e os mesmos pinos; se
 *    for, define HM_BL_MAG_UART4=1 no projeto dela.
 *
 * O binario de diagnostico (DIAG=1) nao tem nenhuma das duas, de proposito:
 * ele e o menor firmware que acende a tela (usbd_cdc_if.c).
 *
 * Este arquivo e so pre-processador: no kit, os tres firmwares saem iguais
 * byte a byte aos de antes da separacao (conferido em 03/12/2026).
 */
#ifndef PLACA_H
#define PLACA_H

#ifndef HM_BL_DIAG_LCD
#define HM_BL_DIAG_LCD 0
#endif

/* MAG pela CN2, so bancada: ver o Makefile (MAG_USB=1). */
#ifndef HM_BL_MAG_PELO_USB
#define HM_BL_MAG_PELO_USB 0
#endif

#if defined(HM_BL_BOARD_DK2) && !HM_BL_DIAG_LCD
  #ifndef HM_BL_USB_ANDAIME
    #define HM_BL_USB_ANDAIME 1
  #endif
  #ifndef HM_BL_MAG_UART4
    #define HM_BL_MAG_UART4 1
  #endif
#endif

#ifndef HM_BL_USB_ANDAIME
#define HM_BL_USB_ANDAIME 0
#endif
#ifndef HM_BL_MAG_UART4
#define HM_BL_MAG_UART4 0
#endif

/* Firmware de medida sem caminho ate o analisador e o defeito que isto
 * existe para impedir: antes ele compilava e ficava calado. */
#if !HM_BL_DIAG_LCD && !HM_BL_MAG_UART4
#error "placa sem transporte do MAG: defina HM_BL_MAG_UART4=1 (ou outro transporte) -- ver placa.h"
#endif

/* O MAG pela CN2 precisa da CN2. */
#if HM_BL_MAG_PELO_USB && !HM_BL_USB_ANDAIME
#error "HM_BL_MAG_PELO_USB=1 sem HM_BL_USB_ANDAIME: o MAG da bancada vem pela CN2"
#endif

#endif /* PLACA_H */
