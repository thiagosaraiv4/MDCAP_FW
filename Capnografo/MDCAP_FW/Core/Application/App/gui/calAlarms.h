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

#include "app.h"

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

/* ---------------------------------------------------------------------------
 * Quais variaveis sao ajustaveis, e em que faixa
 *
 * Exposto para o alarmStore.c conferir o bloco lido do disco contra a MESMA
 * tabela que a tela oferece. Duas listas de faixa divergem no dia em que
 * alguem corrige uma — e a divergencia so apareceria como limite que a tela
 * nao consegue exibir, meses depois.
 * ------------------------------------------------------------------------- */

uint32_t calAlarmsEditableCount(void);

/** @param i indice de 0 a calAlarmsEditableCount()-1.
 *  @return false se o indice nao existe; os ponteiros de saida podem ser NULL. */
bool calAlarmsEditableAt(uint32_t i, sensor_t * var, int16_t * lo, int16_t * hi);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALALARMS_H_ */
