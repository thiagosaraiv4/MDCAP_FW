/**
 * @file calService.h
 * @brief Tela de servico (SW06).
 */

#ifndef APPLICATION_APP_GUI_CALSERVICE_H_
#define APPLICATION_APP_GUI_CALSERVICE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calServicePage;

void calServiceInit(void);
void calServiceTranslateWidgets(void);
void loadCalServiceScreen(void);

/** Rotulo do botao de licencas, para o teste. */
lv_obj_t * calServiceLicensesLabel(void);
/** O botao "restaurar" da confirmacao de fabrica, para a bateria. */
lv_obj_t * calServiceRestoreButton(void);
/** O botao do rodape que PERGUNTA antes de restaurar, e o "cancelar" da
 *  pergunta, para a bateria (revisao de 24/11/2026, D-05). */
lv_obj_t * calServiceAskResetButton(void);
lv_obj_t * calServiceCancelResetButton(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALSERVICE_H_ */
