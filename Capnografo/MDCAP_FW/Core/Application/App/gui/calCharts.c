/**
 * @file calCharts.c
 * @brief Graficos ampliados, com arraste lateral entre eles.
 *
 * Duas telas cheias: VO2/VCO2 numa, RQ/EE na outra. Existem porque na tela de
 * monitoracao cada grafico tem ~338x150 e divide espaco com oito celulas de
 * numero — cabe ver a forma da curva, nao os pontos. Aqui a mesma serie ocupa
 * 780x330 e ganha marcador por ponto.
 *
 * ESPELHAM a serie da tela de monitoracao em vez de acumular a propria. Duas
 * fontes contando em paralelo divergiriam assim que uma das telas ficasse
 * escondida e a outra nao, e o operador veria duas historias diferentes do
 * mesmo exame. Quem gera continua sendo calorimeterTask(); aqui so se copia.
 *
 * O arraste lateral e lv_tileview. O capnografo fazia isso com lv_tabview, que
 * traz barra de abas — com duas telas cheias de grafico, a barra tira altura
 * util para repetir o que dois pontinhos ja dizem.
 */

#include "app.h"
#include "examFlow.h"
#include "calCharts.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calorimeter.h"
#include "i18n.h"

lv_obj_t * wd_calChartsPage;

#define HDR_H     40
#define DOTS_H    18
#define PLOT_H    (SCR_H - HDR_H - DOTS_H - 12)
#define SCALE_W2  46

typedef struct {
    lv_obj_t *          chart;
    lv_chart_series_t * s1;
    lv_chart_series_t * s2;
} bigChart_t;

static bigChart_t gases;   /* VO2 / VCO2 */
static bigChart_t metab;   /* RQ  / EE   */
static bigChart_t fio2;    /* FiO2 + linha dos 60% */
static bigChart_t energy;  /* kcal acumulados */

static lv_obj_t * sc_energy;     /* escala da energia: o topo muda com o exame */
static lv_obj_t * lb_energyNow;  /* o total em texto, que e o numero que se usa */
static lv_obj_t * lb_fio2Limit;
static lv_obj_t * lb_fio2Window;  /**< Janela do tile de FiO2, calculada. */
static lv_obj_t * lb_window;   /**< Janela do grafico de gases, em minutos. */
static lv_obj_t * lb_energyLeg;
static lv_obj_t * lb_kcalDayLeg;
static int32_t    energyTop;     /* topo corrente do eixo, para nao redesenhar a toa */

static lv_obj_t * tileview;
static lv_obj_t * lb_title;
static lv_obj_t * lb_back;
static const char * tileTitle[CAL_CHART_COUNT];
static lv_obj_t * dot[CAL_CHART_COUNT];
static lv_timer_t * mirrorTimer;

/* ---------------------------------------------------------------------------
 * Construcao
 * ------------------------------------------------------------------------- */

static lv_obj_t * makeScale(lv_obj_t * parent, int32_t lo, int32_t hi,
                            bool right, const char ** textSrc)
{
    lv_obj_t * sc = lv_scale_create(parent);
    lv_scale_set_mode(sc, right ? LV_SCALE_MODE_VERTICAL_RIGHT
                                : LV_SCALE_MODE_VERTICAL_LEFT);
    lv_scale_set_range(sc, lo, hi);
    /* 9 tracos com major a cada 2 = 5 rotulos. O dobro do que cabe na tela
     * pequena: e justamente a resolucao de leitura que se veio buscar aqui. */
    lv_scale_set_total_tick_count(sc, 9);
    lv_scale_set_major_tick_every(sc, 2);
    lv_scale_set_label_show(sc, true);
    if(textSrc) lv_scale_set_text_src(sc, textSrc);
    lv_obj_set_style_text_font(sc, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(sc, COL_TEXT_TER, 0);
    lv_obj_set_style_line_color(sc, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_line_color(sc, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_line_color(sc, COL_BORDER, LV_PART_INDICATOR);
    lv_obj_set_style_pad_ver(sc, 8, 0);
    lv_obj_set_size(sc, SCALE_W2 - 4, PLOT_H);
    lv_obj_align(sc, right ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, 0, 0);
    return sc;
}

/**
 * @param rightScale reserva a faixa da direita para um segundo eixo.
 */
static void buildBig(bigChart_t * b, lv_obj_t * tile, int32_t lo, int32_t hi,
                     bool rightScale, lv_color_t c1, lv_color_t c2)
{
    lv_coord_t w = 800 - 24 - SCALE_W2 - (rightScale ? SCALE_W2 : 8);

    b->chart = lv_chart_create(tile);
    lv_obj_set_size(b->chart, w, PLOT_H);
    lv_obj_align(b->chart, LV_ALIGN_LEFT_MID, SCALE_W2, 0);
    lv_chart_set_type(b->chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(b->chart, calorimeterTrendPoints());
    lv_chart_set_range(b->chart, LV_CHART_AXIS_PRIMARY_Y, lo, hi);
    lv_chart_set_update_mode(b->chart, LV_CHART_UPDATE_MODE_SHIFT);
    /* 9 e 12: a grade acompanha os 9 tracos da escala (h*i/(hdiv-1) casa com
     * i/(ticks-1) quando os dois numeros sao iguais). */
    lv_chart_set_div_line_count(b->chart, 9, 12);

    lv_obj_set_style_bg_color(b->chart, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(b->chart, COL_BORDER, 0);
    lv_obj_set_style_border_width(b->chart, 1, 0);
    lv_obj_set_style_radius(b->chart, 6, 0);
    lv_obj_set_style_line_color(b->chart, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(b->chart, 8, 0);
    lv_obj_set_style_line_width(b->chart, 2, LV_PART_ITEMS);
    /* Marcador por ponto, ao contrario da tela pequena: "ver de perto os
     * pontos" e o motivo desta tela existir. Em 780px de largura os 60 pontos
     * ficam a 13px um do outro e o marcador nao vira mancha. */
    lv_obj_set_style_size(b->chart, 5, 5, LV_PART_INDICATOR);

    b->s1 = lv_chart_add_series(b->chart, c1, LV_CHART_AXIS_PRIMARY_Y);
    b->s2 = lv_chart_add_series(b->chart, c2,
                                rightScale ? LV_CHART_AXIS_SECONDARY_Y
                                           : LV_CHART_AXIS_PRIMARY_Y);
}

static lv_obj_t * legend(lv_obj_t * tile, const char * txt, lv_color_t c, lv_coord_t x)
{
    lv_obj_t * l = lv_label_create(tile);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, x, 2);
    return l;
}

/* ---------------------------------------------------------------------------
 * Espelhamento e estado
 * ------------------------------------------------------------------------- */

static void copySeries(lv_obj_t * chart, lv_chart_series_t * dst, calTrendId_t id)
{
    const int32_t * src = calorimeterTrendData(id);
    if(!src) return;

    uint32_t n = calorimeterTrendPoints();
    int32_t * out = lv_chart_get_y_array(chart, dst);

    /* Desenrola o anel na copia.
     *
     * Em LV_CHART_UPDATE_MODE_SHIFT o LVGL NAO desloca o array: escreve em
     * start_point e avanca, e o desenho le (start_point + i) % n. Copiar o
     * array cru para um grafico cujo start_point e zero desenhava a serie
     * ROTACIONADA — o trecho mais antigo aparecia onde devia estar o mais
     * recente, com um degrau no meio da curva onde as pontas se encontram.
     *
     * Passou despercebido porque o gerador do simulador e suave: curva
     * rotacionada de dado suave ainda parece uma curva plausivel. So apareceu
     * quando um teste foi ler "o ultimo ponto" e nao o encontrou no fim.
     *
     * Saindo daqui em ordem cronologica, o destino desenha certo com
     * start_point zero, que e o que ele tem. */
    uint32_t start = calorimeterTrendStart(id);
    for(uint32_t i = 0; i < n; i++) out[i] = src[(start + i) % n];
}

static void mirrorTick(lv_timer_t * t)
{
    LV_UNUSED(t);

    copySeries(gases.chart, gases.s1, CAL_TREND_VO2);
    copySeries(gases.chart, gases.s2, CAL_TREND_VCO2);
    copySeries(metab.chart, metab.s1, CAL_TREND_RQ);
    copySeries(metab.chart, metab.s2, CAL_TREND_REE);
    copySeries(fio2.chart,  fio2.s1,  CAL_TREND_FIO2);
    copySeries(energy.chart, energy.s1, CAL_TREND_ENERGY);

    /* O eixo da energia cresce com o exame. Sobe em degraus fixos e nunca
     * desce: eixo que se reajusta a cada ponto faz a curva parecer parada,
     * porque o desenho se reescala junto com o dado. */
    {
        float k = calorimeterEnergyKcal();
        /* Comeca em 25 e nao em 100: exame de meia hora a 1500 kcal/dia acumula
         * ~31 kcal, e com o topo em 100 a curva fica colada no chao justamente
         * na parte do exame em que ainda se decide se vale continuar. */
        static const int32_t degrau[] = {25, 50, 100, 250, 500, 1000, 2500,
                                         5000, 10000};
        int32_t topo = degrau[sizeof(degrau) / sizeof(degrau[0]) - 1];

        for(uint32_t i = 0; i < sizeof(degrau) / sizeof(degrau[0]); i++) {
            if(k <= (float)degrau[i]) { topo = degrau[i]; break; }
        }
        if(topo > energyTop) {
            energyTop = topo;
            lv_chart_set_range(energy.chart, LV_CHART_AXIS_PRIMARY_Y, 0, energyTop);
            lv_scale_set_range(sc_energy, 0, energyTop);
        }
        lv_label_set_text_fmt(lb_energyNow, "%d kcal %s",
                              (int)(k + 0.5f), TXT(STR_ACCUMULATED));
    }

    lv_chart_refresh(gases.chart);
    lv_chart_refresh(metab.chart);
    lv_chart_refresh(fio2.chart);
    lv_chart_refresh(energy.chart);
}

static void refreshDots(void)
{
    lv_obj_t * act = lv_tileview_get_tile_active(tileview);
    /* Indice pela coluna, e nao "x > 0 logo e a segunda": com duas telas aquilo
     * bastava, com quatro passa a apontar sempre para a segunda. */
    uint32_t idx = act ? (uint32_t)(lv_obj_get_x(act) / 800) : 0u;
    if(idx >= CAL_CHART_COUNT) idx = CAL_CHART_COUNT - 1u;

    for(uint32_t i = 0; i < CAL_CHART_COUNT; i++)
        lv_obj_set_style_bg_color(dot[i], i == idx ? COL_ACCENT : COL_BORDER, 0);

    if(tileTitle[idx]) lv_label_set_text(lb_title, tileTitle[idx]);
}

static void tileEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    refreshDots();
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(guiCanGoBack()) guiBack();
    else               loadCalorimeterScreen();
}

/* ---------------------------------------------------------------------------
 * Init
 * ------------------------------------------------------------------------- */

void calChartsInit(void)
{
    wd_calChartsPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calChartsPage, 800, SCR_H);
    lv_obj_set_pos(wd_calChartsPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calChartsPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calChartsPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calChartsPage, 0, 0);
    lv_obj_set_style_radius(wd_calChartsPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calChartsPage, 0, 0);
    lv_obj_add_flag(wd_calChartsPage, LV_OBJ_FLAG_HIDDEN);

    /* ----- cabecalho ----- */
    lb_title = lv_label_create(wd_calChartsPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_set_pos(lb_title, 12, 6);

    lv_obj_t * bt_back = lv_button_create(wd_calChartsPage);
    lv_obj_set_size(bt_back, 120, 32);
    lv_obj_align(bt_back, LV_ALIGN_TOP_RIGHT, -12, 4);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    /* ----- tileview ----- */
    tileview = lv_tileview_create(wd_calChartsPage);
    lv_obj_set_size(tileview, 800, PLOT_H + 8);
    lv_obj_set_pos(tileview, 0, HDR_H);
    lv_obj_set_style_bg_opa(tileview, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(tileview, 0, 0);
    /* Sem barra de rolagem: quem indica que ha outra tela sao os pontinhos. */
    lv_obj_set_scrollbar_mode(tileview, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(tileview, tileEvent, LV_EVENT_VALUE_CHANGED, NULL);

    /* Os do meio aceitam arraste nos dois sentidos; as pontas so para dentro. */
    lv_obj_t * t0 = lv_tileview_add_tile(tileview, 0, 0, LV_DIR_RIGHT);
    lv_obj_t * t1 = lv_tileview_add_tile(tileview, 1, 0, LV_DIR_HOR);
    lv_obj_t * t2 = lv_tileview_add_tile(tileview, 2, 0, LV_DIR_HOR);
    lv_obj_t * t3 = lv_tileview_add_tile(tileview, 3, 0, LV_DIR_LEFT);
    lv_obj_set_style_pad_all(t0, 0, 0);
    lv_obj_set_style_pad_all(t1, 0, 0);
    lv_obj_set_style_pad_all(t2, 0, 0);
    lv_obj_set_style_pad_all(t3, 0, 0);

    /* ----- grafico 1: VO2 / VCO2 ----- */
    buildBig(&gases, t0, 100, 400, false, COL_ACCENT, COL_ACCENT_2);
    calorimeterAttachMarkerBars(gases.chart);
    makeScale(t0, 100, 400, false, NULL);
    legend(t0, "VO2",    COL_ACCENT,   SCALE_W2 + 8);
    legend(t0, "/",      COL_TEXT_TER, SCALE_W2 + 44);
    legend(t0, "VCO2",   COL_ACCENT_2, SCALE_W2 + 56);
    legend(t0, "mL/min", COL_TEXT_TER, SCALE_W2 + 108);
    /* 10 min de verdade: TREND_POINTS pontos a TREND_STEP_MS cada.
     *
     * Durante um tempo este rotulo dizia "10 min" enquanto a cadencia era de um
     * ponto por tick de 500 ms — 30 s, vinte vezes menos. Foi a cadencia que
     * mudou para casar com o rotulo, e nao o contrario: 30 s nao comportam os
     * 5 min do criterio de estado estacionario.
     *
     * 14/08/2026: com o intervalo configuravel, a janela deixou de ser sempre
     * 10 min — sao TREND_POINTS vezes o passo do exame. O rotulo passou a ser
     * calculado, aqui e na tela de monitoracao, pela mesma razao de sempre:
     * rotulo fixo sobre cadencia variavel volta a errar o eixo do tempo. */
    lb_window = legend(t0, "", COL_TEXT_TER, SCALE_W2 + 200);

    /* ----- grafico 2: RQ / EE ----- */
    buildBig(&metab, t1, 60, 140, true, COL_ACCENT, COL_ACCENT_2);
    calorimeterAttachMarkerBars(metab.chart);
    lv_chart_set_range(metab.chart, LV_CHART_AXIS_SECONDARY_Y, 0, 3000);

    /* Mesma razao da tela pequena: o lv_scale rotula em inteiros e a RQ tem uma
     * casa decimal, entao os rotulos sao texto. Sao 5 (9 tracos, major a cada
     * 2) e precisam cobrir 0,6..1,4 em passos de 0,2. */
    static const char * rqBigTicks[] = {"0,6", "0,8", "1,0", "1,2", "1,4", NULL};
    makeScale(t1, 60, 140, false, rqBigTicks);

    /* Encostada no grafico e nao na borda da tela: alinhada a direita do tile
     * sobrava um vao de ~28px entre a moldura e os numeros, e escala longe da
     * grade obriga o olho a atravessar espaco vazio para casar valor com
     * linha. align_to usa a geometria real, sem repetir a conta da largura. */
    lv_obj_t * scEE = makeScale(t1, 0, 3000, true, NULL);
    lv_obj_align_to(scEE, metab.chart, LV_ALIGN_OUT_RIGHT_MID, 2, 0);
    legend(t1, "RQ",       COL_ACCENT,   SCALE_W2 + 8);
    legend(t1, "/",        COL_TEXT_TER, SCALE_W2 + 36);
    legend(t1, "EE",       COL_ACCENT_2, SCALE_W2 + 48);
    lb_kcalDayLeg = legend(t1, TXT(STR_KCAL_DAY), COL_TEXT_TER, SCALE_W2 + 78);

    /* ----- grafico 3: FiO2 com a linha dos 60% -----
     *
     * A linha e uma SEGUNDA SERIE presa em 60, e nao um desenho por cima: assim
     * ela e escalada, recortada e redesenhada pelo proprio grafico, e continua
     * no lugar certo se o eixo mudar. */
    buildBig(&fio2, t2, 20, 100, false, COL_ACCENT, COL_ALARM);
    calorimeterAttachMarkerBars(fio2.chart);
    makeScale(t2, 20, 100, false, NULL);
    lv_chart_set_all_value(fio2.chart, fio2.s2, 60);
    legend(t2, "FiO2", COL_ACCENT,   SCALE_W2 + 8);
    legend(t2, "%",    COL_TEXT_TER, SCALE_W2 + 52);
    lb_fio2Limit = legend(t2, "", COL_ALARM, SCALE_W2 + 96);

    /* A janela deste tile fica ENCOSTADA A DIREITA, e nao num x fixo.
     *
     * Duas correcoes de 18/08/2026, reportadas por foto do uso:
     *
     * 1. Estava em SCALE_W2+320 e a explicacao dos 60% passava por baixo dela —
     *    "60% - limite de confiabilidade" e mais longo que o vao, e os dois
     *    textos se sobrepunham no meio. Alinhar a direita tira a colisao sem
     *    depender de medir a frase, que muda de tamanho em cada idioma.
     *
     * 2. Estava escrito "10 min" a mao, literal. O tile de gases calcula o
     *    mesmo numero desde 14/08 (pontos vezes o passo do exame) e este aqui
     *    ficou para tras: com o intervalo em 30 s a janela e de 30 min e o
     *    rotulo continuaria dizendo 10. E a mesma familia de defeito que ja
     *    pegou "Melhores 5 min" e a legenda da tendencia — numero embutido em
     *    texto sobre cadencia que varia. */
    lb_fio2Window = legend(t2, "", COL_TEXT_TER, 0);
    /* -32 e nao -8: o grafico termina 32 px antes da borda do tile (a largura
     * desconta a folga da direita), e rotulo passando do fim da grade fica
     * boiando fora do quadro que ele descreve. */
    lv_obj_align(lb_fio2Window, LV_ALIGN_TOP_RIGHT, -32, 2);

    /* ----- grafico 4: energia acumulada ----- */
    buildBig(&energy, t3, 0, 25, false, COL_ACCENT_2, COL_ACCENT_2);
    /* Vetor de marcas PROPRIO: a energia acumula do inicio e decima ao encher,
     * entao o indice de um ponto dela nao e o mesmo instante que o da
     * tendencia. Instalar aqui, e nao dentro do buildBig, e o que deixa cada
     * grafico declarar qual eixo e o seu. */
    calorimeterAttachEnergyMarkerBars(energy.chart);
    sc_energy = makeScale(t3, 0, 25, false, NULL);
    energyTop = 25;
    lb_energyLeg = legend(t3, "", COL_ACCENT_2, SCALE_W2 + 8);

    /* O numero em texto, alinhado a direita do cabecalho do tile: a curva mostra
     * o ritmo, mas quem prescreve dieta le o total. */
    lb_energyNow = lv_label_create(t3);
    lv_obj_set_style_text_font(lb_energyNow, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_energyNow, COL_TEXT, 0);
    lv_obj_align(lb_energyNow, LV_ALIGN_TOP_RIGHT, -SCALE_W2 - 8, 2);

    /* ----- pontinhos ----- */
    for(uint32_t i = 0; i < CAL_CHART_COUNT; i++) {
        dot[i] = lv_obj_create(wd_calChartsPage);
        lv_obj_set_size(dot[i], 8, 8);
        lv_obj_set_style_radius(dot[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(dot[i], 0, 0);
        lv_obj_remove_flag(dot[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_align(dot[i], LV_ALIGN_BOTTOM_MID,
                     (lv_coord_t)(-8 + (int)i * 16), -4);
    }

    /* Pausado ate a tela abrir: espelhar grafico escondido e desenho jogado
     * fora a cada meio segundo. */
    mirrorTimer = lv_timer_create(mirrorTick, 500, NULL);
    lv_timer_pause(mirrorTimer);

    calChartsTranslateWidgets();
}

void calChartsTranslateWidgets(void)
{
    lv_label_set_text(lb_back, TXT(STR_BACK));

    /* Nomes de parametro (VO2, VCO2, RQ, FiO2) nao entram na tabela: sao iguais
     * em qualquer idioma. So o que e prosa traduz. */
    static char tRQ[48], tEnergy[48];
    lv_snprintf(tRQ, sizeof(tRQ), "RQ / %s", TXT(STR_INFO_ENERGY));
    lv_snprintf(tEnergy, sizeof(tEnergy), "%s", TXT(STR_ENERGY_ACC));

    tileTitle[CAL_CHART_GASES]  = "VO2 / VCO2";
    tileTitle[CAL_CHART_METAB]  = tRQ;
    tileTitle[CAL_CHART_FIO2]   = "FiO2";
    tileTitle[CAL_CHART_ENERGY] = tEnergy;

    /* Mesma janela da tela de monitoracao: pontos vezes o passo do exame.
     *
     * Os DOIS rotulos saem da mesma conta, de proposito: sao o mesmo eixo em
     * tiles diferentes, e a versao anterior deixou um calculado e outro escrito
     * a mao — que foi como o de FiO2 passou a mentir. */
    char janela[24];
    lv_snprintf(janela, sizeof(janela), "%u %s",
                (unsigned)((calorimeterTrendPoints() *
                            examFlowSampleIntervalMs()) / 60000u),
                TXT(STR_MIN_SHORT));
    lv_label_set_text(lb_window, janela);
    lv_label_set_text(lb_fio2Window, janela);

    lv_label_set_text_fmt(lb_fio2Limit, "60%% - %s", TXT(STR_FIO2_LIMIT));
    lv_label_set_text(lb_energyLeg, "kcal");   /* unidade, igual em todo idioma */
    lv_label_set_text(lb_kcalDayLeg, TXT(STR_KCAL_DAY));   /* "dia" traduz */
    refreshDots();   /* o titulo depende de qual grafico esta visivel */
}

void loadCalChartsScreen(calChartTile_t tile)
{
    if(tile >= CAL_CHART_COUNT) tile = CAL_CHART_GASES;

    /* ANIM_OFF: a tela ja entra com o fade do guiShowPage, e deslizar por cima
     * disso da a impressao de que o toque errou de destino. */
    lv_tileview_set_tile_by_index(tileview, (uint32_t)tile, 0, LV_ANIM_OFF);

    mirrorTick(NULL);          /* ja abre com o historico, nao em branco */
    lv_timer_resume(mirrorTimer);
    refreshDots();

    guiEnter(loadCalChartsGases);
    guiShowPage(wd_calChartsPage);
}

lv_obj_t * calChartsTitle(void) { return lb_title; }

const int32_t * calChartsGasesArray(void)
{
    return lv_chart_get_y_array(gases.chart, gases.s1);
}

void loadCalChartsGases(void)  { loadCalChartsScreen(CAL_CHART_GASES);  }
void loadCalChartsMetab(void)  { loadCalChartsScreen(CAL_CHART_METAB);  }
void loadCalChartsFiO2(void)   { loadCalChartsScreen(CAL_CHART_FIO2);   }
void loadCalChartsEnergy(void) { loadCalChartsScreen(CAL_CHART_ENERGY); }
