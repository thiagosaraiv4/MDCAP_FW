/**
 * @file menu.h
 * @brief Header file for Screen Template module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Template using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef MENU_H
#define MENU_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void menuInit();
void loadMenuScreen();
void menuTranslateWidgets();

#ifdef __cplusplus
}
#endif

#endif // MENU_H
