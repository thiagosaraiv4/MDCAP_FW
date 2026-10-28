/**
 * @file nitroPanel.h
 * @brief Painel para digitar o nitrogenio urinario de 24 h (D-20, 27/10/2026).
 *
 * Abre por cima da pagina que pediu (a monitoracao, pelo toque no arco PROT, ou
 * a tela de resultado, pelo botao "Nitrogenio"), com o teclado so de digitos e
 * virgula. E criado ao abrir e apagado ao fechar: duas telas o usam, e um painel
 * construido em cada uma seria o dobro de objeto parado na memoria.
 */
#ifndef NITRO_PANEL_H
#define NITRO_PANEL_H

#include "lvgl.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Grava o valor (decigramas por 24 h; 0 = remover). Devolve se gravou: falso
 *  mantem o painel aberto, com a falha escrita nele. */
typedef bool (*nitroSaveCb_t)(uint16_t dg);

/**
 * Abre o painel.
 *
 * @param page      pagina por cima da qual o painel abre (o veu a cobre inteira).
 * @param pageH     altura dela; o teclado encosta no fundo.
 * @param atual_dg  valor de agora, para o campo ja vir com ele (0 = vazio).
 * @param podeGravar falso para exame de formato antigo (examStoreHasUrineN): o
 *                  painel diz por que e nao deixa salvar.
 * @param onSave    quem grava.
 */
void nitroPanelOpen(lv_obj_t * page, lv_coord_t pageH, uint16_t atual_dg,
                    bool podeGravar, nitroSaveCb_t onSave);
void nitroPanelClose(void);
bool nitroPanelIsOpen(void);

/**
 * "12,5" ou "12.5" em decigramas, dentro de SUBST_N_MIN_DG..SUBST_N_MAX_DG.
 * Uma casa decimal no maximo; vazio, letra ou fora da faixa devolvem falso.
 */
bool nitroParse(const char * txt, uint16_t * dg);

/** 125 -> "12,5" (virgula, como o resto da interface). */
void nitroFormat(uint16_t dg, char * out, size_t n);

/* Para a bateria de testes. */
lv_obj_t * nitroPanelTextarea(void);
lv_obj_t * nitroPanelSaveButton(void);
lv_obj_t * nitroPanelRemoveButton(void);
lv_obj_t * nitroPanelCancelButton(void);
lv_obj_t * nitroPanelKeyboard(void);
const char * nitroPanelMessage(void);
lv_obj_t * nitroPanelMessageLabel(void);

#ifdef __cplusplus
}
#endif

#endif /* NITRO_PANEL_H */
