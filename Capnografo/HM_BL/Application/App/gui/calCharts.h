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
/**
 * De qual exame os graficos leem o historico ao arrastar.
 *
 * 0 (ou nunca chamado) = o exame em gravacao. Passar o id de um exame salvo faz
 * a mesma tela servir para rever uma internacao ja encerrada — que, com exame de
 * dias, e o uso principal e nao o acessorio.
 *
 * Chamar ANTES de loadCalChartsScreen, em TODA abertura: a fonte fica ate a
 * proxima, e tela aberta sem dizer de quem e mostra o exame da visita anterior
 * (AUD-CORE-APP-002).
 */
void calChartsSetSource(uint32_t examId);

/** Quantas amostras atras do agora a janela esta. 0 = ao vivo. */
uint32_t calChartsViewBack(void);

/** Arrasta a janela `dxPixels` a partir da posicao atual. Positivo = passado. */
void calChartsPanForTest(int32_t dxPixels);

lv_obj_t * calChartsLiveButton(void);
lv_obj_t * calChartsGasesChart(void);
lv_obj_t * calChartsSpanButton(void);

/** Minutos que a janela cobre. **0 = o exame inteiro.** */
uint16_t calChartsSpanMinutes(void);

/** Marcas de trecho invalido da janela corrente, para o teste. */
const uint8_t * calChartsViewBadForTest(void);

/** O espelho do arquivo (o timer de 500 ms) esta rodando? E um disparo dele,
 *  como o LVGL o faria. Para a bateria conferir que ele para ao sair da
 *  tela (R16-15). */
bool calChartsMirrorRunning(void);
void calChartsMirrorTickForTest(void);

void loadCalChartsScreen(calChartTile_t tile);

/* Atalhos com assinatura void(void), que e o que o tour e a pilha de
 * navegacao sabem chamar. */
void loadCalChartsGases(void);
void loadCalChartsMetab(void);
void loadCalChartsFiO2(void);
void loadCalChartsEnergy(void);

/** Rotulo do titulo, para o teste conferir que ele segue o tile. */
lv_obj_t * calChartsTitle(void);
lv_obj_t * calChartsEnergyLabel(void);
/** De quem e a curva na tela (AUD-CORE-APP-002). */
lv_obj_t * calChartsWhoLabel(void);

/** Array desenhado pelo grafico ampliado de gases (serie VO2), para o teste
 *  conferir que o espelhamento nao roda a serie. */
const int32_t * calChartsGasesArray(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALCHARTS_H_ */
