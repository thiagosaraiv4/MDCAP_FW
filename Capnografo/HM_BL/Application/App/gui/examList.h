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

/* Para o teste de navegacao: apagar e destrutivo e o caminho todo precisa ser
 * exercitado — pedir, cancelar, confirmar, e a recusa com exame em gravacao. */
lv_obj_t * examListRow(uint32_t i);
lv_obj_t * examListDeleteButton(void);
lv_obj_t * examListOpenButton(void);
lv_obj_t * examListExportButton(void);
lv_obj_t * examListConfirmPanel(void);
lv_obj_t * examListConfirmYes(void);
lv_obj_t * examListConfirmNo(void);
/** O titulo da faixa ambar; a faixa e o pai dele. Para a bateria medir a
 *  tinta sobre o preenchimento NA TELA, e nao so na paleta. */
lv_obj_t * examListConfirmWarn(void);
lv_obj_t * examListStatus(void);
uint32_t   examListRowCount(void);
uint32_t   examListRowId(uint32_t i);
lv_obj_t * examListRowMeta(uint32_t i);
/** A linha de cima (data, hora e nome) e a data na confirmacao de apagar: para
 *  a bateria conferir o "sem data" do exame comecado sem hora (D-15). */
lv_obj_t * examListRowLabel(uint32_t i);
lv_obj_t * examListConfirmWhen(void);

/** Duracao em texto: "45 s", "40 min", "3 h 20 min", "4 d 2 h".
 *
 *  Exposta para ser testada direto, com os valores de fronteira, sem ter de
 *  gravar um exame de quatro dias para chegar em cada um deles. */
void examListFormatDuration(uint32_t seconds, char * buf, uint32_t len);
lv_obj_t * examListPrevButton(void);
lv_obj_t * examListNextButton(void);
lv_obj_t * examListPageLabel(void);
uint32_t   examListPageFirst(void);
void examListTranslateWidgets(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_EXAMLIST_H_ */
