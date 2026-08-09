/**
 * @file calAlarms.h
 * @brief Tela de limites de alarme (FW03).
 */

#ifndef APPLICATION_APP_GUI_CALALARMS_H_
#define APPLICATION_APP_GUI_CALALARMS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calAlarmsPage;

void calAlarmsInit(void);
void calAlarmsTranslateWidgets(void);
void loadCalAlarmsScreen(void);

/**
 * Carrega os valores de partida sugeridos em mdcap.settings.Alarms[] e
 * habilita os limites.
 *
 * **Nao sao limiares clinicos validados.** Saem das faixas de plausibilidade
 * fisiologica que o codigo ja usa para julgar sinal, e existem para que o
 * sistema de alarme possa ser exercitado antes da planilha de ERU chegar. Quem
 * define os valores de verdade e a equipe clinica.
 */
void calAlarmsLoadSuggested(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALALARMS_H_ */
