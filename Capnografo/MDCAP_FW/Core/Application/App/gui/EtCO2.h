/**
 * @file screenEtCO2.h
 * @brief Header file for Screen EtCO2 module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen EtCO2 using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef SCREENETCO2_H
#define SCREENETCO2_H

#ifdef __cplusplus
extern "C" {
#endif

void ScreenEtCO2Init();

void loadEtCO2Screen();

void EtCO2translateWidgets();

#ifdef __cplusplus
}
#endif

#endif // SCREENETCO2_H
