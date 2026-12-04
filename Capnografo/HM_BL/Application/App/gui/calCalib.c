/**
 * @file calCalib.c
 * @brief Fatores de calibracao dos analisadores, com faixa e situacao.
 *
 * Entra pelos ajustes e nao pela tela inicial, pela mesma razao da tela de
 * servico: quem revisa fator de calibracao e o tecnico, nao quem vai medir um
 * paciente. A tela inicial fica com os tres destinos do uso normal.
 *
 * A tela MOSTRA e não executa. Calibrar exige gas de referencia e circuito
 * pneumatico; o procedimento entra junto com o driver do MAG4. Oferecer um
 * botao "Calibrar" que nao calibra seria pior que nao ter botao — e a lista
 * dos botoes que nao faziam nada ja e longa neste projeto.
 */

#include "app.h"
#include "calCalib.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calSettings.h"
#include "calibration.h"
#include "calStore.h"
#include "i18n.h"

#include <time.h>

lv_obj_t * wd_calCalibPage;

#define ROW_H    36
#define LIST_Y   96
/* A lista cede altura para a faixa das referencias.
 *
 * Foram 268, depois 244, e agora 196: as referencias precisam de botoes de
 * ajuste, e botao abaixo de TOUCH_MIN nao se acerta com luva. Perde-se pouco
 * mais de uma linha visivel numa lista que rola de qualquer jeito. */
#define LIST_H   176
/* A dica ocupa a faixa entre a lista e as referencias; sem esses 28 px ela
 * caia POR CIMA da ultima linha da lista — a captura mostrou o texto cortando
 * a linha do O2 Gain ao meio. */
#define HINT_Y   (LIST_Y + LIST_H + 4)
#define REF_Y    (LIST_Y + LIST_H + 28)

/* Passo do ajuste, em CENTESIMOS de ponto percentual. Certificado de cilindro
 * traz duas casas, entao 0,01 e a resolucao certa — e o toque longo repete,
 * senao atravessar a faixa levaria centenas de toques.
 *
 * Inteiro, e nao 0.01f (PEN-117, revisao de 01/12/2026): somar 0,01 em float
 * acumulava erro a cada toque. De 16,00, cem toques davam 17,000023, e o teto
 * de 20,50 nunca era alcancado: a ultima soma aceita parava em 20,4901 e a
 * seguinte passava da faixa, entao o certificado de 20,50 nao se digitava.
 * Ver refPasso(). */
#define REF_STEP_CENT 1

static lv_obj_t * wd_list;
static lv_obj_t * lb_title;
static lv_obj_t * lb_back;
static lv_obj_t * lb_result;
static lv_obj_t * lb_last;
static lv_obj_t * lb_defaults;
static lv_obj_t * bt_defaults;
static lv_obj_t * wd_confirm;
static lv_obj_t * lb_cText;
static lv_obj_t * bt_cNo;
static lv_obj_t * bt_cYes;
static lv_obj_t * lb_cNo;
static lv_obj_t * lb_cYes;
static lv_obj_t * lb_refs;
static lv_obj_t * lb_refHint;
static lv_obj_t * lb_refO2;
static lv_obj_t * lb_refCO2;
static lv_obj_t * lb_refRangeO2;
static lv_obj_t * lb_refRangeCO2;

static lv_obj_t * rowName[CAL_F_COUNT];
static lv_obj_t * rowValue[CAL_F_COUNT];
static lv_obj_t * rowRange[CAL_F_COUNT];
static lv_obj_t * rowNote[CAL_F_COUNT];

/* So os do O2 sao expostos: o teste que importa e o da guarda de faixa, e
 * ela e a mesma funcao para os dois gases. */
static lv_obj_t * btRefO2Minus;
static lv_obj_t * btRefO2Plus;

/* ---------------------------------------------------------------------------
 * Formatacao
 * ------------------------------------------------------------------------- */

/** Numero com casas decimais, sem depender de %f — o printf do LVGL nao o tem.
 *
 *  Foi assim que a barra de substratos ja saiu com "%s" sem argumento e travou
 *  o arranque: formatar float aqui exige montar a parte inteira e a decimal
 *  separadas, e nao ha atalho. */
static void fmtNum(char * buf, size_t n, float v, uint8_t dec)
{
    if(dec == 0) {
        lv_snprintf(buf, n, "%d", (int)(v >= 0.0f ? v + 0.5f : v - 0.5f));
        return;
    }
    int32_t mult = 1;
    for(uint8_t i = 0; i < dec; i++) mult *= 10;

    bool neg = (v < 0.0f);
    if(neg) v = -v;
    int32_t scaled = (int32_t)(v * (float)mult + 0.5f);
    lv_snprintf(buf, n, "%s%d,%0*d", neg ? "-" : "",
                (int)(scaled / mult), (int)dec, (int)(scaled % mult));
}

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

static void refreshRows(void)
{
    char buf[48];

    for(uint32_t i = 0; i < CAL_F_COUNT; i++) {
        const calFactorDef_t * d = calFactorsDef((calFactorId_t)i);
        if(!d) continue;

        bool ok = calFactorsInRange((calFactorId_t)i);

        char num[24];
        fmtNum(num, sizeof(num), calFactorsValue((calFactorId_t)i), d->decimals);
        lv_snprintf(buf, sizeof(buf), "%s %s", num, d->unit);
        lv_label_set_text(rowValue[i], buf);

        /* A cor diz a situacao, nunca a identidade do fator — regra do design
         * system. Fator sem faixa fica em cinza: nao ha o que aprovar. */
        lv_obj_set_style_text_color(rowValue[i],
                                    !d->hasRange ? COL_TEXT_SEC
                                                 : (ok ? COL_OK : COL_ALARM), 0);

        if(d->hasRange) {
            char lo[24], hi[24];
            fmtNum(lo, sizeof(lo), d->min, d->decimals);
            fmtNum(hi, sizeof(hi), d->max, d->decimals);
            lv_snprintf(buf, sizeof(buf), "%s %s - %s", TXT(STR_CAL_RANGE), lo, hi);
        }
        else {
            lv_snprintf(buf, sizeof(buf), "%s", "-");
        }
        lv_label_set_text(rowRange[i], buf);

        lv_label_set_text(rowName[i], d->name);
        lv_label_set_text(rowNote[i], TXT(d->note));
    }
}

static void refreshHeader(void)
{
    char buf[64];
    uint32_t fora = calFactorsOutOfRangeCount();

    if(fora == 0) {
        lv_label_set_text(lb_result, TXT(STR_CAL_PASS));
        lv_obj_set_style_text_color(lb_result, COL_OK, 0);
    }
    else {
        /* Quantos, e nao so "reprovado": um fator fora manda conferir aquele
         * analisador, dez mandam suspeitar do procedimento inteiro. */
        lv_snprintf(buf, sizeof(buf), "%u %s", (unsigned)fora,
                    TXT(STR_CAL_OUT_OF_RANGE));
        lv_label_set_text(lb_result, buf);
        lv_obj_set_style_text_color(lb_result, COL_ALARM, 0);
    }

    uint32_t ep = calFactorsLastEpoch();
    if(ep == 0) {
        /* Sem data nao se escreve data. Ver calibration.h: dizer "calibrado"
         * sobre valores de fabrica e a pior mentira de uma tela de servico. */
        lv_label_set_text(lb_last, TXT(STR_CAL_NEVER));
        lv_obj_set_style_text_color(lb_last, COL_WARN, 0);
    }
    else {
        struct tm tmv;
        appLocalTimeFromEpoch(ep, &tmv);
        char hora[16];
        appFormatClock(&tmv, hora, sizeof(hora), false);
        lv_snprintf(buf, sizeof(buf), "%s: %02d/%02d/%04d %s",
                    TXT(STR_CAL_LAST), tmv.tm_mday, tmv.tm_mon + 1,
                    tmv.tm_year + 1900, hora);
        lv_label_set_text(lb_last, buf);
        lv_obj_set_style_text_color(lb_last, COL_TEXT_SEC, 0);
    }

    char o2[16], co2[16], lo[16], hi[16];
    fmtNum(o2,  sizeof(o2),  calFactorsRefO2(),  2);
    fmtNum(co2, sizeof(co2), calFactorsRefCO2(), 2);
    lv_snprintf(buf, sizeof(buf), "%s: %s %%", TXT(STR_CAL_GAS_O2), o2);
    lv_label_set_text(lb_refO2, buf);
    lv_snprintf(buf, sizeof(buf), "%s: %s %%", TXT(STR_CAL_GAS_CO2), co2);
    lv_label_set_text(lb_refCO2, buf);

    fmtNum(lo, sizeof(lo), CAL_REF_O2_MIN, 2);
    fmtNum(hi, sizeof(hi), CAL_REF_O2_MAX, 2);
    lv_snprintf(buf, sizeof(buf), "%s %s - %s %%", TXT(STR_CAL_RANGE), lo, hi);
    lv_label_set_text(lb_refRangeO2, buf);

    fmtNum(lo, sizeof(lo), CAL_REF_CO2_MIN, 2);
    fmtNum(hi, sizeof(hi), CAL_REF_CO2_MAX, 2);
    lv_snprintf(buf, sizeof(buf), "%s %s - %s %%", TXT(STR_CAL_RANGE), lo, hi);
    lv_label_set_text(lb_refRangeCO2, buf);
}

/* ---------------------------------------------------------------------------
 * Eventos
 * ------------------------------------------------------------------------- */

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);

    /* As referencias do cilindro sao digitadas aqui e sao a unica coisa desta
     * tela que o operador altera hoje. Gravar na saida, como os ajustes de
     * conforto, e nao a cada toque nas setas. */
    calStoreSaveIfChanged();

    if(guiCanGoBack()) guiBack();
    else               loadCalSettingsScreen();
}

/* user_data carrega qual referencia e para que lado, codificado como
 * +-1 (O2) e +-2 (CO2). Um so callback para os quatro botoes: quatro funcoes
 * quase iguais e quatro lugares para esquecer a mesma guarda de faixa. */
/** O valor um passo adiante, contado em centesimos inteiros (PEN-117).
 *
 *  Arredonda o atual ao centesimo, soma o passo NO INTEIRO e so entao volta a
 *  float: cada toque cai no float mais proximo de n/100, o mesmo que o numero
 *  do certificado digitado como literal, e o erro nao se acumula. O valor que
 *  veio do disco fora da grade de centesimos entra nela no primeiro toque. As
 *  referencias sao positivas (faixas em calibration.h). */
static float refPasso(float atual, int32_t passoCent)
{
    const int32_t cent = (int32_t)(atual * 100.0f + 0.5f);
    return (float)(cent + passoCent) / 100.0f;
}

static void refEvent(lv_event_t * e)
{
    int code = (int)(intptr_t)lv_event_get_user_data(e);
    int32_t passo = (code > 0) ? REF_STEP_CENT : -REF_STEP_CENT;

    /* O retorno E lido: fora da faixa admissivel a funcao recusa e nao aplica,
     * e a tela nao pode redesenhar como se tivesse mudado. */
    if(code == 1 || code == -1) calFactorsSetRefO2(refPasso(calFactorsRefO2(), passo));
    else                        calFactorsSetRefCO2(refPasso(calFactorsRefCO2(), passo));

    refreshHeader();
}

/* Confirmacao explicita, como a restauracao de fabrica na tela de servico
 * (AUD-CORE-APP-039): aqui um toque apagava a calibracao, em disco, na hora. */
static void defaultsAskEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_confirm);
}

static void confirmCloseEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
}

static void defaultsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    calFactorsRestoreDefaults();

    /* Grava JA, e nao ao sair da tela. Restaurar padroes apaga a calibracao;
     * se faltar energia antes da saida, o aparelho volta com a calibracao
     * antiga em disco e a tela dizendo que ela vale — que e o unico desfecho
     * pior que perder a calibracao. */
    calStoreSaveIfChanged();

    refreshRows();
    refreshHeader();
}

/* Um botao do painel de confirmacao. */
static lv_obj_t * confirmButton(lv_coord_t x, lv_color_t border, lv_color_t fg,
                                lv_event_cb_t cb, lv_obj_t ** lb)
{
    lv_obj_t * b = lv_button_create(wd_confirm);
    lv_obj_set_size(b, 180, TOUCH_MIN);
    lv_obj_set_pos(b, x, 96);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_bg_color(b, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(b, border, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    *lb = lv_label_create(b);
    lv_obj_set_style_text_font(*lb, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(*lb, fg, 0);
    lv_obj_center(*lb);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    return b;
}

/* ---------------------------------------------------------------------------
 * Init
 * ------------------------------------------------------------------------- */

static lv_obj_t * rowLabel(lv_obj_t * parent, lv_coord_t x, lv_coord_t w,
                           const lv_font_t * font, lv_color_t col)
{
    lv_obj_t * l = lv_label_create(parent);
    lv_obj_set_width(l, w);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, col, 0);
    lv_obj_set_pos(l, x, 0);
    return l;
}

/** Valor de referencia com "-" e "+".
 *
 *  @param outRange recebe o rotulo da faixa admissivel, que fica visivel o
 *         tempo todo: quem digita valor de certificado precisa saber onde e
 *         que o aparelho para de aceitar, e nao descobrir apertando.
 *  @param code 1 = O2, 2 = CO2 (o sinal escolhe o sentido no callback).
 */
static lv_obj_t * refField(lv_obj_t ** outRange, lv_coord_t x, int code)
{
    lv_obj_t * val = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(val, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(val, COL_TEXT, 0);
    lv_obj_set_pos(val, x, REF_Y + 10);

    *outRange = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(*outRange, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(*outRange, COL_TEXT_TER, 0);
    lv_obj_set_pos(*outRange, x, REF_Y + 34);

    for(int k = 0; k < 2; k++) {
        lv_obj_t * b = lv_button_create(wd_calCalibPage);
        lv_obj_set_size(b, TOUCH_MIN, TOUCH_MIN);
        lv_obj_set_pos(b, x + 228 + k * (TOUCH_MIN + 8), REF_Y);
        lv_obj_set_style_radius(b, 6, 0);
        lv_obj_set_style_bg_color(b, COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(b, COL_BORDER, 0);
        lv_obj_set_style_border_width(b, 1, 0);

        lv_obj_t * l = lv_label_create(b);
        lv_label_set_text(l, k == 0 ? "-" : "+");
        lv_obj_set_style_text_font(l, &lv_font_tt_28, 0);
        lv_obj_set_style_text_color(l, COL_TEXT, 0);
        lv_obj_center(l);

        void * ud = (void *)(intptr_t)(k == 0 ? -code : code);
        lv_obj_add_event_cb(b, refEvent, LV_EVENT_CLICKED, ud);
        /* Toque longo repete: 0,01 por toque atravessaria a faixa em centenas
         * de apertos. */
        lv_obj_add_event_cb(b, refEvent, LV_EVENT_LONG_PRESSED_REPEAT, ud);

        if(code == 1 && k == 0) btRefO2Minus = b;
        if(code == 1 && k == 1) btRefO2Plus  = b;
    }
    return val;
}

void calCalibInit(void)
{
    wd_calCalibPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calCalibPage, 800, SCR_H);
    lv_obj_set_pos(wd_calCalibPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calCalibPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calCalibPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calCalibPage, 0, 0);
    lv_obj_set_style_radius(wd_calCalibPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calCalibPage, 0, 0);
    lv_obj_add_flag(wd_calCalibPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 12);

    /* Resultado e data no cabecalho: sao a leitura de tres segundos. A tabela
     * embaixo e para quem ja decidiu investigar. */
    lb_result = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(lb_result, &lv_font_tt_20, 0);
    lv_obj_align(lb_result, LV_ALIGN_TOP_RIGHT, -24, 18);

    lb_last = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(lb_last, &lv_font_tt_16, 0);
    lv_obj_set_pos(lb_last, 24, 52);

    lv_obj_t * lb_warm = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(lb_warm, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_warm, COL_TEXT_TER, 0);
    lv_obj_align(lb_warm, LV_ALIGN_TOP_RIGHT, -24, 52);
    lb_refHint = lb_warm;   /* reaproveitado na retraducao */

    /* ----- tabela ----- */
    wd_list = lv_obj_create(wd_calCalibPage);
    lv_obj_set_size(wd_list, 752, LIST_H);
    lv_obj_set_pos(wd_list, 24, LIST_Y);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wd_list, 0, 0);
    lv_obj_set_style_pad_all(wd_list, 0, 0);
    lv_obj_set_style_pad_row(wd_list, 2, 0);
    lv_obj_set_flex_flow(wd_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(wd_list, LV_DIR_VER);
    lv_obj_set_style_bg_color(wd_list, COL_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(wd_list, 6, LV_PART_SCROLLBAR);

    for(uint32_t i = 0; i < CAL_F_COUNT; i++) {
        lv_obj_t * row = lv_obj_create(wd_list);
        lv_obj_set_size(row, 736, ROW_H);
        lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(row, COL_BG_PANEL, 0);
        lv_obj_set_style_border_width(row, 0, 0);
        lv_obj_set_style_radius(row, 4, 0);
        lv_obj_set_style_pad_all(row, 6, 0);

        /* Quatro colunas, e a nota por ultimo com a maior largura.
         *
         * Com nome e nota na mesma coluna de 400 px a nota era cortada no meio
         * — e a nota e justamente a parte que precisa ser lida: o nome tecnico
         * fica em ingles de proposito, igual ao do equipamento de referencia,
         * para o tecnico comparar numero com numero. */
        rowName[i]  = rowLabel(row, 0,   165, &lv_font_tt_16, COL_TEXT);
        rowValue[i] = rowLabel(row, 170, 105, &lv_font_tt_20, COL_TEXT);
        rowRange[i] = rowLabel(row, 280, 150, &lv_font_tt_16, COL_TEXT_TER);
        rowNote[i]  = rowLabel(row, 435, 295, &lv_font_tt_16, COL_TEXT_SEC);
    }

    /* ----- referencias do cilindro ----- */
    lb_refs = lv_label_create(wd_calCalibPage);
    lv_obj_set_style_text_font(lb_refs, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_refs, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_refs, 24, HINT_Y);

    lb_refO2  = refField(&lb_refRangeO2,  24,  1);
    lb_refCO2 = refField(&lb_refRangeCO2, 404, 2);

    /* ----- rodape ----- */
    lv_obj_t * bt_back = lv_button_create(wd_calCalibPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -16);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    bt_defaults = lv_button_create(wd_calCalibPage);
    lv_obj_set_size(bt_defaults, 240, TOUCH_MIN);
    lv_obj_align(bt_defaults, LV_ALIGN_BOTTOM_RIGHT, -24, -16);
    lv_obj_set_style_radius(bt_defaults, 6, 0);
    lv_obj_set_style_bg_color(bt_defaults, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_defaults, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_defaults, 1, 0);
    lb_defaults = lv_label_create(bt_defaults);
    lv_obj_set_style_text_font(lb_defaults, &lv_font_tt_20, 0);
    lv_obj_center(lb_defaults);
    lv_obj_add_event_cb(bt_defaults, defaultsAskEvent, LV_EVENT_CLICKED, NULL);

    /* ----- confirmacao de "Restaurar padroes" ----- */
    wd_confirm = lv_obj_create(wd_calCalibPage);
    lv_obj_set_size(wd_confirm, 460, 180);
    lv_obj_center(wd_confirm);
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_confirm, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_confirm, COL_ALARM, 0);
    lv_obj_set_style_border_width(wd_confirm, 2, 0);
    lv_obj_set_style_radius(wd_confirm, 8, 0);
    lv_obj_set_style_pad_all(wd_confirm, 16, 0);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);

    lb_cText = lv_label_create(wd_confirm);
    lv_obj_set_style_text_font(lb_cText, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_cText, COL_TEXT, 0);
    lv_obj_align(lb_cText, LV_ALIGN_TOP_LEFT, 0, 0);

    bt_cNo = confirmButton(0, COL_BORDER, COL_TEXT, confirmCloseEvent, &lb_cNo);
    bt_cYes = confirmButton(240, COL_ALARM, COL_ALARM, defaultsEvent, &lb_cYes);

    calCalibTranslateWidgets();
}

void calCalibTranslateWidgets(void)
{
    lv_label_set_text(lb_title,    TXT(STR_CAL_TITLE));
    lv_label_set_text(lb_back,     TXT(STR_BACK));
    lv_label_set_text(lb_defaults, TXT(STR_CAL_DEFAULTS));
    lv_label_set_text(lb_cText,    TXT(STR_CAL_DEFAULTS_CONFIRM));
    lv_label_set_text(lb_cNo,      TXT(STR_CANCEL));
    lv_label_set_text(lb_cYes,     TXT(STR_RESTORE));
    lv_label_set_text(lb_refs,     TXT(STR_CAL_REFS));
    /* As duas dicas cabem: aquecimento no cabecalho, certificado junto das
     * referencias. A do certificado estava definida e sem uso — string que
     * ninguem mostra apodrece. */
    lv_label_set_text(lb_refHint,  TXT(STR_CAL_WARMUP_HINT));
    lv_label_set_text(lb_refs,     TXT(STR_CAL_REF_HINT));

    refreshRows();
    refreshHeader();
}

void loadCalCalibScreen(void)
{
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    refreshRows();
    refreshHeader();
    lv_obj_scroll_to_y(wd_list, 0, LV_ANIM_OFF);

    guiEnter(loadCalCalibScreen);
    guiShowPage(wd_calCalibPage);
}

lv_obj_t * calCalibResultLabel(void)   { return lb_result; }
lv_obj_t * calCalibLastLabel(void)     { return lb_last; }
lv_obj_t * calCalibDefaultsButton(void) { return bt_defaults; }
lv_obj_t * calCalibConfirmPanel(void)   { return wd_confirm; }
lv_obj_t * calCalibConfirmText(void)    { return lb_cText; }
lv_obj_t * calCalibConfirmNo(void)      { return bt_cNo; }
lv_obj_t * calCalibConfirmYes(void)     { return bt_cYes; }
lv_obj_t * calCalibRowValue(uint32_t i) { return i < CAL_F_COUNT ? rowValue[i] : NULL; }
lv_obj_t * calCalibRefO2Minus(void)     { return btRefO2Minus; }
lv_obj_t * calCalibRefO2Plus(void)      { return btRefO2Plus; }
