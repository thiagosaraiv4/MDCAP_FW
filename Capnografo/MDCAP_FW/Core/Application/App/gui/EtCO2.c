/**
 * @file screenEtCO2.c
 * @brief Implementation file for Screen EtCO2 module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen EtCO2 functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "EtCO2.h"
#include "app.h"
#include "settings.h"
#include <stdio.h>   /* snprintf */
#include <stdlib.h>  /* atoi, atof */

/**
 * @brief Options for wave selection in a combo box.
 */
#define CB_WAVE_OPT "50\n100\n150"

/**
 * @brief Options for tendencies selection in a combo box.
 */
#define CB_TEND_OPT "50\n100\n150"

/**
 * @brief Options for frequency selection in a combo box.
 */
#define CB_FR_OPT "40\n80\n100"

/**
 * @brief Options for speed selection in a combo box.
 */
#define CB_SPEED_OPT "1\n2\n3\n6.3\n12.5\n25"

/**
 * @brief LVGL object for the EtCO2 window.
 */
static lv_obj_t *wd_EtCO2;

/**
 * @brief LVGL object for the title label.
 */
static lv_obj_t *lb_title;

/**
 * @brief LVGL objects for wave settings.
 */
static lv_obj_t *lb_wave;
static lv_obj_t *lb_waveInfo;
static lv_obj_t *lb_waveUnit;
static lv_obj_t *cb_wave;

/**
 * @brief LVGL objects for tendencies settings.
 */
static lv_obj_t *lb_tendencies;
static lv_obj_t *lb_tendenciesInfo;
static lv_obj_t *lb_tendenciesUnit;
static lv_obj_t *cb_tendencies;

/**
 * @brief LVGL objects for frequency settings.
 */
static lv_obj_t *lb_fr;
static lv_obj_t *lb_frInfo;
static lv_obj_t *lb_frUnit;
static lv_obj_t *cb_fr;

/**
 * @brief LVGL objects for speed settings.
 */
static lv_obj_t *lb_speed;
static lv_obj_t *lb_speedInfo;
static lv_obj_t *cb_speed;

/**
 * @brief LVGL objects for back button.
 */
static lv_obj_t *bt_back;
static lv_obj_t *lb_back;

/**
 * @brief LVGL group for EtCO2 page navigation.
 */
static lv_group_t * EtCO2PageGroup;

/**
 * @brief Enum for EtCO2 page elements.
 */
enum
{
    SENSOR_PROP,        /**< CO2 Sensor properties */
    ETCO2_WAVE,         /**< EtCO2 wave */
    MAXIMUM_VERTICAL,   /**< Maximum vertical axis value */
    ETCO2_TEND,         /**< EtCO2 trends */
    SPEED_GRAPH,        /**< Speed on the graph */
    BACK                /**< Back button */
};

/**
 * @brief Macro for translating EtCO2 page text.
 *
 * @param ID Identifier for the text.
 */
#define TR(ID) langEtCO2[ID][IDIOM]

/**
 * @brief Array of strings for EtCO2 page text translations.
 */
const strLang_t langEtCO2[] = {
    {
        "Propriedades do Sensor CO2",   /**< SENSOR_PROP: Portuguese */
        "CO2 Sensor Properties",        /**< SENSOR_PROP: English */
        "Propiedades del sensor de CO2" /**< SENSOR_PROP: Spanish */
    },
    {
        "Onda EtCO2",                   /**< ETCO2_WAVE: Portuguese */
        "EtCO2 wave",                   /**< ETCO2_WAVE: English */
        "Onda de EtCO2"                 /**< ETCO2_WAVE: Spanish */
    },
    {
        "(Valor máximo eixo vertical)", /**< MAXIMUM_VERTICAL: Portuguese */
        "(Maximum vertical axis value)",/**< MAXIMUM_VERTICAL: English */
        "(Valor máximo del eje vertical)"/**< MAXIMUM_VERTICAL: Spanish */
    },
    {
        "Tendências EtCO2",             /**< ETCO2_TEND: Portuguese */
        "EtCO2 Trends",                 /**< ETCO2_TEND: English */
        "Tendencias de EtCO2"           /**< ETCO2_TEND: Spanish */
    },
    {
        "Velocidade no Gráfico",        /**< SPEED_GRAPH: Portuguese */
        "Speed on the Graph",           /**< SPEED_GRAPH: English */
        "Velocidad en el gráfico"       /**< SPEED_GRAPH: Spanish */
    },
    {
        "Voltar",                       /**< BACK: Portuguese */
        "Back",                         /**< BACK: English */
        "volver"                        /**< BACK: Spanish */
    }
};

static void event_handler(lv_event_t * e);
static int findOption(const char *options, const char *substring);

/**
 * @brief Initializes the EtCO2 screen.
 *
 * This function sets up the graphical user interface for the EtCO2 screen,
 * creating and configuring various LVGL objects such as labels, dropdowns, and buttons.
 * It also initializes the group for page navigation and sets default values based on the system settings.
 */
void ScreenEtCO2Init()
{
    // Create the main window for the EtCO2 screen
    wd_EtCO2 = lv_obj_create(lv_scr_act());
    lv_obj_set_size(wd_EtCO2, 800, 440);
    lv_obj_align(wd_EtCO2, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_EtCO2, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_style(wd_EtCO2, &mainPageStyle, 0);

    // Create the title label
    lb_title = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_title, TR(SENSOR_PROP));
    lv_label_set_size(lb_title, 40);
    lv_obj_set_pos(lb_title, 32, -20);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt, 0);
    lv_obj_add_style(lb_title, &TitleStyle, 0);


    // Create the label for wave settings
    lb_wave = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_wave, TR(ETCO2_WAVE));
    lv_label_set_size(lb_wave, 28);
    lv_obj_set_pos(lb_wave, 32, 50);

    // Create the informational label for wave settings
    lb_waveInfo = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_waveInfo, TR(MAXIMUM_VERTICAL));
    lv_label_set_size(lb_waveInfo, 18);
    lv_obj_align_to(lb_waveInfo, lb_wave, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);

    // Create the dropdown for selecting wave options
    cb_wave = lv_dropdown_create(wd_EtCO2);
    lv_dropdown_set_options(cb_wave, CB_WAVE_OPT);
    lv_obj_set_size(cb_wave, 150, 50);
    lv_obj_align_to(cb_wave, lb_wave, LV_ALIGN_OUT_RIGHT_MID, 100, 12);
    lv_obj_set_x(cb_wave, 320);
    lv_obj_add_event_cb(cb_wave, event_handler, LV_EVENT_VALUE_CHANGED, NULL);

    // Create the label for wave unit
    lb_waveUnit = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_waveUnit, "mmHg");
    lv_label_set_size(lb_waveUnit, 30);
    lv_obj_set_pos(lb_waveUnit, 480, 50);
    lv_obj_align_to(lb_waveUnit, cb_wave, LV_ALIGN_OUT_RIGHT_MID, 14, 0);

    // Create the label for tendencies settings
    lb_tendencies = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_tendencies, TR(ETCO2_TEND));
    lv_label_set_size(lb_tendencies, 28);
    lv_obj_align_to(lb_tendencies, lb_wave, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 40);

    // Create the informational label for tendencies settings
    lb_tendenciesInfo = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_tendenciesInfo, TR(MAXIMUM_VERTICAL));
    lv_label_set_size(lb_tendenciesInfo, 18);
    lv_obj_align_to(lb_tendenciesInfo, lb_tendencies, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);

    // Create the dropdown for selecting tendencies options
    cb_tendencies = lv_dropdown_create(wd_EtCO2);
    lv_dropdown_set_options(cb_tendencies, CB_TEND_OPT);
    lv_obj_set_size(cb_tendencies, 150, 50);
    lv_obj_align_to(cb_tendencies, lb_tendencies, LV_ALIGN_OUT_RIGHT_MID, 100, 12);
    lv_obj_set_x(cb_tendencies, 320);
    lv_obj_add_event_cb(cb_tendencies, event_handler, LV_EVENT_VALUE_CHANGED, NULL);

    // Create the label for tendencies unit
    lb_tendenciesUnit = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_tendenciesUnit, "mmHg");
    lv_label_set_size(lb_tendenciesUnit, 30);
    lv_obj_align_to(lb_tendenciesUnit, cb_tendencies, LV_ALIGN_OUT_RIGHT_MID, 14, 0);

    // Create the label for frequency (FR) settings
    lb_fr = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_fr, "FR");
    lv_label_set_size(lb_fr, 28);
    lv_obj_align_to(lb_fr, lb_tendencies, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 40);

    // Create the informational label for frequency settings
    lb_frInfo = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_frInfo, TR(MAXIMUM_VERTICAL));
    lv_label_set_size(lb_frInfo, 18);
    lv_obj_align_to(lb_frInfo, lb_fr, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);

    // Create the dropdown for selecting frequency options
    cb_fr = lv_dropdown_create(wd_EtCO2);
    lv_dropdown_set_options(cb_fr, CB_FR_OPT);
    lv_obj_set_size(cb_fr, 150, 50);
    lv_obj_align_to(cb_fr, lb_fr, LV_ALIGN_OUT_RIGHT_MID, 100, 12);
    lv_obj_set_x(cb_fr, 320);
    lv_obj_add_event_cb(cb_fr, event_handler, LV_EVENT_VALUE_CHANGED, NULL);

    // Create the label for frequency unit
    lb_frUnit = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_frUnit, "ipms");
    lv_label_set_size(lb_frUnit, 30);
    lv_obj_align_to(lb_frUnit, cb_fr, LV_ALIGN_OUT_RIGHT_MID, 14, 0);

    // Create the label for speed settings
    lb_speed = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_speed, TR(SPEED_GRAPH));
    lv_label_set_size(lb_speed, 28);
    lv_obj_align_to(lb_speed, lb_fr, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 40);

    // Create the dropdown for selecting speed options
    cb_speed = lv_dropdown_create(wd_EtCO2);
    lv_dropdown_set_options(cb_speed, CB_SPEED_OPT);
    lv_obj_set_size(cb_speed, 150, 50);
    lv_obj_align_to(cb_speed, lb_speed, LV_ALIGN_OUT_RIGHT_MID, 100, 12);
    lv_obj_set_x(cb_speed, 320);
    lv_obj_add_event_cb(cb_speed, event_handler, LV_EVENT_VALUE_CHANGED, NULL);

    // Create the informational label for speed settings
    lb_speedInfo = lv_label_create(wd_EtCO2);
    lv_label_set_text(lb_speedInfo, "mm/seg");
    lv_label_set_size(lb_speedInfo, 30);
    lv_obj_align_to(lb_speedInfo, cb_speed, LV_ALIGN_OUT_RIGHT_MID, 14, 0);

    // Create the back button
    bt_back = lv_btn_create(wd_EtCO2);
    lv_obj_set_size(bt_back, 134, 38);
    lv_obj_set_pos(bt_back, 32, 350);
    lv_obj_add_style(bt_back, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_back, event_handler, LV_EVENT_RELEASED, NULL);

    // Create the label for the back button
    lb_back = lv_label_create(bt_back);
    lv_obj_align(lb_back, LV_ALIGN_CENTER, 0, 0);
    lv_label_set_text(lb_back, TR(BACK));

    // Create the navigation group for the EtCO2 page
    EtCO2PageGroup = lv_group_create();
    lv_group_add_obj(EtCO2PageGroup, cb_wave);
    lv_group_add_obj(EtCO2PageGroup, cb_tendencies);
    lv_group_add_obj(EtCO2PageGroup, cb_fr);
    lv_group_add_obj(EtCO2PageGroup, cb_speed);
    lv_group_add_obj(EtCO2PageGroup, bt_back);

    // Set default values for dropdowns based on system settings
    char temp[16];

    snprintf(temp, 16, "%d", mdcap.settings.sensorCO2.CO2Range);
    lv_dropdown_set_selected(cb_wave, findOption(CB_WAVE_OPT, temp));

    snprintf(temp, 16, "%d", mdcap.settings.sensorCO2.CO2Tend);
    lv_dropdown_set_selected(cb_tendencies, findOption(CB_TEND_OPT, temp));

    snprintf(temp, 16, "%d", mdcap.settings.sensorCO2.frRange);
    lv_dropdown_set_selected(cb_fr, findOption(CB_FR_OPT, temp));

    snprintf(temp, 16, "%.1f", mdcap.settings.sensorCO2.chartSpeed);
    lv_dropdown_set_selected(cb_speed, findOption(CB_SPEED_OPT, temp));
}

/**
 * @brief Finds the index of a substring in a newline-separated string.
 *
 * @param options The newline-separated string of options.
 * @param substring The substring to find within the options.
 * @return The index of the substring if found, otherwise 0.
 */
int findOption(const char *options, const char *substring)
{
    const char *optionStart = options;
    const char *nextOption;
    char currentOption[32];
    uint8_t i = 0;

    while ((nextOption = strchr(optionStart, '\n')) != NULL || *optionStart != '\0')
    {
        // Copy the current option to currentOption
        if (nextOption != NULL) {
            strncpy(currentOption, optionStart, nextOption - optionStart);
            currentOption[nextOption - optionStart] = '\0';
        } else {
            strcpy(currentOption, optionStart);
        }

        // Check if the substring matches the current option
        if (strcmp(currentOption, substring) == 0) {
            return i;
        }

        // Move to the next option
        if (nextOption != NULL) {
            optionStart = nextOption + 1;
        } else {
            break;
        }
        i++;
    }
    return 0;
}

/**
 * @brief Handles events for the EtCO2 screen objects.
 *
 * This function handles events for dropdowns and buttons on the EtCO2 screen,
 * updating the system settings based on user input.
 *
 * @param e The LVGL event information.
 */
void event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

    char temp[16];

    if(obj == bt_back)
    {
        lv_obj_add_flag(wd_EtCO2, LV_OBJ_FLAG_HIDDEN);
        loadSettingsScreen();
    }
    if(code == LV_EVENT_VALUE_CHANGED)
    {
        if(obj == cb_wave)
        {
            lv_dropdown_get_selected_str(cb_wave, temp, 16);
            mdcap.settings.sensorCO2.CO2Range = atoi(temp);
        }
        else if(obj == cb_tendencies)
        {
            lv_dropdown_get_selected_str(cb_tendencies, temp, 16);
            mdcap.settings.sensorCO2.CO2Tend = atoi(temp);
        }
        else if(obj == cb_fr)
        {
            lv_dropdown_get_selected_str(cb_fr, temp, 16);
            mdcap.settings.sensorCO2.frRange = atoi(temp);
        }
        else if(obj == cb_speed)
        {
            lv_dropdown_get_selected_str(cb_speed, temp, 16);
            mdcap.settings.sensorCO2.chartSpeed = atof(temp);
        }
    }
}

/**
 * @brief Loads and displays the EtCO2 screen.
 *
 * This function sets up the input device group for the EtCO2 screen,
 * focuses on the initial dropdown, and displays the EtCO2 screen.
 */
void loadEtCO2Screen()
{
    lv_indev_set_group(indev_keypad, EtCO2PageGroup);
    lv_group_focus_obj(cb_wave);
    lv_obj_clear_flag(wd_EtCO2, LV_OBJ_FLAG_HIDDEN);
}

/**
 * @brief Translate the texts of LVGL widgets containing the TR() macro based on the selected language.
 *
 * This function updates the texts of LVGL widgets containing the TR() macro to match the selected language.
 */
void EtCO2translateWidgets()
{
    // Update text of labels containing TR() macro
    lv_label_set_text(lb_title, TR(SENSOR_PROP));
    lv_label_set_text(lb_wave, TR(ETCO2_WAVE));
    lv_label_set_text(lb_waveInfo, TR(MAXIMUM_VERTICAL));
    lv_label_set_text(lb_tendencies, TR(ETCO2_TEND));
    lv_label_set_text(lb_tendenciesInfo, TR(MAXIMUM_VERTICAL));
    lv_label_set_text(lb_speed, TR(SPEED_GRAPH));
    lv_label_set_text(lb_back, TR(BACK));
}
