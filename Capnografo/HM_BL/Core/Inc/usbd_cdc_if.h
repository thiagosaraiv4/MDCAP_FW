/**
 * @file usbd_cdc_if.h
 * @brief Porta serial virtual pela CN2, e o transporte do protocolo MAG.
 *
 * ⚠ Andaime do kit -- ver usbd_conf.h. Na placa do produto nao existe.
 */
#ifndef USBD_CDC_IF_H_
#define USBD_CDC_IF_H_

#include "usbd_cdc.h"

/* MAG pela CN2, so bancada: ver o Makefile (MAG_USB=1). */
#ifndef HM_BL_MAG_PELO_USB
#define HM_BL_MAG_PELO_USB 0
#endif

extern USBD_CDC_ItfTypeDef HM_BL_CDC_fops;

/** Sobe a pilha e registra o transporte do MAG. Chamar uma vez, no arranque. */
void usbCdcInit(void);

/** Ha computador do outro lado com a porta aberta? */
bool usbCdcPronto(void);

/* Envia pela porta virtual. Deixou de ser estatico para o transporte serial
 * poder ESPELHAR nela o que manda ao MAG: com o analisador ligado nos pinos,
 * o trafego seria invisivel sem um conversor USB-serial na bancada. Assinatura
 * igual a magTransporte_t de proposito -- ainda serve de transporte sozinha. */
bool usbCdcEnvia(const uint8_t * dados, uint16_t n);

#if HM_BL_MAG_PELO_USB
/** MAG_USB=1: dali em diante o que chega pela CN2 vai para a fila do MAG.
 *  Chamado por magUartInit, depois do magRxReset. */
void usbCdcLigaMag(void);
#endif

#endif /* USBD_CDC_IF_H_ */
