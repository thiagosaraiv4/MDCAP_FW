/**
 * @file newPatient.h
 * @brief Header file for Screen Template module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Template using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef NEWPATIENT_H
#define NEWPATIENT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void newPatientInit();
void loadNewPatientScreen();
void newPatientTranslateWidgets();

#ifdef __cplusplus
}
#endif

#endif // NEWPATIENT_H
