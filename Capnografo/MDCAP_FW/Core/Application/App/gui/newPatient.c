/**
 * @file newPatient.c
 * @brief Implementation file for Screen newPatient module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen newPatient functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "newPatient.h"

#include "app.h"
#include "home.h"
#include "monitor.h"
#include <time.h>
#include <stdio.h>   /* snprintf, sprintf, sscanf */
#include <string.h>

enum
{
    PATIENTE_DATA,
    BIRTH,
    PATIENT_NAME,
    GENDER,
    MONITORING,
    BACK,
};

#define TR(ID) newPatientLang[ID][IDIOM]

const strLang_t newPatientLang[] =
{

    {"Dados do paciente",
     "Patient's data",
     "Datos del paciente"}, // PACIENTE_DATA

    {"Data de nascimento",
     "Date of birth",
     "Fecha de nacimiento"}, // BIRTH

    {"Nome do paciente",
     "Name of patient",
     "Nombre del paciente"}, // PATIENT_NAME

    {ICON_CANCEL_CIRCLED "   Não informado\n"
     ICON_MARS           "   Masculino\n"
     ICON_VENUS          "   Feminino",
     ICON_CANCEL_CIRCLED "   Not informed\n"
     ICON_MARS           "   Masculine\n"
     ICON_VENUS          "   Feminine",
     ICON_CANCEL_CIRCLED "   No informado\n"
     ICON_MARS           "   Masculino\n"
     ICON_VENUS          "   Femenino"}, // GENDER

    {ICON_HEARTBEAT  "   Monitorização",
     ICON_HEARTBEAT  "   Monitoring",
     ICON_HEARTBEAT  "   Supervisión"}, // MONITORING

    { ICON_LEFT_BIG   "   Voltar",
      ICON_LEFT_BIG   "   Back",
      ICON_LEFT_BIG   "   Volver"}, // BACK
};

static const char * btnm_map[] = {"1", "2", "3", "\n",
                                  "4", "5", "6", "\n",
                                  "7", "8", "9", "\n",
                                  "0", LV_SYMBOL_BACKSPACE , ""
                                 };

static lv_obj_t *wd_newPatientPage;
static lv_obj_t *lb_newPatientTitle;
static lv_obj_t *ta_patientName;
static lv_obj_t *cb_patientGender;
static lv_obj_t *ta_patientBirthDate;
static lv_obj_t *kb_keyboard;
static lv_obj_t *bt_monitoring;
static lv_obj_t *lb_monitoring;
static lv_obj_t *bt_back;
static lv_obj_t *lb_back;
static lv_group_t * newPatientGroup;
static lv_obj_t  * calendar;
static lv_obj_t * cb_year;

static void event_handler(lv_event_t * e);
static bool isValidDate(const char *dateStr);
static int  calculateAge(const char *dateOfBirth);
static void updatePatientInfo();
static void btnm_event_handler(lv_event_t * e);


static void event_handler_cl(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_current_target(e);

    if(code == LV_EVENT_VALUE_CHANGED)
    {
        lv_calendar_date_t date;
        if(lv_calendar_get_pressed_date(obj, &date))
        {
            /*Highlight a few days*/
            static lv_calendar_date_t highlighted_days[1];       /*Only its pointer will be saved so should be static*/
            highlighted_days[0].year = date.year;
            highlighted_days[0].month = date.month;
            highlighted_days[0].day = date.day;

            lv_calendar_set_highlighted_dates(calendar, highlighted_days, 1);
            char temp[16] = {'\0'};
            switch (mdcap.settings.general.dateFormat)
            {
            case DD_MM_AAAA: snprintf(temp, 16, "%d/%d/%d", date.day, date.month, date.year); break;
            case AAAA_MM_DD: snprintf(temp, 16, "%d/%d/%d", date.year, date.month, date.day); break;
            case AAAA_DD_MM: snprintf(temp, 16, "%d/%d/%d", date.year, date.day, date.month); break;
            default: break;
            }
            lv_textarea_set_text(ta_patientBirthDate, temp);
        }
    }
}



/**
 * @brief Initializes the Screen newPatient module.
 *
 * This function initializes the Screen newPatient and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen newPatient.
 */
void newPatientInit()
{
    // Create and configure main page
    wd_newPatientPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_newPatientPage, 800, 440);
    lv_obj_align(wd_newPatientPage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_newPatientPage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_style(wd_newPatientPage, &mainPageStyle, 0);
    lv_obj_clear_flag(wd_newPatientPage, LV_OBJ_FLAG_SCROLLABLE);

    lb_newPatientTitle = lv_label_create(wd_newPatientPage);
    lv_label_set_text(lb_newPatientTitle, TR(PATIENTE_DATA));
    lv_obj_set_pos(lb_newPatientTitle, 12, -18);
    lv_obj_add_style(lb_newPatientTitle, &TitleStyle, 0);
    lv_obj_set_style_text_font(lb_newPatientTitle, &lv_font_tt, 0);

    ta_patientName = lv_textarea_create(wd_newPatientPage);
    lv_textarea_set_one_line(ta_patientName, true);
    lv_textarea_set_placeholder_text(ta_patientName, TR(PATIENT_NAME));
    lv_obj_set_pos(ta_patientName,  12, 40);
    lv_obj_add_event_cb(ta_patientName, event_handler, LV_EVENT_ALL, NULL);

    ta_patientBirthDate = lv_textarea_create(wd_newPatientPage);
    lv_textarea_set_one_line(ta_patientBirthDate, true);
    lv_textarea_set_placeholder_text(ta_patientBirthDate, TR(BIRTH));
    lv_obj_set_pos(ta_patientBirthDate,  286, 40);
    lv_obj_set_size(ta_patientBirthDate, 200, 50);
    lv_obj_add_event_cb(ta_patientBirthDate, event_handler, LV_EVENT_ALL, NULL);

    /*Create a normal drop down list*/
    cb_patientGender = lv_dropdown_create(wd_newPatientPage);
    lv_dropdown_set_symbol(cb_patientGender, ICON_DOWN_OPEN);
    lv_dropdown_set_options(cb_patientGender, TR(GENDER));
    lv_obj_set_pos(cb_patientGender,  500, 40);
    lv_obj_set_size(cb_patientGender, 232, 45);

    /*Create a keyboard to use it with an of the text areas*/
    kb_keyboard = lv_keyboard_create(wd_newPatientPage);
    lv_keyboard_set_textarea(kb_keyboard, ta_patientName);
    lv_obj_align(kb_keyboard, LV_ALIGN_CENTER, 0, 110);
    lv_obj_set_size(kb_keyboard, 740, 220);
    lv_obj_add_event_cb(kb_keyboard, event_handler, LV_EVENT_ALL, NULL);


    calendar = lv_calendar_create(wd_newPatientPage);
    lv_obj_set_size(calendar, 300, 300);
    lv_obj_align(calendar, LV_ALIGN_BOTTOM_MID, 0, 5);
    lv_obj_add_event_cb(calendar, event_handler_cl, LV_EVENT_ALL, NULL);
    lv_obj_add_flag(calendar, LV_OBJ_FLAG_HIDDEN);
    lv_calendar_set_today_date(calendar, 2024, 07, 1);

    lv_calendar_set_showed_date(calendar, 2024, 07);
    lv_calendar_header_dropdown_create(calendar);


    bt_monitoring = lv_btn_create(wd_newPatientPage);
    lv_obj_set_size(bt_monitoring, 192, 38);
    lv_obj_set_pos(bt_monitoring, 12, 100);
    lv_obj_add_style(bt_monitoring, &buttonStyle, 0);

    lb_monitoring = lv_label_create(bt_monitoring);
    lv_obj_align(lb_monitoring, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_monitoring, TR(MONITORING));

    bt_back = lv_btn_create(wd_newPatientPage);
    lv_obj_set_size(bt_back, 192, 38);
    lv_obj_set_pos(bt_back, 12, 150);
    lv_obj_add_style(bt_back, &buttonStyle, 0);
    lv_obj_add_event_cb(bt_back, event_handler, LV_EVENT_RELEASED, NULL);

    lb_back = lv_label_create(bt_back);
    lv_obj_align(lb_back, LV_ALIGN_LEFT_MID, -5, 0);
    lv_label_set_text(lb_back, TR(BACK));

    newPatientGroup = lv_group_create();

    lv_group_add_obj(newPatientGroup, ta_patientName);
    lv_group_add_obj(newPatientGroup, ta_patientBirthDate);
    lv_group_add_obj(newPatientGroup, cb_patientGender);
    lv_group_add_obj(newPatientGroup, bt_monitoring);
    lv_group_add_obj(newPatientGroup, bt_back);
    lv_group_add_obj(newPatientGroup, kb_keyboard);

    lv_obj_t *cal_header = lv_obj_get_child(calendar, 0);
    lv_obj_t *cb_year = lv_obj_get_child(cal_header, -1);
    lv_obj_t *cb_month = lv_obj_get_child(cal_header, 0);
    lv_group_add_obj(newPatientGroup, cb_month);
    lv_group_add_obj(newPatientGroup, cb_year);

    lv_group_add_obj(newPatientGroup, lv_calendar_get_btnmatrix(calendar));
}


void event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

    if(obj == ta_patientName)
    {
        if(code == LV_EVENT_PRESSED)
        {
            //lv_keyboard_set_mode(kb_keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
            //lv_obj_set_size(kb_keyboard, 740, 220);
            lv_obj_add_flag(calendar, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(kb_keyboard, LV_OBJ_FLAG_HIDDEN);

#ifndef LV_EVENT_USER
#define LV_EVENT_USER (lv_event_code_t)100
#endif

            if(lv_indev_get_type(lv_indev_active()) == LV_INDEV_TYPE_ENCODER)
            {
                lv_group_focus_obj(kb_keyboard);
                lv_group_set_editing(newPatientGroup, true);
                lv_obj_send_event(ta_patientName, LV_EVENT_FOCUSED, lv_indev_active());
            }
            lv_keyboard_set_textarea(kb_keyboard, ta_patientName);
        }
    }
    else if(obj == ta_patientBirthDate)
    {
        if(code == LV_EVENT_PRESSED)
        {
            //lv_keyboard_set_mode(kb_keyboard, LV_KEYBOARD_MODE_NUMBER);
            //lv_obj_set_size(kb_keyboard, 350, 210);

            lv_obj_add_flag(kb_keyboard, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(calendar, LV_OBJ_FLAG_HIDDEN);

            if(lv_indev_get_type(lv_indev_active()) == LV_INDEV_TYPE_ENCODER)
            {
                lv_group_focus_obj(cb_year);
                //lv_group_set_editing(newPatientGroup, true);
                //lv_obj_send_event(ta_patientBirthDate, LV_EVENT_FOCUSED, lv_indev_active());
            }
            //lv_keyboard_set_textarea(kb_keyboard, ta_patientBirthDate);
        }
    }
    else if(obj == bt_back)
    {
        updatePatientInfo();
        lv_obj_add_flag(wd_newPatientPage, LV_OBJ_FLAG_HIDDEN);
        loadHomeScreen();
    }
    else if(obj == kb_keyboard)
    {
        if(code == LV_EVENT_USER)
        {
            lv_group_focus_obj(lv_keyboard_get_textarea(kb_keyboard));
        }
    }
    else if(obj == bt_monitoring)
    {
        lv_obj_add_flag(wd_newPatientPage, LV_OBJ_FLAG_HIDDEN);
        loadMonitorScreen();
    }
}

void updatePatientInfo()
{
    const char *patientName = lv_textarea_get_text(ta_patientName);
    const char *birthDate = lv_textarea_get_text(ta_patientBirthDate);
    uint16_t gender = lv_dropdown_get_selected(cb_patientGender);
    char patientInfo[48];
    size_t size;

    int age = 0;
    const char *str_gender[] =
    {
        "",
        "Masculino",
        "Feminino"
    };

    if (isValidDate(birthDate)) {
        age = calculateAge(birthDate);
        if (age < 0 || age > 150) {
            age = -1;
        }
    }

    size = 0;
    if (strlen(patientName) > 0)
    {
        size += sprintf(patientInfo + size, "%s", patientName);
    }
    if (age >= 0)
    {
        size += sprintf(patientInfo + size, " - %d Anos", age);
    }
    if (gender > 0 && gender < sizeof(str_gender) / sizeof(str_gender[0]))
    {
        size += sprintf(patientInfo + size, " - %s", str_gender[gender]);
    }

    lv_label_set_text(lb_patient_data, patientInfo);
}



// Função para validar se uma data é válida
bool isValidDate(const char *dateStr)
{
    int day, month, year;
    switch (mdcap.settings.general.dateFormat)
    {
    case DD_MM_AAAA:
        if (sscanf(dateStr, "%d/%d/%d", &day, &month, &year) != 3) {
            return false;
        }
        break;
    case AAAA_MM_DD:
        if (sscanf(dateStr, "%d/%d/%d", &year, &month, &day) != 3) {
            return false;
        }
        break;
    case AAAA_DD_MM:
        if (sscanf(dateStr, "%d/%d/%d", &year, &day, &month) != 3) {
            return false;
        }
        break;
    default:
        return false;
    }

    if (month < 1 || month > 12) {
        return false;
    }

    // Checa se o dia é válido para o mês
    if (day < 1 || day > 31) {
        return false;
    }
    if ((month == 4 || month == 6 || month == 9 || month == 11) && (day > 30)) {
        return false;
    }
    if (month == 2) {
        if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
            if (day > 29) {
                return false;
            }
        } else {
            if (day > 28) {
                return false;
            }
        }
    }

    return true;
}

// Função para calcular a idade do paciente
int calculateAge(const char *dateOfBirth)
{
    // Obtém a data atual
    time_t now = time(NULL);
    struct tm *localTime = localtime(&now);
    int currentYear = localTime->tm_year + 1900;
    int currentMonth = localTime->tm_mon + 1;
    int currentDay = localTime->tm_mday;

    // Extrai a data de nascimento
    int birthDay, birthMonth, birthYear;
    switch (mdcap.settings.general.dateFormat)
    {
    case DD_MM_AAAA:
        sscanf(dateOfBirth, "%d/%d/%d", &birthDay, &birthMonth, &birthYear);
        break;
    case AAAA_MM_DD:
        sscanf(dateOfBirth, "%d/%d/%d", &birthYear, &birthMonth, &birthDay);
        break;
    case AAAA_DD_MM:
        sscanf(dateOfBirth, "%d/%d/%d", &birthYear, &birthDay, &birthMonth);
        break;
    default:
        return -1; // Formato inválido
    }

    // Calcula a idade
    int age = currentYear - birthYear;
    if (currentMonth < birthMonth || (currentMonth == birthMonth && currentDay < birthDay))
    {
        age--;
    }
    return age;
}

void loadNewPatientScreen()
{
    lv_indev_set_group(indev_keypad, newPatientGroup);
    lv_group_focus_obj(ta_patientName);
    lv_obj_clear_flag(wd_newPatientPage, LV_OBJ_FLAG_HIDDEN);
    lv_textarea_set_text(ta_patientName, "");
}



void newPatientTranslateWidgets()
{
    lv_label_set_text(lb_newPatientTitle, TR(PATIENTE_DATA));
    lv_textarea_set_placeholder_text(ta_patientName, TR(PATIENT_NAME));
    lv_textarea_set_placeholder_text(ta_patientBirthDate, TR(BIRTH));
    lv_dropdown_set_options(cb_patientGender, TR(GENDER));
    lv_label_set_text(lb_monitoring, TR(MONITORING));
    lv_label_set_text(lb_back, TR(BACK));
}

