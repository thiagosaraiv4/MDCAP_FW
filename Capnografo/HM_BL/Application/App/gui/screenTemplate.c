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
 * @brief Task function for Screen Template.
 *
 * This function is intended to be called periodically by an LVGL timer.
 * It handles the logic and updates for the Screen Template.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
static void screenTemplateTask(lv_timer_t * timer);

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
    // Uncomment the following line to create an LVGL timer for the screenTemplateTask
    // lv_timer_create(screenTemplateTask, 100, NULL);
}

/**
 * @brief Task function for Screen Template.
 *
 * This function is intended to be called periodically by an LVGL timer.
 * Currently, it is an empty function and can be filled with the necessary logic
 * to update the Screen Template.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
static void screenTemplateTask(lv_timer_t * timer)
{
    // Implement the logic for the Screen Template task here
}
