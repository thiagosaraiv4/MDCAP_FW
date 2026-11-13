/**
 * @file calLicenses.h
 * @brief Avisos de licenca do software de terceiros embarcado.
 *
 * NAO e enfeite nem cortesia: as licencas MIT e BSD-3-Clause exigem que o aviso
 * de copyright e o texto da permissao acompanhem "copias ou porcoes
 * substanciais do Software". Um firmware distribuido num equipamento e uma
 * copia. Sem isto ou sem o equivalente na documentacao impressa, a distribuicao
 * do aparelho esta em desacordo com as licencas do LVGL, do stb_truetype e da
 * HAL da ST.
 *
 * O equipamento de referencia (COSMED Q-NRG) resolve do mesmo jeito: tem
 * "Info/Open Source Licenses" na propria tela.
 *
 * Esta tela e a lista dos componentes com o texto integral da permissao. A
 * relacao de versoes para o dossie de SOUP (IEC 62304) fica no relatorio, que
 * e outro documento com outro proposito.
 */

#ifndef APPLICATION_APP_GUI_CALLICENSES_H_
#define APPLICATION_APP_GUI_CALLICENSES_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calLicensesPage;

void calLicensesInit(void);
void calLicensesTranslateWidgets(void);
void loadCalLicensesScreen(void);

/* Para o teste de navegacao. Desde 13/11/2026 o texto e dividido em blocos
 * de paragrafos, um rotulo por bloco, numa coluna dentro da caixa que rola. */
lv_obj_t * calLicensesBox(void);
uint32_t calLicensesParagraphCount(void);
lv_obj_t * calLicensesParagraph(uint32_t i);
const char * calLicensesSource(void);   /**< a constante com o texto legal inteiro */

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALLICENSES_H_ */
