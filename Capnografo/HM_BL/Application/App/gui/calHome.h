/**
 * @file calHome.h
 * @brief Tela inicial do calorimetro.
 */

#ifndef APPLICATION_APP_GUI_CALHOME_H_
#define APPLICATION_APP_GUI_CALHOME_H_

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * wd_calHomePage;

void calHomeInit(void);
void loadCalHomeScreen(void);
void calHomeTranslateWidgets(void);
/** Um disparo do timer de 500 ms da tela inicial, para a bateria. */
void calHomeStateTaskForTest(void);

/** A faixa de estado do rodape, para o teste. Ler o rotulo de verdade e o que
 *  cobre "o cartao afirma aptidao que ninguem conferiu" — comparar um enum
 *  interno provaria so que a variavel mudou. */
lv_obj_t * calHomeStateLabel(void);
lv_obj_t * calHomeStateHint(void);
lv_obj_t * calHomeStateIcon(void);
/** A contagem de exames do cartao "Exames" ("N exames"). */
lv_obj_t * calHomeExamsHint(void);
/** O valor de uma das quatro leituras (0 O2, 1 CO2, 2 fluxo, 3 bateria). */
lv_obj_t * calHomeMetricLabel(uint32_t i);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALHOME_H_ */
