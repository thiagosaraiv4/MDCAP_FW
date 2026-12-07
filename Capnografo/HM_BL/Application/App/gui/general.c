/**
 * @file screenGeneral.c
 * @brief Implementation file for Screen General module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen General functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "app.h"
#include "settingsStore.h"
#include "guiNav.h"
#include "i18n.h"
#include "mdiTheme.h"
#include "calHome.h"
#include "calSettings.h"
#include "calorimeter.h"
#include "general.h"

lv_obj_t *wd_general;
static lv_obj_t *lb_title;
static lv_obj_t *cb_idiom;
static lv_obj_t *cb_dateFormat;
static lv_obj_t *cb_HourFormat;
static lv_obj_t *lb_idiom;
static lv_obj_t *lb_dateFormat;
static lv_obj_t *lb_HourFormat;
static lv_obj_t *cb_theme;
static lv_obj_t *lb_theme;
static lv_obj_t *lb_themeHint;

static lv_obj_t *wd_Hour;
static lv_obj_t *lb_hour;
static lv_obj_t *lb_min;
static lv_obj_t *lb_sec;
static lv_obj_t *rl_hour;
static lv_obj_t *rl_min;
static lv_obj_t *rl_sec;

static lv_obj_t *wd_date;
static lv_obj_t *lb_year;
static lv_obj_t *lb_day;
static lv_obj_t *lb_month;
static lv_obj_t *rl_month;
static lv_obj_t *rl_year;
static lv_obj_t *rl_day;

static lv_obj_t *bt_back;
static lv_obj_t *lb_back;

static lv_group_t * generalPageGroup;

static void event_handler(lv_event_t * e);
static void syncRollersToClock(void);
static void relogioTick(lv_timer_t * t);

const char * cstr_day = "01\n02\n03\n04\n05\n06\n07\n08\n09\n10"
                        "\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20"
                        "\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31";
const char * cstr_hour= "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10"
                        "\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23";
/* O primeiro ano da lista. Estava repetido como literal no calculo do
 * tm_year, entao acrescentar um ano a lista exigia lembrar de mexer nos
 * dois lugares.
 *
 * E o primeiro ano que o relogio aceita (R16-11, decisao D-15): a lista
 * comecava em 2024, e escolher 2024 ou 2025 deixaria o aparelho "sem hora",
 * com o alarme pedindo para acertar a hora que se acabou de acertar. */
#define ROLLER_YEAR0 APP_CLOCK_YEAR_MIN
const char * cstr_year= "2026\n2027\n2028\n2029\n2030\n2031"
                        "\n2032\n2033\n2034\n2035\n2036\n2037\n2038\n2039\n2040";
const char * cstr_min= "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10"
                       "\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20"
                       "\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30"
                       "\n31\n32\n33\n34\n35\n36\n37\n38\n39\n40"
                       "\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50"
                       "\n51\n52\n53\n54\n55\n56\n57\n58\n59";

/* A tabela de textos desta tela mora em App/i18n.c, como as das demais.
 *
 * Havia aqui um enum LangKeys, um array langGeneral[] e um TR() proprios,
 * herdados do capnografo. Duas tabelas para o mesmo fim significavam que
 * acrescentar idioma exigia lembrar das duas — e foi por isso que esta
 * ficou sendo a unica tela que se retraduzia sozinha, fora de
 * i18nRetranslateAll(). */

void generalTranslateWidgets(void);

/**
 * @brief Initializes the general settings screen.
 *
 * This function sets up various UI elements and their properties for displaying
 * and configuring general settings.
 */

/**
 * Aplica a paleta MDI por cima dos estilos herdados do capnografo.
 *
 * Sobrepor em vez de reescrever a tela: o layout desta tela funciona e o que
 * destoava era so a aparencia — fundo claro demais, titulo em azul de link e o
 * azul padrao do LVGL na selecao dos rollers, que colide com o vermelho de
 * alarme por ser igualmente saturado. Estilo local vence o add_style anterior,
 * entao mainPageStyle/TitleStyle/buttonStyle continuam aplicados e sem efeito
 * visivel. Some quando a tela for refeita no padrao das demais.
 */
static void applyMdiTheme(void)
{
    lv_obj_set_style_bg_color(wd_general, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_general, 0, 0);
    lv_obj_set_style_radius(wd_general, 0, 0);

    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);

    lv_obj_t * const labels[] = { lb_idiom, lb_dateFormat, lb_HourFormat,
                                  lb_theme,
                                  lb_hour, lb_min, lb_sec,
                                  lb_day, lb_month, lb_year };
    for(unsigned i = 0; i < sizeof(labels) / sizeof(labels[0]); i++) {
        lv_obj_set_style_text_font(labels[i], &lv_font_tt_16, 0);
        lv_obj_set_style_text_color(labels[i], COL_TEXT_SEC, 0);
    }

    lv_obj_t * const drops[] = { cb_idiom, cb_dateFormat, cb_HourFormat,
                                 cb_theme };
    for(unsigned i = 0; i < sizeof(drops) / sizeof(drops[0]); i++) {
        lv_obj_set_style_bg_color(drops[i], COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(drops[i], COL_BORDER, 0);
        lv_obj_set_style_border_width(drops[i], 1, 0);
        lv_obj_set_style_radius(drops[i], 6, 0);
        lv_obj_set_style_text_font(drops[i], &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(drops[i], COL_TEXT, 0);

        /* A lista aberta e um objeto separado e nao herda o estilo do campo. */
        lv_obj_t * list = lv_dropdown_get_list(drops[i]);
        if(list) {
            lv_obj_set_style_bg_color(list, COL_BG_PANEL, 0);
            lv_obj_set_style_border_color(list, COL_BORDER, 0);
            lv_obj_set_style_text_font(list, &lv_font_tt_20, 0);
            lv_obj_set_style_text_color(list, COL_TEXT, 0);
            lv_obj_set_style_bg_color(list, COL_ACCENT, LV_PART_SELECTED | LV_STATE_CHECKED);
            lv_obj_set_style_text_color(list, COL_ON_ACCENT, LV_PART_SELECTED | LV_STATE_CHECKED);
        }
    }

    lv_obj_t * const panels[] = { wd_Hour, wd_date };
    for(unsigned i = 0; i < sizeof(panels) / sizeof(panels[0]); i++) {
        lv_obj_set_style_bg_opa(panels[i], LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(panels[i], COL_BG_SURFACE, 0);
        lv_obj_set_style_border_color(panels[i], COL_BORDER, 0);
        lv_obj_set_style_border_width(panels[i], 1, 0);
        lv_obj_set_style_radius(panels[i], 8, 0);
    }

    lv_obj_t * const rollers[] = { rl_hour, rl_min, rl_sec,
                                   rl_day, rl_month, rl_year };
    for(unsigned i = 0; i < sizeof(rollers) / sizeof(rollers[0]); i++) {
        lv_obj_set_style_bg_color(rollers[i], COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(rollers[i], COL_BORDER, 0);
        lv_obj_set_style_border_width(rollers[i], 1, 0);
        lv_obj_set_style_radius(rollers[i], 6, 0);
        lv_obj_set_style_text_font(rollers[i], &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(rollers[i], COL_TEXT_SEC, 0);
        /* Teal e nao o azul padrao: o azul do LVGL tem saturacao de cor de
         * alarme e disputa atencao com o vermelho na mesma tela. */
        lv_obj_set_style_bg_color(rollers[i], COL_ACCENT, LV_PART_SELECTED);
        lv_obj_set_style_text_color(rollers[i], COL_ON_ACCENT, LV_PART_SELECTED);
        lv_obj_set_style_border_width(rollers[i], 0, LV_PART_SELECTED);
    }

    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_back, COL_TEXT, 0);
}

void screenGeneralInit(void)
{
    wd_general = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_general, 800, 440);
    lv_obj_align(wd_general, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_flag(wd_general, LV_OBJ_FLAG_HIDDEN); // Initially hide the screen
    lv_obj_add_style(wd_general, &mainPageStyle, 0); // Apply main page style

    lb_title = lv_label_create(wd_general);
    lv_label_set_text(lb_title, TXT(STR_GEN_TITLE));
    //lv_label_set_size(lb_title, 40);
    lv_obj_set_pos(lb_title, 32, -5); // Position the title label
    lv_obj_set_style_text_font(lb_title, &lv_font_tt, 0);
    lv_obj_add_style(lb_title, &TitleStyle, 0);

    cb_idiom = lv_dropdown_create(wd_general);
    lv_dropdown_set_symbol(cb_idiom, ICON_DOWN_OPEN);
    lv_dropdown_set_options(cb_idiom, TXT(STR_GEN_LANG_OPTS));
    /* PASSO DE 72 px, e nao 90: o seletor de tema entrou como quarto
     * item desta coluna em 09/09/2026 e nao havia folga. Cada bloco e
     * rotulo (21) mais campo (46); com 72 sobram 5 px entre eles. */
    lv_obj_set_pos(cb_idiom,  32, 70);
    lv_obj_set_size(cb_idiom, 232, 46); // Position and size the language dropdown

    lb_idiom = lv_label_create(wd_general);
    lv_obj_align_to(lb_idiom, cb_idiom, LV_ALIGN_OUT_TOP_LEFT, 0, -5);
    lv_label_set_text(lb_idiom, TXT(STR_GEN_LANG)); // Position and label the language label
    lv_obj_add_event_cb(cb_idiom, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    cb_dateFormat = lv_dropdown_create(wd_general);
    lv_dropdown_set_symbol(cb_dateFormat, ICON_DOWN_OPEN);
    lv_dropdown_set_options(cb_dateFormat, TXT(STR_GEN_DATEFMT_OPTS));
    lv_obj_set_pos(cb_dateFormat,  32, 142);
    lv_obj_set_size(cb_dateFormat, 232, 46); // Position and size the date format dropdown
    lv_obj_add_event_cb(cb_dateFormat, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_dateFormat = lv_label_create(wd_general);
    lv_obj_align_to(lb_dateFormat, cb_dateFormat, LV_ALIGN_OUT_TOP_LEFT, 0, -5);
    lv_label_set_text(lb_dateFormat, TXT(STR_GEN_DATEFMT)); // Position and label the date format label

    cb_HourFormat = lv_dropdown_create(wd_general);
    lv_dropdown_set_symbol(cb_HourFormat, ICON_DOWN_OPEN);
    lv_dropdown_set_options(cb_HourFormat, TXT(STR_GEN_HOURFMT_OPTS));
    lv_obj_set_pos(cb_HourFormat,  32, 214);
    lv_obj_set_size(cb_HourFormat, 232, 46); // Position and size the hour format dropdown
    lv_obj_add_event_cb(cb_HourFormat, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_HourFormat = lv_label_create(wd_general);
    lv_obj_align_to(lb_HourFormat, cb_HourFormat, LV_ALIGN_OUT_TOP_LEFT, 0, -5);
    lv_label_set_text(lb_HourFormat, TXT(STR_GEN_HOURFMT)); // Position and label the hour format label

    /* ----- tema da tela -----
     *
     * Fica aqui, e nao na tela de Configuracoes, porque e ajuste de CONFORTO,
     * como idioma e formato de data -- e porque a de Configuracoes esta cheia:
     * a coluna direita dela vai ate y=434 numa pagina de 440.
     *
     * O seletor grava o tema PENDENTE, nao o ativo. Trocar o ativo com as
     * telas ja montadas repintaria so os 87 sitios que rodam depois da
     * construcao, deixando a tela com dois temas ao mesmo tempo. Por isso o
     * aviso logo abaixo, que nao e cosmetico. */
    cb_theme = lv_dropdown_create(wd_general);
    lv_dropdown_set_symbol(cb_theme, ICON_DOWN_OPEN);
    lv_dropdown_set_options(cb_theme, TXT(STR_GEN_THEME_OPTS));
    lv_obj_set_pos(cb_theme,  32, 286);
    lv_obj_set_size(cb_theme, 232, 46);
    lv_obj_add_event_cb(cb_theme, event_handler, LV_EVENT_VALUE_CHANGED, NULL);

    lb_theme = lv_label_create(wd_general);
    lv_obj_align_to(lb_theme, cb_theme, LV_ALIGN_OUT_TOP_LEFT, 0, -5);
    lv_label_set_text(lb_theme, TXT(STR_GEN_THEME));

    lb_themeHint = lv_label_create(wd_general);
    lv_obj_set_style_text_font(lb_themeHint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_themeHint, COL_TEXT_TER, 0);
    lv_obj_set_width(lb_themeHint, 264);
    lv_label_set_long_mode(lb_themeHint, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(lb_themeHint, 32, 336);
    lv_label_set_text(lb_themeHint, TXT(STR_GEN_THEME_HINT));

    wd_Hour = lv_obj_create(wd_general);
    lv_obj_set_size(wd_Hour, 390, 194);
    lv_obj_align(wd_Hour, LV_ALIGN_TOP_RIGHT, -50, 0);
    lv_obj_clear_flag(wd_Hour, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(wd_Hour, LV_OPA_0, 0); // Configure hour widget properties

    rl_hour = lv_roller_create(wd_Hour);
    lv_roller_set_options(rl_hour, cstr_hour, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(rl_hour, 3);
    lv_obj_set_pos(rl_hour, 0, 20);
    lv_obj_set_size(rl_hour, 100, 140); // Configure hour roller properties
    lv_obj_add_event_cb(rl_hour, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_hour = lv_label_create(wd_Hour);
    lv_obj_align_to(lb_hour, rl_hour, LV_ALIGN_OUT_TOP_MID, -2, -5);
    lv_label_set_text(lb_hour, TXT(STR_GEN_HOUR)); // Position and label the hour label

    rl_min = lv_roller_create(wd_Hour);
    lv_roller_set_options(rl_min, cstr_min, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(rl_min, 3);
    lv_obj_set_pos(rl_min,  120, 20);
    lv_obj_set_size(rl_min, 100, 140); // Configure minute roller properties
    lv_obj_add_event_cb(rl_min, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_min = lv_label_create(wd_Hour);
    lv_obj_align_to(lb_min, rl_min, LV_ALIGN_OUT_TOP_MID, -12, -5);
    lv_label_set_text(lb_min, TXT(STR_GEN_MIN)); // Position and label the minute label

    rl_sec = lv_roller_create(wd_Hour);
    lv_roller_set_options(rl_sec, cstr_min, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(rl_sec, 3);
    lv_obj_set_pos(rl_sec, 240, 20);
    lv_obj_set_size(rl_sec, 100, 140); // Configure second roller properties
    lv_obj_add_event_cb(rl_sec, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_sec = lv_label_create(wd_Hour);
    lv_obj_align_to(lb_sec, rl_sec, LV_ALIGN_OUT_TOP_MID, -16, -5);
    lv_label_set_text(lb_sec, TXT(STR_GEN_SEC)); // Position and label the second label

    wd_date = lv_obj_create(wd_general);
    lv_obj_set_size(wd_date, 390, 190);
    lv_obj_align(wd_date, LV_ALIGN_TOP_RIGHT, -50, 200);
    lv_obj_clear_flag(wd_date, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(wd_date, LV_OPA_0, 0); // Configure date widget properties

    rl_day = lv_roller_create(wd_date);
    lv_roller_set_options(rl_day, cstr_day, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(rl_day, 3);
    lv_obj_set_pos(rl_day, 0, 20);
    lv_obj_set_size(rl_day, 100, 140); // Configure day roller properties
    lv_obj_add_event_cb(rl_day, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_day = lv_label_create(wd_date);
    lv_obj_align_to(lb_day, rl_day, LV_ALIGN_OUT_TOP_MID, 0, -5);
    lv_label_set_text(lb_day, TXT(STR_GEN_DAY)); // Position and label the day label

    rl_month = lv_roller_create(wd_date);
    lv_roller_set_options(rl_month, TXT(STR_GEN_MONTHS), LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(rl_month, 3);
    lv_obj_set_pos(rl_month,  120, 20);
    lv_obj_set_size(rl_month, 100, 140); // Configure month roller properties
    lv_obj_add_event_cb(rl_month, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_month = lv_label_create(wd_date);
    lv_obj_align_to(lb_month, rl_month, LV_ALIGN_OUT_TOP_MID, 0, -5);
    lv_label_set_text(lb_month, TXT(STR_GEN_MONTH)); // Position and label the month label

    rl_year = lv_roller_create(wd_date);
    lv_roller_set_options(rl_year, cstr_year, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(rl_year, 3);
    lv_obj_set_pos(rl_year, 240, 20);
    lv_obj_set_size(rl_year, 100, 140); // Configure year roller properties
    lv_obj_add_event_cb(rl_year, event_handler, LV_EVENT_VALUE_CHANGED, NULL); // Set event handler

    lb_year = lv_label_create(wd_date);
    lv_obj_align_to(lb_year, rl_year, LV_ALIGN_OUT_TOP_MID, 0, -5);
    lv_label_set_text(lb_year, TXT(STR_GEN_YEAR)); // Position and label the year label

    lv_timer_create(relogioTick, 1000, NULL);

    bt_back = lv_btn_create(wd_general);
    lv_obj_set_size(bt_back, 120, 38);
    /* 372, e nao 392: o applyMdiTheme() poe 44 px de altura neste botao (e
     * nao os 38 declarados aqui), e a pagina fica ~60 px abaixo na tela. Em
     * 392 o botao saia pela borda de baixo -- visto na captura, nao deduzido. */
    lv_obj_set_pos(bt_back, 32, 372);
    lv_obj_add_style(bt_back, &buttonStyle, 0); // Configure back button style
    lv_obj_add_event_cb(bt_back, event_handler, LV_EVENT_RELEASED, NULL); // Set event handler for back button

    lb_back = lv_label_create(bt_back);
    lv_obj_align(lb_back, LV_ALIGN_CENTER, 0, 0);
    lv_label_set_text(lb_back, TXT(STR_BACK)); // Position and label the back button

    applyMdiTheme();

    generalPageGroup = lv_group_create();
    // Add objects to the group for navigation
    lv_group_add_obj(generalPageGroup, cb_idiom);
    lv_group_add_obj(generalPageGroup, cb_dateFormat);
    lv_group_add_obj(generalPageGroup, cb_HourFormat);
    lv_group_add_obj(generalPageGroup, rl_hour);
    lv_group_add_obj(generalPageGroup, rl_min);
    lv_group_add_obj(generalPageGroup, rl_sec);
    lv_group_add_obj(generalPageGroup, rl_day);
    lv_group_add_obj(generalPageGroup, rl_month);
    lv_group_add_obj(generalPageGroup, rl_year);
}

/* ---------------------------------------------------------------------------
 * O seletor de dia tem de caber no mes escolhido
 *
 * cstr_day oferecia 01..31 SEMPRE, e o manipulador entregava os tres seletores
 * a mktime(), que NORMALIZA data impossivel em vez de recusar: 31 de setembro
 * virava 1o de outubro, e 31 de fevereiro virava 2 ou 3 de marco. O relogio ia
 * parar em outra data enquanto o seletor continuava mostrando 31 — e aqui os
 * exames sao carimbados com essa data, entao o exame nascia datado errado no
 * arquivo do paciente, sem aviso nenhum.
 *
 * A escolha foi IMPEDIR em vez de corrigir depois: a lista de dias encolhe
 * junto com o mes — e com o ano, por causa do fevereiro bissexto —, entao a
 * data impossivel nao chega a existir na tela. O que o operador le e o que o
 * RTC recebe.
 * ------------------------------------------------------------------------- */

/** @param mon0  mes 0-11, na convencao do tm_mon e do roller.
 *  @param year4 ano com quatro digitos. */
static int daysInMonth(int mon0, int year4)
{
    static const int dias[12] = { 31, 28, 31, 30, 31, 30,
                                  31, 31, 30, 31, 30, 31 };

    if(mon0 < 0 || mon0 > 11) return 31;   /* nao encolhe o que nao entende */

    if(mon0 == 1) {   /* fevereiro: regra gregoriana inteira, e nao so o %4 */
        bool bissexto = (year4 % 4 == 0)
                     && ((year4 % 100 != 0) || (year4 % 400 == 0));
        return bissexto ? 29 : 28;
    }
    return dias[mon0];
}

/* SEM HORA, OS SELETORES ABREM EM "--" (01/12/2026, visto no kit).
 *
 * O RTC que perdeu o dominio de backup le 01/01/2000, e a lista de anos comeca
 * em 2026: a tela mostrava 1 de janeiro de 2026, que ninguem escolheu. Mexer
 * em UM seletor gravava os seis, e acertar so a hora apagava o "Relogio sem
 * hora" com essa data inventada -- os exames seguintes saiam datados dela.
 *
 * Agora hora, minuto, dia, mes e ano abrem em "--", e nada vai ao RTC enquanto
 * faltar um deles. O segundo fica de fora: nao muda a data de nada. */
#define VAZIO "--"
static bool s_semHora;

/* Onde o programa deixou cada seletor. O LVGL avisa VALUE_CHANGED a cada
 * toque, mesmo sem mudanca: encostar num seletor regravava o campo. */
static lv_obj_t ** const rols[] = { &rl_hour, &rl_min, &rl_sec, &rl_day, &rl_month, &rl_year };
#define ROLS (sizeof(rols) / sizeof(rols[0]))
static uint32_t s_posto[ROLS];

static void rolAnota(void)
{
    for(uint32_t i = 0; i < ROLS; i++) s_posto[i] = lv_roller_get_selected(*rols[i]);
}

static bool rolMexido(const lv_obj_t * r)
{
    for(uint32_t i = 0; i < ROLS; i++)
        if(*rols[i] == r) return lv_roller_get_selected(r) != s_posto[i];
    return false;
}

static uint32_t rolPrimeiro(void) { return s_semHora ? 1u : 0u; }

/** O valor do seletor, sem contar o "--". -1 quando ele ainda esta no "--". */
static int rolValor(lv_obj_t * r)
{
    return (int)lv_roller_get_selected(r) - (int)rolPrimeiro();
}

/** Troca as opcoes, com ou sem o "--" na frente. ZERA a selecao. */
static void rolOpcoes(lv_obj_t * r, const char * opcoes)
{
    char txt[200];
    lv_snprintf(txt, sizeof(txt), "%s%s", s_semHora ? VAZIO "\n" : "", opcoes);
    lv_roller_set_options(r, txt, LV_ROLLER_MODE_NORMAL);
}

/** Poe o seletor em i, se ele ja nao estiver la: repor o mesmo valor cortaria
 *  o deslize do que o dedo acabou de soltar. */
static void rolMostra(lv_obj_t * r, uint32_t i)
{
    if(lv_roller_get_selected(r) != i) lv_roller_set_selected(r, i, LV_ANIM_OFF);
}

/** O ano que o seletor diz, ja em quatro digitos. Sem ano, um bissexto: a
 *  lista nao pode esconder o 29 de fevereiro de quem ainda nao disse o ano. */
static int selectedYear4(void)
{
    return (rolValor(rl_year) < 0) ? 2028 : rolValor(rl_year) + ROLLER_YEAR0;
}

/**
 * Poe no rl_day so os dias que existem no mes e no ano selecionados.
 *
 * Chamada ao abrir a tela e a cada troca de mes ou de ano. Reescrever as
 * opcoes ZERA a selecao — a mesma armadilha do rl_month na retraducao —, por
 * isso guarda e repoe. E quando o dia selecionado nao cabe mais no mes novo
 * (31 de janeiro -> fevereiro), ele fica no ULTIMO dia do mes: 28, e nao 1o
 * de marco.
 *
 * SEM HORA ele volta ao "--" (revisao de 01/12/2026): quem escolhe o dia 31 e
 * passa por fevereiro a caminho de marco gravaria 29, que nao escolheu.
 */
static void syncDayRollerToMonth(void)
{
    const int nDias = daysInMonth(rolValor(rl_month), selectedYear4());
    const uint32_t nOpc = (uint32_t)nDias + rolPrimeiro();

    uint32_t sel = lv_roller_get_selected(rl_day);

    if(lv_roller_get_option_count(rl_day) != nOpc) {
        /* "01\n02\n...\n31": 31 entradas de dois digitos e 30
         * separadores, 92 caracteres mais o NUL — exatamente 3 * 31. */
        char opcoes[3 * 31];
        int n = 0;

        for(int d = 1; d <= nDias; d++)
            n += lv_snprintf(opcoes + n, sizeof(opcoes) - n,
                             (d == 1) ? "%02d" : "\n%02d", d);

        rolOpcoes(rl_day, opcoes);
    }

    if(sel >= nOpc) sel = s_semHora ? 0u : nOpc - 1u;
    rolMostra(rl_day, sel);
}

/** Poe os seletores em t. */
static void rolPoe(const struct tm * t)
{
    /* Ano fora da lista fica no extremo mais proximo em vez de estourar o
     * indice: o roller tem quinze anos e o aparelho pode sobreviver a eles. */
    int idx = t->tm_year + 1900 - ROLLER_YEAR0;
    const int nAnos = (int)lv_roller_get_option_count(rl_year);
    if(idx < 0) idx = 0;
    if(idx >= nAnos) idx = nAnos - 1;

    rolMostra(rl_hour,  (uint32_t)t->tm_hour);
    rolMostra(rl_min,   (uint32_t)t->tm_min);
    rolMostra(rl_sec,   (uint32_t)t->tm_sec);
    rolMostra(rl_month, (uint32_t)t->tm_mon);
    rolMostra(rl_year,  (uint32_t)idx);

    /* Mes e ano ANTES do dia, e a lista de dias antes de escolher um: o
     * tamanho dela depende dos dois, e set_selected prende ao ultimo indice
     * que existe. Escolher o dia numa lista curta demais o perderia — 31 numa
     * lista de 28 viraria 28, e a tela abriria mentindo sobre o RTC. */
    syncDayRollerToMonth();
    rolMostra(rl_day, (uint32_t)(t->tm_mday - 1));
    rolAnota();
}

/* OS SELETORES ANDAM COM O RELOGIO (revisao de 01/12/2026). Parados, a tela
 * mostrava uma base que ja nao era a do RTC: aberta as 14:58, acertar so o
 * minuto as 15:00 gravava 15 horas com o "14" a vista. Com um dedo ou a
 * edicao em curso, ninguem se mexe. */
static void relogioTick(lv_timer_t * t)
{
    LV_UNUSED(t);
    if(lv_obj_has_flag(wd_general, LV_OBJ_FLAG_HIDDEN)) return;

    for(uint32_t i = 0; i < ROLS; i++)
        if(lv_obj_has_state(*rols[i], LV_STATE_PRESSED) || lv_obj_has_state(*rols[i], LV_STATE_EDITED)) return;

    if((appNowEpoch() == 0u) != s_semHora) { syncRollersToClock(); return; }
    if(s_semHora) return;

    struct tm agora;
    appGetDateTime(&agora);
    rolPoe(&agora);
}

/**
 * @brief Event handler for handling events from user interface elements.
 *
 * This function handles events triggered by user interaction with various UI elements,
 * such as buttons and dropdowns, on the general settings screen.
 *
 * @param e Pointer to the event structure containing information about the event.
 */
void event_handler(lv_event_t *e)
{
    //lv_event_code_t code = lv_event_get_code(e); // Unused code variable
    lv_obj_t *obj = lv_event_get_target(e); // Get the object that triggered the event

    if (obj == bt_back)
    {
        /* Os quatro seletores ja gravaram ao mudar (ver o fim desta funcao);
         * aqui fica como rede, e sem nada mudado ela nao escreve. */
        settingsStoreSaveIfChanged();
        lv_obj_add_flag(wd_general, LV_OBJ_FLAG_HIDDEN);
        if(guiCanGoBack()) guiBack();
        else               loadCalSettingsScreen();
    }
    else if (obj == cb_idiom)
    {
        // Language dropdown selected
        if (lv_dropdown_get_selected(cb_idiom) != hmbl.settings.general.idiom)
        {
            // Update selected language in settings
            hmbl.settings.general.idiom = lv_dropdown_get_selected(cb_idiom);

            // Update widgets' text with new language
            /* Uma chamada so. Antes eram tres escolhidas a mao, e as telas
             * criadas depois nunca foram acrescentadas — por isso o idioma so
             * mudava nesta tela. */
            /* Uma chamada so: i18nRetranslateAll() ja inclui esta tela desde
             * que a tabela dela passou a ser a central. */
            i18nRetranslateAll();
        }
    }
    else if (obj == cb_HourFormat)
    {
        // Hour format dropdown selected
        hmbl.settings.general.hourFormat = (hourFormat_t)lv_dropdown_get_selected(cb_HourFormat);
    }
    else if (obj == cb_theme)
    {
        /* themeSetPending, NAO themeSet: a escolha vale no proximo arranque.
         * Vai a disco logo abaixo, no fim desta funcao. */
        themeSetPending((themeId_t)lv_dropdown_get_selected(cb_theme));
    }
    else if (obj == cb_dateFormat)
    {
        // Date format dropdown selected
        hmbl.settings.general.dateFormat = (dateFormat_t)lv_dropdown_get_selected(cb_dateFormat);
    }
    else if (obj == rl_hour || obj == rl_min || obj == rl_sec || obj == rl_month || obj == rl_year || obj == rl_day)
    {
        // One of the rollers for time or date was changed

        /* Trocar de mes — ou de ano, por causa de fevereiro — pode deixar o
         * dia selecionado fora do mes novo. Encolhe a lista ANTES de ler o
         * dia: ler primeiro e prender depois gravaria a data normalizada. */
        if(obj == rl_month || obj == rl_year) syncDayRollerToMonth();

        /* Struct ZERADA. Antes era `struct tm new_time;` sem inicializar, e
         * mktime le tm_isdst: lixo de pilha ali desloca a hora em ate uma
         * hora, de forma intermitente. */
        struct tm new_time = {0};

        /* COM HORA, O RELOGIO MANDA E SO O CAMPO MEXIDO MUDA (01/12/2026). Os
         * seis vinham dos seletores, parados desde a abertura da tela: corrigir
         * so o dia seis minutos depois atrasava o relogio seis minutos. SEM
         * HORA nao ha o que aproveitar: falta um, nao grava. */
        if(!s_semHora && !rolMexido(obj)) return;
        if(!s_semHora) appGetDateTime(&new_time);
        else if(rolValor(rl_hour) < 0 || rolValor(rl_min) < 0 || rolValor(rl_day) < 0 ||
                rolValor(rl_month) < 0 || rolValor(rl_year) < 0) return;

        if(s_semHora || obj == rl_hour) new_time.tm_hour = rolValor(rl_hour);
        if(s_semHora || obj == rl_min)  new_time.tm_min  = rolValor(rl_min);
        if(s_semHora || obj == rl_sec)  new_time.tm_sec  = (int)lv_roller_get_selected(rl_sec);
        if(s_semHora || obj == rl_day)  new_time.tm_mday = rolValor(rl_day) + 1;

        /* Duas conversoes que estavam erradas e nunca puderam ser notadas,
         * porque updateDateTime() era vazia:
         *
         *   tm_mon  e 0-based (0 = janeiro) e o roller tambem — somar 1 fazia
         *           janeiro virar fevereiro.
         *   tm_year conta a partir de 1900. O codigo somava 2024, entao 2024
         *           virava o ano 3924.
         *
         * O driver do RTC ja faz as conversoes dele (tm_mon+1, tm_year-100),
         * e espera um struct tm correto — fazer a conversao duas vezes e o que
         * produzia o erro. */
        if(s_semHora || obj == rl_month) new_time.tm_mon  = rolValor(rl_month);
        if(s_semHora || obj == rl_year)  new_time.tm_year = rolValor(rl_year) + (ROLLER_YEAR0 - 1900);

        /* Cinto e suspensorio. O seletor ja nao oferece dia impossivel, mas
         * mktime normaliza CALADO, e um caminho futuro que esqueca de chamar
         * syncDayRollerToMonth() gravaria outro mes sem nenhum sinal. Preso
         * aqui, o pior caso e o ultimo dia do mes certo. */
        {
            const int nDias = daysInMonth(new_time.tm_mon,
                                          new_time.tm_year + 1900);
            if(new_time.tm_mday > nDias) new_time.tm_mday = nDias;
        }

        new_time.tm_isdst = -1;   /* deixa a biblioteca decidir */

        /* O mktime fica: ele preenche o tm_wday, que o RTC grava como dia da
         * semana (AUD-CORE-APP-046). Sem ele, grava-se dia 0. */
        (void)mktime(&new_time);
        const bool gravou = updateDateTime(&new_time);

        /* Os outros seletores acompanham. Saindo do sem hora, o "--" sai junto;
         * se o RTC recusou, continua sem hora e a tela volta ao "--".
         *
         * Em 02/12/2026 (AUD-CORE-APP-036): COM hora, o retorno era ignorado e
         * a tela ficava com a hora pedida, sem aviso, enquanto o RTC seguia na
         * dele. Agora, se recusou, os seletores voltam ao que o RTC tem, pelo
         * mesmo caminho do sem hora. Nenhuma mensagem nova. */
        if(s_semHora || !gravou) syncRollersToClock();
        else                     rolPoe(&new_time);
    }

    /* GRAVA NA HORA (25/11/2026). Ate aqui idioma, formatos e tema so iam a
     * disco no Voltar: quem escolhia o tema e fechava o programa (ou desligava
     * o aparelho) sem voltar, reabria com o tema antigo -- e o aviso da tela
     * dizia "vale no proximo arranque". Os quatro sao seletores, que disparam
     * uma vez por escolha; o motivo do calSettings.c para gravar so ao sair
     * (o slider de brilho dispara a cada passo) nao vale aqui. Os rollers de
     * hora ficam de fora: vao para o RTC, nao para o registro de ajustes. */
    if(obj == cb_idiom || obj == cb_dateFormat || obj == cb_HourFormat || obj == cb_theme)
    {
        settingsStoreSaveIfChanged();
    }
}

/**
 * @brief Loads and displays the general settings screen.
 *
 * This function sets the input device group to the general settings screen, focuses on the language dropdown,
 * and makes the general settings container visible.
 */
/**
 * Poe os seletores na hora que o RTC marca.
 *
 * Sem isto a tela abria sempre em 00:00:00 de 01/janeiro/2024 enquanto a barra
 * de status mostrava a hora certa — e, como mexer em UM seletor grava os SEIS,
 * corrigir so o minuto arrastava o relogio inteiro para 2024.
 *
 * Sem hora valida, cinco deles abrem em "--" (ver VAZIO).
 */
static void syncRollersToClock(void)
{
    struct tm now;
    appGetDateTime(&now);

    s_semHora = (appNowEpoch() == 0u);
    rolOpcoes(rl_hour,  cstr_hour);
    rolOpcoes(rl_min,   cstr_min);
    rolOpcoes(rl_day,   cstr_day);
    rolOpcoes(rl_month, TXT(STR_GEN_MONTHS));
    rolOpcoes(rl_year,  cstr_year);

    if(!s_semHora) { rolPoe(&now); return; }

    lv_obj_t * const vazios[] = { rl_hour, rl_min, rl_day, rl_month, rl_year };
    for(unsigned i = 0; i < sizeof(vazios) / sizeof(vazios[0]); i++)
        lv_roller_set_selected(vazios[i], 0, LV_ANIM_OFF);
    lv_roller_set_selected(rl_sec, 0, LV_ANIM_OFF);
    rolAnota();
}

lv_obj_t * generalRollerHour(void)  { return rl_hour; }
lv_obj_t * generalRollerMin(void)   { return rl_min; }
lv_obj_t * generalRollerSec(void)   { return rl_sec; }
lv_obj_t * generalRollerMonth(void) { return rl_month; }
lv_obj_t * generalRollerDay(void)   { return rl_day; }
lv_obj_t * generalRollerYear(void)  { return rl_year; }
lv_obj_t * generalHourFormatDropdown(void) { return cb_HourFormat; }
lv_obj_t * generalThemeDropdown(void)      { return cb_theme; }
lv_obj_t * generalIdiomDropdown(void)      { return cb_idiom; }

lv_obj_t * generalTitleLabel(void)  { return lb_title; }

/** Poe os tres dropdowns no que o MODELO diz.
 *
 * Chamado ao abrir a tela E na retraducao. Nao basta um dos dois: a
 * retraducao cobre a troca de idioma, e a abertura cobre o modelo ter mudado
 * por fora — carga da persistencia no arranque, restauracao de fabrica na tela
 * de servico. Foi por faltar isto que a tela abria em "12 horas" com o
 * aparelho em 24 h. */
static void syncDropdownsToModel(void)
{
    lv_dropdown_set_selected(cb_idiom,      (uint32_t)hmbl.settings.general.idiom);
    lv_dropdown_set_selected(cb_HourFormat, (uint32_t)hmbl.settings.general.hourFormat);
    lv_dropdown_set_selected(cb_dateFormat, (uint32_t)hmbl.settings.general.dateFormat);
    /* O tema NAO mora em hmbl.settings.general -- a fonte da verdade e o modulo
     * de tema -- mas precisa do mesmo cuidado, e a bateria pegou isto vermelho:
     * sem esta linha, um aparelho com "Claro" gravado abriria esta tela dizendo
     * "Ardosia", porque o widget nasce em zero e so era sincronizado na troca de
     * idioma. */
    lv_dropdown_set_selected(cb_theme,      (uint32_t)themePending());
}

void loadGeneralScreen(void)
{
    syncRollersToClock();
    syncDropdownsToModel();

    /**< Set the input device group to the general settings screen. */
    lv_indev_set_group(indev_keypad, generalPageGroup);
    /**< Focus on the language dropdown. */
    lv_group_focus_obj(cb_idiom);
    /**< Make the general settings container visible. */
    guiEnter(loadGeneralScreen);
    lv_obj_clear_flag(wd_general, LV_OBJ_FLAG_HIDDEN);
}

/**
 * @brief Updates the text and options of widgets on the general settings screen based on language.
 *
 * This function sets the text labels and options of various widgets on the general settings screen
 * according to the currently selected language.
 */
void generalTranslateWidgets(void)
{
    lv_label_set_text(lb_title, TXT(STR_GEN_TITLE)); // Update title label text
    /* Do MODELO, e nao da selecao que o widget ja tinha.
     *
     * Preservar a selecao do widget resolvia so metade: ela sobrevive a troca
     * das opcoes, mas nasce em ZERO. Com HH_24 de padrao (indice 1), a tela
     * abria dizendo "12 horas" enquanto o modelo dizia 24 — e desde que os
     * ajustes passaram a persistir, qualquer um dos tres pode voltar do disco
     * diferente de zero. Ler o modelo faz os dois concordarem sempre. */
    {
        lv_dropdown_set_options(cb_idiom, TXT(STR_GEN_LANG_OPTS));
        lv_dropdown_set_selected(cb_idiom, (uint32_t)hmbl.settings.general.idiom);
    }
    lv_label_set_text(lb_idiom, TXT(STR_GEN_LANG)); // Update language label text
    {
        lv_dropdown_set_options(cb_HourFormat, TXT(STR_GEN_HOURFMT_OPTS));
        lv_dropdown_set_selected(cb_HourFormat,
                                 (uint32_t)hmbl.settings.general.hourFormat);
    }
    lv_label_set_text(lb_HourFormat, TXT(STR_GEN_HOURFMT)); // Update hour format label text
    {
        /* Do PENDENTE, pelo mesmo motivo dos outros tres: trocar as opcoes zera
         * a selecao, e aqui zero seria "Ardosia" -- a tela abriria mentindo
         * sobre o que o operador escolheu. */
        lv_dropdown_set_options(cb_theme, TXT(STR_GEN_THEME_OPTS));
        lv_dropdown_set_selected(cb_theme, (uint32_t)themePending());
    }
    lv_label_set_text(lb_theme,     TXT(STR_GEN_THEME));
    lv_label_set_text(lb_themeHint, TXT(STR_GEN_THEME_HINT));
    {
        /* Mesmo cuidado dos outros dois: trocar as opcoes zera a selecao, e
         * aqui ela nao e cosmetica — o indice escolhido diz ao app.cpp qual
         * formato de data usar. Perde-la trocaria o formato do relogio por
         * conta propria. */
        lv_dropdown_set_options(cb_dateFormat, TXT(STR_GEN_DATEFMT_OPTS));
        lv_dropdown_set_selected(cb_dateFormat,
                                 (uint32_t)hmbl.settings.general.dateFormat);
    }
    lv_label_set_text(lb_dateFormat, TXT(STR_GEN_DATEFMT)); // Update date format label text
    lv_label_set_text(lb_hour, TXT(STR_GEN_HOUR)); // Update hour label text
    lv_label_set_text(lb_min, TXT(STR_GEN_MIN)); // Update minute label text
    lv_label_set_text(lb_sec, TXT(STR_GEN_SEC)); // Update second label text
    lv_label_set_text(lb_day, TXT(STR_GEN_DAY)); // Update day label text
    lv_label_set_text(lb_month, TXT(STR_GEN_MONTH)); // Update month label text
    lv_label_set_text(lb_year, TXT(STR_GEN_YEAR)); // Update year label text
    lv_label_set_text(lb_back, TXT(STR_BACK)); // Update back button label text
    /* Reescrever as opcoes ZERA a selecao do roller. Sem guardar e repor, o
     * mes voltava para Janeiro toda vez que o idioma mudasse — a mesma
     * armadilha que ja tinha aparecido no dropdown de sexo do cadastro. */
    {
        uint32_t mesSel = lv_roller_get_selected(rl_month);
        rolOpcoes(rl_month, TXT(STR_GEN_MONTHS));
        lv_roller_set_selected(rl_month, mesSel, LV_ANIM_OFF);
    }
}
