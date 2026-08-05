/**
 * @file calorimeter.c
 * @brief Tela de monitoramento em tempo real do calorimetro.
 *
 * Arquitetura da tela, na linha do que os calorimetros de UTI de referencia
 * fazem: tendencias a esquerda, numeros a direita, comandos em baixo. O valor
 * atual responde "como esta agora", a curva responde "para onde esta indo" —
 * e as duas perguntas aparecem juntas, sem trocar de tela.
 *
 * Convencao de toda celula de metrica, repetida sem excecao:
 *   rotulo pequeno (canto superior esquerdo)
 *   valor grande alinhado a direita
 *   unidade pequena (canto inferior direito)
 * A repeticao e o que da coesao; o olho aprende uma vez e le todas.
 *
 * COR: valores em texto primario, nunca uma cor por parametro. Vermelho e
 * ambar ficam reservados a fora-de-faixa. Colorir VCO2 de vermelho o tempo
 * todo, como a tela antiga fazia, queima justamente o sinal que precisa
 * gritar quando algo sai da faixa.
 */

#include "app.h"
#include "calorimeter.h"

/* ---------------------------------------------------------------------------
 * Paleta
 *
 * Valores escolhidos para cair EXATOS na grade do RGB565 (R e B multiplos de 8,
 * G multiplo de 4), entao o que se ve aqui e o que o display mostra, sem desvio
 * de quantizacao. Derivados do design system Metabolix, com o preto ajustado:
 * o #0a0d0f original quantiza para #080c08 e perde o tom frio.
 * ------------------------------------------------------------------------- */
#define COL_BG_APP        lv_color_hex(0x080c10)
#define COL_BG_SURFACE    lv_color_hex(0x101418)
#define COL_BG_PANEL      lv_color_hex(0x182028)
#define COL_BORDER        lv_color_hex(0x283438)
#define COL_TEXT          lv_color_hex(0xf0f4f8)
#define COL_TEXT_SEC      lv_color_hex(0xa0b4b8)
#define COL_TEXT_TER      lv_color_hex(0x789098)
#define COL_ACCENT        lv_color_hex(0x18a898)
#define COL_ACCENT_2      lv_color_hex(0x387ca8)
#define COL_ALARM         lv_color_hex(0xd02c28)
#define COL_WARN          lv_color_hex(0xd09810)

/* Geometria. A StatusBar ocupa os 40px do topo; sobram 440. */
#define CAL_Y0        40
#define CAL_H         440
#define HEADER_H      34
#define FOOTER_H      48
#define BODY_H        (CAL_H - HEADER_H - FOOTER_H)   /* 358 */
#define CHART_W       384
#define GRID_W        (800 - CHART_W)                 /* 416 */
#define ROW1_H        130
#define ROW2_H        114
#define ROW3_H        (BODY_H - ROW1_H - ROW2_H)      /* 114 */

#define TREND_POINTS  60
#define SCALE_W       38   /**< Faixa reservada a escala numerica do eixo Y. */

lv_obj_t * wd_calorimeterPage;

typedef enum
{
    CELL_REE, CELL_RQ,          /* fileira 1 — os dois parametros de decisao   */
    CELL_VO2, CELL_VCO2,        /* fileira 2 — o par medido diretamente        */
    CELL_S1, CELL_S2, CELL_S3, CELL_S4, /* fileira 3 — muda conforme o modo    */
    CELL_COUNT
} calCell_t;

typedef struct
{
    lv_obj_t * box;
    lv_obj_t * lb_label;
    lv_obj_t * lb_value;
    lv_obj_t * lb_unit;
    lv_obj_t * lb_sub;   /**< Linha de contexto ("% do predito"), so na REE. */
} metricCell_t;

static metricCell_t cell[CELL_COUNT];

static lv_obj_t * lb_headerPatient;
static lv_obj_t * lb_headerMode;
static lv_obj_t * lb_headerElapsed;
static lv_obj_t * bt_avgToggle;
static lv_obj_t * lb_avgToggle;
static lv_obj_t * lb_record;

static lv_obj_t * chartTop;
static lv_obj_t * chartBottom;
static lv_chart_series_t * srVO2;
static lv_chart_series_t * srVCO2;
static lv_chart_series_t * srRQ;
static lv_chart_series_t * srREE;

static lv_timer_t * calTimer;

static void calorimeterTask(lv_timer_t * timer);

/* ---------------------------------------------------------------------------
 * Construcao
 * ------------------------------------------------------------------------- */

/** Painel base: fundo chapado, borda de 1px, sem sombra. Sombra em software
 *  custa caro e o DMA2D nao acelera; a profundidade vem do degrau de valor
 *  entre os fundos, que e de graca. */
static lv_obj_t * panel(lv_obj_t * parent, lv_color_t bg)
{
    lv_obj_t * o = lv_obj_create(parent);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(o, bg, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, COL_BORDER, 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_radius(o, 6, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    return o;
}

static void buildCell(metricCell_t * c, lv_obj_t * parent,
                      const char * label, const char * unit, const lv_font_t * valueFont)
{
    c->box = panel(parent, COL_BG_PANEL);
    lv_obj_set_flex_grow(c->box, 1);
    lv_obj_set_height(c->box, LV_PCT(100));

    c->lb_label = lv_label_create(c->box);
    lv_label_set_text(c->lb_label, label);
    lv_obj_set_style_text_font(c->lb_label, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(c->lb_label, COL_TEXT_SEC, 0);
    lv_obj_align(c->lb_label, LV_ALIGN_TOP_LEFT, 10, 6);

    c->lb_value = lv_label_create(c->box);
    lv_label_set_text(c->lb_value, "--");
    lv_obj_set_style_text_font(c->lb_value, valueFont, 0);
    lv_obj_set_style_text_color(c->lb_value, COL_TEXT, 0);
    lv_obj_align(c->lb_value, LV_ALIGN_RIGHT_MID, -10, 2);

    c->lb_unit = lv_label_create(c->box);
    lv_label_set_text(c->lb_unit, unit);
    lv_obj_set_style_text_font(c->lb_unit, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(c->lb_unit, COL_TEXT_TER, 0);
    lv_obj_align(c->lb_unit, LV_ALIGN_BOTTOM_RIGHT, -10, -6);

    c->lb_sub = NULL;
}

/** Fileira flex: esconder uma celula faz as demais reocuparem a largura, que e
 *  como o modo Espontaneo (3 parametros) reaproveita a faixa do Ventilador (4). */
static lv_obj_t * buildRow(lv_obj_t * parent, lv_coord_t h)
{
    lv_obj_t * row = lv_obj_create(parent);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(row, LV_PCT(100), h);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_style_pad_column(row, 4, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    return row;
}

/* Escala e grafico vao dentro de um involucro sem flex. Pendurar os dois
 * direto na coluna flex faz a escala ocupar um slot da coluna e desmontar o
 * layout — o segundo grafico some. O involucro e que e o item flex. */
static lv_obj_t * buildChart(lv_obj_t * parent, int32_t yMin, int32_t yMax, lv_obj_t ** outScale)
{
    lv_obj_t * wrap = lv_obj_create(parent);
    lv_obj_remove_flag(wrap, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_width(wrap, LV_PCT(100));
    lv_obj_set_flex_grow(wrap, 1);
    lv_obj_set_style_bg_opa(wrap, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wrap, 0, 0);
    lv_obj_set_style_pad_all(wrap, 0, 0);

    lv_obj_t * ch = lv_chart_create(wrap);
    lv_obj_set_size(ch, CHART_W - 8 - SCALE_W - (SCALE_W + 6), LV_PCT(100));
    lv_obj_align(ch, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_chart_set_type(ch, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(ch, TREND_POINTS);
    lv_chart_set_range(ch, LV_CHART_AXIS_PRIMARY_Y, yMin, yMax);
    lv_chart_set_update_mode(ch, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_div_line_count(ch, 4, 6);

    lv_obj_set_style_bg_color(ch, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(ch, COL_BORDER, 0);
    lv_obj_set_style_border_width(ch, 1, 0);
    lv_obj_set_style_radius(ch, 6, 0);
    lv_obj_set_style_line_color(ch, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(ch, 6, 0);
    /* Linha de 2px: a de 1px some no meio da grade quando a tela e vista de
     * longe, que e como esta tela vai ser lida na beira do leito. */
    lv_obj_set_style_line_width(ch, 2, LV_PART_ITEMS);
    /* Sem marcador por ponto: com 60 pontos a linha ja conta a historia e cada
     * marcador seria mais desenho por quadro sem informacao nova. */
    lv_obj_set_style_size(ch, 0, 0, LV_PART_INDICATOR);

    /* Escala vertical no padrao que o projeto ja adotou na migracao para o
     * LVGL 9 (lv_scale, ja que os eixos saíram do lv_chart). Sem numero no
     * eixo a curva mostra a forma mas nao a magnitude — e magnitude e
     * exatamente o que decide conduta. */
    lv_obj_t * sc = lv_scale_create(wrap);
    lv_scale_set_mode(sc, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_scale_set_range(sc, yMin, yMax);
    lv_scale_set_total_tick_count(sc, 5);
    lv_scale_set_major_tick_every(sc, 2);
    lv_scale_set_label_show(sc, true);
    lv_obj_set_style_text_font(sc, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(sc, COL_TEXT_TER, 0);
    lv_obj_set_style_line_color(sc, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_line_color(sc, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_line_color(sc, COL_BORDER, LV_PART_INDICATOR);
    /* Mesmo recuo vertical do pad do grafico, senao os rotulos das pontas
     * saem cortados e os tracos nao casam com a grade. */
    lv_obj_set_style_pad_ver(sc, 8, 0);
    lv_obj_set_size(sc, SCALE_W - 4, LV_PCT(100));
    lv_obj_align(sc, LV_ALIGN_LEFT_MID, 0, 0);

    if(outScale) *outScale = sc;
    return ch;
}

/** Legenda do grafico: marcador da cor da serie + nome. Fica sobre o canto do
 *  proprio grafico, para nao gastar altura. */
static void chartLegend(lv_obj_t * chart, const char * txt, lv_color_t c, lv_coord_t xOfs)
{
    lv_obj_t * l = lv_label_create(chart);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, xOfs, -2);
}

void calorimeterInit(void)
{
    wd_calorimeterPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calorimeterPage, 800, CAL_H);
    lv_obj_set_pos(wd_calorimeterPage, 0, CAL_Y0);
    lv_obj_remove_flag(wd_calorimeterPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calorimeterPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calorimeterPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calorimeterPage, 0, 0);
    lv_obj_set_style_radius(wd_calorimeterPage, 0, 0);

    /* ----- cabecalho: quem, em que modo, ha quanto tempo ----- */
    lv_obj_t * header = lv_obj_create(wd_calorimeterPage);
    lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(header, 800, HEADER_H);
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_style_bg_color(header, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 0, 0);

    lb_headerPatient = lv_label_create(header);
    lv_obj_set_style_text_font(lb_headerPatient, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_headerPatient, COL_TEXT, 0);
    lv_obj_align(lb_headerPatient, LV_ALIGN_LEFT_MID, 12, 0);

    lb_headerMode = lv_label_create(header);
    lv_obj_set_style_text_font(lb_headerMode, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_headerMode, COL_ACCENT, 0);
    lv_obj_align(lb_headerMode, LV_ALIGN_CENTER, 0, 0);

    lb_headerElapsed = lv_label_create(header);
    lv_obj_set_style_text_font(lb_headerElapsed, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_headerElapsed, COL_TEXT_SEC, 0);
    lv_obj_align(lb_headerElapsed, LV_ALIGN_RIGHT_MID, -12, 0);

    /* ----- tendencias ----- */
    lv_obj_t * chartCol = lv_obj_create(wd_calorimeterPage);
    lv_obj_remove_flag(chartCol, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(chartCol, CHART_W, BODY_H);
    lv_obj_set_pos(chartCol, 0, HEADER_H);
    lv_obj_set_style_bg_opa(chartCol, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(chartCol, 0, 0);
    lv_obj_set_style_pad_all(chartCol, 4, 0);
    lv_obj_set_style_pad_row(chartCol, 4, 0);
    lv_obj_set_flex_flow(chartCol, LV_FLEX_FLOW_COLUMN);

    lv_obj_t * scVO2 = NULL;
    chartTop = buildChart(chartCol, 0, 400, &scVO2);
    LV_UNUSED(scVO2);
    srVO2  = lv_chart_add_series(chartTop, COL_ACCENT,   LV_CHART_AXIS_PRIMARY_Y);
    srVCO2 = lv_chart_add_series(chartTop, COL_ACCENT_2, LV_CHART_AXIS_PRIMARY_Y);
    chartLegend(chartTop, "VO2", COL_ACCENT, 4);
    chartLegend(chartTop, "VCO2", COL_ACCENT_2, 52);

    /* RQ (adimensional, 0..1,6) e REE (kcal/d, 0..4000) nao cabem num eixo so.
     * Forcar as duas na mesma escala — que era o que este grafico fazia —
     * produz um eixo que nao descreve nenhuma das duas. Cada uma ganha o seu:
     * RQ a esquerda, REE a direita. */
    lv_obj_t * scRQ = NULL;
    chartBottom = buildChart(chartCol, 0, 160, &scRQ);
    lv_chart_set_range(chartBottom, LV_CHART_AXIS_SECONDARY_Y, 0, 4000);
    srRQ  = lv_chart_add_series(chartBottom, COL_ACCENT,   LV_CHART_AXIS_PRIMARY_Y);
    srREE = lv_chart_add_series(chartBottom, COL_ACCENT_2, LV_CHART_AXIS_SECONDARY_Y);
    chartLegend(chartBottom, "RQ", COL_ACCENT, 4);
    chartLegend(chartBottom, "REE", COL_ACCENT_2, 40);

    /* O lv_scale rotula em inteiros, e a RQ e lida com duas casas. A serie
     * anda em centesimos (0..160) e os rotulos sao fixos em texto. */
    static const char * rqTicks[] = {"0.0", "0.4", "0.8", "1.2", "1.6", NULL};
    lv_scale_set_text_src(scRQ, rqTicks);

    lv_obj_t * scREE = lv_scale_create(lv_obj_get_parent(chartBottom));
    lv_scale_set_mode(scREE, LV_SCALE_MODE_VERTICAL_RIGHT);
    lv_scale_set_range(scREE, 0, 4000);
    lv_scale_set_total_tick_count(scREE, 5);
    lv_scale_set_major_tick_every(scREE, 2);
    lv_scale_set_label_show(scREE, true);
    lv_obj_set_style_text_font(scREE, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(scREE, COL_TEXT_TER, 0);
    lv_obj_set_style_line_color(scREE, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_line_color(scREE, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_line_color(scREE, COL_BORDER, LV_PART_INDICATOR);
    lv_obj_set_style_pad_ver(scREE, 8, 0);
    lv_obj_set_size(scREE, SCALE_W + 6, LV_PCT(100));
    lv_obj_align(scREE, LV_ALIGN_RIGHT_MID, 0, 0);

    /* ----- grade numerica ----- */
    lv_obj_t * grid = lv_obj_create(wd_calorimeterPage);
    lv_obj_remove_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(grid, GRID_W, BODY_H);
    lv_obj_set_pos(grid, CHART_W, HEADER_H);
    lv_obj_set_style_bg_opa(grid, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(grid, 0, 0);
    lv_obj_set_style_pad_all(grid, 4, 0);
    lv_obj_set_style_pad_row(grid, 4, 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_COLUMN);

    lv_obj_t * row1 = buildRow(grid, ROW1_H - 4);
    buildCell(&cell[CELL_REE], row1, "REE", "kcal/d", &lv_font_tt_44);
    buildCell(&cell[CELL_RQ],  row1, "RQ",  "",       &lv_font_tt_44);
    /* A REE leva mais largura que a RQ: e o parametro que decide a prescricao
     * (ERU-P01), carrega quatro digitos e ainda a linha do predito embaixo. */
    lv_obj_set_flex_grow(cell[CELL_REE].box, 3);
    lv_obj_set_flex_grow(cell[CELL_RQ].box, 2);

    /* A REE ganha uma linha de contexto porque o numero sozinho nao decide
     * nada: 1800 kcal/d e muito ou pouco depende do predito do paciente. */
    cell[CELL_REE].lb_sub = lv_label_create(cell[CELL_REE].box);
    lv_obj_set_style_text_font(cell[CELL_REE].lb_sub, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(cell[CELL_REE].lb_sub, COL_TEXT_TER, 0);
    lv_obj_align(cell[CELL_REE].lb_sub, LV_ALIGN_BOTTOM_LEFT, 10, -6);

    lv_obj_t * row2 = buildRow(grid, ROW2_H - 4);
    buildCell(&cell[CELL_VO2],  row2, "VO2",  "mL/min", &lv_font_tt_44);
    buildCell(&cell[CELL_VCO2], row2, "VCO2", "mL/min", &lv_font_tt_44);

    lv_obj_t * row3 = buildRow(grid, ROW3_H - 4);
    buildCell(&cell[CELL_S1], row3, "", "", &lv_font_tt_28);
    buildCell(&cell[CELL_S2], row3, "", "", &lv_font_tt_28);
    buildCell(&cell[CELL_S3], row3, "", "", &lv_font_tt_28);
    buildCell(&cell[CELL_S4], row3, "", "", &lv_font_tt_28);

    /* ----- barra de comandos ----- */
    lv_obj_t * footer = lv_obj_create(wd_calorimeterPage);
    lv_obj_remove_flag(footer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(footer, 800, FOOTER_H);
    lv_obj_set_pos(footer, 0, HEADER_H + BODY_H);
    lv_obj_set_style_bg_color(footer, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_width(footer, 0, 0);
    lv_obj_set_style_radius(footer, 0, 0);
    lv_obj_set_style_pad_all(footer, 0, 0);

    /* 44px de altura = 8,4mm na tela de 7". Os calorimetros de referencia
     * usam ~9mm nesta barra; abaixo disso fica ruim de acertar com luva. */
    bt_avgToggle = lv_button_create(footer);
    lv_obj_set_size(bt_avgToggle, 150, 44);
    lv_obj_align(bt_avgToggle, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_set_style_bg_color(bt_avgToggle, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_avgToggle, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_avgToggle, 1, 0);
    lv_obj_set_style_radius(bt_avgToggle, 6, 0);
    lb_avgToggle = lv_label_create(bt_avgToggle);
    lv_obj_set_style_text_font(lb_avgToggle, &lv_font_tt_20, 0);
    lv_obj_center(lb_avgToggle);

    lv_obj_t * bt_marker = lv_button_create(footer);
    lv_obj_set_size(bt_marker, 150, 44);
    lv_obj_align(bt_marker, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(bt_marker, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_marker, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_marker, 1, 0);
    lv_obj_set_style_radius(bt_marker, 6, 0);
    lv_obj_t * lb_marker = lv_label_create(bt_marker);
    lv_label_set_text(lb_marker, "Marcador");
    lv_obj_set_style_text_font(lb_marker, &lv_font_tt_20, 0);
    lv_obj_center(lb_marker);

    lv_obj_t * bt_record = lv_button_create(footer);
    lv_obj_set_size(bt_record, 180, 44);
    lv_obj_align(bt_record, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_set_style_bg_color(bt_record, COL_ACCENT, 0);
    lv_obj_set_style_radius(bt_record, 6, 0);
    lb_record = lv_label_create(bt_record);
    lv_obj_set_style_text_font(lb_record, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_record, COL_BG_APP, 0);
    lv_obj_center(lb_record);

    calorimeterSetMode(MODE_VENTILATOR);
    calorimeterTranslateWidgets();

    calTimer = lv_timer_create(calorimeterTask, 500, NULL);
    lv_timer_pause(calTimer);

    lv_obj_add_flag(wd_calorimeterPage, LV_OBJ_FLAG_HIDDEN);
}

/* ---------------------------------------------------------------------------
 * Modo
 * ------------------------------------------------------------------------- */

static void setCellLabel(calCell_t id, const char * label, const char * unit, bool dim)
{
    lv_label_set_text(cell[id].lb_label, label);
    lv_label_set_text(cell[id].lb_unit, unit);
    lv_obj_remove_flag(cell[id].box, LV_OBJ_FLAG_HIDDEN);
    /* "Esmaecido" = opcional/informativo, nao um estado de erro (ERU-P06). */
    lv_obj_set_style_opa(cell[id].box, dim ? LV_OPA_60 : LV_OPA_COVER, 0);
}

void calorimeterSetMode(testMode_t mode)
{
    mdcap.monitor.testMode = mode;

    if(mode == MODE_VENTILATOR) {
        /* VT, VE e RF so fazem sentido com ventilador (ERU-P07). */
        setCellLabel(CELL_S1, "FiO2", "%",      false);
        setCellLabel(CELL_S2, "VT",   "mL",     false);
        setCellLabel(CELL_S3, "VE",   "L/min",  false);
        setCellLabel(CELL_S4, "RF",   "irpm",   false);
    }
    else {
        /* FeO2 e FeCO2 entram esmaecidos: sao opcionais e a decisao de
         * mante-los na tela final ainda esta em aberto (ERU-P06). */
        setCellLabel(CELL_S1, "FiO2",  "%", false);
        setCellLabel(CELL_S2, "FeO2",  "%", true);
        setCellLabel(CELL_S3, "FeCO2", "%", true);
        lv_obj_add_flag(cell[CELL_S4].box, LV_OBJ_FLAG_HIDDEN);
    }

    calorimeterTranslateWidgets();
}

void calorimeterTranslateWidgets(void)
{
    /* TODO: estas strings ainda nao passaram pela tabela de traducao (TR).
     * Sao poucas e todas ficam aqui; entram junto com a revisao de idiomas. */
    lv_label_set_text(lb_headerMode,
                      mdcap.monitor.testMode == MODE_VENTILATOR
                          ? "Modo Ventilador" : "Modo Espontaneo");

    lv_label_set_text(lb_avgToggle, mdcap.monitor.showAverage ? "Medio" : "Atual");
    lv_label_set_text(lb_record, mdcap.monitor.recording ? "Parar" : "Gravar");
}

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

/** O printf embarcado do LVGL nao traz %f, entao a parte fracionaria e montada
 *  a mao. Cuidado com o transbordo do arredondamento: 0.96 com uma casa vira
 *  "0.10" se a fracao arredondar para 10 e a parte inteira nao acompanhar. */
static void setValue(calCell_t id, float v, int decimals)
{
    if(decimals <= 0) {
        lv_label_set_text_fmt(cell[id].lb_value, "%d", (int)(v + 0.5f));
        return;
    }

    int32_t mult = 1;
    for(int i = 0; i < decimals; i++) mult *= 10;

    int32_t scaled = (int32_t)(v * mult + (v < 0 ? -0.5f : 0.5f));
    int32_t ip = scaled / mult;
    int32_t fp = scaled % mult;
    if(fp < 0) fp = -fp;

    /* Largura dinamica ("%0*d") nao e garantida no printf embarcado do LVGL,
     * entao os dois casos que a tela usa ficam explicitos. */
    if(decimals == 1) lv_label_set_text_fmt(cell[id].lb_value, "%d.%d",   (int)ip, (int)fp);
    else              lv_label_set_text_fmt(cell[id].lb_value, "%d.%02d", (int)ip, (int)fp);
}

static void calorimeterTask(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    setValue(CELL_REE,  mdcap.sensorData.REE,  0);
    setValue(CELL_RQ,   mdcap.sensorData.RQ,   2);
    setValue(CELL_VO2,  mdcap.sensorData.VO2,  0);
    setValue(CELL_VCO2, mdcap.sensorData.VCO2, 0);

    if(mdcap.monitor.testMode == MODE_VENTILATOR) {
        setValue(CELL_S1, mdcap.sensorData.FiO2, 1);
        setValue(CELL_S2, (float)mdcap.sensorData.VT, 0);
        setValue(CELL_S3, mdcap.sensorData.VE, 1);
        setValue(CELL_S4, (float)mdcap.sensorData.FR, 0);
    }
    else {
        setValue(CELL_S1, mdcap.sensorData.FiO2,  1);
        setValue(CELL_S2, mdcap.sensorData.FeO2,  1);
        setValue(CELL_S3, mdcap.sensorData.FeCO2, 1);
    }

    if(cell[CELL_REE].lb_sub) {
        /* Predito por Harris-Benedict exige peso/altura/idade/sexo. Enquanto o
         * cadastro nao os fornece, a linha mostra "--" em vez de um numero
         * inventado — um predito errado e pior que nenhum. */
        if(mdcap.patient.weightKg > 0 && mdcap.patient.heightCm > 0)
            lv_label_set_text(cell[CELL_REE].lb_sub, "-- % pred");
        else
            lv_label_set_text(cell[CELL_REE].lb_sub, "sem predito");
    }

    lv_chart_set_next_value(chartTop, srVO2,  (int32_t)mdcap.sensorData.VO2);
    lv_chart_set_next_value(chartTop, srVCO2, (int32_t)mdcap.sensorData.VCO2);
    lv_chart_set_next_value(chartBottom, srRQ,  (int32_t)(mdcap.sensorData.RQ * 100.0f));
    lv_chart_set_next_value(chartBottom, srREE, (int32_t)(mdcap.sensorData.REE));

    mdcap.monitor.elapsedSec++;
    lv_label_set_text_fmt(lb_headerElapsed, "%02u:%02u",
                          (unsigned)(mdcap.monitor.elapsedSec / 120),
                          (unsigned)((mdcap.monitor.elapsedSec / 2) % 60));

    if(mdcap.patient.name[0] != '\0')
        lv_label_set_text_fmt(lb_headerPatient, "%s", mdcap.patient.name);
    else
        lv_label_set_text(lb_headerPatient, "Paciente nao identificado");
}

void calorimeterSeedTrend(void)
{
    for(uint32_t i = 0; i < TREND_POINTS; i++) {
        float t = (float)i / (float)TREND_POINTS;
        float ramp = 0.55f + 0.45f * t;   /* sobe ate o patamar, como um teste real */
        lv_chart_set_next_value(chartTop, srVO2,  (int32_t)(mdcap.sensorData.VO2 * ramp));
        lv_chart_set_next_value(chartTop, srVCO2, (int32_t)(mdcap.sensorData.VCO2 * ramp));
        lv_chart_set_next_value(chartBottom, srRQ,  (int32_t)(mdcap.sensorData.RQ * 100.0f * (0.85f + 0.15f * t)));
        lv_chart_set_next_value(chartBottom, srREE, (int32_t)(mdcap.sensorData.REE * ramp));
    }
}

void loadCalorimeterScreen(void)
{
    lv_obj_remove_flag(wd_calorimeterPage, LV_OBJ_FLAG_HIDDEN);
    lv_timer_resume(calTimer);
    calorimeterTask(NULL);
}
