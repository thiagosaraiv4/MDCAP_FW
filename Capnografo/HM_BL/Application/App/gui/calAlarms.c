/**
 * @file calAlarms.c
 * @brief Tela de limites de alarme (FW03).
 *
 * O motor de alarme (App/alarms.c) sabe QUE FiO2 fora da faixa e grave e RQ
 * fora da faixa e medio. Esta tela responde a outra pergunta: ONDE fica a
 * fronteira. Os dois vivem separados de proposito — a gravidade e do
 * equipamento, a fronteira e do paciente.
 *
 * Os limites moram em hmbl.settings.Alarms[], que ja existia com min, max e
 * enable por variavel. De fabrica as variaveis de calorimetria nascem com
 * alarme DESABILITADO, porque o limiar generico de 120 do capnografo nao faz
 * sentido em kcal/dia nem em mL/min: um paciente saudavel dispararia alarme
 * permanente.
 *
 * ATENCAO ao que esta tela nao e: os valores sugeridos aqui **nao sao limiares
 * clinicos validados**. Saem das faixas de plausibilidade fisiologica que o
 * codigo ja usa, e servem para exercitar o sistema antes da planilha de ERU.
 * A tela diz isso ao operador, em vez de deixar que ele suponha.
 */

#include "app.h"
#include "calAlarms.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calSettings.h"
#include "alarmStore.h"
#include "alarms.h"
#include "i18n.h"

/* ---------------------------------------------------------------------------
 * Tabela das variaveis editaveis
 *
 * Espelha o physRule[] de alarms.c: editar aqui uma variavel que o motor nao
 * vigia daria ao operador a impressao de ter configurado algo que nunca
 * dispara.
 * ------------------------------------------------------------------------- */
typedef struct {
    sensor_t     var;
    const char * name;
    const char * unit;
    int16_t      step;      /**< Incremento de um toque. */
    int16_t      lo;        /**< Menor valor ajustavel. */
    int16_t      hi;        /**< Maior valor ajustavel. */
    bool         centi;     /**< Guardado em centesimos; mostra com virgula. */
} limitRow_t;

/** Sugestao desta variavel, vinda de alarms.c. NULL se nao houver. */
static const alarmSuggestion_t * suggestionFor(sensor_t v)
{
    uint32_t n = 0;
    const alarmSuggestion_t * s = alarmsSuggestions(&n);
    for(uint32_t i = 0; i < n; i++) if(s[i].var == v) return &s[i];
    return NULL;
}

/* So apresentacao: rotulo, unidade, passo e faixa ajustavel. Os VALORES
 * sugeridos vem de alarms.c, para que resetSettings() e esta tela nao possam
 * discordar. */
static const limitRow_t rowDef[] = {
    { FiO2, "FiO2", "%",        1,   15,  100, false },
    { VO2,  "VO2",  "mL/min",  10,   50, 1000, false },
    { VCO2, "VCO2", "mL/min",  10,   50, 1000, false },
    { REE,  "REE",  "kcal/d",  50,  300, 5000, false },
    { RQ,   "RQ",   "",         5,   50,  160, true  },
    { FR,   "FR",   "irpm",     1,    4,   60, false },
};
#define ROW_N (sizeof(rowDef) / sizeof(rowDef[0]))

lv_obj_t * wd_calAlarmsPage;

typedef struct {
    lv_obj_t * swMin;
    lv_obj_t * swMax;
    lv_obj_t * lbMin;
    lv_obj_t * lbMax;
    lv_obj_t * step[2][2];   /**< [isMax][up]: os botoes de passo, para a bateria */
} limitWidgets_t;

static limitWidgets_t wg[ROW_N];
static lv_obj_t * wd_list;
static lv_obj_t * bt_backLim;   /* o Voltar, que grava: a bateria o aperta (R16-13) */
static lv_obj_t * lb_title;
static lv_obj_t * lb_warn;
static lv_obj_t * lb_hMin;
static lv_obj_t * lb_hMax;
static lv_obj_t * lb_back;
static lv_obj_t * lb_sug;

#define ROW_H   56
#define LIST_H  268
#define BTN_W   44

/* ---------------------------------------------------------------------------
 * Formatacao e atualizacao
 * ------------------------------------------------------------------------- */

/** RQ e o unico com casa decimal, e o lv_label_set_text_fmt nao tem %f. */
static void formatValue(char * out, size_t n, const limitRow_t * d, int16_t v)
{
    if(d->centi) lv_snprintf(out, n, "%d,%02d", v / 100, v % 100);
    else         lv_snprintf(out, n, "%d", v);
}

static void refreshRow(uint32_t i)
{
    const limitRow_t * d = &rowDef[i];
    char buf[16];

    bool onMin = hmbl.settings.Alarms[d->var].minEnable;
    bool onMax = hmbl.settings.Alarms[d->var].maxEnable;

    if(onMin) lv_obj_add_state(wg[i].swMin, LV_STATE_CHECKED);
    else      lv_obj_remove_state(wg[i].swMin, LV_STATE_CHECKED);
    if(onMax) lv_obj_add_state(wg[i].swMax, LV_STATE_CHECKED);
    else      lv_obj_remove_state(wg[i].swMax, LV_STATE_CHECKED);

    formatValue(buf, sizeof(buf), d, hmbl.settings.Alarms[d->var].min);
    lv_label_set_text(wg[i].lbMin, buf);
    /* Valor apagado quando o limite esta desligado: o numero continua ali para
     * quando religar, mas nao pode parecer que esta vigiando. */
    lv_obj_set_style_text_color(wg[i].lbMin, onMin ? COL_TEXT : COL_TEXT_TER, 0);

    formatValue(buf, sizeof(buf), d, hmbl.settings.Alarms[d->var].max);
    lv_label_set_text(wg[i].lbMax, buf);
    lv_obj_set_style_text_color(wg[i].lbMax, onMax ? COL_TEXT : COL_TEXT_TER, 0);
}

static void refreshAll(void)
{
    for(uint32_t i = 0; i < ROW_N; i++) refreshRow(i);
}

/**
 * Traz para a faixa ajustavel o que veio de fora dela.
 *
 * De fabrica as variaveis de calorimetria herdam DEFAULT_MIN_THRESHOLD 0 e
 * DEFAULT_MAX_THRESHOLD 120, que sao do capnografo e nao significam nada em
 * kcal/dia nem em mL/min. Sem isto a tela exibiria "0" onde o minimo ajustavel
 * de FiO2 e 15: um numero que ela propria nao deixa escolher.
 *
 * Trocar por um valor plausivel e seguro porque estes limites nascem
 * DESABILITADOS — nada esta sendo vigiado com eles. Se o limite ja estiver
 * ligado, respeita-se o que o operador ajustou e so se apara ao extremo da
 * faixa.
 */
static void normalize(void)
{
    for(uint32_t i = 0; i < ROW_N; i++) {
        const limitRow_t * d = &rowDef[i];
        int16_t * mn = &hmbl.settings.Alarms[d->var].min;
        int16_t * mx = &hmbl.settings.Alarms[d->var].max;

        const alarmSuggestion_t * sug = suggestionFor(d->var);

        if(*mn < d->lo || *mn > d->hi)
            *mn = (!hmbl.settings.Alarms[d->var].minEnable && sug)
                      ? sug->min : (*mn < d->lo ? d->lo : d->hi);

        if(*mx < d->lo || *mx > d->hi)
            *mx = (!hmbl.settings.Alarms[d->var].maxEnable && sug)
                      ? sug->max : (*mx < d->lo ? d->lo : d->hi);

        if(*mn > *mx) *mn = *mx;
    }
}

/* ---------------------------------------------------------------------------
 * Eventos
 *
 * O user_data carrega linha, qual limite e o sentido, empacotados num inteiro:
 * seis linhas vezes quatro botoes seriam 24 callbacks quase iguais.
 * ------------------------------------------------------------------------- */

#define TAG(row, isMax, delta) ((void *)(uintptr_t)(((row) << 2) | ((isMax) << 1) | (delta)))
#define TAG_ROW(t)   (((uintptr_t)(t)) >> 2)
#define TAG_ISMAX(t) ((((uintptr_t)(t)) >> 1) & 1u)
#define TAG_UP(t)    (((uintptr_t)(t)) & 1u)

static void stepEvent(lv_event_t * e)
{
    uintptr_t t = (uintptr_t)lv_event_get_user_data(e);
    uint32_t  i = (uint32_t)TAG_ROW(t);
    if(i >= ROW_N) return;

    const limitRow_t * d = &rowDef[i];
    int16_t * v = TAG_ISMAX(t) ? &hmbl.settings.Alarms[d->var].max
                               : &hmbl.settings.Alarms[d->var].min;

    int32_t nv = (int32_t)*v + (TAG_UP(t) ? d->step : -d->step);
    if(nv < d->lo) nv = d->lo;
    if(nv > d->hi) nv = d->hi;

    /* Minimo nao passa do maximo. Cruzados, TODA leitura fica fora de faixa e o
     * alarme dispara para sempre — o operador desligaria o alarme para calar,
     * que e exatamente o desfecho que a norma quer evitar. */
    if(TAG_ISMAX(t)) {
        if(nv < hmbl.settings.Alarms[d->var].min) nv = hmbl.settings.Alarms[d->var].min;
    }
    else {
        if(nv > hmbl.settings.Alarms[d->var].max) nv = hmbl.settings.Alarms[d->var].max;
    }

    *v = (int16_t)nv;
    refreshRow(i);
}

static void toggleEvent(lv_event_t * e)
{
    uintptr_t t = (uintptr_t)lv_event_get_user_data(e);
    uint32_t  i = (uint32_t)TAG_ROW(t);
    if(i >= ROW_N) return;

    lv_obj_t * sw = lv_event_get_target(e);
    bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);

    if(TAG_ISMAX(t)) hmbl.settings.Alarms[rowDef[i].var].maxEnable = on;
    else             hmbl.settings.Alarms[rowDef[i].var].minEnable = on;

    refreshRow(i);
}

static void suggestEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    calAlarmsLoadSuggested();
    refreshAll();
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);

    /* Grava na saida, e nao a cada toque: os botoes de passo disparam por
     * toque, e levar o VO2 de 100 a 500 sao quarenta eventos. */
    alarmStoreSaveIfChanged();

    /* Reconfigurou e gravou: o aviso de limites perdidos nao tem mais sobre o
     * que falar. Desligado aqui, e nao dentro do store, porque quem sabe que o
     * operador TERMINOU e a tela — o store so sabe que houve escrita.
     *
     * Sem condicao sobre ter mudado algo, de proposito. Sair sem mudar nada
     * tambem e uma decisao: quem abriu a tela depois do aviso e saiu conferiu
     * os limites, e manter o alarme depois disso o transformaria em ruido
     * permanente.
     *
     * MAS SO SE A GRAVACAO NAO FALHOU (R16-13, 16/10/2026). Era incondicional:
     * com a escrita falhando, o aviso sumia e, no proximo arranque, voltavam o
     * registro recusado ou os limites antigos, sem alarme nenhum. A falha em si
     * acende ALARM_TECH_CONFIG_SAVE, pelo alarmStore. */
    if(alarmStoreLastSaveResult() != ALARM_SAVE_FAILED)
        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);

    if(guiCanGoBack()) guiBack();
    else               loadCalSettingsScreen();
}

/* ---------------------------------------------------------------------------
 * Tabela das ajustaveis, para quem esta fora da tela (ver calAlarms.h)
 * ------------------------------------------------------------------------- */

lv_obj_t * calAlarmsBackButton(void) { return bt_backLim; }

lv_obj_t * calAlarmsStepButton(uint32_t row, bool isMax, bool up)
{
    if(row >= ROW_N) return NULL;
    return wg[row].step[isMax ? 1 : 0][up ? 1 : 0];
}

uint32_t calAlarmsEditableCount(void)
{
    return ROW_N;
}

bool calAlarmsEditableAt(uint32_t i, sensor_t * var, int16_t * lo, int16_t * hi)
{
    if(i >= ROW_N) return false;
    if(var) *var = rowDef[i].var;
    if(lo)  *lo  = rowDef[i].lo;
    if(hi)  *hi  = rowDef[i].hi;
    return true;
}

/* ---------------------------------------------------------------------------
 * Construcao
 * ------------------------------------------------------------------------- */

static lv_obj_t * stepBtn(lv_obj_t * parent, const char * txt, lv_coord_t x, void * tag)
{
    lv_obj_t * b = lv_button_create(parent);
    lv_obj_set_size(b, BTN_W, BTN_W);
    lv_obj_align(b, LV_ALIGN_LEFT_MID, x, 0);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_bg_color(b, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(b, COL_BORDER, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_border_color(b, COL_ACCENT, LV_STATE_PRESSED);

    lv_obj_t * l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(l, COL_TEXT, 0);
    lv_obj_center(l);

    lv_obj_add_event_cb(b, stepEvent, LV_EVENT_CLICKED, tag);
    return b;
}

static lv_obj_t * makeSwitch(lv_obj_t * parent, lv_coord_t x, void * tag)
{
    lv_obj_t * sw = lv_switch_create(parent);
    lv_obj_set_size(sw, 46, 24);
    lv_obj_align(sw, LV_ALIGN_LEFT_MID, x, 0);
    lv_obj_set_style_bg_color(sw, COL_BG_SURFACE, LV_PART_MAIN);
    lv_obj_set_style_border_color(sw, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_border_width(sw, 1, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, COL_ACCENT, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(sw, COL_TEXT_TER, LV_PART_KNOB);
    /* Area de toque maior que o desenho: o switch tem 24px de altura e o dedo
     * com luva nao acerta isso. */
    lv_obj_set_ext_click_area(sw, 12);
    lv_obj_add_event_cb(sw, toggleEvent, LV_EVENT_VALUE_CHANGED, tag);
    return sw;
}

static lv_obj_t * valueLabel(lv_obj_t * parent, lv_coord_t x)
{
    lv_obj_t * l = lv_label_create(parent);
    lv_obj_set_width(l, 72);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, x, 0);
    return l;
}

static void buildRow(uint32_t i)
{
    const limitRow_t * d = &rowDef[i];

    lv_obj_t * r = lv_obj_create(wd_list);
    lv_obj_set_size(r, 728, ROW_H - 4);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(r, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(r, COL_BORDER, 0);
    lv_obj_set_style_border_width(r, 1, 0);
    lv_obj_set_style_radius(r, 6, 0);
    lv_obj_set_style_pad_all(r, 0, 0);

    lv_obj_t * nm = lv_label_create(r);
    lv_label_set_text(nm, d->name);
    lv_obj_set_style_text_font(nm, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(nm, COL_TEXT, 0);
    lv_obj_align(nm, LV_ALIGN_LEFT_MID, 12, 0);

    lv_obj_t * un = lv_label_create(r);
    lv_label_set_text(un, d->unit);
    lv_obj_set_style_text_font(un, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(un, COL_TEXT_TER, 0);
    lv_obj_align(un, LV_ALIGN_LEFT_MID, 12, 18);

    wg[i].swMin = makeSwitch(r, 92,  TAG(i, 0, 0));
    wg[i].step[0][0] = stepBtn(r, "-", 150, TAG(i, 0, 0));
    wg[i].lbMin = valueLabel(r, 198);
    wg[i].step[0][1] = stepBtn(r, "+", 274, TAG(i, 0, 1));

    wg[i].swMax = makeSwitch(r, 384, TAG(i, 1, 0));
    wg[i].step[1][0] = stepBtn(r, "-", 442, TAG(i, 1, 0));
    wg[i].lbMax = valueLabel(r, 490);
    wg[i].step[1][1] = stepBtn(r, "+", 566, TAG(i, 1, 1));
}

void calAlarmsLoadSuggested(void)
{
    alarmsApplySuggestions(true);
}

void calAlarmsInit(void)
{
    wd_calAlarmsPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calAlarmsPage, 800, SCR_H);
    lv_obj_set_pos(wd_calAlarmsPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calAlarmsPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calAlarmsPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calAlarmsPage, 0, 0);
    lv_obj_set_style_radius(wd_calAlarmsPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calAlarmsPage, 0, 0);
    lv_obj_add_flag(wd_calAlarmsPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_calAlarmsPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 10);

    /* O aviso fica na tela e nao so no codigo: quem ajusta precisa saber que
     * os numeros oferecidos nao vieram de validacao clinica. */
    lb_warn = lv_label_create(wd_calAlarmsPage);
    lv_obj_set_style_text_font(lb_warn, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_warn, COL_WARN, 0);
    lv_obj_align(lb_warn, LV_ALIGN_TOP_LEFT, 24, 44);

    /* Cabecalho das colunas, uma vez so em vez de repetir "Min"/"Max" em cada
     * uma das seis linhas. */
    lb_hMin = lv_label_create(wd_calAlarmsPage);
    lv_obj_set_style_text_font(lb_hMin, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_hMin, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_hMin, 116, 68);

    lb_hMax = lv_label_create(wd_calAlarmsPage);
    lv_obj_set_style_text_font(lb_hMax, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_hMax, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_hMax, 408, 68);

    wd_list = lv_obj_create(wd_calAlarmsPage);
    lv_obj_set_size(wd_list, 752, LIST_H);
    lv_obj_set_pos(wd_list, 24, 88);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wd_list, 0, 0);
    lv_obj_set_style_pad_all(wd_list, 0, 0);
    lv_obj_set_style_pad_row(wd_list, 4, 0);
    lv_obj_set_flex_flow(wd_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(wd_list, LV_DIR_VER);
    lv_obj_set_scroll_snap_y(wd_list, LV_SCROLL_SNAP_START);
    lv_obj_set_style_bg_color(wd_list, COL_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(wd_list, 6, LV_PART_SCROLLBAR);

    for(uint32_t i = 0; i < ROW_N; i++) buildRow(i);

    normalize();

    lv_obj_t * bt_back = lv_button_create(wd_calAlarmsPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -20);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);
    bt_backLim = bt_back;

    lv_obj_t * bt_sug = lv_button_create(wd_calAlarmsPage);
    lv_obj_set_size(bt_sug, 280, TOUCH_MIN);
    lv_obj_align(bt_sug, LV_ALIGN_BOTTOM_RIGHT, -24, -20);
    lv_obj_set_style_radius(bt_sug, 6, 0);
    lv_obj_set_style_bg_color(bt_sug, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_sug, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_sug, 1, 0);
    lb_sug = lv_label_create(bt_sug);
    lv_obj_set_style_text_font(lb_sug, &lv_font_tt_20, 0);
    lv_obj_center(lb_sug);
    lv_obj_add_event_cb(bt_sug, suggestEvent, LV_EVENT_CLICKED, NULL);

    calAlarmsTranslateWidgets();
    refreshAll();
}

void calAlarmsTranslateWidgets(void)
{
    lv_label_set_text(lb_title, TXT(STR_LIMITS_TITLE));
    lv_label_set_text(lb_warn,  TXT(STR_LIMITS_WARN));
    lv_label_set_text(lb_hMin,  TXT(STR_MIN));
    lv_label_set_text(lb_hMax,  TXT(STR_MAX));
    lv_label_set_text(lb_back,  TXT(STR_BACK));
    lv_label_set_text(lb_sug,   TXT(STR_LOAD_SUGGESTED));
}

void loadCalAlarmsScreen(void)
{
    lv_obj_scroll_to_y(wd_list, 0, LV_ANIM_OFF);
    normalize();
    refreshAll();
    guiEnter(loadCalAlarmsScreen);
    guiShowPage(wd_calAlarmsPage);
}
