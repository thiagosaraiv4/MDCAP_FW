/**
 * @file settings.c
 * @brief Implementation file for Screen settings module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen settings functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "settings.h"

#include "app.h"
#include "home.h"
#include "general.h"
#include "setAlarms.h"
#include "SpO2.h"
#include "EtCO2.h"



static lv_obj_t *wd_settingsPage;
static lv_obj_t *lb_title;

static lv_obj_t *bt_general;
static lv_obj_t *lb_general;

static lv_obj_t *bt_sensorCO2;
static lv_obj_t *lb_sensorCO2;

static lv_obj_t *bt_sensorSpO2;
static lv_obj_t *lb_sensorSpO2;

static lv_obj_t *bt_alarms;
static lv_obj_t *lb_alarms;

static lv_obj_t *bt_autoZero;
static lv_obj_t *lb_autoZero;

static lv_obj_t *bt_servico;
static lv_obj_t *lb_servico;

static lv_obj_t *bt_back;
static lv_obj_t *lb_back;

static lv_group_t * settingsPageGroup;

/**
 * @brief Enum for SpO2 page elements.
 */
enum
{
    SETTINGS,
    GENERAL,
    CO2_SENSOR,
    SPO2_SENSOR,
    ALARMS,
    AUTO_ZERO,
    SERVICE,
    BACK
};

/**
 * @brief Macro for translating SpO2 page text.
 *
 * @param ID Identifier for the text.
 */
#define TR(ID) settingsMenu[ID][IDIOM]

/**
 * @brief Array of strings for SpO2 page text translations.
 */
const strLang_t settingsMenu[] = {
    {
        "Configurações",  /**< Settings: Portuguese */
        "Settings",       /**< Settings: English */
        "Ajustes"         /**< Settings: Spanish */
    },
    {
        "Geral",          /**< General: Portuguese */
        "General",        /**< General: English */
        "General"         /**< General: Spanish */
    },
    {
        "Sensor CO2",     /**< CO2 Sensor: Portuguese */
        "CO2 Sensor",     /**< CO2 Sensor: English */
        "Sensor de CO2"   /**< CO2 Sensor: Spanish */
    },
    {
        "Sensor SpO2",    /**< SpO2 Sensor: Portuguese */
        "SpO2 Sensor",    /**< SpO2 Sensor: English */
        "Sensor SpO2"     /**< SpO2 Sensor: Spanish */
    },
    {
        "Alarmes",        /**< Alarms: Portuguese */
        "Alarms",         /**< Alarms: English */
        "Alarmas"         /**< Alarms: Spanish */
    },
    {
        "Auto zero",      /**< Auto Zero: Portuguese */
        "Auto Zero",      /**< Auto Zero: English */
        "Cero Automático" /**< Auto Zero: Spanish */
    },
    {
        "Serviço",        /**< Service: Portuguese */
        "Service",        /**< Service: English */
        "Servicio"        /**< Service: Spanish */
    },
    {
        "Voltar",         /**< Back: Portuguese */
        "Back",           /**< Back: English */
        "Volver"          /**< Back: Spanish */
    }
};


static void event_handler(lv_event_t * e);

/**
 * @brief Initializes the Screen settings module.
 *
 * This function initializes the Screen settings and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen settings.
 */
void settingsInit()
{
    // Create and configure main page
    wd_settingsPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_settingsPage, 800, 440);
    lv_obj_align(wd_settingsPage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_style(wd_settingsPage, &mainPageStyle, 0);

    // Create title label and set its text and style
    lb_title = lv_label_create(wd_settingsPage);
    lv_label_set_text(lb_title, TR(SETTINGS)); /**< Set title text to "Configurações" in Portuguese */
    lv_obj_set_pos(lb_title, 32, 0);
    lv_obj_add_style(lb_title, &TitleStyle, 0);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt, 0);

    // Create "General" button and set its properties
    bt_general = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_general, 192, 38);
    lv_obj_set_pos(bt_general, 32, 100);
    lv_obj_add_style(bt_general, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_general, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "General" button and set its text
    lb_general = lv_label_create(bt_general);
    lv_obj_align(lb_general, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_general, TR(GENERAL)); /**< Set label text to "Geral" in Portuguese */

    // Create "CO2 Sensor" button and set its properties
    bt_sensorCO2 = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_sensorCO2, 194, 38);
    lv_obj_set_pos(bt_sensorCO2, 32, 150);
    lv_obj_add_style(bt_sensorCO2, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_sensorCO2, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "CO2 Sensor" button and set its text
    lb_sensorCO2 = lv_label_create(bt_sensorCO2);
    lv_obj_align(lb_sensorCO2, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_sensorCO2, TR(CO2_SENSOR)); /**< Set label text to "Sensor CO2" in Portuguese */

    // Create "SpO2 Sensor" button and set its properties
    bt_sensorSpO2 = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_sensorSpO2, 194, 38);
    lv_obj_set_pos(bt_sensorSpO2, 32, 200);
    lv_obj_add_style(bt_sensorSpO2, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_sensorSpO2, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "SpO2 Sensor" button and set its text
    lb_sensorSpO2 = lv_label_create(bt_sensorSpO2);
    lv_obj_align(lb_sensorSpO2, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_sensorSpO2, TR(SPO2_SENSOR)); /**< Set label text to "Sensor SpO2" in Portuguese */

    // Create "Alarms" button and set its properties
    bt_alarms = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_alarms, 194, 38);
    lv_obj_set_pos(bt_alarms, 500, 100);
    lv_obj_add_style(bt_alarms, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_alarms, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "Alarms" button and set its text
    lb_alarms = lv_label_create(bt_alarms);
    lv_obj_align(lb_alarms, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_alarms, TR(ALARMS)); /**< Set label text to "Alarmes" in Portuguese */

    // Create "Auto Zero" button and set its properties
    bt_autoZero = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_autoZero, 194, 38);
    lv_obj_set_pos(bt_autoZero, 500, 150);
    lv_obj_add_style(bt_autoZero, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_autoZero, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "Auto Zero" button and set its text
    lb_autoZero = lv_label_create(bt_autoZero);
    lv_obj_align(lb_autoZero, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_autoZero, TR(AUTO_ZERO)); /**< Set label text to "Auto zero" in Portuguese */

    // Create "Service" button and set its properties
    bt_servico = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_servico, 194, 38);
    lv_obj_set_pos(bt_servico, 500, 200);
    lv_obj_add_style(bt_servico, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_servico, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "Service" button and set its text
    lb_servico = lv_label_create(bt_servico);
    lv_obj_align(lb_servico, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_servico, TR(SERVICE)); /**< Set label text to "Serviço" in Portuguese */

    // Create "Back" button and set its properties
    bt_back = lv_btn_create(wd_settingsPage);
    lv_obj_set_size(bt_back, 194, 38);
    lv_obj_set_pos(bt_back, 32, 350);
    lv_obj_add_style(bt_back, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_back, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for "Back" button and set its text
    lb_back = lv_label_create(bt_back);
    lv_obj_align(lb_back, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_back, TR(BACK)); /**< Set label text to "Voltar" in Portuguese */

    // Create and configure the settings page group
    settingsPageGroup = lv_group_create();
    lv_group_add_obj(settingsPageGroup, bt_general);
    lv_group_add_obj(settingsPageGroup, bt_sensorCO2);
    lv_group_add_obj(settingsPageGroup, bt_sensorSpO2);
    lv_group_add_obj(settingsPageGroup, bt_alarms);
    lv_group_add_obj(settingsPageGroup, bt_autoZero);
    lv_group_add_obj(settingsPageGroup, bt_servico);
    lv_group_add_obj(settingsPageGroup, bt_back);
}


void event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

    if(code != LV_EVENT_RELEASED)
        return;

    if(obj == bt_general)
    {
        lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
        loadGeneralScreen();
    }
    else if(obj == bt_sensorCO2)
    {
        lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
        loadEtCO2Screen();
    }
    else if(obj == bt_sensorSpO2)
    {
        lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
        loadSpO2Screen();

    }
    else if(obj == bt_alarms)
    {
        lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
        loadAlarmScreen();
    }
    else if(obj == bt_autoZero)
    {
        //lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
    }
    else if(obj == bt_servico)
    {
        //lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);

    }
    else if(obj == bt_back)
    {
        lv_obj_add_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
        loadHomeScreen();
    }
}

void loadSettingsScreen()
{
    lv_indev_set_group(indev_keypad, settingsPageGroup);
    lv_group_focus_obj(bt_general);
    lv_obj_clear_flag(wd_settingsPage, LV_OBJ_FLAG_HIDDEN);
}


/**
 * @brief Resets the alarm settings to their default values.
 *
 * This function resets the alarm settings for each sensor type (EtCO2, SpO2, FR, PR)
 * to predefined default values.
 */
void resetSettings()
{
    // Reset Alarms settings
    for (int i = 0; i < _VAR_NUM_; i++)
    {
        /* Só EtCO2, SpO2, FR e PR têm limiar de fábrica. As variáveis de calorimetria
         * nascem com o alarme desativado — ver DEFAULT_CAL_MAX_ENABLE em app.h. */
        bool isCalorimetry = (i > PR);

        mdcap.settings.Alarms[i].minEnable = isCalorimetry ? DEFAULT_CAL_MIN_ENABLE : DEFAULT_MIN_ENABLE;
        mdcap.settings.Alarms[i].maxEnable = isCalorimetry ? DEFAULT_CAL_MAX_ENABLE : DEFAULT_MAX_ENABLE;
        mdcap.settings.Alarms[i].min = DEFAULT_MIN_THRESHOLD;
        mdcap.settings.Alarms[i].max = DEFAULT_MAX_THRESHOLD;
    }

    // Reset General settings
    mdcap.settings.general.idiom = DEFAULT_IDIOM;
    mdcap.settings.general.dateFormat = DEFAULT_DATE_FORMAT;
    mdcap.settings.general.hourFormat = DEFAULT_HOUR_FORMAT;
    mdcap.settings.general.volume = DEFAULT_VOLUME;
    mdcap.settings.general.backLigth = DEFAULT_BACKLIGHT;
    mdcap.settings.general.sampleIntervalS    = DEFAULT_SAMPLE_INTERVAL_S;
    mdcap.settings.general.averageIntervalMin = DEFAULT_AVERAGE_INTERVAL_M;
    mdcap.monitor.silent = DEFAULT_SILENT_MODE;

    // Reset SpO2 sensor settings
    mdcap.settings.sensorSpO2.SpO2Range  = DEFAULT_SPO2_RANGE;
    mdcap.settings.sensorSpO2.SpO2Tend   = DEFAULT_SPO2_TEND;
    mdcap.settings.sensorSpO2.prRange    = DEFAULT_PR_RANGE;
    mdcap.settings.sensorSpO2.chartSpeed = DEFAULT_SPO2_CHART_SPEED;

    // Reset CO2 sensor settings
    mdcap.settings.sensorCO2.CO2Range   = DEFAULT_CO2_RANGE;
    mdcap.settings.sensorCO2.CO2Tend    = DEFAULT_CO2_TEND;
    mdcap.settings.sensorCO2.frRange    = DEFAULT_FR_RANGE;
    mdcap.settings.sensorCO2.chartSpeed = DEFAULT_CO2_CHART_SPEED;
}


/**
 * @brief Translate the text of the settings page widgets.
 */
void settingsTranslateWidgets()
{
    // Translate the title of the settings page
    lv_label_set_text(lb_title, TR(SETTINGS));

    // Translate the "General" button label
    lv_label_set_text(lb_general, TR(GENERAL));

    // Translate the "CO2 Sensor" button label
    lv_label_set_text(lb_sensorCO2, TR(CO2_SENSOR));

    // Translate the "SpO2 Sensor" button label
    lv_label_set_text(lb_sensorSpO2, TR(SPO2_SENSOR));

    // Translate the "Alarms" button label
    lv_label_set_text(lb_alarms, TR(ALARMS));

    // Translate the "Auto Zero" button label
    lv_label_set_text(lb_autoZero, TR(AUTO_ZERO));

    // Translate the "Service" button label
    lv_label_set_text(lb_servico, TR(SERVICE));

    // Translate the "Back" button label
    lv_label_set_text(lb_back, TR(BACK));
}
