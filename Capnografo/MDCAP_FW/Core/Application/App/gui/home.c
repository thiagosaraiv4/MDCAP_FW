/**
 * @file homeScreen.c
 * @brief Implementation file for Screen home module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen home functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "home.h"

#include "app.h"
#include "newPatient.h"
#include "monitor.h"
#include "settings.h"

lv_obj_t *wd_homePage;
static lv_obj_t *lb_title;

static lv_obj_t *bt_newPatient;
static lv_obj_t *lb_newPatient;

static lv_obj_t *bt_goToMonitoring;
static lv_obj_t *lb_goToMonitoring;

static lv_obj_t *bt_settings;
static lv_obj_t *lb_settings;

static lv_obj_t *wd_state;
static lv_obj_t *lb_state;
static lv_obj_t *lb_version;
static lv_obj_t *ic_state;

//static lv_obj_t *bt_calibration;

static lv_group_t * homePageGroup;

/**
 * @brief Event handler function for handling GUI events.
 *
 * @param e Pointer to the event structure.
 */
static void event_handler(lv_event_t *e);

/**
 * @brief Enumeration defining different text IDs for localization.
 */
enum
{
    WELCOME,
    NEW_PATIENT,
    MONITORING,
    SETTINGS,
    STATUS,
    VERSION,
};

/**
 * @brief Macro to fetch translated text based on ID and language.
 *
 * @param ID ID of the text to fetch.
 * @return Translated text corresponding to the ID and language.
 */
#define TR(ID) langHome[ID][IDIOM]

/**
 * @brief Structure containing translated strings for different IDs.
 */
const strLang_t langHome[] = {
    {"Bem vindo ao Handmet Hospital", // WELCOME
     "Welcome to Handmet Hospital",   // WELCOME
     "Bienvenido a Handmet Hospital"},// WELCOME

    {ICON_USER "   Novo paciente",   // NEW_PATIENT
     ICON_USER "   New patient",     // NEW_PATIENT
     ICON_USER "   Nuevo paciente"}, // NEW_PATIENT

    {ICON_HEARTBEAT  "   Retomar monitorização",  // MONITORING
     ICON_HEARTBEAT  "   Resume monitoring",     // MONITORING
     ICON_HEARTBEAT  "   Reanudar el supervisión"}, // MONITORING

    {ICON_COG "   Configurações",    // SETTINGS
     ICON_COG "   Settings",         // SETTINGS
     ICON_COG "   Ajustes"},         // SETTINGS

    {"Estado: Pronto",               // STATUS
     "Status: Ready",                // STATUS
     "Estado: Listo"},               // STATUS

    {"Versão 1.0",                  // VERSION
     "Version 1.0",                 // VERSION
     "Versión 1.0"},                // VERSION
};


/**
 * @brief Initializes the Screen home module.
 *
 * This function initializes the Screen home and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen home.
 */
void homeScreenInit()
{
    // Create and configure main page
    wd_homePage = lv_obj_create(lv_scr_act());
    lv_obj_set_size(wd_homePage, 800, 440);
    lv_obj_align(wd_homePage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_homePage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_style(wd_homePage, &mainPageStyle, 0);

    lb_title = lv_label_create(wd_homePage);
    lv_label_set_text(lb_title, TR(WELCOME));
    lv_label_set_size(lb_title, 40);
    lv_obj_set_pos(lb_title, 64, 8);
    lv_obj_add_style(lb_title, &TitleStyle, 0);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt, 0);

    bt_newPatient = lv_btn_create(wd_homePage);
    lv_obj_set_size(bt_newPatient, 192, 38);
    lv_obj_set_pos(bt_newPatient, 64, 113);
    lv_obj_add_style(bt_newPatient, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_newPatient, event_handler, LV_EVENT_RELEASED, NULL);

    lb_newPatient = lv_label_create(bt_newPatient);
    lv_obj_align(lb_newPatient, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_newPatient, TR(NEW_PATIENT));

    bt_goToMonitoring = lv_btn_create(wd_homePage);
    lv_obj_set_size(bt_goToMonitoring, 255, 38);
    lv_obj_set_pos(bt_goToMonitoring, 64, 177);
    lv_obj_add_style(bt_goToMonitoring, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_goToMonitoring, event_handler, LV_EVENT_RELEASED, NULL);

    lb_goToMonitoring = lv_label_create(bt_goToMonitoring);
    lv_obj_align(lb_goToMonitoring, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_goToMonitoring, TR(MONITORING));

    bt_settings = lv_btn_create(wd_homePage);
    lv_obj_set_size(bt_settings, 194, 38);
    lv_obj_set_pos(bt_settings, 64, 241);
    lv_obj_add_style(bt_settings, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_settings, event_handler, LV_EVENT_RELEASED, NULL);


    lb_settings = lv_label_create(bt_settings);
    lv_obj_align(lb_settings, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_settings, TR(SETTINGS));

    wd_state = lv_obj_create(wd_homePage);
    lv_obj_set_size(wd_state, 200, 60);
    lv_obj_set_pos(wd_state, 551, 325);
    lv_obj_clear_flag(wd_state, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_style(wd_state, &statePageStyle, 0);

    ic_state = lv_label_create(wd_state);
    lv_obj_align(ic_state, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_size(ic_state, 30);
    lv_label_set_text(ic_state, ICON_OK_CIRCLED);

    lb_state = lv_label_create(wd_state);
    lv_obj_align(lb_state, LV_ALIGN_LEFT_MID, 30, -10);
    lv_label_set_size(lb_state, 16);
    lv_label_set_text(lb_state, TR(STATUS));

    lb_version = lv_label_create(wd_state);
    lv_obj_align(lb_version, LV_ALIGN_LEFT_MID, 30, 10);
    lv_label_set_size(lb_version, 16);
    lv_label_set_text(lb_version, TR(VERSION));

    homePageGroup = lv_group_create();

    lv_group_add_obj(homePageGroup, bt_newPatient);
    lv_group_add_obj(homePageGroup, bt_goToMonitoring);
    lv_group_add_obj(homePageGroup, bt_settings);
    lv_group_focus_obj(bt_newPatient);
}

/**
 * @brief Event handler function for handling GUI events.
 *
 * This function processes events triggered by GUI objects.
 * It checks the event code and performs actions based on the event target.
 *
 * @param e Pointer to the event structure containing event data.
 */
void event_handler(lv_event_t *e)
{
    // Retrieve the event code
    lv_event_code_t code = lv_event_get_code(e);

    // Check if the event is a release event; if not, exit
    if (code != LV_EVENT_RELEASED)
        return;

    // Handle different event targets
    if (e->target == bt_newPatient)
    {
        // Hide the home page
        lv_obj_add_flag(wd_homePage, LV_OBJ_FLAG_HIDDEN);

        // Load the new patient screen
        loadNewPatientScreen();
    }
    else if (e->target == bt_goToMonitoring)
    {
        // Hide the home page
        lv_obj_add_flag(wd_homePage, LV_OBJ_FLAG_HIDDEN);

        // Load the monitoring screen
        loadMonitorScreen();
    }
    else if (e->target == bt_settings)
    {
        // Hide the home page
        lv_obj_add_flag(wd_homePage, LV_OBJ_FLAG_HIDDEN);

        // Load the settings screen
        loadSettingsScreen();
    }
}

/**
 * @brief Loads and displays the home screen.
 *
 * This function sets the input device group to the home page group
 * and clears the hidden flag of the home page widget, making it visible.
 *
 * @note This function assumes the existence of global variables:
 *       - `indev_keypad`: LVGL input device used for interaction.
 *       - `homePageGroup`: LVGL group containing objects on the home page.
 */
void loadHomeScreen()
{
    // Set the input device group to the home page group
    lv_indev_set_group(indev_keypad, homePageGroup);

    // Clear the hidden flag of the home page widget to make it visible
    lv_obj_clear_flag(wd_homePage, LV_OBJ_FLAG_HIDDEN);
}

/**
 * @brief Translates text on the home screen widgets according to the selected language.
 *
 * This function updates the text labels on various widgets of the home screen,
 * such as titles and buttons, based on the current language settings.
 *
 * @note This function assumes the existence of global variables:
 *       - `lb_title`: LVGL label widget for the title.
 *       - `lb_newPatient`, `lb_goToMonitoring`, `lb_settings`, `lb_state`, `lb_version`:
 *         LVGL label widgets for different buttons or labels on the home screen.
 *       - `TR()`: Macro/function for translating text based on language identifiers.
 */
void homeTranslateWidgets()
{
    // Update the title label with translated text
    lv_label_set_text(lb_title, TR(WELCOME));

    // Update the labels for specific buttons or widgets
    lv_label_set_text(lb_newPatient, TR(NEW_PATIENT));
    lv_label_set_text(lb_goToMonitoring, TR(MONITORING));
    lv_label_set_text(lb_settings, TR(SETTINGS));
    lv_label_set_text(lb_state, TR(STATUS));
    lv_label_set_text(lb_version, TR(VERSION));
}
