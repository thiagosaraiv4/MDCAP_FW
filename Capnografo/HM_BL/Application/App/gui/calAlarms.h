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
 * Carrega os valores de partida sugeridos em hmbl.settings.Alarms[] e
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

/**
 * Botao de passo de uma linha da tela de limites: o "-" ou o "+" do minimo ou do
 * maximo. Para a bateria tocar o botao de verdade, e nao escrever no modelo:
 * a trava que impede o minimo de passar do maximo mora no evento do botao, e
 * um caso que escrevesse direto em hmbl.settings nao a exercitaria (auditoria
 * da documentacao de 25/09/2026, DOC-05).
 */
lv_obj_t * calAlarmsStepButton(uint32_t row, bool isMax, bool up);

/** O Voltar da tela, que grava os limites e decide o aviso de limites
 *  perdidos (R16-13): a bateria o aperta, em vez de chamar o store por fora. */
lv_obj_t * calAlarmsBackButton(void);

/** @param i indice de 0 a calAlarmsEditableCount()-1.
 *  @return false se o indice nao existe; os ponteiros de saida podem ser NULL. */
bool calAlarmsEditableAt(uint32_t i, sensor_t * var, int16_t * lo, int16_t * hi);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALALARMS_H_ */
