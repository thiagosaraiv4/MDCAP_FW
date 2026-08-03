/**
 * @file screenSpO2.h
 * @brief Header file for Screen SpO2 module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen SpO2 using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef SCREENSPO2_H
#define SCREENSPO2_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void ScreenSpO2Init();
void loadSpO2Screen();
void SpO2translateWidgets();

#ifdef __cplusplus
}
#endif

#endif // SCREENSPO2_H
