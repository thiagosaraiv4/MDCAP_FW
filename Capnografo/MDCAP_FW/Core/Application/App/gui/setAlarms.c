/**
 * @file setAlarms.c
 * @brief Implementation file for Screen setAlarms module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen setAlarms functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "setAlarms.h"
#include "settings.h"
#include "app.h"

typedef struct
{
    lv_obj_t *widget;

    lv_obj_t *infoWidget;
    lv_obj_t *lb_widgetTitle;
    lv_obj_t *lb_widgetInfo;
    char str_unitTitle[16];
    char str_unitInfo[64];

    lv_obj_t *sp_spinBox;
    lv_obj_t *bt_decrement;
    lv_obj_t *bt_increment;
    lv_obj_t *lb_spin;
    lv_obj_t *lb_unit;
    char str_spin[12];
    char str_unit[8];

    lv_obj_t *sw_switch;
    lv_obj_t *lb_switch;
    char str_switch[16];

}setAlarmCard_t;

typedef enum
{
    CARD_EtCO2,
    CARD_SpO2,
    CARD_FR,
    CARD_PR,
    CARD_VOLUME,
}cardId_t;

typedef struct
{
    const char *unit;
    const char *info;
}cardUpdate_t;

static cardUpdate_t cardUpdate[CARD_VOLUME];
static cardId_t currentCard = CARD_EtCO2;

/**
 * @brief Enum for Alarm page elements.
 */
enum
{
    LESS_THAN,       /**< Set alarms */
    VOLUME,          /**< Volume */
    BACK,            /**< Back */
    ALARM_ON,        /**< Alarm on */
    ALARM_OFF,       /**< Alarm off */
    WIDGET_INFO_MIN, /**< Sound will be emitted for %s below the minimum value */
    WIDGET_INFO_MAX, /**< No sound will be emitted for %s above the maximum value */
    MIN,             /**< Minimum */
    MAX,             /**< Maximum */
    CONFIRM,         /**< Confirm */
    RESTORE_DEFAULT, /**< Restore default */
};

/**
 * @brief Macro for translating Alarm page text.
 *
 * @param ID Identifier for the text.
 */
#define TR(ID) langAlarm[ID][IDIOM]

/**
 * @brief Array of strings for Alarm page text translations.
 */
const strLang_t langAlarm[] = {
    {
        "Definir alarmes",  /**< Portuguese: Set alarms */
        "Set alarms",       /**< English: Set alarms */
        "Configurar alarmas" /**< Spanish: Set alarms */
    }, // LESS_THAN

    {
        "Volume",           /**< Portuguese: Volume */
        "Volume",           /**< English: Volume */
        "Volumen"           /**< Spanish: Volume */
    }, // VOLUME

    {
        "Voltar",           /**< Portuguese: Back */
        "Back",             /**< English: Back */
        "Volver"            /**< Spanish: Back */
    }, // BACK

    {
        "Alarme ligado",    /**< Portuguese: Alarm on */
        "Alarm on",         /**< English: Alarm on */
        "Alarma encendida"  /**< Spanish: Alarm on */
    }, // ALARM_ON

    {
        "Alarme desligado", /**< Portuguese: Alarm off */
        "Alarm off",        /**< English: Alarm off */
        "Alarma apagada"    /**< Spanish: Alarm off */
    }, // ALARM_OFF

    {
        "Som será emitido para %s abaixo do valor mínimo",
        "Sound will be emitted for %s below the minimum value",
        "Se emitirá un sonido para %s por debajo del valor mínimo"
    }, // WIDGET_INFO_MIN

    {
        "Nenhum som será emitido para %s acima do valor máximo",
        "No sound will be emitted for %s above the maximum value",
        "No se emitirá ningún sonido para %s por encima del valor máximo"
    }, // WIDGET_INFO_MAX

    {
        "Mínimo",           /**< Portuguese: Minimum */
        "Minimum",          /**< English: Minimum */
        "Mínimo"            /**< Spanish: Minimum */
    }, // WIDGET_INFO_MIN

    {
        "Máximo",           /**< Portuguese: Maximum */
        "Maximum",          /**< English: Maximum */
        "Máximo"            /**< Spanish: Maximum */
    }, // WIDGET_INFO_MAX

    {
        "Confirmar",        /**< Portuguese: Confirm */
        "Confirm",          /**< English: Confirm */
        "Confirmar"         /**< Spanish: Confirm */
    }, // Confirm

    {
        "Restaurar padrão",
        "Restore default",
        "Restaurar valor"
    },
};


lv_obj_t *wd_alarmPage;
static lv_obj_t *lb_title;
lv_obj_t *bt_EtCO2;
lv_obj_t *bt_SpO2;
lv_obj_t *bt_FR;
lv_obj_t *bt_PR;

lv_obj_t *bt_back;
lv_obj_t *lb_back;

lv_obj_t *bt_default;
lv_obj_t *lb_default;

lv_obj_t *bt_ok;
lv_obj_t *lb_ok;

lv_obj_t *bt_volume;
lv_obj_t *lb_volume;

lv_obj_t * sl_volume;
lv_obj_t * slider_label;

lv_obj_t * sideBtnLayout;

static lv_group_t * alarmsPageGroup;

enum
{
    CARD_MIN,
    CARD_MAX,
};

setAlarmCard_t setAlarmCard[2];


static void createBtn(lv_obj_t **btn, lv_obj_t **label, const char *str,
                      lv_coord_t x, lv_coord_t y, lv_coord_t w,
                      lv_coord_t h,bool checkable);

static void createCard(uint8_t card);
void event_handler(lv_event_t * e);
void checkable_bt_event_handler(lv_event_t * e);
static void slider_event_cb(lv_event_t * e);
void updateCard(cardId_t id);

/**
 * @brief Initializes the Screen setAlarms module.
 *
 * This function initializes the Screen setAlarms and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen setAlarms.
 */
void setAlarmsInit()
{
    // Create and configure the main alarm settings page
    wd_alarmPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_alarmPage, 800, 440);
    lv_obj_align(wd_alarmPage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_alarmPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_style(wd_alarmPage, &mainPageStyle, 0);

    // Create and set the title label
    lb_title = lv_label_create(wd_alarmPage);
    lv_label_set_text(lb_title, TR(LESS_THAN)); // "Definir alarmes"
    lv_obj_set_pos(lb_title, 32, -15);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt, 0);
    lv_obj_add_style(lb_title, &TitleStyle, 0);

    // Create buttons for various settings
    createBtn(&bt_EtCO2, NULL, "EtCO2", 32, 50, 100, 40, true);
    createBtn(&bt_FR, NULL, "FR", 32, 100, 70, 40, true);
    createBtn(&bt_SpO2, NULL, "SpO2", 32, 150, 100, 40, true);
    createBtn(&bt_PR, NULL, "PR", 32, 200, 70, 40, true);
    createBtn(&bt_volume, &lb_volume, TR(VOLUME), 32, 250, 100, 40, true); // "Volume"

    // Create navigation buttons
    createBtn(&bt_back, &lb_back, TR(BACK), 32, 350, 100, 40, false); // "Voltar"
    createBtn(&bt_default, &lb_default, TR(RESTORE_DEFAULT), 400, 350, 180, 40, false);
    createBtn(&bt_ok, &lb_ok, TR(CONFIRM), 620, 350, 120, 40, false); // "Confirmar"

    // Create cards for minimum and maximum values
    createCard(CARD_MIN);
    createCard(CARD_MAX);

    // Create a group for navigating the alarm settings page
    alarmsPageGroup = lv_group_create();
    lv_group_add_obj(alarmsPageGroup, bt_EtCO2);
    lv_group_add_obj(alarmsPageGroup, bt_FR);
    lv_group_add_obj(alarmsPageGroup, bt_SpO2);
    lv_group_add_obj(alarmsPageGroup, bt_PR);
    lv_group_add_obj(alarmsPageGroup, bt_volume);
    lv_group_add_obj(alarmsPageGroup, bt_back);
    lv_group_add_obj(alarmsPageGroup, bt_default);
    lv_group_add_obj(alarmsPageGroup, bt_ok);


    /*Create a slider in the center of the display*/
    sl_volume = lv_slider_create(wd_alarmPage);
    lv_obj_center(sl_volume);
    lv_obj_add_event_cb(sl_volume, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /*Create a label below the slider*/
    slider_label = lv_label_create(wd_alarmPage);
    lv_label_set_text(sl_volume, "0%");

    lv_obj_align_to(slider_label, sl_volume, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    lv_obj_add_flag(sl_volume, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(slider_label, LV_OBJ_FLAG_HIDDEN);

    // Update card information and units
    /* Estes textos usavam o markup de recolor do LVGL 8 ("#RRGGBB texto#"), que
     * dependia de lv_label_set_recolor(). Essa API saiu no LVGL 9 e o markup
     * passou a ser impresso literalmente: a tela mostrava "#FFD900 mmHg#".
     *
     * Ficaram em texto puro. Para colorir de novo seria preciso um lv_spangroup
     * (a palavra vem embutida numa frase traduzida, entao estilizar o label
     * inteiro coloriria a frase toda) — decisao de design em aberto. */
    cardUpdate[CARD_EtCO2].info = "EtCO2";
    cardUpdate[CARD_EtCO2].unit = "mmHg";
    cardUpdate[CARD_SpO2].info = "SpO2";
    cardUpdate[CARD_SpO2].unit = "%";
    cardUpdate[CARD_FR].info = "FR";
    cardUpdate[CARD_FR].unit = "ipm";
    cardUpdate[CARD_PR].info = "PR";
    cardUpdate[CARD_PR].unit = "BPM";
}


static void slider_event_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target(e);
    char buf[8];
    lv_snprintf(buf, sizeof(buf), "%d%%", (int)lv_slider_get_value(slider));
    lv_label_set_text(slider_label, buf);
    lv_obj_align_to(slider_label, slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
}


void event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

#define MIN_CARD setAlarmCard[CARD_MIN]
#define MAX_CARD setAlarmCard[CARD_MAX]

    if(code != LV_EVENT_RELEASED)
        return;

    if(obj == bt_back)
    {
        lv_obj_add_flag(wd_alarmPage, LV_OBJ_FLAG_HIDDEN);
        loadSettingsScreen();
    }
    else if(obj == setAlarmCard[CARD_MIN].bt_increment)
    {
        mdcap.settings.Alarms[currentCard].min++;
        if(mdcap.settings.Alarms[currentCard].min > 100)
            mdcap.settings.Alarms[currentCard].min = 100;

        lv_label_set_text_fmt(MIN_CARD.sp_spinBox, "%d", mdcap.settings.Alarms[currentCard].min);
    }
    else if(obj == setAlarmCard[CARD_MIN].bt_decrement)
    {
        mdcap.settings.Alarms[currentCard].min--;
        if(mdcap.settings.Alarms[currentCard].min < 0)
            mdcap.settings.Alarms[currentCard].min = 0;

        lv_label_set_text_fmt(MIN_CARD.sp_spinBox, "%d", mdcap.settings.Alarms[currentCard].min);
    }
    else if(obj == setAlarmCard[CARD_MAX].bt_increment)
    {
        mdcap.settings.Alarms[currentCard].max++;
        if(mdcap.settings.Alarms[currentCard].max > 100)
            mdcap.settings.Alarms[currentCard].max = 100;

        lv_label_set_text_fmt(MAX_CARD.sp_spinBox, "%d", mdcap.settings.Alarms[currentCard].max);
    }
    else if(obj == setAlarmCard[CARD_MAX].bt_decrement)
    {
        mdcap.settings.Alarms[currentCard].max--;
        if(mdcap.settings.Alarms[currentCard].max < 0)
            mdcap.settings.Alarms[currentCard].max = 0;

        lv_label_set_text_fmt(MAX_CARD.sp_spinBox, "%d", mdcap.settings.Alarms[currentCard].max);
    }
    else if(obj == setAlarmCard[CARD_MIN].sw_switch)
    {
        mdcap.settings.Alarms[currentCard].minEnable =
                lv_obj_has_state(setAlarmCard[CARD_MIN].sw_switch, LV_STATE_CHECKED);

        updateCard(currentCard);
    }
    else if(obj == setAlarmCard[CARD_MAX].sw_switch)
    {
        mdcap.settings.Alarms[currentCard].maxEnable =
                lv_obj_has_state(setAlarmCard[CARD_MAX].sw_switch, LV_STATE_CHECKED);

        updateCard(currentCard);
    }

#undef MIN_CARD
#undef MAX_CARD
}

void updateCard(cardId_t id)
{
#define MIN_CARD setAlarmCard[CARD_MIN]
#define MAX_CARD setAlarmCard[CARD_MAX]

    currentCard = id;

    lv_label_set_text_fmt(MIN_CARD.sp_spinBox, "%d", mdcap.settings.Alarms[currentCard].min);
    lv_label_set_text_fmt(MAX_CARD.sp_spinBox, "%d", mdcap.settings.Alarms[currentCard].max);

    lv_label_set_text(MIN_CARD.lb_widgetTitle,
                      mdcap.settings.Alarms[currentCard].minEnable ? TR(ALARM_ON) : TR(ALARM_OFF));

    lv_label_set_text(MAX_CARD.lb_widgetTitle,
                      mdcap.settings.Alarms[currentCard].maxEnable ? TR(ALARM_ON) : TR(ALARM_OFF));

    lv_label_set_text_fmt(MIN_CARD.lb_widgetInfo, TR(WIDGET_INFO_MIN), cardUpdate[currentCard].info);
    lv_label_set_text_fmt(MAX_CARD.lb_widgetInfo, TR(WIDGET_INFO_MAX), cardUpdate[currentCard].info);

    lv_label_set_text(MIN_CARD.lb_unit, cardUpdate[currentCard].unit);
    lv_label_set_text(MAX_CARD.lb_unit, cardUpdate[currentCard].unit);

    if(mdcap.settings.Alarms[currentCard].minEnable)
        lv_obj_add_state(MIN_CARD.sw_switch,  LV_STATE_CHECKED);
    else
        lv_obj_clear_state(MIN_CARD.sw_switch,  LV_STATE_CHECKED);

    if(mdcap.settings.Alarms[currentCard].maxEnable)
        lv_obj_add_state(MAX_CARD.sw_switch,  LV_STATE_CHECKED);
    else
        lv_obj_clear_state(MAX_CARD.sw_switch,  LV_STATE_CHECKED);

#undef MIN_CARD
#undef MAX_CARD
}

void checkable_bt_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

    if(code != LV_EVENT_RELEASED)
        return;


    if(lv_obj_has_flag(setAlarmCard[0].widget, LV_OBJ_FLAG_HIDDEN))
    {
        lv_obj_clear_flag(setAlarmCard[0].widget, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(setAlarmCard[1].widget, LV_OBJ_FLAG_HIDDEN);

        lv_obj_add_flag(sl_volume, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(slider_label, LV_OBJ_FLAG_HIDDEN);
    }

    if(obj == bt_EtCO2)
        updateCard(CARD_EtCO2);
    else
        lv_obj_clear_state(bt_EtCO2,  LV_STATE_CHECKED);

    if(obj == bt_FR)
        updateCard(CARD_FR);
    else
        lv_obj_clear_state(bt_FR,     LV_STATE_CHECKED);

    if(obj == bt_SpO2)
        updateCard(CARD_SpO2);
    else
        lv_obj_clear_state(bt_SpO2,   LV_STATE_CHECKED);

    if(obj == bt_PR)
    {

        updateCard(CARD_PR);
    }
    else
        lv_obj_clear_state(bt_PR,     LV_STATE_CHECKED);

    if(obj == bt_volume)
    {
        lv_obj_add_flag(setAlarmCard[0].widget, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(setAlarmCard[1].widget, LV_OBJ_FLAG_HIDDEN);

        lv_obj_clear_flag(sl_volume, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(slider_label, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_clear_state(bt_volume, LV_STATE_CHECKED);
    }

}

void loadAlarmScreen()
{
    lv_indev_set_group(indev_keypad, alarmsPageGroup);
    lv_group_focus_obj(bt_EtCO2);
    lv_obj_clear_flag(wd_alarmPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_state(bt_EtCO2,  LV_STATE_CHECKED);
    updateCard(CARD_EtCO2);
}

void createCard(uint8_t card)
{
#define C setAlarmCard[card]

    // Create main widget for the card
    C.widget = lv_obj_create(wd_alarmPage);
    lv_obj_set_size(C.widget, 260, 300);
    lv_obj_set_style_bg_opa(C.widget, LV_OPA_0, 0);
    lv_obj_set_style_border_opa(C.widget, LV_OPA_0, 0);

    // Align the card based on whether it is for min or max values
    if (card == CARD_MIN) {
        lv_obj_align(C.widget, LV_ALIGN_TOP_MID, -70, 26);
    } else {
        lv_obj_align(C.widget, LV_ALIGN_TOP_MID, 200, 26);
    }

    // Create label to display the spin box value
    C.sp_spinBox = lv_label_create(C.widget);
    lv_label_set_text(C.sp_spinBox, "80");
    lv_obj_align(C.sp_spinBox, LV_ALIGN_TOP_MID, 0, 10);

    // Create decrement button
    C.bt_decrement = lv_btn_create(C.widget);
    lv_obj_set_size(C.bt_decrement, 46, 46);
    lv_obj_align_to(C.bt_decrement, C.sp_spinBox, LV_ALIGN_OUT_LEFT_MID, -20, 6);
    lv_obj_t * lbl_dec = lv_label_create(C.bt_decrement);
    lv_label_set_text(lbl_dec, "-");
    lv_obj_center(lbl_dec);
    lv_obj_add_style(C.bt_decrement, &buttonStyle, 0);
    lv_obj_add_event_cb(C.bt_decrement, event_handler, LV_EVENT_RELEASED, NULL);

    // Create increment button
    C.bt_increment = lv_btn_create(C.widget);
    lv_obj_set_size(C.bt_increment, 46, 46);
    lv_obj_align_to(C.bt_increment, C.sp_spinBox, LV_ALIGN_OUT_RIGHT_MID, 25, 6);
    lv_obj_t * lbl_inc = lv_label_create(C.bt_increment);
    lv_label_set_text(lbl_inc, "+");
    lv_obj_center(lbl_inc);
    lv_obj_add_style(C.bt_increment, &buttonStyle, 0);
    lv_obj_add_event_cb(C.bt_increment, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for the spin box type (Min or Max)
    C.lb_spin = lv_label_create(C.widget);
    lv_label_set_text(C.lb_spin, card == CARD_MIN ? TR(MIN) : TR(MAX));
    lv_obj_align_to(C.lb_spin, C.bt_decrement, LV_ALIGN_OUT_TOP_LEFT, 0, -4);

    // Create label for the unit
    C.lb_unit = lv_label_create(C.widget);
    lv_label_set_text(C.lb_unit, "%");
    lv_obj_align_to(C.lb_unit, C.bt_increment, LV_ALIGN_OUT_TOP_LEFT, 0, -4);

    // Create info widget
    C.infoWidget = lv_obj_create(C.widget);
    lv_obj_set_size(C.infoWidget, 200, 200);
    lv_obj_align(C.infoWidget, LV_ALIGN_BOTTOM_MID, 0, 0);

    // Create switch for alarm state
    C.sw_switch = lv_switch_create(C.infoWidget);
    lv_obj_add_state(C.sw_switch, LV_STATE_CHECKED);
    lv_obj_set_style_border_opa(C.sw_switch, LV_OPA_100, 0);
    lv_obj_add_event_cb(C.sw_switch, event_handler, LV_EVENT_RELEASED, NULL);

    // Create label for alarm state title
    C.lb_widgetTitle = lv_label_create(C.infoWidget);
    lv_label_set_text(C.lb_widgetTitle, TR(ALARM_ON));
    lv_obj_align_to(C.lb_widgetTitle, C.sw_switch, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);

    // Create label for alarm info
    C.lb_widgetInfo = lv_label_create(C.infoWidget);
    lv_label_set_text_fmt(C.lb_widgetInfo, TR(card == CARD_MIN ? WIDGET_INFO_MIN : WIDGET_INFO_MAX), "EtCO2");
    lv_obj_align_to(C.lb_widgetInfo, C.lb_widgetTitle, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 8);
    lv_obj_set_width(C.lb_widgetInfo, 155);

#undef C
}

void createBtn(lv_obj_t **btn, lv_obj_t **label, const char* str, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h, bool checkable)
{
    *btn = lv_btn_create(wd_alarmPage);
    lv_obj_set_pos(*btn, x, y);
    lv_obj_set_size(*btn, w, h);
    lv_obj_add_style(*btn, &buttonStyle, 0);


    if(checkable)
    {
        lv_obj_add_event_cb(*btn, checkable_bt_event_handler, LV_EVENT_RELEASED, NULL);
        lv_obj_add_flag(*btn, LV_OBJ_FLAG_CHECKABLE);
    }
    else
        lv_obj_add_event_cb(*btn, event_handler, LV_EVENT_RELEASED, NULL);


    if(label != NULL)
    {
        *label = lv_label_create(*btn);
        lv_obj_align(*label, LV_ALIGN_CENTER, 0, 0);
        lv_label_set_text_static(*label, str);
    }
    else
    {
        lv_obj_t *lb = lv_label_create(*btn);
        lv_obj_align(lb, LV_ALIGN_CENTER, 0, 0);
        lv_label_set_text(lb, str);
    }
}

/**
 * @brief Translate the widgets on the Alarms page based on the current language setting.
 */
/**
 * @brief Translate the widgets on the Alarms page based on the current language setting.
 */
void setAlarmsTranslateWidgets()
{
    // Set the title text
    lv_label_set_text(lb_title, TR(LESS_THAN));

    // Set button labels
    lv_label_set_text(lb_volume, TR(VOLUME));
    lv_label_set_text(lb_back, TR(BACK));
    lv_label_set_text(lb_default, TR(RESTORE_DEFAULT));
    lv_label_set_text(lb_ok, TR(CONFIRM));

    // Update card information
    for (int i = 0; i < 2; ++i)
    {
        setAlarmCard_t *card = &setAlarmCard[i];

        // Update spin label and info text
        if (i == CARD_MIN)
        {
            lv_label_set_text(card->lb_spin, TR(MIN));
            lv_label_set_text_fmt(card->lb_widgetInfo, TR(WIDGET_INFO_MIN), card->str_unitTitle);
        }
        else if (i == CARD_MAX)
        {
            lv_label_set_text(card->lb_spin, TR(MAX));
            lv_label_set_text_fmt(card->lb_widgetInfo, TR(WIDGET_INFO_MAX), card->str_unitTitle);
        }

        // Update switch label
        if (!lv_obj_has_flag(card->sw_switch, LV_STATE_CHECKED)) {
            lv_label_set_text(card->lb_widgetTitle, TR(ALARM_OFF));
        } else {
            lv_label_set_text(card->lb_widgetTitle, TR(ALARM_ON));
        }
    }
}
