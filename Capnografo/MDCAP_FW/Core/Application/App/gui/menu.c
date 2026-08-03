/**
 * @file menu.c
 * @brief Implementation file for Screen menu module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen menu functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "menu.h"

#include "app.h"
#include "home.h"
#include "general.h"
#include "setAlarms.h"
#include "EtCO2.h"
#include "SpO2.h"
#include "monitor.h"


static lv_obj_t *wd_menuPage;
static lv_obj_t *lb_title;
static lv_obj_t *lb_dismiss;

static lv_obj_t *bt_setAlarms;
static lv_obj_t *lb_setAlarms;

static lv_obj_t *bt_sensorCO2;
static lv_obj_t *lb_sensorCO2;

static lv_obj_t *bt_sensorSpO2;
static lv_obj_t *lb_sensorSpO2;

static lv_obj_t *bt_stop;
static lv_obj_t *lb_stop;

static lv_obj_t *bt_onlyThis;
static lv_obj_t *lb_onlyThis;
static lv_obj_t *ic_onlyThis;

static lv_obj_t *bt_nextOccurrence;
static lv_obj_t *lb_nextOccurrence;
static lv_obj_t *ic_nextOccurrence;

static lv_obj_t *bt_5Minutes;
static lv_obj_t *lb_5Minutes;
static lv_obj_t *ic_5Minutes;

static lv_obj_t *bt_30Minutes;
static lv_obj_t *lb_30Minutes;
static lv_obj_t *ic_30Minutes;

static lv_obj_t *bt_back;
static lv_obj_t *lb_back;

static lv_group_t * menuPageGroup;

enum
{
    MENU,
    SET_ALARMS,
    SENSOR_CO2,
    SENSOR_SPO2,
    STOP_MONITORING,
    DISMISS_ALARM,
    ONLY_THIS,
    NEXT_OCCURRENCE,
    FIVE_MINUTES,
    THIRTY_MINUTES,
    BACK,
};

#define TR(ID) langMenu[ID][IDIOM]

/**
 * @brief Array of language-specific menu item strings.
 *
 * Contains translated strings for each menu item in different languages.
 */
const strLang_t langMenu[] = {
    {"Menu", /**< Portuguese: Menu */
     "Menu", /**< English: Menu */
     "Menú"}, /**< Spanish: Menú */

    {ICON_BELL " Definir Alarmes", /**< Portuguese: Set Alarms */
     ICON_BELL " Set Alarms", /**< English: Set Alarms */
     ICON_BELL " Configurar Alarmas"}, /**< Spanish: Set Alarms */

    {"Sensor CO2", /**< Portuguese: CO2 Sensor */
     "CO2 Sensor", /**< English: CO2 Sensor */
     "Sensor de CO2"}, /**< Spanish: CO2 Sensor */

    {"Sensor SpO2", /**< Portuguese: SpO2 Sensor */
     "SpO2 Sensor", /**< English: SpO2 Sensor */
     "Sensor de SpO2"}, /**< Spanish: SpO2 Sensor */

    {"Parar monitorização", /**< Portuguese: Stop Monitoring */
     "Stop Monitoring", /**< English: Stop Monitoring */
     "Detener Monitoreo"}, /**< Spanish: Stop Monitoring */

    {"Dispensar alarme", /**< Portuguese: Dismiss Alarm */
     "Dismiss Alarm", /**< English: Dismiss Alarm */
     "Descartar Alarma"}, /**< Spanish: Dismiss Alarm */

    { "Somente este", /**< Portuguese: Only This */
      "Only This", /**< English: Only This */
      "Solo Este"}, /**< Spanish: Only This */

    { "Próxima ocorrência", /**< Portuguese: Next Occurrence */
      "Next Occurrence", /**< English: Next Occurrence */
      "Próxima Ocurrencia"}, /**< Spanish: Next Occurrence */

    { "5 minutos", /**< Portuguese: 5 Minutes */
      "5 Minutes", /**< English: 5 Minutes */
      "5 Minutos"}, /**< Spanish: 5 Minutes */

    { "30 minutos", /**< Portuguese: 30 Minutes */
      "30 Minutes", /**< English: 30 Minutes */
      "30 Minutos"}, /**< Spanish: 30 Minutes */

    {"Voltar", /**< Portuguese: Back */
     "Back", /**< English: Back */
     "Volver"}, /**< Spanish: Back */
};

static void event_handler(lv_event_t * e);

/**
 * @brief Initializes the Screen menu module.
 *
 * This function initializes the Screen menu and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen menu.
 */
void menuInit()
{
    // Create and configure main page
    wd_menuPage = lv_obj_create(lv_scr_act());
    lv_obj_set_size(wd_menuPage, 800, 440);
    lv_obj_align(wd_menuPage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_style(wd_menuPage, &mainPageStyle, 0);

    lb_title = lv_label_create(wd_menuPage);
    lv_label_set_text(lb_title, TR(MENU));
    lv_label_set_size(lb_title, 40);
    lv_obj_set_pos(lb_title, 32, 0);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt, 0);
    lv_obj_add_style(lb_title, &TitleStyle, 0);

    lb_dismiss = lv_label_create(wd_menuPage);
    lv_label_set_text(lb_dismiss, TR(DISMISS_ALARM));
    lv_label_set_size(lb_dismiss, 40);
    lv_obj_set_pos(lb_dismiss, 460, 0);
    lv_obj_set_style_text_font(lb_dismiss, &lv_font_tt, 0);
    lv_obj_add_style(lb_dismiss, &TitleStyle, 0);
    lv_obj_set_style_text_color(lb_dismiss, lv_color_hex(0xFF2366) ,0);

    bt_setAlarms = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_setAlarms, 192, 38);
    lv_obj_set_pos(bt_setAlarms, 32, 100);
    lv_obj_add_style(bt_setAlarms, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_setAlarms, event_handler, LV_EVENT_RELEASED, NULL);

    lb_setAlarms = lv_label_create(bt_setAlarms);
    lv_obj_align(lb_setAlarms, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_setAlarms, TR(SET_ALARMS));

    bt_sensorCO2 = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_sensorCO2, 140, 38);
    lv_obj_set_pos(bt_sensorCO2, 32, 150);
    lv_obj_add_style(bt_sensorCO2, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_sensorCO2, event_handler, LV_EVENT_RELEASED, NULL);

    lb_sensorCO2 = lv_label_create(bt_sensorCO2);
    lv_obj_align(lb_sensorCO2, LV_ALIGN_LEFT_MID, 0, 0);
    lv_label_set_text(lb_sensorCO2, TR(SENSOR_CO2));

    bt_sensorSpO2 = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_sensorSpO2, 140, 38);
    lv_obj_set_pos(bt_sensorSpO2, 32, 200);
    lv_obj_add_style(bt_sensorSpO2, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_sensorSpO2, event_handler, LV_EVENT_RELEASED, NULL);

    lb_sensorSpO2 = lv_label_create(bt_sensorSpO2);
    lv_obj_align(lb_sensorSpO2, LV_ALIGN_LEFT_MID, 0, 0);
    lv_label_set_text(lb_sensorSpO2, TR(SENSOR_SPO2));

    bt_stop = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_stop, 194, 38);
    lv_obj_set_pos(bt_stop, 32, 350);
    lv_obj_add_style(bt_stop, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_stop, event_handler, LV_EVENT_RELEASED, NULL);

    lb_stop = lv_label_create(bt_stop);
    lv_obj_align(lb_stop, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_stop, TR(STOP_MONITORING));

    bt_onlyThis = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_onlyThis, 194, 38);
    lv_obj_set_pos(bt_onlyThis, 460, 100);
    lv_obj_add_style(bt_onlyThis, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_onlyThis, event_handler, LV_EVENT_RELEASED, NULL);

    lb_onlyThis = lv_label_create(bt_onlyThis);
    lv_obj_align(lb_onlyThis, LV_ALIGN_LEFT_MID, 20, 0);
    lv_label_set_text(lb_onlyThis, TR(ONLY_THIS));

    ic_onlyThis = lv_label_create(bt_onlyThis);
    lv_obj_align(ic_onlyThis, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(ic_onlyThis, ICON_BELL);

    bt_nextOccurrence = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_nextOccurrence, 210, 38);
    lv_obj_set_pos(bt_nextOccurrence, 460, 150);
    lv_obj_add_style(bt_nextOccurrence, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_nextOccurrence, event_handler, LV_EVENT_RELEASED, NULL);

    lb_nextOccurrence = lv_label_create(bt_nextOccurrence);
    lv_obj_align(lb_nextOccurrence, LV_ALIGN_LEFT_MID, 20, 0);
    lv_label_set_text(lb_nextOccurrence, TR(NEXT_OCCURRENCE));

    ic_nextOccurrence = lv_label_create(bt_nextOccurrence);
    lv_obj_align(ic_nextOccurrence, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(ic_nextOccurrence, ICON_BELL);


    bt_5Minutes = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_5Minutes, 140, 38);
    lv_obj_set_pos(bt_5Minutes, 460, 200);
    lv_obj_add_style(bt_5Minutes, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_5Minutes, event_handler, LV_EVENT_RELEASED, NULL);

    lb_5Minutes = lv_label_create(bt_5Minutes);
    lv_obj_align(lb_5Minutes, LV_ALIGN_LEFT_MID, 20, 0);
    lv_label_set_text(lb_5Minutes, TR(FIVE_MINUTES));

    ic_5Minutes = lv_label_create(bt_5Minutes);
    lv_obj_align(ic_5Minutes, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(ic_5Minutes, ICON_BELL);


    bt_30Minutes = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_30Minutes, 150, 38);
    lv_obj_set_pos(bt_30Minutes, 460, 250);
    lv_obj_add_style(bt_30Minutes, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_30Minutes, event_handler, LV_EVENT_RELEASED, NULL);

    lb_30Minutes = lv_label_create(bt_30Minutes);
    lv_obj_align(lb_30Minutes, LV_ALIGN_LEFT_MID, 20, 0);
    lv_label_set_text(lb_30Minutes, TR(THIRTY_MINUTES));

    ic_30Minutes = lv_label_create(bt_30Minutes);
    lv_obj_align(ic_30Minutes, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(ic_30Minutes, ICON_BELL);

    bt_back = lv_btn_create(wd_menuPage);
    lv_obj_set_size(bt_back, 140, 38);
    lv_obj_set_pos(bt_back, 460, 350);
    lv_obj_add_style(bt_back, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_back, event_handler, LV_EVENT_RELEASED, NULL);

    lb_back = lv_label_create(bt_back);
    lv_obj_align(lb_back, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_back, TR(BACK));

    menuPageGroup = lv_group_create();
    lv_group_add_obj(menuPageGroup, bt_setAlarms);
    lv_group_add_obj(menuPageGroup, bt_sensorCO2);
    lv_group_add_obj(menuPageGroup, bt_sensorSpO2);
    lv_group_add_obj(menuPageGroup, bt_stop);
    lv_group_add_obj(menuPageGroup, bt_onlyThis);
    lv_group_add_obj(menuPageGroup, bt_nextOccurrence);
    lv_group_add_obj(menuPageGroup, bt_5Minutes);
    lv_group_add_obj(menuPageGroup, bt_30Minutes);
    lv_group_add_obj(menuPageGroup, bt_back);
}


/**
 * @brief Event handler function for menu buttons.
 *
 * Handles button press events for menu navigation.
 * Hides the current menu page and loads corresponding screens based on button presses.
 *
 * @param e Pointer to the event object.
 */
void event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);  // Get the event code from the event object.
    lv_obj_t * obj = lv_event_get_target(e);      // Get the object that triggered the event.

    if(code != LV_EVENT_RELEASED) {
        return;  // Ignore events other than RELEASED.
    }

    // Handle events based on the object that triggered the event.
    if(obj == bt_setAlarms)
    {
        lv_obj_add_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);  // Hide the current menu page.
        loadAlarmScreen(); // Load the general settings screen.
    }
    else if(obj == bt_sensorCO2)
    {
        lv_obj_add_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);  // Hide the current menu page.
        loadEtCO2Screen();
    }
    else if(obj == bt_sensorSpO2)
    {
        lv_obj_add_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);  // Hide the current menu page.
        loadSpO2Screen();
    }
    else if(obj == bt_stop)
    {
        lv_obj_add_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);  // Hide the current menu page.
        loadHomeScreen();
    }
    else if(obj == bt_nextOccurrence)
    {
        if(mdcap.monitor.iginoreNextOccurrence == true)
        {
            mdcap.monitor.iginoreNextOccurrence = false;
            lv_label_set_text(ic_nextOccurrence, ICON_BELL);
        }
        else
        {
            mdcap.monitor.iginoreNextOccurrence = true;
            lv_label_set_text(ic_nextOccurrence, ICON_BELL_OFF_EMPTY);
        }
    }
    else if(obj == bt_onlyThis)
    {
        if(mdcap.monitor.iginoreOnlyThis == true)
        {
            mdcap.monitor.iginoreOnlyThis = false;
            lv_label_set_text(ic_onlyThis, ICON_BELL);
        }
        else
        {
            mdcap.monitor.iginoreOnlyThis = true;
            lv_label_set_text(ic_onlyThis, ICON_BELL_OFF_EMPTY);
        }
    }
    else if(obj == bt_5Minutes)
    {
        if(mdcap.monitor.iginore5Minutes == true)
        {
            mdcap.monitor.iginore5Minutes = false;
            mdcap.monitor.iginore5MinutesTimeOut = 0;
            lv_label_set_text(ic_5Minutes, ICON_BELL);
        }
        else
        {
            mdcap.monitor.iginore5Minutes = true;
            mdcap.monitor.iginore5MinutesTimeOut = lv_tick_get() + (5 /*min*/ * 60 /*sec*/ * 1000 /*miliSec*/);
            lv_label_set_text(ic_5Minutes, ICON_BELL_OFF_EMPTY);
        }
    }
    else if(obj == bt_30Minutes)
    {
        if(mdcap.monitor.iginore30Minutes == true)
        {
            mdcap.monitor.iginore30Minutes = false;

            lv_label_set_text(ic_30Minutes, ICON_BELL);
        }
        else
        {
            mdcap.monitor.iginore30Minutes = true;
            mdcap.monitor.iginore30MinutesTimeOut = lv_tick_get() + (30 /*min*/ * 60 /*sec*/ * 1000 /*miliSec*/);
            lv_label_set_text(ic_30Minutes, ICON_BELL_OFF_EMPTY);
        }
    }
    else if(obj == bt_back)
    {
        lv_obj_add_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);  // Hide the current menu page.
        loadMonitorScreen();  // Load the home screen.
    }
}


/**
 * @brief Loads and displays the menu screen.
 *
 * Sets up input device group for menu navigation, focuses on the general button,
 * and clears the hidden flag to make the menu screen visible.
 */
void loadMenuScreen()
{
    lv_indev_set_group(indev_keypad, menuPageGroup);  // Set input device group for menu navigation.
    lv_group_focus_obj(bt_setAlarms);                  // Focuses on the 'General' button initially.
    lv_obj_clear_flag(wd_menuPage, LV_OBJ_FLAG_HIDDEN);  // Makes the menu screen visible.

    if(mdcap.monitor.iginore5Minutes == false)
    {
        lv_label_set_text(ic_5Minutes, ICON_BELL);
    }
    else
    {
        lv_label_set_text(ic_5Minutes, ICON_BELL_OFF_EMPTY);
    }

    if(mdcap.monitor.iginore30Minutes == false)
    {
        lv_label_set_text(ic_30Minutes, ICON_BELL);
    }
    else
    {
        lv_label_set_text(ic_30Minutes, ICON_BELL_OFF_EMPTY);
    }

}

/**
 * @brief Translates and updates text labels on the menu screen widgets according to the selected language.
 *
 * Uses translation macros (TR) to set text on each label widget to their corresponding translated text
 * based on the current language setting.
 */
void menuTranslateWidgets()
{
    lv_label_set_text(lb_title, TR(MENU));
    lv_label_set_text(lb_dismiss, TR(DISMISS_ALARM));
    lv_label_set_text(lb_setAlarms, TR(SET_ALARMS));
    lv_label_set_text(lb_sensorCO2, TR(SENSOR_CO2));
    lv_label_set_text(lb_sensorSpO2, TR(SENSOR_SPO2));
    lv_label_set_text(lb_stop, TR(STOP_MONITORING));
    lv_label_set_text(lb_onlyThis, TR(ONLY_THIS));
    lv_label_set_text(lb_nextOccurrence, TR(NEXT_OCCURRENCE));
    lv_label_set_text(lb_5Minutes, TR(FIVE_MINUTES));
    lv_label_set_text(lb_30Minutes, TR(THIRTY_MINUTES));
    lv_label_set_text(lb_back, TR(BACK));
}
