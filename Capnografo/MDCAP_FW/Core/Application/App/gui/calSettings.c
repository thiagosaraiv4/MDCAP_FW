/**
 * @file calSettings.c
 * @brief Tela de configuracoes do calorimetro (SW05).
 */

#include "app.h"
#include "calSettings.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "general.h"
#include "calorimeter.h"
#include "calHome.h"
#include "calService.h"
#include "calAlarms.h"

lv_obj_t * wd_calSettingsPage;

static lv_obj_t * dd_sample;
static lv_obj_t * dd_average;
static lv_obj_t * sl_bright;
static lv_obj_t * sl_volume;
static lv_obj_t * lb_bright;
static lv_obj_t * lb_volume;

/** Opcoes de intervalo, em segundos. Os calorimetros de referencia usam 30 s;
 *  10 s da mais resolucao na tendencia e ainda cabe folgado em memoria. */
static const uint16_t sampleOpts[]  = { 10, 30, 60 };
static const uint16_t averageOpts[] = { 1, 5, 10 };   /* minutos */

static lv_obj_t * sectionLabel(lv_obj_t * p, const char * txt, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * l = lv_label_create(p);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, COL_TEXT_SEC, 0);
    lv_obj_set_pos(l, x, y);
    return l;
}

static lv_obj_t * makeDropdown(lv_obj_t * p, const char * opts, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * dd = lv_dropdown_create(p);
    lv_dropdown_set_options(dd, opts);
    lv_dropdown_set_symbol(dd, ICON_DOWN_OPEN);
    lv_obj_set_pos(dd, x, y);
    lv_obj_set_size(dd, 300, TOUCH_MIN);
    lv_obj_set_style_bg_color(dd, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(dd, COL_BORDER, 0);
    lv_obj_set_style_border_width(dd, 1, 0);
    lv_obj_set_style_radius(dd, 6, 0);
    lv_obj_set_style_text_font(dd, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(dd, COL_TEXT, 0);
    return dd;
}

static lv_obj_t * makeSlider(lv_obj_t * p, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * s = lv_slider_create(p);
    lv_obj_set_pos(s, x, y + 8);
    lv_obj_set_size(s, 240, 12);
    lv_slider_set_range(s, 10, 100);
    lv_obj_set_style_bg_color(s, COL_BG_PANEL, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s, COL_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, COL_ACCENT, LV_PART_KNOB);
    /* Knob generoso: 12px de trilho e fino para o dedo, mas o alvo de arraste e
     * o knob, nao o trilho. */
    lv_obj_set_style_pad_all(s, 12, LV_PART_KNOB);
    return s;
}

static void sampleEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    uint32_t i = lv_dropdown_get_selected(dd_sample);
    if(i < sizeof(sampleOpts) / sizeof(sampleOpts[0]))
        mdcap.settings.general.sampleIntervalS = sampleOpts[i];
}

static void averageEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    uint32_t i = lv_dropdown_get_selected(dd_average);
    if(i < sizeof(averageOpts) / sizeof(averageOpts[0]))
        mdcap.settings.general.averageIntervalMin = averageOpts[i];
}

static void brightEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    int32_t v = lv_slider_get_value(sl_bright);
    mdcap.settings.general.backLigth = (uint8_t)v;
    lv_label_set_text_fmt(lb_bright, "Brilho  %d%%", (int)v);
}

static void volumeEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    int32_t v = lv_slider_get_value(sl_volume);
    mdcap.settings.general.volume = (uint8_t)v;
    lv_label_set_text_fmt(lb_volume, "Volume do alarme  %d%%", (int)v);
}

static void alarmsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalAlarmsScreen();
}

static void serviceEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalServiceScreen();
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(guiCanGoBack()) guiBack();
    else               loadCalHomeScreen();
}

static void dateTimeEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* general.c e anterior ao guiShowPage e so remove o proprio flag HIDDEN —
     * apareceria atras desta tela. Esconder tudo antes resolve. */
    guiShowPage(NULL);
    loadGeneralScreen();
}

void calSettingsInit(void)
{
    wd_calSettingsPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calSettingsPage, 800, SCR_H);
    lv_obj_set_pos(wd_calSettingsPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calSettingsPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calSettingsPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calSettingsPage, 0, 0);
    lv_obj_set_style_radius(wd_calSettingsPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calSettingsPage, 0, 0);
    lv_obj_add_flag(wd_calSettingsPage, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * title = lv_label_create(wd_calSettingsPage);
    lv_label_set_text(title, "Configuracoes");
    lv_obj_set_style_text_font(title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(title, COL_TEXT, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 24, 14);

    /* ----- coluna esquerda: o que muda o exame ----- */
    sectionLabel(wd_calSettingsPage, "Intervalo entre amostras", 24, 62);
    dd_sample = makeDropdown(wd_calSettingsPage, "10 s\n30 s\n60 s", 24, 86);
    lv_obj_add_event_cb(dd_sample, sampleEvent, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t * hint = lv_label_create(wd_calSettingsPage);
    lv_label_set_text(hint, "Define a resolucao da tendencia e o tamanho do exame.\n"
                            "A 10 s, uma hora ocupa cerca de 8 KB.");
    lv_obj_set_style_text_font(hint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(hint, COL_TEXT_TER, 0);
    lv_obj_set_width(hint, 320);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(hint, 24, 138);

    sectionLabel(wd_calSettingsPage, "Intervalo de media", 24, 190);
    dd_average = makeDropdown(wd_calSettingsPage, "1 min\n5 min\n10 min", 24, 214);
    lv_obj_add_event_cb(dd_average, averageEvent, LV_EVENT_VALUE_CHANGED, NULL);

    /* ----- coluna direita: o que muda o aparelho ----- */
    lb_bright = sectionLabel(wd_calSettingsPage, "Brilho", 420, 62);
    sl_bright = makeSlider(wd_calSettingsPage, 420, 86);
    lv_obj_add_event_cb(sl_bright, brightEvent, LV_EVENT_VALUE_CHANGED, NULL);

    lb_volume = sectionLabel(wd_calSettingsPage, "Volume do alarme", 420, 148);
    sl_volume = makeSlider(wd_calSettingsPage, 420, 172);
    lv_obj_add_event_cb(sl_volume, volumeEvent, LV_EVENT_VALUE_CHANGED, NULL);

    /* Volume zero nao e oferecido de proposito: silenciar alarme por
     * configuracao contraria a IEC 60601-1-8. Silenciar temporariamente e
     * funcao do botao de alarme, com retorno automatico — nao de um ajuste
     * que fica esquecido. O minimo do slider e 10%. */
    lv_obj_t * warn = lv_label_create(wd_calSettingsPage);
    lv_label_set_text(warn, "O alarme nao pode ser silenciado por configuracao.");
    lv_obj_set_style_text_font(warn, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(warn, COL_TEXT_TER, 0);
    lv_obj_set_pos(warn, 420, 210);

    sectionLabel(wd_calSettingsPage, "Data, hora e idioma", 420, 250);
    lv_obj_t * bt_dt = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_dt, 300, TOUCH_MIN);
    lv_obj_set_pos(bt_dt, 420, 274);
    lv_obj_set_style_radius(bt_dt, 6, 0);
    lv_obj_set_style_bg_color(bt_dt, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_dt, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_dt, 1, 0);
    lv_obj_t * lbdt = lv_label_create(bt_dt);
    lv_label_set_text(lbdt, "Abrir ajustes gerais");
    lv_obj_set_style_text_font(lbdt, &lv_font_tt_20, 0);
    lv_obj_center(lbdt);
    lv_obj_add_event_cb(bt_dt, dateTimeEvent, LV_EVENT_CLICKED, NULL);

    /* Limites de alarme entram aqui, na coluna do que muda o exame: e ajuste
     * por paciente, nao manutencao do aparelho. */
    lv_obj_t * bt_alm = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_alm, 300, TOUCH_MIN);
    lv_obj_set_pos(bt_alm, 24, 280);
    lv_obj_set_style_radius(bt_alm, 6, 0);
    lv_obj_set_style_bg_color(bt_alm, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_alm, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_alm, 1, 0);
    lv_obj_t * lbalm = lv_label_create(bt_alm);
    lv_label_set_text(lbalm, "Limites de alarme");
    lv_obj_set_style_text_font(lbalm, &lv_font_tt_20, 0);
    lv_obj_center(lbalm);
    lv_obj_add_event_cb(bt_alm, alarmsEvent, LV_EVENT_CLICKED, NULL);

    /* Servico entra pelos ajustes e nao pela tela inicial: quem procura
     * diagnostico de enlace e o tecnico chamado, nao quem vai medir um
     * paciente. A tela inicial fica com os tres destinos do uso normal. */
    lv_obj_t * bt_svc = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_svc, 300, TOUCH_MIN);
    lv_obj_set_pos(bt_svc, 420, 330);
    lv_obj_set_style_radius(bt_svc, 6, 0);
    lv_obj_set_style_bg_color(bt_svc, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_svc, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_svc, 1, 0);
    lv_obj_t * lbsvc = lv_label_create(bt_svc);
    lv_label_set_text(lbsvc, "Servico e diagnostico");
    lv_obj_set_style_text_font(lbsvc, &lv_font_tt_20, 0);
    lv_obj_center(lbsvc);
    lv_obj_add_event_cb(bt_svc, serviceEvent, LV_EVENT_CLICKED, NULL);

    lv_obj_t * bt_back = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lv_obj_t * lbb = lv_label_create(bt_back);
    lv_label_set_text(lbb, "Voltar");
    lv_obj_set_style_text_font(lbb, &lv_font_tt_20, 0);
    lv_obj_center(lbb);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);
}

void loadCalSettingsScreen(void)
{
    /* Reflete o estado atual em vez de assumir o primeiro item: se a tela abrir
     * mostrando "10 s" enquanto a configuracao e 30, o operador acredita numa
     * coisa e o exame faz outra. */
    for(uint32_t i = 0; i < sizeof(sampleOpts) / sizeof(sampleOpts[0]); i++)
        if(mdcap.settings.general.sampleIntervalS == sampleOpts[i])
            lv_dropdown_set_selected(dd_sample, i);

    for(uint32_t i = 0; i < sizeof(averageOpts) / sizeof(averageOpts[0]); i++)
        if(mdcap.settings.general.averageIntervalMin == averageOpts[i])
            lv_dropdown_set_selected(dd_average, i);

    lv_slider_set_value(sl_bright, mdcap.settings.general.backLigth, LV_ANIM_OFF);
    lv_slider_set_value(sl_volume, mdcap.settings.general.volume, LV_ANIM_OFF);
    lv_label_set_text_fmt(lb_bright, "Brilho  %d%%", mdcap.settings.general.backLigth);
    lv_label_set_text_fmt(lb_volume, "Volume do alarme  %d%%", mdcap.settings.general.volume);

    guiEnter(loadCalSettingsScreen);
    guiShowPage(wd_calSettingsPage);
}
