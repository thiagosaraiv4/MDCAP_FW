/**
 * @file calCalib.h
 * @brief Tela de fatores de calibracao dos analisadores.
 */

#ifndef APPLICATION_APP_GUI_CALCALIB_H_
#define APPLICATION_APP_GUI_CALCALIB_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calCalibPage;

void calCalibInit(void);
void calCalibTranslateWidgets(void);
void loadCalCalibScreen(void);

/* Para o teste de navegacao. */
lv_obj_t * calCalibResultLabel(void);
lv_obj_t * calCalibLastLabel(void);
lv_obj_t * calCalibDefaultsButton(void);
lv_obj_t * calCalibConfirmPanel(void);
lv_obj_t * calCalibConfirmText(void);
lv_obj_t * calCalibConfirmNo(void);
lv_obj_t * calCalibConfirmYes(void);
lv_obj_t * calCalibRowValue(uint32_t i);
lv_obj_t * calCalibRefO2Minus(void);
lv_obj_t * calCalibRefO2Plus(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALCALIB_H_ */
