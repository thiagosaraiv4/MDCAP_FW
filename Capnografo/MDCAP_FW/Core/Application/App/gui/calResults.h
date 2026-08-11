/**
 * @file calResults.h
 * @brief Tela de resultado do exame: intervalo de media e melhores 5 minutos.
 */

#ifndef APPLICATION_APP_GUI_CALRESULTS_H_
#define APPLICATION_APP_GUI_CALRESULTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calResultsPage;

void calResultsInit(void);
void calResultsTranslateWidgets(void);

/** Abre com o exame `id`. */
void loadCalResultsScreenFor(uint32_t id);

/** Abre com o ultimo exame gravado. Assinatura void(void) para o tour e para a
 *  pilha de navegacao. */
void loadCalResultsScreen(void);

/* Para o teste de navegacao. */
lv_obj_t * calResultsBestButton(void);
lv_obj_t * calResultsStartMinus(void);
lv_obj_t * calResultsStartPlus(void);
lv_obj_t * calResultsEndMinus(void);
lv_obj_t * calResultsEndPlus(void);
lv_obj_t * calResultsReeLabel(void);
lv_obj_t * calResultsWindowLabel(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALRESULTS_H_ */
