/**
 * @file screenGenaral.h
 * @brief Header file for Screen Genaral module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Genaral using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef SCREENGENERAL_H
#define SCREENGENERAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/** Pagina desta tela. As demais telas exportam a sua; esta nao exportava, e o
 *  teste de navegacao precisa saber se ela esta visivel. */
extern lv_obj_t * wd_general;

void screenGeneralInit(void);
void loadGeneralScreen(void);

/** Reescreve os textos desta tela no idioma corrente. Chamada por
 *  i18nRetranslateAll(). */
void generalTranslateWidgets(void);

/* Para o teste de navegacao: ajustar o relogio pela tela precisa MUDAR o
 * relogio, e isso nao tinha como ser conferido de fora. */
lv_obj_t * generalRollerHour(void);
lv_obj_t * generalRollerMin(void);
lv_obj_t * generalRollerSec(void);
lv_obj_t * generalRollerMonth(void);
lv_obj_t * generalRollerYear(void);

/** O seletor de DIA. O teste precisa ver quantas opcoes ele oferece: a
 *  garantia nao e so que o RTC recebe data valida, e que a tela nunca chega a
 *  oferecer uma invalida. */
lv_obj_t * generalRollerDay(void);
lv_obj_t * generalTitleLabel(void);

/** O dropdown de formato de hora, para o teste conferir que ele reflete o
 *  MODELO. Ele abria no indice zero — "12 horas" — com o aparelho em HH_24. */
lv_obj_t * generalHourFormatDropdown(void);
/** O seletor de tema, para a bateria exercitar o caminho real do widget. */
lv_obj_t * generalThemeDropdown(void);
/** O seletor de idioma: a bateria confere que escolher ja grava (25/11/2026). */
lv_obj_t * generalIdiomDropdown(void);

void generaltranslateWidgets(void);


#ifdef __cplusplus
}
#endif

#endif // SCREENGENERAL_H
