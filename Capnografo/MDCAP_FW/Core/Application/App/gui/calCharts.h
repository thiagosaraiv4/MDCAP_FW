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
    CAL_CHART_FIO2,    /**< FiO2 com a linha dos 60% */
    CAL_CHART_ENERGY,  /**< kcal acumulados no exame */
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
void loadCalChartsFiO2(void);
void loadCalChartsEnergy(void);

/** Rotulo do titulo, para o teste conferir que ele segue o tile. */
lv_obj_t * calChartsTitle(void);

/** Array desenhado pelo grafico ampliado de gases (serie VO2), para o teste
 *  conferir que o espelhamento nao roda a serie. */
const int32_t * calChartsGasesArray(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALCHARTS_H_ */
