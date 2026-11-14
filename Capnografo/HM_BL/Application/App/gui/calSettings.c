/**
 * @file calSettings.c
 * @brief Tela de configuracoes do calorimetro (SW05).
 */

#include "app.h"
#include "settingsStore.h"
#include "calSettings.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "general.h"
#include "calorimeter.h"
#include "calHome.h"
#include "calService.h"
#include "calAlarms.h"
#include "i18n.h"
#include "calCalib.h"
#include "predicted.h"

lv_obj_t * wd_calSettingsPage;

static lv_obj_t * dd_sample;
static lv_obj_t * dd_average;
static lv_obj_t * sl_bright;
static lv_obj_t * sl_volume;
static lv_obj_t * lb_title;
static lv_obj_t * lb_secSample;
static lv_obj_t * lb_hint;
static lv_obj_t * lb_secAvg;
static lv_obj_t * lb_warn;
static lv_obj_t * lb_secDate;
static lv_obj_t * lb_btDate;
static lv_obj_t * lb_btAlarms;
static lv_obj_t * lb_btSvc;
static lv_obj_t * lb_btCal;
static lv_obj_t * lb_secPred;
static lv_obj_t * dd_pred;
static lv_obj_t * lb_predHint;
static lv_obj_t * bt_dt;
static lv_obj_t * bt_cal;
static lv_obj_t * bt_svc;
static lv_obj_t * lb_back;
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

    /* E a FAIXA DE TOQUE cresce ate TOUCH_MIN, sem engordar o trilho.
     *
     * O comentario acima resolvia o arraste e deixava passar o toque direto: o
     * LVGL deixa tocar em qualquer ponto do trilho para saltar o valor, e essa
     * faixa media 26 px — 5 mm, contra os 8,4 mm que o TOUCH_MIN existe para
     * garantir. Com luva, metade dos toques cai fora.
     *
     * ext_click_area e o mesmo recurso ja usado no sino da barra de status e
     * nos interruptores dos limites de alarme: aumenta o alvo sem mudar um
     * pixel do que se ve. */
    lv_obj_set_ext_click_area(s, (TOUCH_MIN - 12) / 2);
    return s;
}

static void sampleEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    uint32_t i = lv_dropdown_get_selected(dd_sample);
    if(i < sizeof(sampleOpts) / sizeof(sampleOpts[0]))
        hmbl.settings.general.sampleIntervalS = sampleOpts[i];
}

static void averageEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    uint32_t i = lv_dropdown_get_selected(dd_average);
    if(i < sizeof(averageOpts) / sizeof(averageOpts[0]))
        hmbl.settings.general.averageIntervalMin = averageOpts[i];
}

static void brightEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    int32_t v = lv_slider_get_value(sl_bright);
    hmbl.settings.general.backLigth = (uint8_t)v;
    /* Ao vivo, a cada passo do arraste: e so escrever um registrador. Gravar
     * na memoria continua sendo so ao sair (backEvent). */
    backlightApply((uint8_t)v);
    lv_label_set_text_fmt(lb_bright, "%s  %d%%", TXT(STR_BRIGHTNESS), (int)v);
}

static void volumeEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    int32_t v = lv_slider_get_value(sl_volume);
    hmbl.settings.general.volume = (uint8_t)v;
    lv_label_set_text_fmt(lb_volume, "%s  %d%%", TXT(STR_VOLUME), (int)v);
}

static void alarmsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalAlarmsScreen();
}

static void predEvent(lv_event_t * e)
{
    predictedSelect((predictedEq_t)lv_dropdown_get_selected(lv_event_get_target(e)));
}

static void calibEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalCalibScreen();
}

static void serviceEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalServiceScreen();
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* Ao SAIR, e nao a cada alteracao: o slider de brilho dispara a cada passo
     * do arraste, e gravar por evento castigaria a flash do MCU a toa. */
    settingsStoreSaveIfChanged();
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

    lb_title = lv_label_create(wd_calSettingsPage);
    
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 14);

    /* ----- coluna esquerda: o que muda o exame ----- */
    lb_secSample = sectionLabel(wd_calSettingsPage, "", 24, 62);
    dd_sample = makeDropdown(wd_calSettingsPage, "10 s\n30 s\n60 s", 24, 86);
    lv_obj_add_event_cb(dd_sample, sampleEvent, LV_EVENT_VALUE_CHANGED, NULL);

    lb_hint = lv_label_create(wd_calSettingsPage);
    
    lv_obj_set_style_text_font(lb_hint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_hint, COL_TEXT_TER, 0);
    lv_obj_set_width(lb_hint, 370);
    lv_label_set_long_mode(lb_hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(lb_hint, 24, 138);

    lb_secAvg = sectionLabel(wd_calSettingsPage, "", 24, 184);
    dd_average = makeDropdown(wd_calSettingsPage, "1 min\n5 min\n10 min", 24, 208);
    lv_obj_add_event_cb(dd_average, averageEvent, LV_EVENT_VALUE_CHANGED, NULL);

    /* A equacao de predito e ajuste de EXAME e nao de aparelho, entao fica na
     * coluna esquerda com o intervalo de amostragem e o de media. */
    lb_secPred = sectionLabel(wd_calSettingsPage, "", 24, 262);
    dd_pred = makeDropdown(wd_calSettingsPage, predictedOptions(), 24, 286);
    lv_obj_add_event_cb(dd_pred, predEvent, LV_EVENT_VALUE_CHANGED, NULL);

    lb_predHint = lv_label_create(wd_calSettingsPage);
    lv_obj_set_style_text_font(lb_predHint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_predHint, COL_TEXT_TER, 0);
    lv_obj_set_width(lb_predHint, 370);
    lv_label_set_long_mode(lb_predHint, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(lb_predHint, 24, 336);

    /* ----- coluna direita: o que muda o aparelho ----- */
    /* Estes dois nascem ja no idioma corrente. O texto e sobrescrito com o
     * valor ("Brilho  70%") antes da tela aparecer, entao o literal nunca
     * chegava ao operador — mas ficava ali como isca para quem editasse a
     * linha achando que era o texto de verdade. */
    lb_bright = sectionLabel(wd_calSettingsPage, TXT(STR_BRIGHTNESS), 420, 62);
    sl_bright = makeSlider(wd_calSettingsPage, 420, 86);
    lv_obj_add_event_cb(sl_bright, brightEvent, LV_EVENT_VALUE_CHANGED, NULL);

    lb_volume = sectionLabel(wd_calSettingsPage, TXT(STR_VOLUME), 420, 148);
    sl_volume = makeSlider(wd_calSettingsPage, 420, 172);
    lv_obj_add_event_cb(sl_volume, volumeEvent, LV_EVENT_VALUE_CHANGED, NULL);

    /* Volume zero nao e oferecido de proposito: silenciar alarme por
     * configuracao contraria a IEC 60601-1-8. Silenciar temporariamente e
     * funcao do botao de alarme, com retorno automatico — nao de um ajuste
     * que fica esquecido. O minimo do slider e 10%. */
    lb_warn = lv_label_create(wd_calSettingsPage);
    
    lv_obj_set_style_text_font(lb_warn, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_warn, COL_TEXT_TER, 0);
    lv_obj_set_pos(lb_warn, 420, 206);

/* Tres botoes empilhados a partir daqui, com passo de 50 px (44 de altura
 * mais 6 de folga): data/hora/idioma, calibracao e servico.
 *
 * As posicoes estao juntas de proposito. Quando a calibracao foi acrescentada
 * ela recebeu 274, que era EXATAMENTE a posicao do botao de data e hora — e o
 * botao novo, criado depois, ficou por cima engolindo o toque. A tela de data,
 * hora e idioma ficou inalcancavel sem que nada acusasse: compila, aparece na
 * captura (o tour a abre por atalho) e o teste de navegacao nao tinha caso
 * nenhum para os botoes desta tela. Agora tem. */
#define SET_BTN_X    420
#define SET_BTN_Y0   240
#define SET_BTN_STEP 50

    /* Sem rotulo de secao: os quatro botoes se descrevem sozinhos, e um
     * rotulo que nomeia so o primeiro deles e pior que nenhum. */
    lb_secDate = NULL;
    bt_dt = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_dt, 300, TOUCH_MIN);
    lv_obj_set_pos(bt_dt, SET_BTN_X, SET_BTN_Y0);
    lv_obj_set_style_radius(bt_dt, 6, 0);
    lv_obj_set_style_bg_color(bt_dt, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_dt, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_dt, 1, 0);
    lb_btDate = lv_label_create(bt_dt);
    
    lv_obj_set_style_text_font(lb_btDate, &lv_font_tt_20, 0);
    lv_obj_center(lb_btDate);
    lv_obj_add_event_cb(bt_dt, dateTimeEvent, LV_EVENT_CLICKED, NULL);

    /* Limites de alarme entram aqui, na coluna do que muda o exame: e ajuste
     * por paciente, nao manutencao do aparelho. */
    lv_obj_t * bt_alm = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_alm, 300, TOUCH_MIN);
    /* Passou para a coluna DIREITA, como quarto destino.
     *
     * Ficava a esquerda em y=280, e a equacao de predito com a dica dela
     * passaram a ocupar 256..366 ali. Empurrado para baixo, encostava no
     * "Voltar"; a esquerda nao cabe mais. A direita ja e a coluna dos destinos
     * — data/hora, calibracao e servico — e limites de alarme e um deles. */
    lv_obj_set_pos(bt_alm, SET_BTN_X, SET_BTN_Y0 + 3 * SET_BTN_STEP);
    lv_obj_set_style_radius(bt_alm, 6, 0);
    lv_obj_set_style_bg_color(bt_alm, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_alm, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_alm, 1, 0);
    lb_btAlarms = lv_label_create(bt_alm);
    
    lv_obj_set_style_text_font(lb_btAlarms, &lv_font_tt_20, 0);
    lv_obj_center(lb_btAlarms);
    lv_obj_add_event_cb(bt_alm, alarmsEvent, LV_EVENT_CLICKED, NULL);

    /* Servico entra pelos ajustes e nao pela tela inicial: quem procura
     * diagnostico de enlace e o tecnico chamado, nao quem vai medir um
     * paciente. A tela inicial fica com os tres destinos do uso normal. */
    bt_svc = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_svc, 300, TOUCH_MIN);
    lv_obj_set_pos(bt_svc, SET_BTN_X, SET_BTN_Y0 + 2 * SET_BTN_STEP);
    lv_obj_set_style_radius(bt_svc, 6, 0);
    lv_obj_set_style_bg_color(bt_svc, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_svc, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_svc, 1, 0);
    lb_btSvc = lv_label_create(bt_svc);
    
    lv_obj_set_style_text_font(lb_btSvc, &lv_font_tt_20, 0);
    lv_obj_center(lb_btSvc);
    lv_obj_add_event_cb(bt_svc, serviceEvent, LV_EVENT_CLICKED, NULL);

    /* Calibracao entra aqui pela mesma razao de Servico: quem revisa fator de
     * calibracao e o tecnico. Fica acima do Servico, porque calibracao e
     * rotina periodica e diagnostico e excecao. */
    bt_cal = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_cal, 300, TOUCH_MIN);
    lv_obj_set_pos(bt_cal, SET_BTN_X, SET_BTN_Y0 + SET_BTN_STEP);
    lv_obj_set_style_radius(bt_cal, 6, 0);
    lv_obj_set_style_bg_color(bt_cal, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_cal, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_cal, 1, 0);
    lb_btCal = lv_label_create(bt_cal);
    lv_obj_set_style_text_font(lb_btCal, &lv_font_tt_20, 0);
    lv_obj_center(lb_btCal);
    lv_obj_add_event_cb(bt_cal, calibEvent, LV_EVENT_CLICKED, NULL);

    lv_obj_t * bt_back = lv_button_create(wd_calSettingsPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    calSettingsTranslateWidgets();
}

lv_obj_t * calSettingsDateButton(void)  { return bt_dt; }
lv_obj_t * calSettingsCalibButton(void) { return bt_cal; }
lv_obj_t * calSettingsSvcButton(void)   { return bt_svc; }
lv_obj_t * calSettingsPredDropdown(void) { return dd_pred; }
lv_obj_t * calSettingsBrightSlider(void) { return sl_bright; }

void calSettingsTranslateWidgets(void)
{
    lv_label_set_text(lb_btCal, TXT(STR_CAL_BTN));
    lv_label_set_text(lb_secPred,  TXT(STR_PRED_EQ));
    lv_label_set_text(lb_predHint, TXT(STR_PRED_HINT));

    /* Nomes de autor nao traduzem, mas a selecao tem de sobreviver: reescrever
     * as opcoes zera o dropdown. */
    {
        uint32_t sel = lv_dropdown_get_selected(dd_pred);
        lv_dropdown_set_options(dd_pred, predictedOptions());
        lv_dropdown_set_selected(dd_pred, sel);
    }
    lv_label_set_text(lb_title,     TXT(STR_SETTINGS_TITLE));
    lv_label_set_text(lb_secSample, TXT(STR_SAMPLE_INTERVAL));
    lv_label_set_text(lb_hint,      TXT(STR_SAMPLE_HINT));
    lv_label_set_text(lb_secAvg,    TXT(STR_AVG_INTERVAL));
    lv_label_set_text(lb_warn,      TXT(STR_ALARM_CANNOT_MUTE));
    lv_label_set_text(lb_btDate,    TXT(STR_OPEN_GENERAL));
    lv_label_set_text(lb_btAlarms,  TXT(STR_ALARM_LIMITS));
    lv_label_set_text(lb_btSvc,     TXT(STR_SERVICE_DIAG));
    lv_label_set_text(lb_back,      TXT(STR_BACK));

    lv_label_set_text_fmt(lb_bright, "%s  %d%%", TXT(STR_BRIGHTNESS),
                          hmbl.settings.general.backLigth);
    lv_label_set_text_fmt(lb_volume, "%s  %d%%", TXT(STR_VOLUME),
                          hmbl.settings.general.volume);
}

void loadCalSettingsScreen(void)
{
    /* Reflete o estado atual em vez de assumir o primeiro item: se a tela abrir
     * mostrando "10 s" enquanto a configuracao e 30, o operador acredita numa
     * coisa e o exame faz outra. */
    for(uint32_t i = 0; i < sizeof(sampleOpts) / sizeof(sampleOpts[0]); i++)
        if(hmbl.settings.general.sampleIntervalS == sampleOpts[i])
            lv_dropdown_set_selected(dd_sample, i);

    for(uint32_t i = 0; i < sizeof(averageOpts) / sizeof(averageOpts[0]); i++)
        if(hmbl.settings.general.averageIntervalMin == averageOpts[i])
            lv_dropdown_set_selected(dd_average, i);

    /* Gravada, a equacao pode nao ser a primeira da lista (AUD-CORE-APP-012). */
    lv_dropdown_set_selected(dd_pred, (uint32_t)predictedSelected());

    lv_slider_set_value(sl_bright, hmbl.settings.general.backLigth, LV_ANIM_OFF);
    lv_slider_set_value(sl_volume, hmbl.settings.general.volume, LV_ANIM_OFF);
    lv_label_set_text_fmt(lb_bright, "%s  %d%%", TXT(STR_BRIGHTNESS), hmbl.settings.general.backLigth);
    lv_label_set_text_fmt(lb_volume, "%s  %d%%", TXT(STR_VOLUME), hmbl.settings.general.volume);

    guiEnter(loadCalSettingsScreen);
    guiShowPage(wd_calSettingsPage);
}
