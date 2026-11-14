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

/* Para o teste de navegacao. Os tres destinos desta tela precisam de caso
 * proprio: botao coberto por outro nao aparece em compilacao nem em captura. */
lv_obj_t * calSettingsDateButton(void);
lv_obj_t * calSettingsCalibButton(void);
lv_obj_t * calSettingsSvcButton(void);
lv_obj_t * calSettingsPredDropdown(void);
/** O slider de brilho, para a bateria conferir que ele chega ao painel. */
lv_obj_t * calSettingsBrightSlider(void);
void calSettingsTranslateWidgets(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALSETTINGS_H_ */
