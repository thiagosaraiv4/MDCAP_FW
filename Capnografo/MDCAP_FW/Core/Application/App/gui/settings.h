/**
 * @file settings.h
 * @brief Header file for Screen Template module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Template using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void settingsInit();
void loadSettingsScreen();
void resetSettings();
void settingsTranslateWidgets();


#ifdef __cplusplus
}
#endif

#endif // SETTINGS_H
