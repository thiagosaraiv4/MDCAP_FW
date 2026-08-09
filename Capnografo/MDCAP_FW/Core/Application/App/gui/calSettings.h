/**
 * @file calSettings.h
 * @brief Tela de configuracoes do calorimetro (SW05).
 *
 * Substitui a settings.c herdada do capnografo, que oferecia ajustes de EtCO2
 * e SpO2 que este produto nao tem. Aqui ficam so os ajustes que mudam o
 * comportamento do exame ou do aparelho.
 */

#ifndef APPLICATION_APP_GUI_CALSETTINGS_H_
#define APPLICATION_APP_GUI_CALSETTINGS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calSettingsPage;

void calSettingsInit(void);
void loadCalSettingsScreen(void);
void calSettingsTranslateWidgets(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALSETTINGS_H_ */
