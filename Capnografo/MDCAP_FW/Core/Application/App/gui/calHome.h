/**
 * @file calHome.h
 * @brief Tela inicial do calorimetro.
 */

#ifndef APPLICATION_APP_GUI_CALHOME_H_
#define APPLICATION_APP_GUI_CALHOME_H_

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * wd_calHomePage;

void calHomeInit(void);
void loadCalHomeScreen(void);
void calHomeTranslateWidgets(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALHOME_H_ */
