/**
 * @file calResults.h
 * @brief Tela de resultado do exame: intervalo de media e melhores 5 minutos.
 */

#ifndef APPLICATION_APP_GUI_CALRESULTS_H_
#define APPLICATION_APP_GUI_CALRESULTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calResultsPage;

void calResultsInit(void);
void calResultsTranslateWidgets(void);
/** "Nome · data hora" do exame, como o resultado mostra, cabendo em `width` px
 * na `font`: encurta o nome, nunca a data. Falso sem cabecalho. */
bool calResultsWhoFit(uint32_t id, char * out, size_t n, const lv_font_t * font, int32_t width);

/** Abre com o exame `id`. */
void loadCalResultsScreenFor(uint32_t id);

/** Abre com o ultimo exame gravado. Assinatura void(void) para o tour e para a
 *  pilha de navegacao. */
void loadCalResultsScreen(void);

/* Para o teste de navegacao. */
lv_obj_t * calResultsBestButton(void);
/** Redesenha a tela depois de o teste mexer na janela por fora. */
void refreshResultsForTest(void);

/** Rotulo do "Inicio", que carrega o passo entre parenteses. */
lv_obj_t * calResultsStartCaption(void);
lv_obj_t * calResultsStartMinus(void);
lv_obj_t * calResultsStartPlus(void);
lv_obj_t * calResultsEndMinus(void);
lv_obj_t * calResultsEndPlus(void);
lv_obj_t * calResultsReeLabel(void);
lv_obj_t * calResultsWindowLabel(void);

/** Rotulo do botao ("Melhores N min") e a linha de qualidade, que tambem traz
 *  o aviso de exame curto demais. Expostos porque o NUMERO nos dois passou a
 *  vir do ajuste, e ler o texto e o que prova que ele acompanha. */
lv_obj_t * calResultsBestLabel(void);
lv_obj_t * calResultsQualityLabel(void);

/** De quem e o exame e quando comecou, na linha do titulo (R16-06); o numero
 *  de cada celula (0 REE, 1 RQ, 2 VO2, 3 VCO2) e a linha do "% do predito". */
lv_obj_t * calResultsWhoLabel(void);
/** A composicao do intervalo (GORD, CARB e PROT) e o botao do nitrogenio
 *  urinario (D-20). */
lv_obj_t * calResultsCompLabel(void);
lv_obj_t * calResultsNitroButton(void);
lv_obj_t * calResultsTrendsButton(void);
/** A curva do resultado nao tem ponto nenhum? */
bool calResultsChartEmpty(void);
lv_obj_t * calResultsCellValue(uint32_t i);
lv_obj_t * calResultsPredLabel(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALRESULTS_H_ */
