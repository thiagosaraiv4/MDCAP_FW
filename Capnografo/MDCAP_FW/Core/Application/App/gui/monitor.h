/**
 * @file monitor.h
 * @brief Header file for Screen Template module.
 *
 * This header file provides declarations for initializing and managing
 * the Screen Template using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef MONITOR_H
#define MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

enum
{
//  TAB_1,
//  TAB_2,
//  TAB_3,
//  TAB_4,
//  TAB_5,
//  TAB_6,
    TAB_7, /**< Calorimetria - Visualização Numérica */
    TAB_8, /**< Calorimetria - Visualização Gráfica (tempo real) */
    TAB_9, /**< Calorimetria - Tendências (longa duração, 24h) */
    TAB_10, /**< Calorimetria - Curto prazo (10s/ponto, últimos 30min) */
    TAB_11, /**< Estilo Q-NRG "Actual": 2 gráficos à esquerda + grade 2x4 à direita */
    TAB_12, /**< Estilo Q-NRG compacto: 1 gráfico alto + grade 3 colunas */
    _NUM_TAB_
};

typedef struct
{
    lv_obj_t *widget;
    lv_obj_t *title;
    lv_obj_t *value;
    lv_obj_t *icon;
    lv_obj_t *alarm;
    lv_obj_t *info;
    lv_obj_t *unit;
    lv_obj_t *bar;
    lv_obj_t *chart;
    lv_obj_t *chartInfo;
    lv_chart_series_t * serie;
    lv_chart_series_t * serie2; /**< Second series, used by dual-line charts (e.g. VO2+VCO2). */
    bool alarmOn;
}monitorCard_t;

typedef struct
{
    char strAlarm[32];
    int16_t alarmMin;
    int16_t alarmMax;
    char strInfo[16];
    float infoVal;
    char strValue[8];
    float value;
    uint8_t decimals; /**< Casas decimais na formatação de strValue (0 p/ EtCO2/SpO2/FR/PR/REE/VO2/VCO2, 2 p/ RQ/FiO2/FeO2/FeCO2). */
}cardValues_t;

typedef struct
{
    char *title;
    char *icon;
    char *unit;
    lv_color_t color;
    cardValues_t value;
}cardParams_t;

void monitorInit();
void loadMonitorScreen();
void monitorTranslateWidgets();

#ifdef __cplusplus
}
#endif

#endif // MONITOR_H
