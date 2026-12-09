/**
 * @file screenTemplate.c
 * @brief Implementation file for Screen Template module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen Template functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "screenTemplate.h"

#include "app.h"

/**
 * @brief Initializes the Screen Template module.
 *
 * This function initializes the Screen Template and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen Template.
 */
void ScreenTemplateInit(void)
{
    /* Sem tarefa periodica: o modelo nao precisa de uma (MISRA 2.2 e Dir 4.4, 08/12/2026). */
}
