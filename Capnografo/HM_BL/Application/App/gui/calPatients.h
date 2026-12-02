/**
 * @file calPatients.h
 * @brief Busca de paciente no arquivo.
 */

#ifndef APPLICATION_APP_GUI_CALPATIENTS_H_
#define APPLICATION_APP_GUI_CALPATIENTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calPatientsPage;

void calPatientsInit(void);
void calPatientsTranslateWidgets(void);
void loadCalPatientsScreen(void);

/* Para o teste de navegacao. */
lv_obj_t * calPatientsRow(uint32_t i);
lv_obj_t * calPatientsRowLabel(uint32_t i);
lv_obj_t * calPatientsFilter(void);
lv_obj_t * calPatientsBackButton(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALPATIENTS_H_ */
