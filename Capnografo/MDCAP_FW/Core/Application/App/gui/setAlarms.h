/**
 * @file setAlarms.h
 * @brief Header file for Screen Template module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Template using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef SETALARMS_H
#define SETALARMS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void setAlarmsInit();
void loadAlarmScreen();
void setAlarmsTranslateWidgets();

#ifdef __cplusplus
}
#endif

#endif // SETALARMS_H
