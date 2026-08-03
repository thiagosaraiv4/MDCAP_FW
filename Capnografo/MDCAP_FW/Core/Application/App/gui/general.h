/**
 * @file screenGenaral.h
 * @brief Header file for Screen Genaral module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Genaral using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef SCREENGENERAL_H
#define SCREENGENERAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void screenGeneralInit();
void loadGeneralScreen();

void generaltranslateWidgets();


#ifdef __cplusplus
}
#endif

#endif // SCREENGENERAL_H
