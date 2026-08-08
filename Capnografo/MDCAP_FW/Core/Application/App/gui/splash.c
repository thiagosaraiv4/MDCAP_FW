/**
 * @file splash.c
 * @brief Implementation file for Splash Screen module.
 *
 * This file provides the implementation for initializing and managing
 * the Splash Screen functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "splash.h"
#include "app.h"
#include "calorimeter.h"
#include "testFlow.h"
#include "examFlow.h"
#include "examList.h"
#include "calSettings.h"
#include "home.h"
#include "monitor.h"
#include "newPatient.h"
#include "setAlarms.h"
#include "settings.h"
#include "splash.h"
#include "general.h"
#include "EtCO2.h"
#include "SpO2.h"
#include "menu.h"
#include <main.h>

LV_IMAGE_DECLARE(Logo);

uint32_t timeout = 0;

enum
{
    HOME_SCREEN_INIT,
    NEW_PATIENT_INIT,
    MONITOR_INIT,
    SETTINGS_INIT,
    SCREEN_GENERAL_INIT,
    SET_ALARMS_INIT,
    SCREEN_ETCO2_INIT,
    SCREEN_SPO2_INIT,
    MENU_INIT,
    CALORIMETER_INIT,
    PATIENT_SETUP_INIT,
    CALIBRATION_INIT,
    EXAM_FLOW_INIT,
    EXAM_LIST_INIT,
    CAL_SETTINGS_INIT
};

/**
 * @brief LVGL object representing the progress bar of the Splash Screen.
 */
static lv_obj_t * SplashBar;
static uint8_t initScreen = HOME_SCREEN_INIT;

/**
 * @brief LVGL object representing the main application page.
 */
lv_obj_t * wd_splashPage;

/**
 * @brief LVGL object representing the logo displayed on the Splash Screen.
 */
static lv_obj_t * mdcapLogo;

/**
 * @brief Task function for the Splash Screen.
 *
 * This function is intended to be called periodically by an LVGL timer.
 * It handles the logic and updates for the Splash Screen, including
 * the progress bar and logo display.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
static void SplashTask(lv_timer_t * timer);

/**
 * @brief Initializes the Splash Screen module.
 *
 * This function initializes the Splash Screen by creating and setting up
 * the progress bar and logo display. It also starts an LVGL timer to periodically
 * update the Splash Screen.
 *
 * @note This function should be called once before showing the Splash Screen.
 */
void SplashInit()
{
    // Create and configure main page
    wd_splashPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_splashPage, 800, 440);
    lv_obj_align(wd_splashPage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_style(wd_splashPage, &mainPageStyle, 0);

    // Create and set up the title text display ("HANDMET HOSPITAL")
    mdcapLogo = lv_label_create(wd_splashPage);
    lv_label_set_text(mdcapLogo, "HANDMET HOSPITAL");
    lv_obj_set_style_text_font(mdcapLogo, &lv_font_tt, 0);
    lv_obj_set_style_text_color(mdcapLogo, lv_color_white(), 0);
    lv_obj_align(mdcapLogo, LV_ALIGN_CENTER, 0, -20);

    // Create and set up the progress bar
    SplashBar = lv_bar_create(wd_splashPage);
    lv_obj_align(SplashBar, LV_ALIGN_CENTER, 0, 60);

    // Create an LVGL timer to periodically update the Splash Screen
    lv_timer_create(SplashTask, 20, NULL);

    resetSettings();

}

/**
 * @brief Task function for the Splash Screen.
 *
 * This function is called periodically by an LVGL timer.
 * It updates the progress bar and checks if the progress bar value
 * has reached 100%. If so, it stops the timer, deletes the Splash Screen objects,
 * and sends a close event to indicate that the Splash Screen is done.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
void SplashTask(lv_timer_t * timer)
{
    // Increment the progress bar value

    if(timeout == 0)
    {
        timeout = lv_tick_get();
        if(timeout == 0) timeout = 1; /* garante que timeout != 0 na próxima iteração */
        beep(true);
    }
    else if(timeout > 0)
    {
        beep(false);
    }

    /* DIAGNÓSTICO: Atualiza a barra ANTES de chamar a função init.
     * Se a barra parar em N*10%, sabemos que a N-ésima init trava. */
    lv_bar_set_value(SplashBar, (initScreen + 1) * 10, LV_ANIM_OFF);

    switch (initScreen)
    {
    case HOME_SCREEN_INIT:      homeScreenInit();   break;
    case NEW_PATIENT_INIT:      newPatientInit();   break;
    case MONITOR_INIT:          monitorInit();      break;
    case SETTINGS_INIT:         settingsInit();     break;
    case SCREEN_GENERAL_INIT:   screenGeneralInit();break;
    case SET_ALARMS_INIT:       setAlarmsInit();    break;
    case SCREEN_ETCO2_INIT:     ScreenEtCO2Init();  break;
    case SCREEN_SPO2_INIT:      ScreenSpO2Init();   break;
    case MENU_INIT:             menuInit();         break;
    case CALORIMETER_INIT:      calorimeterInit();  break;
    case PATIENT_SETUP_INIT:    patientSetupInit(); break;
    case CALIBRATION_INIT:      calibrationInit();  break;
    case EXAM_FLOW_INIT:        examFlowInit();     break;
    case EXAM_LIST_INIT:        examListInit();     break;
    case CAL_SETTINGS_INIT:     calSettingsInit();  break;
    default: break;
    }

    initScreen++;

    // Check if all screens initialized (MENU_INIT is the last = 8, so initScreen becomes 9)
    if(initScreen > CAL_SETTINGS_INIT)
    {
        lv_bar_set_value(SplashBar, 100, LV_ANIM_OFF);

        // Pause and delete the timer
        lv_timer_pause(timer);
        lv_timer_del(timer);
        beep(false);
        // Delete the Splash Screen container and all its children
        if(wd_splashPage) {
            lv_obj_del(wd_splashPage);
            wd_splashPage = NULL;
        }
        loadHomeScreen();
    }
}
