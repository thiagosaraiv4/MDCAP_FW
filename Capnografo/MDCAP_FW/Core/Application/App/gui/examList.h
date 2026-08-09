/**
 * @file examList.h
 * @brief Tela de exames salvos e exportacao CSV.
 *
 * Ultimo elo do fluxo: sem ela, examStoreList() e examStoreExportCsv()
 * funcionavam mas nenhuma tela os alcancava — depois de finalizar um exame o
 * operador nao tinha como ve-lo nem exporta-lo.
 */

#ifndef APPLICATION_APP_GUI_EXAMLIST_H_
#define APPLICATION_APP_GUI_EXAMLIST_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_examListPage;

void examListInit(void);
void loadExamListScreen(void);
void examListTranslateWidgets(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_EXAMLIST_H_ */
