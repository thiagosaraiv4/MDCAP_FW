/**
 * @file calCharts.h
 * @brief Graficos ampliados, com arraste lateral entre eles.
 */

#ifndef APPLICATION_APP_GUI_CALCHARTS_H_
#define APPLICATION_APP_GUI_CALCHARTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calChartsPage;

/** Qual grafico aparece ao abrir. Arrastar para o lado alterna entre os dois. */
typedef enum {
    CAL_CHART_GASES,   /**< VO2 e VCO2 */
    CAL_CHART_METAB,   /**< RQ e EE    */
    CAL_CHART_COUNT
} calChartTile_t;

void calChartsInit(void);
void calChartsTranslateWidgets(void);

/** Abre a tela ja no grafico pedido. */
void loadCalChartsScreen(calChartTile_t tile);

/* Atalhos com assinatura void(void), que e o que o tour e a pilha de
 * navegacao sabem chamar. */
void loadCalChartsGases(void);
void loadCalChartsMetab(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALCHARTS_H_ */
