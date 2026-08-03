/**
 * @file homeScreen.h
 * @brief Header file for Screen Template module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Template using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef HOMESCREEN_H
#define HOMESCREEN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t *wd_homePage;


void homeScreenInit();

void loadHomeScreen();
void homeTranslateWidgets();


#ifdef __cplusplus
}
#endif

#endif // HOMESCREEN_H
