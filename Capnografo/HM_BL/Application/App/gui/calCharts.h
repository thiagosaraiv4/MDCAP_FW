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

/**
 * Se a gravacao que a tela seguia foi desfeita (o "Repetir" que o MAG recusou),
 * volta ao exame da monitoracao e redesenha na hora (PEN-127). O espelho de
 * 500 ms faz o mesmo sozinho; quem devolve o exame chama isto para a tela nao
 * mostrar o desfeito nem por meio segundo. Sem efeito em qualquer outro caso.
 */
void calChartsSegueMonitoracao(void);

/** Quantas amostras atras do agora a janela esta. 0 = ao vivo. */
uint32_t calChartsViewBack(void);

/** Arrasta a janela `dxPixels` a partir da posicao atual. Positivo = passado. */
void calChartsPanForTest(int32_t dxPixels);

lv_obj_t * calChartsLiveButton(void);
/** A tela mostra o exame que a monitoracao esta gravando agora (ou o buffer ao vivo)? */
bool calChartsViewIsLive(void);
lv_obj_t * calChartsGasesChart(void);
lv_obj_t * calChartsSpanButton(void);

/** Minutos que a janela cobre. **0 = o exame inteiro.** */
uint16_t calChartsSpanMinutes(void);
/** Teste: texto do botao (0) e das legendas de janela dos gases (1) e da FiO2 (2). */
const char * calChartsSpanText(int qual);

/** Marcas de trecho invalido da janela corrente, para o teste. */
const uint8_t * calChartsViewBadForTest(void);

/** O espelho do arquivo (o timer de 500 ms) esta rodando? E um disparo dele,
 *  como o LVGL o faria. Para a bateria conferir que ele para ao sair da
 *  tela (R16-15). */
bool calChartsMirrorRunning(void);
void calChartsMirrorTickForTest(void);

/** As escalas fixas que, na primeira abertura da tela, viram imagem (VO2, RQ,
 *  EE e FiO2; a da energia fica de fora), e a imagem de cada uma, ou NULL se
 *  ainda nao foi feita ou nao coube. O tileview, para conferir que nao rola na
 *  horizontal nem os tiles viram rolaveis. Para a bateria. */
uint32_t   calChartsScaleCount(void);
lv_obj_t * calChartsScale(uint32_t i);
lv_obj_t * calChartsScaleImage(uint32_t i);
lv_obj_t * calChartsTileview(void);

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
/** Array desenhado do RQ (x100), para o teste do arredondamento (PEN-124). */
const int32_t * calChartsRqArray(void);
/** Topo da escala da energia em kcal, para o teste do eixo (PEN-118). */
int32_t calChartsEnergyScaleTop(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALCHARTS_H_ */
