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

/** A faixa de estado do rodape, para o teste. Ler o rotulo de verdade e o que
 *  cobre "o cartao afirma aptidao que ninguem conferiu" — comparar um enum
 *  interno provaria so que a variavel mudou. */
lv_obj_t * calHomeStateLabel(void);
lv_obj_t * calHomeStateIcon(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALHOME_H_ */
