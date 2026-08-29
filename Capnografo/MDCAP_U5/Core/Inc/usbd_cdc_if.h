/**
 * @file usbd_cdc_if.h
 * @brief Porta serial virtual pela CN2, e o transporte do protocolo MAG.
 *
 * ⚠ Andaime do kit -- ver usbd_conf.h. Na placa do produto nao existe.
 */
#ifndef USBD_CDC_IF_H_
#define USBD_CDC_IF_H_

#include "usbd_cdc.h"

extern USBD_CDC_ItfTypeDef MDCAP_CDC_fops;

/** Sobe a pilha e registra o transporte do MAG. Chamar uma vez, no arranque. */
void usbCdcInit(void);

/** Ha computador do outro lado com a porta aberta? */
bool usbCdcPronto(void);

#endif /* USBD_CDC_IF_H_ */
