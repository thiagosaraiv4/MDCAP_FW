/**
 * @file monitor.c
 * @brief Implementation file for Screen monitor module.
 *
 * This file provides the implementation for initializing and managing
 * the Screen monitor functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "monitor.h"
#include "home.h"
#include "menu.h"
#include "app.h"
#include <stdio.h>
#include <math.h>
#include "main.h"

/**
 * Empurra um ponto no grafico em modo varredura, abrindo uma lacuna a frente da
 * cabeca de escrita.
 *
 * No LV_CHART_UPDATE_MODE_CIRCULAR o LVGL sobrescreve o ponto da vez e liga a
 * linha do ponto anterior ao novo. Quando a cabeca da a volta, ela acaba ligando
 * o valor mais recente ao mais antigo que ainda resta no buffer — e e isso que
 * desenha o degrau vertical no meio da tela, como se a onda tivesse despencado.
 * Nao e falha de aquisicao: sao dois instantes sem relacao ligados por uma reta.
 *
 * Monitores de cabeceira tambem varrem, mas apagam alguns pontos a frente da
 * cabeca. O que se ve e uma lacuna limpa correndo pela tela, que ainda comunica
 * onde a escrita esta, sem inventar uma transicao que nao existiu.
 */
static void chartPushSweep(lv_obj_t * chart, lv_chart_series_t * ser, int32_t value)
{
    if(chart == NULL || ser == NULL) return;

    lv_chart_set_next_value(chart, ser, value);

    const uint32_t total = lv_chart_get_point_count(chart);
    if(total == 0) return;

    /* 3 pontos leem como interrupcao proposital; 1 ainda parece falha de
     * desenho, e mais que uns 5 comecam a comer historico util. */
    const uint32_t GAP = 3;
    uint32_t head = lv_chart_get_x_start_point(chart, ser);
    for(uint32_t i = 0; i < GAP; i++)
        lv_chart_set_value_by_id(chart, ser, (head + i) % total, LV_CHART_POINT_NONE);
}

/**
 * @brief Gerador de dados de calorimetria para bancada.
 *
 * Enquanto não existe aquisição real, isto preenche mdcap.sensorData com valores
 * fisiologicamente plausíveis para que as telas e os gráficos possam ser avaliados.
 *
 * PARA PRODUÇÃO: basta trocar para 0. Todo o código fica fora da compilação e nada
 * mais escreve em sensorData — o comportamento volta a ser exatamente o atual.
 */
#define SIMULATE_CALORIMETRY 1

lv_obj_t *wd_monitorPage;
lv_obj_t *tabview;
lv_obj_t *tab[_NUM_TAB_];
lv_timer_t *monitorTimer;
lv_timer_t *alarmTimer;
lv_timer_t *chartTimerSpO2;
lv_timer_t *chartTimerEtCO2;
lv_timer_t *chartTimerCalorimetry;
lv_timer_t *chartTimerTrend;
lv_timer_t *chartTimerShortTrend;

static lv_group_t *monitorGroup;
static lv_obj_t *mbox;

lv_obj_t *tabClose[_NUM_TAB_];


enum
{
    LESS_THAN,
    BIGGER_THAN,
    NO,
    YES,
    WARNING,
    EXIT_MONITORING,
};

#define TR(ID) monitorLang[ID][IDIOM]

/** Nº de pontos do buffer das tendências de calorimetria (TAB_9).
 * REDUZIDO de 1440 (24h) para 360 (6h a 1 amostra/min) para caber em 64KB de LV_MEM_SIZE. */
#define TREND_POINT_COUNT 360

/** Nº de pontos do buffer de curto prazo (TAB_10): 90 = 15min a 1 amostra/10s.
 * REDUZIDO de 180 (30min) para 90. */
#define SHORT_TREND_POINT_COUNT 90

/** Nº de pontos das telas estilo Q-NRG (TAB_11/TAB_12): 60 = 10min a 1 amostra/10s.
 * REDUZIDO de 120 para 60. */
#define QNRG_POINT_COUNT 60

/*
 * Geometria dos charts
 * --------------------
 * O LVGL desenha os rótulos do eixo Y FORA da área do chart, à esquerda. O espaço
 * necessário é: 1px de offset + comprimento do tick + gap do tema + largura do texto.
 * Com Montserrat 14 (avanço de 10,125px/dígito) um rótulo de 3 dígitos ocupa ~30px,
 * logo reservamos 40px (valor passado como draw_size em lv_chart_set_axis_tick).
 *
 * Consequência prática: um chart NUNCA pode ser posicionado com x < CHART_Y_LABEL_ROOM,
 * senão os números saem da tela. Idem à direita quando há eixo secundário.
 * A área útil de uma aba é 760 x 390 px (800x440 menos padding do tema e a barra de abas).
 */
#define CHART_TICK_LEN        7    /**< major_len usado nos ticks do eixo Y. */
#define CHART_Y_LABEL_ROOM   40    /**< Espaço p/ rótulos de até 3 dígitos ("800", "533"). */
#define CHART_Y_LABEL_ROOM_4 56    /**< Idem p/ 4 dígitos ("3000"): 4x10,125 + tick + gap. */
#define TAB_USABLE_W        760    /**< Largura útil da aba. */
#define TAB_USABLE_H        390    /**< Altura útil da aba. */

/*
 * Folga vertical para o rótulo do topo do eixo Y.
 * O LVGL centra o rótulo VERTICALMENTE no tick. O tick do fundo de escala fica na borda
 * superior do chart, então metade do texto (linha de 22px do Montserrat 14 -> 11px) sai
 * acima do chart. Com o chart em y=-10 essa metade caía fora da aba e era cortada.
 */
#define CHART_TOP_LABEL_ROOM 12

/*
 * Fundo de escala dos charts de onda.
 * Antes era fixo em 0-240 para todos, o que achatava o capnograma (EtCO2 fisiológico
 * vai a ~50 mmHg) e não correspondia à faixa real de nenhum dos dois sinais.
 */
#define CHART_ETCO2_Y_MAX    60    /**< EtCO2 em mmHg -> rótulos 0 / 20 / 40 / 60. */
#define CHART_SPO2_Y_MAX    127    /**< Pletismograma SpO2 é byte cru 0-127. */

strLang_t monitorLang[] = {
    {"Menor que",  /**< Portuguese: Less than */
     "Less than",  /**< English: Less than */
     "Menor que"}, /**< Spanish: Less than */

    {"Maior que",  /**< Portuguese: Bigger than */
     "Bigger than",  /**< English: Bigger than */
     "Mayor que"}, /**< Spanish: Bigger than */

    {"Não",        /**< Portuguese: No */
     "No",         /**< English: No */
     "No"},        /**< Spanish: No */

    {"Sim",        /**< Portuguese: Yes */
     "Yes",        /**< English: Yes */
     "Sí"},        /**< Spanish: Yes */

    {"Aviso!",     /**< Portuguese: Warning! */
     "Warning!",   /**< English: Warning! */
     "¡Advertencia!"}, /**< Spanish: Warning! */

    {"Sair da monitorização?", /**< Portuguese: Exit monitoring? */
     "Exit monitoring?", /**< English: Exit monitoring? */
     "¿Salir de la monitorización?"} /**< Spanish: Exit monitoring? */
};

#define MK_COLOR(x) { .blue = (uint8_t)((x) & 0xFF), .green = (uint8_t)(((x) >> 8) & 0xFF), .red = (uint8_t)(((x) >> 16) & 0xFF) }

cardParams_t cardParams[_VAR_NUM_] =
{
    {
        .title = "EtCO2",
        .icon  = ICON_LUNG,
        .unit  = "mmHg",
        .color = MK_COLOR(0xFFD900),
        .value = {}
    },
    {
        .title = "SpO2",
        .icon  = ICON_HEARTBEAT,
        .unit  = "%",
        .color = MK_COLOR(0xFF2366),
        .value = {}
    },
    {
        .title = "FR",
        .icon  = ICON_LUNG,
        .unit  = "rpm",
        .color = MK_COLOR(0xF8AEA1),
        .value = {}
    },
    {
        .title = "PR",
        .icon  = ICON_HEARTBEAT,
        .unit  = "bpm",
        .color = MK_COLOR(0x277D47),
        .value = {}
    },
    /* ATENCAO: a ordem daqui para baixo tem de seguir EXATAMENTE o enum sensor_t
     * de app.h (EtCO2, SpO2, FR, PR, REE, RQ, VO2, VCO2, FiO2, FeO2, FeCO2).
     * O codigo indexa este array pelo enum: cardParams[REE], cardTab[VO2][tab]...
     *
     * Estava trocado aos pares (REE<->VO2 e RQ<->VCO2), o que fazia a TAB_8 exibir
     * "VO2 = 1975" (valor do REE) e "VCO2 = 0" (o RQ de 0,79 formatado como inteiro
     * pela entrada errada). */
    {
        .title = "REE",
        .icon  = ICON_FLASH,
        .unit  = "kcal/d",
        .color = MK_COLOR(0x378ADD),
        .value = { .decimals = 0 }
    },
    {
        .title = "RQ",
        .icon  = ICON_HEARTBEAT,
        .unit  = "",
        .color = MK_COLOR(0xAFA9EC),
        .value = { .decimals = 2 }
    },
    {
        .title = "VO2",
        .icon  = ICON_LUNG,
        .unit  = "mL/min",
        .color = MK_COLOR(0x5DCAA5),
        .value = { .decimals = 0 }
    },
    {
        .title = "VCO2",
        .icon  = ICON_LUNG,
        .unit  = "mL/min",
        .color = MK_COLOR(0xF0997B),
        .value = { .decimals = 0 }
    },
    {
        .title = "FiO2",
        .icon  = ICON_LUNG,
        .unit  = "%",
        .color = MK_COLOR(0xB4B2A9),
        .value = { .decimals = 1 }
    },
    {
        .title = "FeO2",
        .icon  = ICON_LUNG,
        .unit  = "%",
        .color = MK_COLOR(0xB4B2A9),
        .value = { .decimals = 1 }
    },
    {
        .title = "FeCO2",
        .icon  = ICON_LUNG,
        .unit  = "%",
        .color = MK_COLOR(0xB4B2A9),
        .value = { .decimals = 1 }
    },
};

static monitorCard_t cardTab[_VAR_NUM_][_NUM_TAB_];

#if SIMULATE_CALORIMETRY

static lv_timer_t *simTimer;

/** Ruído pseudo-aleatório leve, em [-1, 1]. LCG próprio para não depender de rand(). */
static float simNoise(void)
{
    static uint32_t seed = 0x12345678u;
    seed = seed * 1664525u + 1013904223u;
    return ((float)((seed >> 16) & 0xFFFFu) / 32768.0f) - 1.0f;
}

/**
 * @brief Gera um quadro de dados de calorimetria (chamado a cada 50ms).
 *
 * Modelo:
 *  - VO2 e VCO2 oscilam em torno de valores de repouso de adulto (250 e 200 mL/min),
 *    com uma deriva lenta de 2 minutos mais um ruído pequeno.
 *  - RQ é DERIVADO (VCO2/VO2), não sorteado, para os três números serem coerentes
 *    entre si na tela — como aconteceria num equipamento real.
 *  - REE vem da equação de Weir abreviada:
 *        REE(kcal/dia) = [3,941 x VO2(L/min) + 1,106 x VCO2(L/min)] x 1440
 *    que com VO2/VCO2 em mL/min vira o fator 1,44 usado abaixo.
 *  - As ondas (VO2Wave/VCO2Wave) seguem um ciclo respiratório de ~15 irpm, para o
 *    gráfico de tempo real da TAB_8 ter forma de respiração e não uma linha reta.
 */
static void calorimetrySimTask(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    static float t = 0.0f;
    t += 0.05f;

    const float drift    = sinf(2.0f * 3.14159265f * t / 120.0f); /* deriva de 2 min */
    const float breath   = sinf(2.0f * 3.14159265f * t * 0.25f);  /* 15 irpm */

    const float vo2  = 250.0f + 35.0f * drift + 4.0f * simNoise();
    const float vco2 = 200.0f + 25.0f * drift + 3.0f * simNoise();

    mdcap.sensorData.VO2  = vo2;
    mdcap.sensorData.VCO2 = vco2;
    mdcap.sensorData.RQ   = vco2 / vo2;
    mdcap.sensorData.REE  = (3.941f * vo2 + 1.106f * vco2) * 1.44f;

    mdcap.sensorData.FiO2  = 21.0f + 0.1f * simNoise();
    mdcap.sensorData.FeO2  = 16.5f + 0.4f * drift;
    mdcap.sensorData.FeCO2 =  4.0f + 0.3f * drift;

    /* Ondas: meio ciclo expiratório visível, nunca negativas. */
    float w1 = vo2  * (1.0f + 0.9f * breath);
    float w2 = vco2 * (1.0f + 0.9f * breath);
    mdcap.sensorData.VO2Wave  = (uint16_t)(w1 < 0.0f ? 0.0f : w1);
    mdcap.sensorData.VCO2Wave = (uint16_t)(w2 < 0.0f ? 0.0f : w2);
}

#endif /* SIMULATE_CALORIMETRY */

/**
 * @brief Escolhe a fonte do número grande do card.
 *
 * Monitor_val é uma fonte bitmap que contém APENAS os dígitos '0'-'9' (cmap: range_start 48,
 * range_length 10). Um valor formatado com casas decimais ("0.85") pede o glifo '.' (0x2E),
 * que não existe nela: o LVGL desenha o retângulo de "glifo ausente" e o texto ainda estoura
 * a largura do card. Para esses casos usamos uma fonte TrueType, que tem o conjunto completo.
 */
/**
 * @brief Reescreve os rótulos do eixo primário dos charts de tendência, desfazendo o x100.
 *
 * O RQ é adimensional e vale ~0,70-1,00, mas o eixo do LVGL é inteiro. Por isso o valor é
 * multiplicado por 100 antes de entrar no chart (ver chartTaskTrend). Sem isto o eixo
 * mostraria "200 / 133 / 66 / 0" — números que não existem em RQ e induzem a leitura errada.
 * Aqui dividimos de volta na hora de desenhar: "2.00 / 1.33 / 0.66 / 0.00".
 *
 * O LVGL envia LV_EVENT_DRAW_PART_BEGIN com dsc->text apontando para um buffer gravável e
 * só mede o texto DEPOIS do evento, então a largura reservada acompanha o novo conteúdo.
 */
#ifndef LV_EVENT_USER
#define LV_EVENT_USER (lv_event_code_t)100
#endif

#if LVGL_VERSION_MAJOR < 9
static void chartTrendTickLabel_event(lv_event_t * e)
{
    lv_obj_draw_part_dsc_t * dsc = lv_event_get_draw_part_dsc(e);

    if(!lv_obj_draw_part_check_type(dsc, &lv_chart_class, LV_CHART_DRAW_PART_TICK_LABEL))
        return;

    if(dsc->id != LV_CHART_AXIS_PRIMARY_Y || dsc->text == NULL)
        return;

    lv_snprintf(dsc->text, dsc->text_length, "%d.%02d",
                (int)(dsc->value / 100), (int)(dsc->value % 100));
}
#endif

static const lv_font_t * cardValueFont(const cardParams_t *params)
{
    /* Índice do parâmetro dentro de cardParams[] — params sempre aponta para dentro
     * do array, então a subtração de ponteiros é válida. */
    const int idx = (int)(params - cardParams);

    /* Monitor_val é uma fonte de display monoespaçada com adv_w = 722/16 = 45,1 px por
     * dígito. Um REE de "1737" ocuparia 180px, mais que o card small inteiro (152px), e
     * o texto acabava coberto pelo card vizinho. Além disso ela não tem o glifo '.'.
     *
     * As variáveis de calorimetria usam a TrueType (proporcional, ~29px/dígito em corpo
     * 52): "1737" cabe em ~116px e o ponto decimal existe.
     *
     * EtCO2/SpO2/FR/PR continuam na Monitor_val: são no máximo 3 dígitos sem decimais e
     * a aparência original é preservada. */
    if(idx >= (int)REE)
        return &ubuntu_16;

    return &Monitor_val;
}

lv_style_t tabWdigetStyle;

/**
 * @brief Task function for Screen monitor.
 *
 * This function is intended to be called periodically by an LVGL timer.
 * It handles the logic and updates for the Screen monitor.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
static void monitorTask(lv_timer_t * timer);
static void chartTaskSpO2(lv_timer_t * timer);
static void chartTaskEtCO2(lv_timer_t * timer);
static void chartTaskCalorimetry(lv_timer_t * timer);
static void chartTaskTrend(lv_timer_t * timer);
static void chartTaskShortTrend(lv_timer_t * timer);

static void createCardSmall(lv_obj_t *tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y);
static void createCardTile(lv_obj_t *tab, monitorCard_t *card, cardParams_t *params,
                           lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h);
static void createCardMid1(lv_obj_t *tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y);
static void createCardMid2(lv_obj_t *tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y);
static void createCardBig(lv_obj_t *tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y);
static void updateSensorValue(sensor_t sensor, float value);
static void alarmTask(lv_timer_t * timer);
static void updateAlarmValue(sensor_t sensor, bool updateLabel);
static void updateInfoValue(sensor_t sensor, float value);
static void applyChartLineStyle(lv_obj_t *chart);
static void createChart(lv_obj_t *tab, monitorCard_t *card, lv_color_t color, lv_coord_t yMin, lv_coord_t yMax, lv_area_t coords);
static void createChartDual(lv_obj_t *tab, monitorCard_t *card, lv_color_t color1, lv_color_t color2, lv_coord_t range, uint16_t pointCount, lv_area_t coords);
static void createChartDualAxis(lv_obj_t *tab, monitorCard_t *card, lv_color_t color1, lv_color_t color2, lv_coord_t range1Max, lv_coord_t range2Max, uint16_t pointCount, lv_area_t coords);
static void event_handler(lv_event_t * e);
static void tab_close_event_handler(lv_event_t * e);

static void tabViewKeyProc(lv_group_t * group, bool state);

/**
 * @brief Initializes the Screen monitor module.
 *
 * This function initializes the Screen monitor and can set up any required
 * initializations, LVGL objects, or event handlers.
 *
 * @note This function should be called once before using any other functions
 *       related to the Screen monitor.
 */
void monitorInit()
{
    tabview = lv_tabview_create(lv_screen_active());
    lv_tabview_set_tab_bar_position(tabview, LV_DIR_BOTTOM);
    lv_tabview_set_tab_bar_size(tabview, 10);
    lv_obj_set_size(tabview, 800, 440);
    lv_obj_align(tabview, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_event_cb(tabview, event_handler, LV_EVENT_USER, NULL);
    lv_obj_add_flag(tabview, LV_OBJ_FLAG_HIDDEN);

    /* Habilita o gesto de arrastar telas com toque, desativando inercia longa para economizar CPU */
    lv_obj_t * tab_content = lv_tabview_get_content(tabview);
    if(tab_content) {
        lv_obj_add_flag(tab_content, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(tab_content, LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_ELASTIC);
    }

    /* Abas de monitoramento legadas (comentadas - descomente TAB_1..TAB_6 no enum para reativar):
    tab[TAB_1] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_2] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_3] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_4] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_5] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_6] = lv_tabview_add_tab(tabview, " ");
    */
    /* Abas de Calorimetria (TAB_7 a TAB_12) */
    tab[TAB_7] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_8] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_9] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_10] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_11] = lv_tabview_add_tab(tabview, " ");
    tab[TAB_12] = lv_tabview_add_tab(tabview, " ");

    //lv_tabview_set_act(tabview, 1, LV_ANIM_OFF);

    lv_style_init(&tabWdigetStyle);
    lv_style_set_border_width(&tabWdigetStyle, 0);
    lv_style_set_bg_color(&tabWdigetStyle, lv_color_black());

    for(uint8_t i = 0; i < _VAR_NUM_; i++)
        updateAlarmValue((sensor_t)i, false);

    /* Cards e gráficos das abas TAB_1 a TAB_6 (comentados):
    createCardMid2(tab[TAB_1], &cardTab[EtCO2][TAB_1], &cardParams[EtCO2], 0,    -10);
    createCardMid2(tab[TAB_1], &cardTab[SpO2][TAB_1],  &cardParams[SpO2],  386,  -10);
    createCardMid2(tab[TAB_1], &cardTab[FR][TAB_1],    &cardParams[FR],    0,    198);
    createCardMid2(tab[TAB_1], &cardTab[PR][TAB_1],    &cardParams[PR],    386,  198);

    createCardMid1(tab[TAB_2], &cardTab[FR][TAB_2],    &cardParams[FR],    0,    -10);
    createCardMid1(tab[TAB_2], &cardTab[SpO2][TAB_2],  &cardParams[SpO2],  257,  -10);
    createCardMid1(tab[TAB_2], &cardTab[PR][TAB_2],    &cardParams[PR],    514,  -10);
    createCardSmall(tab[TAB_2], &cardTab[EtCO2][TAB_2], &cardParams[EtCO2], 0,    198);

    lv_area_t chartAreaChart1 = { 200, 196, 560, 194};

    createChart(tab[TAB_2],
                &cardTab[EtCO2][TAB_2],
                lv_color_hex(0xFFD900),
                0, CHART_ETCO2_Y_MAX,
                chartAreaChart1);

    createCardMid1(tab[TAB_3], &cardTab[FR][TAB_3],    &cardParams[FR],    0,    -10);
    createCardMid1(tab[TAB_3], &cardTab[EtCO2][TAB_3],  &cardParams[EtCO2],  257,  -10);
    createCardMid1(tab[TAB_3], &cardTab[PR][TAB_3],    &cardParams[PR],    514,  -10);
    createCardSmall(tab[TAB_3], &cardTab[SpO2][TAB_3], &cardParams[SpO2], 0,    198);

    createChart(tab[TAB_3],
                &cardTab[SpO2][TAB_3],
                lv_color_hex(0xFF2366),
                0, CHART_SPO2_Y_MAX,
                chartAreaChart1);

    createCardBig(tab[TAB_4], &cardTab[EtCO2][TAB_4],    &cardParams[EtCO2], 0,    -10);
    createCardBig(tab[TAB_4], &cardTab[FR][TAB_4],  &cardParams[FR],  386,  -10);

    createCardMid2(tab[TAB_5], &cardTab[EtCO2][TAB_5],    &cardParams[EtCO2], 0,    -10);
    createCardMid2(tab[TAB_5], &cardTab[FR][TAB_5],       &cardParams[FR],  386,  -10);

    lv_area_t chartAreaChart2 = { 50, 196, 700, 194};

    createChart(tab[TAB_5],
                &cardTab[EtCO2][TAB_5],
                lv_color_hex(0xFFD900),
                0, CHART_ETCO2_Y_MAX,
                chartAreaChart2);

    createCardSmall(tab[TAB_6], &cardTab[EtCO2][TAB_6], &cardParams[EtCO2], 0,  -10);
    createCardSmall(tab[TAB_6], &cardTab[SpO2][TAB_6], &cardParams[SpO2], 0,    198);

    lv_area_t chartAreaChart3 = { 200, -10, 560, 194};

    createChart(tab[TAB_6],
                &cardTab[EtCO2][TAB_6],
                lv_color_hex(0xFFD900),
                0, CHART_ETCO2_Y_MAX,
                chartAreaChart3);

    lv_area_t chartAreaChart4 = { 200, 196, 560, 194};

    createChart(tab[TAB_6],
                &cardTab[SpO2][TAB_6],
                lv_color_hex(0xFF2366),
                0, CHART_SPO2_Y_MAX,
                chartAreaChart4);
    */

    /* TAB_7 - Calorimetria - Visualização Numérica (grade de 7 cards small, 5+2).
     * O card small tem 152px de largura; 5 colunas com passo de 152 ocupam exatamente
     * os TAB_USABLE_W (760px) da aba. Com o passo de 162 originalmente usado, o 5º card
     * saía 40px para fora da tela e ainda se sobrepunha ao 4º. */
    createCardSmall(tab[TAB_7], &cardTab[REE][TAB_7],   &cardParams[REE],   0,   -10);
    createCardSmall(tab[TAB_7], &cardTab[RQ][TAB_7],    &cardParams[RQ],    152, -10);
    createCardSmall(tab[TAB_7], &cardTab[VO2][TAB_7],   &cardParams[VO2],   304, -10);
    createCardSmall(tab[TAB_7], &cardTab[VCO2][TAB_7],  &cardParams[VCO2],  456, -10);
    createCardSmall(tab[TAB_7], &cardTab[FiO2][TAB_7],  &cardParams[FiO2],  608, -10);
    createCardSmall(tab[TAB_7], &cardTab[FeO2][TAB_7],  &cardParams[FeO2],  0,   190);
    createCardSmall(tab[TAB_7], &cardTab[FeCO2][TAB_7], &cardParams[FeCO2], 152, 190);

    /* TAB_8 - Calorimetria - Visualização Gráfica (VO2+VCO2 sobrepostos + REE/RQ em destaque) */
    /* Chart em x=CHART_Y_LABEL_ROOM para caberem os rótulos do eixo Y; largura 460 deixa
     * os 244px do card Mid1 (em x=516) dentro dos 760px úteis da aba. */
    lv_area_t chartAreaCalorimetry = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM, 460, 366 };

    createChartDual(tab[TAB_8],
                     &cardTab[VO2][TAB_8],
                     lv_color_hex(0x5DCAA5),  /* VO2  - verde-água */
                     lv_color_hex(0xF0997B),  /* VCO2 - coral */
                     800,                     /* fundo de escala comum (mL/min) */
                     200,                     /* 200 pontos, tempo real ~50ms/ponto */
                     chartAreaCalorimetry);

    createCardMid1(tab[TAB_8], &cardTab[REE][TAB_8], &cardParams[REE], 516, -10);
    createCardMid1(tab[TAB_8], &cardTab[RQ][TAB_8],  &cardParams[RQ],  516, 190);

    /* TAB_9 - Calorimetria - Tendências (24h, 1 ponto/minuto = 1440 pontos)
     *
     * Orçamento horizontal (760px úteis):
     *   40 (rótulos à esquerda) + 664 (chart) + 56 (rótulos do eixo secundário) = 760
     * A largura era 680, o que deixava só 40px à direita — suficiente para 3 dígitos, mas
     * o eixo do REE chega a "3000" e o último zero era cortado pela borda da tela.
     *
     * Os dois charts usam a MESMA largura para ficarem alinhados verticalmente, mesmo o de
     * cima não tendo eixo secundário. */
    lv_area_t chartAreaTrendTop    = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM,       664, 172 };
    lv_area_t chartAreaTrendBottom = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM + 192, 664, 172 };

    createChartDual(tab[TAB_9],
                     &cardTab[VO2][TAB_9],
                     lv_color_hex(0x5DCAA5),  /* VO2  - verde-água */
                     lv_color_hex(0xF0997B),  /* VCO2 - coral */
                     800,
                     TREND_POINT_COUNT,
                     chartAreaTrendTop);

    /* RQ (0-2, escalado x100 -> eixo 0-200) no eixo primário, REE (0-3000 Kcal/d) no secundário */
    createChartDualAxis(tab[TAB_9],
                         &cardTab[RQ][TAB_9],
                         lv_color_hex(0xAFA9EC),  /* RQ  - roxo */
                         lv_color_hex(0x378ADD),  /* REE - azul */
                         200, 3000,
                         TREND_POINT_COUNT,
                         chartAreaTrendBottom);

    /* TAB_10 - Calorimetria - Curto prazo (últimos 30min, 1 amostra/10s = 180 pontos) */
    lv_area_t chartAreaShortTop    = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM,       664, 172 };
    lv_area_t chartAreaShortBottom = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM + 192, 664, 172 };

    createChartDual(tab[TAB_10],
                     &cardTab[VO2][TAB_10],
                     lv_color_hex(0x5DCAA5),  /* VO2  - verde-água */
                     lv_color_hex(0xF0997B),  /* VCO2 - coral */
                     800,
                     SHORT_TREND_POINT_COUNT,
                     chartAreaShortTop);

    createChartDualAxis(tab[TAB_10],
                         &cardTab[RQ][TAB_10],
                         lv_color_hex(0xAFA9EC),  /* RQ  - roxo */
                         lv_color_hex(0x378ADD),  /* REE - azul */
                         200, 3000,
                         SHORT_TREND_POINT_COUNT,
                         chartAreaShortBottom);

    /* ---------------------------------------------------------------------------------
     * TAB_11 - Layout estilo Q-NRG "Actual": gráficos à esquerda, grade numérica à direita.
     *
     * Orçamento horizontal (760px):
     *    40 (rótulos)  + 340 (gráficos) + 56 (rótulos do eixo secundário) = 436
     *    grade numérica de x=444 a 760 = 316px -> 2 colunas de 158
     *
     * Orçamento vertical (390px): linhas em y = 0 / 104 / 200 / 296, alturas 100 e 92.
     * --------------------------------------------------------------------------------- */
    lv_area_t qnrgChartTop    = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM,       340, 172 };
    lv_area_t qnrgChartBottom = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM + 192, 340, 172 };

    createChartDual(tab[TAB_11],
                     &cardTab[VO2][TAB_11],
                     lv_color_hex(0x5DCAA5),
                     lv_color_hex(0xF0997B),
                     800,
                     QNRG_POINT_COUNT,
                     qnrgChartTop);

    createChartDualAxis(tab[TAB_11],
                         &cardTab[RQ][TAB_11],
                         lv_color_hex(0xAFA9EC),
                         lv_color_hex(0x378ADD),
                         200, 3000,
                         QNRG_POINT_COUNT,
                         qnrgChartBottom);

    createCardTile(tab[TAB_11], &cardTab[REE][TAB_11],   &cardParams[REE],   444,   0, 158, 100);
    createCardTile(tab[TAB_11], &cardTab[RQ][TAB_11],    &cardParams[RQ],    602,   0, 158, 100);
    createCardTile(tab[TAB_11], &cardTab[VO2][TAB_11],   &cardParams[VO2],   444, 104, 158,  92);
    createCardTile(tab[TAB_11], &cardTab[VCO2][TAB_11],  &cardParams[VCO2],  602, 104, 158,  92);
    createCardTile(tab[TAB_11], &cardTab[FiO2][TAB_11],  &cardParams[FiO2],  444, 200, 158,  92);
    createCardTile(tab[TAB_11], &cardTab[FeO2][TAB_11],  &cardParams[FeO2],  602, 200, 158,  92);
    createCardTile(tab[TAB_11], &cardTab[FeCO2][TAB_11], &cardParams[FeCO2], 444, 296, 158,  92);

    /* ---------------------------------------------------------------------------------
     * TAB_12 - Variante compacta: um gráfico alto à esquerda, grade de 3 colunas.
     *
     *    40 (rótulos) + 300 (gráfico) = 340 ; grade de x=356 a 760 = 404px
     *    colunas de 132 em x = 356 / 492 / 628
     * --------------------------------------------------------------------------------- */
    lv_area_t qnrgCompactChart = { CHART_Y_LABEL_ROOM, CHART_TOP_LABEL_ROOM, 300, 364 };

    createChartDual(tab[TAB_12],
                     &cardTab[VO2][TAB_12],
                     lv_color_hex(0x5DCAA5),
                     lv_color_hex(0xF0997B),
                     800,
                     QNRG_POINT_COUNT,
                     qnrgCompactChart);

    createCardTile(tab[TAB_12], &cardTab[REE][TAB_12],   &cardParams[REE],   356,   0, 268, 100);
    createCardTile(tab[TAB_12], &cardTab[RQ][TAB_12],    &cardParams[RQ],    628,   0, 132, 100);
    createCardTile(tab[TAB_12], &cardTab[VO2][TAB_12],   &cardParams[VO2],   356, 104, 200,  92);
    createCardTile(tab[TAB_12], &cardTab[VCO2][TAB_12],  &cardParams[VCO2],  560, 104, 200,  92);
    createCardTile(tab[TAB_12], &cardTab[FiO2][TAB_12],  &cardParams[FiO2],  356, 200, 132,  92);
    createCardTile(tab[TAB_12], &cardTab[FeO2][TAB_12],  &cardParams[FeO2],  492, 200, 132,  92);
    createCardTile(tab[TAB_12], &cardTab[FeCO2][TAB_12], &cardParams[FeCO2], 628, 200, 132,  92);


    cardParams[EtCO2].value.value = 1;
    cardParams[SpO2].value.value = 1;
    cardParams[FR].value.value = 1;
    cardParams[PR].value.value = 1;

    updateSensorValue(EtCO2,    110);
    updateSensorValue(SpO2,     110);
    updateSensorValue(FR,       110);
    updateSensorValue(PR,       110);

    /* Mesmo truque para a calorimetria: updateSensorValue() só reescreve strValue quando o
     * valor MUDA. Sem semear um valor diferente de zero, os cards ficariam com o texto
     * vazio enquanto o sensor não reportasse nada. */
    for(uint8_t i = REE; i < _VAR_NUM_; i++)
    {
        cardParams[i].value.value = -1;
        updateSensorValue((sensor_t)i, 0);
    }


    monitorGroup = lv_group_create();
    lv_group_add_obj(monitorGroup, tabview);
    lv_group_set_edge_cb(monitorGroup, tabViewKeyProc);

    monitorTimer = lv_timer_create(monitorTask, 5000, NULL);

    chartTimerSpO2   = lv_timer_create(chartTaskSpO2, 30, NULL);
    chartTimerEtCO2   = lv_timer_create(chartTaskEtCO2, 50, NULL);
    chartTimerCalorimetry = lv_timer_create(chartTaskCalorimetry, 50, NULL);
    chartTimerTrend = lv_timer_create(chartTaskTrend, 60000, NULL); /* 1 amostra/min -> 24h de histórico em 1440 pontos */
    chartTimerShortTrend = lv_timer_create(chartTaskShortTrend, 10000, NULL); /* 1 amostra/10s -> 30min de histórico em 180 pontos */

#if SIMULATE_CALORIMETRY
    simTimer = lv_timer_create(calorimetrySimTask, 50, NULL);

    /* Só em simulação: acelera as tendências para a curva aparecer em segundos em vez
     * de horas. Com os períodos reais (60s e 10s) a TAB_9 levaria 24h para preencher os
     * 1440 pontos e as telas Q-NRG levariam 20 min. Aqui:
     *    TAB_9  -> 1440 pts x 500ms = 12 min
     *    TAB_10 ->  180 pts x 250ms = 45 s
     *    TAB_11/12 -> 120 pts x 250ms = 30 s
     * Ao desligar SIMULATE_CALORIMETRY, os períodos originais voltam sozinhos. */
    lv_timer_set_period(chartTimerTrend, 500);
    lv_timer_set_period(chartTimerShortTrend, 250);

    /* O painel numérico atualiza a cada 5s no código original. Em bancada isso parece
     * travado, então aceleramos também — só na simulação. */
    lv_timer_set_period(monitorTimer, 500);
#endif

    alarmTimer   = lv_timer_create(alarmTask, 1000, NULL);

    lv_timer_pause(monitorTimer);
    lv_timer_pause(chartTimerEtCO2);
    lv_timer_pause(chartTimerSpO2);
    lv_timer_pause(chartTimerCalorimetry);
    lv_timer_pause(chartTimerTrend);
    lv_timer_pause(chartTimerShortTrend);
#if SIMULATE_CALORIMETRY
    lv_timer_pause(simTimer);
#endif

    lv_timer_pause(alarmTimer);

    for(uint8_t i = 0; i < _NUM_TAB_; i++)
    {
        tabClose[i] = lv_obj_create(tab[i]);
        lv_obj_set_size(tabClose[i], 760, 390);
        lv_obj_set_pos(tabClose[i], 0, 0);
        lv_obj_set_style_bg_opa(tabClose[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_opa(tabClose[i], LV_OPA_TRANSP, 0);
        lv_obj_add_event_cb(tabClose[i], tab_close_event_handler, LV_EVENT_LONG_PRESSED, NULL);
    }
}

static lv_obj_t * mbox_btn_yes = NULL;
static lv_obj_t * mbox_btn_no = NULL;

static void showExitMsgBox(void)
{
    if(mbox != NULL) return;
    mbox = lv_msgbox_create(lv_screen_active());
    lv_msgbox_add_title(mbox, TR(WARNING));
    lv_msgbox_add_text(mbox, TR(EXIT_MONITORING));
    mbox_btn_no = lv_msgbox_add_footer_button(mbox, TR(NO));
    mbox_btn_yes = lv_msgbox_add_footer_button(mbox, TR(YES));

    lv_obj_add_event_cb(mbox_btn_no, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(mbox_btn_yes, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_center(mbox);

    lv_group_add_obj(monitorGroup, mbox_btn_no);
    lv_group_add_obj(monitorGroup, mbox_btn_yes);
    lv_group_focus_obj(mbox_btn_no);
}

void tab_close_event_handler(lv_event_t * e)
{
    LV_UNUSED(e);
    showExitMsgBox();
}


void loadMonitorScreen()
{
    lv_obj_remove_flag(tabview, LV_OBJ_FLAG_HIDDEN);
    lv_indev_set_group(indev_keypad, monitorGroup);
    lv_group_focus_obj(tabview);

    for(uint8_t i = 0; i < _VAR_NUM_; i++)
        updateAlarmValue((sensor_t)i, true);

    lv_timer_resume(monitorTimer);
    lv_timer_resume(alarmTimer);

    lv_timer_set_period(chartTimerEtCO2, 50);
    lv_timer_set_period(chartTimerSpO2, 30);

    lv_timer_resume(chartTimerEtCO2);
    lv_timer_resume(chartTimerSpO2);
    lv_timer_resume(chartTimerCalorimetry);
    lv_timer_resume(chartTimerTrend);
    lv_timer_resume(chartTimerShortTrend);
#if SIMULATE_CALORIMETRY
    lv_timer_resume(simTimer);
#endif
}

void tabViewKeyProc(lv_group_t * group, bool state)
{
    lv_obj_send_event(tabview, LV_EVENT_USER, NULL);
}

void event_handler(lv_event_t * e)
{
    lv_obj_t *obj = lv_event_get_target(e);

    if(obj == tabview)
    {
        lv_indev_t *dev = lv_indev_active();
        if(!dev) return;

        uint32_t key = lv_indev_get_key(dev);

        switch (key)
        {

        /* LV_ANIM_OFF, e nao ON: a animacao de deslize redesenha os 800x480
         * inteiros a cada quadro. Medido com LV_USE_PERF_MONITOR: 3 fps e 99% de
         * CPU durante a troca, contra 40-55 fps nas telas paradas.
         * Sem aceleracao por hardware (o LVGL 9.1 nao tem driver DMA2D), um
         * salto instantaneo e melhor que um deslize travado.
         * Reavaliar depois de migrar para a 9.2+ com LV_USE_DRAW_DMA2D. */
        case LV_KEY_RIGHT:
        {
            uint32_t tab = lv_tabview_get_tab_active(tabview);
            if(tab + 1 >= lv_tabview_get_tab_count(tabview))
                return;

            lv_tabview_set_active(tabview, tab+1, LV_ANIM_OFF);
        }break;

        case LV_KEY_LEFT:
        {
            uint32_t tab = lv_tabview_get_tab_active(tabview);
            if(tab == 0)
                return;
            lv_tabview_set_active(tabview, tab-1, LV_ANIM_OFF);
        }break;

        case LV_KEY_ESC:
        {
            showExitMsgBox();
        }
        default: break;
        }
    }
    else if(obj == mbox_btn_yes)
    {
        if(mbox) {
            lv_msgbox_close(mbox);
            mbox = NULL;
        }
        lv_obj_add_flag(tabview, LV_OBJ_FLAG_HIDDEN);

        lv_timer_pause(monitorTimer);
        lv_timer_pause(chartTimerEtCO2);
        lv_timer_pause(chartTimerSpO2);
        lv_timer_pause(chartTimerCalorimetry);
        lv_timer_pause(chartTimerTrend);
        lv_timer_pause(chartTimerShortTrend);
#if SIMULATE_CALORIMETRY
        lv_timer_pause(simTimer);
#endif
        lv_timer_pause(alarmTimer);
        loadMenuScreen();
        beep(false);
    }
    else if(obj == mbox_btn_no)
    {
        if(mbox) {
            lv_msgbox_close(mbox);
            mbox = NULL;
        }
    }
}

void updateSensorValue(sensor_t sensor, float value)
{
    if(cardParams[sensor].value.value != value)
    {
        char *str = cardParams[sensor].value.strValue;
        cardParams[sensor].value.value = value;

        if(cardParams[sensor].value.decimals == 0)
            sprintf(str, "%d", (int)value);
        else
            sprintf(str, "%.*f", cardParams[sensor].value.decimals, value);

        /* lv_obj_invalidate() apenas manda REDESENHAR: o label mantém a largura que foi
         * calculada quando o texto foi definido pela primeira vez. Como o texto inicial é
         * curto ("0"), um valor que cresce para "1737" é desenhado dentro da caixa antiga
         * e aparece cortado depois do primeiro dígito.
         *
         * lv_label_set_text_static() chama lv_label_refr_text(), que recalcula o tamanho
         * e invalida — é seguro chamar com o mesmo ponteiro, que é o nosso caso (o buffer
         * strValue não muda de endereço, só de conteúdo).
         *
         * Atualizamos TODAS as abas, não só a ativa: as demais também guardam o tamanho
         * velho e apareceriam cortadas ao trocar de aba. */
        for(uint8_t t = 0; t < _NUM_TAB_; t++)
        {
            if(cardTab[sensor][t].value != NULL)
                lv_label_set_text_static(cardTab[sensor][t].value, str);
        }
    }
}


void updateAlarmValue(sensor_t sensor, bool updateLabel)
{
    int16_t min = mdcap.settings.Alarms[sensor].min;
    int16_t max = mdcap.settings.Alarms[sensor].max;
    bool minEnable = mdcap.settings.Alarms[sensor].minEnable;
    bool maxEnable = mdcap.settings.Alarms[sensor].maxEnable;

    if(cardParams[sensor].value.alarmMax != max || cardParams[sensor].value.alarmMin != min)
    {
        char *str = cardParams[sensor].value.strAlarm;
        cardParams[sensor].value.alarmMin = min;
        cardParams[sensor].value.alarmMax = max;

        if(minEnable && maxEnable)
        {
            sprintf(str, "%s %d\n%s %d",
                    TR(LESS_THAN),
                    min,
                    TR(BIGGER_THAN),
                    max
                    );
        }
        else if(minEnable)
        {
            sprintf(str, "%s %d", TR(LESS_THAN), min);
        }
        else if(maxEnable)
        {
            sprintf(str, "%s %d",  TR(BIGGER_THAN), max);
        }
        else
        {
            str[0] = '\0'; /* Ambos os limites desativados: não mostrar linha de alarme. */
        }

        if(updateLabel)
        {
            if(cardTab[sensor][lv_tabview_get_tab_act(tabview)].alarm != NULL)
                lv_obj_invalidate(cardTab[sensor][lv_tabview_get_tab_act(tabview)].alarm);
        }
    }
}

void updateInfoValue(sensor_t sensor, float value)
{
    if(cardParams[sensor].value.infoVal != value)
    {
        char *str = cardParams[sensor].value.strInfo;
        cardParams[sensor].value.infoVal = value;
        switch (sensor)
        {
        case EtCO2:
            if(cardTab[EtCO2][lv_tabview_get_tab_act(tabview)].info != NULL)
            {
                sprintf(str, "FiCO2 %d%%", (int)value);
                lv_obj_invalidate(cardTab[EtCO2][lv_tabview_get_tab_act(tabview)].info);
            }
            break;
        case PR:
            if(cardTab[PR][lv_tabview_get_tab_act(tabview)].info != NULL)
            {
                sprintf(str, "%%IR %.1f", value);
                lv_obj_invalidate(cardTab[PR][lv_tabview_get_tab_act(tabview)].info);
            }
            break;
        default: break;
        }
    }
}

/**
 * @brief Task function for Screen monitor.
 *
 * This function is intended to be called periodically by an LVGL timer.
 * Currently, it is an empty function and can be filled with the necessary logic
 * to update the Screen monitor.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
void monitorTask(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    // Implement the logic for the Screen monitor task here
    updateSensorValue(EtCO2, mdcap.sensorData.EtCo2);
    updateSensorValue(SpO2,  mdcap.sensorData.Spo2);
    updateSensorValue(PR,  mdcap.sensorData.PR);
    updateSensorValue(FR,  mdcap.sensorData.FR);
    updateSensorValue(REE,   mdcap.sensorData.REE);
    updateSensorValue(RQ,    mdcap.sensorData.RQ);
    updateSensorValue(VO2,   mdcap.sensorData.VO2);
    updateSensorValue(VCO2,  mdcap.sensorData.VCO2);
    updateSensorValue(FiO2,  mdcap.sensorData.FiO2);
    updateSensorValue(FeO2,  mdcap.sensorData.FeO2);
    updateSensorValue(FeCO2, mdcap.sensorData.FeCO2);
}

void alarmTask(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    static bool updateAlarm[_VAR_NUM_] = {false};
    static bool enableAlarm = false;
    float val = 0;

    for(uint8_t i = 0; i < _VAR_NUM_; i++)
    {
        lv_obj_t * widget = cardTab[i][lv_tabview_get_tab_act(tabview)].widget;

        switch (i)
        {
        case EtCO2: val = mdcap.sensorData.EtCo2; break;
        case SpO2:  val = mdcap.sensorData.Spo2;  break;
        case FR:    val = mdcap.sensorData.FR;    break;
        case PR:    val = mdcap.sensorData.PR;    break;
        case REE:   val = mdcap.sensorData.REE;   break;
        case RQ:    val = mdcap.sensorData.RQ;    break;
        case VO2:   val = mdcap.sensorData.VO2;   break;
        case VCO2:  val = mdcap.sensorData.VCO2;  break;
        case FiO2:  val = mdcap.sensorData.FiO2;  break;
        case FeO2:  val = mdcap.sensorData.FeO2;  break;
        case FeCO2: val = mdcap.sensorData.FeCO2; break;
        default: break;
        }

        if(widget == NULL)
            continue;

        if(widget)
        {
            if(updateAlarm[i] == true)
            {
                updateAlarm[i] = false;
                lv_obj_set_style_bg_color(widget, lv_color_black(), 0);
            }
            else if((mdcap.settings.Alarms[i].maxEnable && val >= mdcap.settings.Alarms[i].max) ||
                    (mdcap.settings.Alarms[i].minEnable && val <= mdcap.settings.Alarms[i].min))
            {
                updateAlarm[i] = true;
                lv_obj_set_style_bg_color(widget, lv_color_hex(0x675E26), 0);
                enableAlarm = true;
            }
        }
    }


    if(enableAlarm && !mdcap.monitor.silent)
    {
        if(mdcap.monitor.iginoreNextOccurrence)
        {
            mdcap.monitor.iginoreNextOccurrence = false;
            return;
        }

        if(mdcap.monitor.iginore5MinutesTimeOut  < lv_tick_get() &&
           mdcap.monitor.iginore30MinutesTimeOut < lv_tick_get())
        {
            mdcap.monitor.iginore30Minutes = false;
            mdcap.monitor.iginore5Minutes  = false;
            beep(true);
        }
        enableAlarm = false;
    }
    else
    {
        beep(false);
    }
}



void chartTaskSpO2(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    /*
    switch (lv_tabview_get_tab_act(tabview))
    {
    case TAB_3:
        chartPushSweep(cardTab[SpO2][TAB_3].chart,
                                cardTab[SpO2][TAB_3].serie,
                                mdcap.sensorData.Spo2Wave);
        break;

    case TAB_6:
        chartPushSweep(cardTab[SpO2][TAB_6].chart,
                                cardTab[SpO2][TAB_6].serie,
                                mdcap.sensorData.Spo2Wave);
        break;
    default: break;
    }
    */
}


void chartTaskEtCO2(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    /*
    switch (lv_tabview_get_tab_act(tabview)) {
    case TAB_2:
        chartPushSweep(cardTab[EtCO2][TAB_2].chart,
                                cardTab[EtCO2][TAB_2].serie,
                                mdcap.sensorData.EtCo2Wave);
        break;

    case TAB_5:
        chartPushSweep(cardTab[EtCO2][TAB_5].chart,
                                cardTab[EtCO2][TAB_5].serie,
                                mdcap.sensorData.EtCo2Wave);
        break;

    case TAB_6:
        chartPushSweep(cardTab[EtCO2][TAB_6].chart,
                                cardTab[EtCO2][TAB_6].serie,
                                mdcap.sensorData.EtCo2Wave);
        break;
    default: break;
    }
    */
}


#include "perf_measure.h"

/**
 * @brief Alimenta o chart em tempo real de VO2/VCO2 (TAB_8), a cada ciclo rápido (50ms).
 */
void chartTaskCalorimetry(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    uint32_t t_start = perf_start();

    if(lv_tabview_get_tab_act(tabview) == TAB_8)
    {
        chartPushSweep(cardTab[VO2][TAB_8].chart,
                                cardTab[VO2][TAB_8].serie,
                                mdcap.sensorData.VO2Wave);

        chartPushSweep(cardTab[VO2][TAB_8].chart,
                                cardTab[VO2][TAB_8].serie2,
                                mdcap.sensorData.VCO2Wave);
    }
    g_perf.charts_us = perf_stop_us(t_start);
}


/**
 * @brief Alimenta os charts de TENDÊNCIA (TAB_9), amostragem lenta (1 amostra/min).
 *
 * Ao contrário do chartTaskCalorimetry (curva respiração-a-respiração), aqui cada ponto
 * representa o valor "atual" do parâmetro a cada 1 minuto, cobrindo as ÚLTIMAS 24 HORAS
 * de monitorização do paciente (1440 pontos = 24h × 60min).
 *
 * @note Ao contrário das curvas de tempo real, a tendência acumula SEMPRE, mesmo com a
 *       aba fechada. Uma tendência de 24h que só registasse enquanto o operador estivesse
 *       a olhar para o ecrã não seria uma tendência.
 */
void chartTaskTrend(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    if(cardTab[VO2][TAB_9].chart != NULL)
    {
        chartPushSweep(cardTab[VO2][TAB_9].chart,
                                cardTab[VO2][TAB_9].serie,
                                mdcap.sensorData.VO2);

        chartPushSweep(cardTab[VO2][TAB_9].chart,
                                cardTab[VO2][TAB_9].serie2,
                                mdcap.sensorData.VCO2);

        chartPushSweep(cardTab[RQ][TAB_9].chart,
                                cardTab[RQ][TAB_9].serie,
                                (int32_t)(mdcap.sensorData.RQ * 100)); /* RQ x100 p/ manter precisão em eixo inteiro */

        chartPushSweep(cardTab[RQ][TAB_9].chart,
                                cardTab[RQ][TAB_9].serie2,
                                mdcap.sensorData.REE);
    }
}


/**
 * @brief Alimenta os charts de CURTO PRAZO (TAB_10), amostragem a cada 10s.
 *
 * Janela intermediária entre a curva respiração-a-respiração (TAB_8) e a tendência de
 * 24h (TAB_9): últimos 30 minutos, atualizado a cada 10s (180 pontos).
 */
void chartTaskShortTrend(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    if(cardTab[VO2][TAB_10].chart != NULL)
    {
        chartPushSweep(cardTab[VO2][TAB_10].chart,
                                cardTab[VO2][TAB_10].serie,
                                mdcap.sensorData.VO2);

        chartPushSweep(cardTab[VO2][TAB_10].chart,
                                cardTab[VO2][TAB_10].serie2,
                                mdcap.sensorData.VCO2);

        chartPushSweep(cardTab[RQ][TAB_10].chart,
                                cardTab[RQ][TAB_10].serie,
                                (int32_t)(mdcap.sensorData.RQ * 100));

        chartPushSweep(cardTab[RQ][TAB_10].chart,
                                cardTab[RQ][TAB_10].serie2,
                                mdcap.sensorData.REE);
    }

    /* Telas estilo Q-NRG. O Q-NRG atualiza os parâmetros a cada 30s; aqui usamos os 10s
     * do timer de curto prazo, o que dá uma curva mais viva sem custar memória relevante
     * (120 pontos x 2 séries x 2 bytes = 480 B por gráfico). */
    if(cardTab[VO2][TAB_11].chart != NULL)
    {
        chartPushSweep(cardTab[VO2][TAB_11].chart,
                                cardTab[VO2][TAB_11].serie,  mdcap.sensorData.VO2);
        chartPushSweep(cardTab[VO2][TAB_11].chart,
                                cardTab[VO2][TAB_11].serie2, mdcap.sensorData.VCO2);

        chartPushSweep(cardTab[RQ][TAB_11].chart,
                                cardTab[RQ][TAB_11].serie,  (int32_t)(mdcap.sensorData.RQ * 100));
        chartPushSweep(cardTab[RQ][TAB_11].chart,
                                cardTab[RQ][TAB_11].serie2, mdcap.sensorData.REE);
    }

    if(cardTab[VO2][TAB_12].chart != NULL)
    {
        chartPushSweep(cardTab[VO2][TAB_12].chart,
                                cardTab[VO2][TAB_12].serie,  mdcap.sensorData.VO2);
        chartPushSweep(cardTab[VO2][TAB_12].chart,
                                cardTab[VO2][TAB_12].serie2, mdcap.sensorData.VCO2);
    }
}


/**
 * @brief Cria um chart com 2 curvas em ESCALAS DIFERENTES (eixo primário e secundário).
 *
 * Uso: variáveis que não cabem na mesma faixa numérica, ex. RQ (0-2) vs REE (0-3000 Kcal/d).
 */
void createChartDualAxis(lv_obj_t *tab, monitorCard_t *card, lv_color_t color1, lv_color_t color2,
                          lv_coord_t range1Max, lv_coord_t range2Max, uint16_t pointCount, lv_area_t coords)
{
    card->chart = lv_chart_create(tab);
    applyChartLineStyle(card->chart);

    lv_obj_set_pos(card->chart, coords.x1, coords.y1);
    lv_obj_set_size(card->chart, coords.x2, coords.y2);

    lv_chart_set_point_count(card->chart, pointCount);
    lv_chart_set_range(card->chart, LV_CHART_AXIS_PRIMARY_Y, 0, range1Max);
    lv_chart_set_range(card->chart, LV_CHART_AXIS_SECONDARY_Y, 0, range2Max);

    /* Eixo primario Y (esquerda) */
    lv_obj_t * scale_left = lv_scale_create(tab);
    lv_scale_set_mode(scale_left, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_obj_set_pos(scale_left, coords.x1 - CHART_Y_LABEL_ROOM, coords.y1);
    lv_obj_set_size(scale_left, CHART_Y_LABEL_ROOM, coords.y2);
    lv_scale_set_range(scale_left, 0, range1Max);
    lv_scale_set_total_tick_count(scale_left, 5);
    lv_scale_set_major_tick_every(scale_left, 2);
    lv_scale_set_label_show(scale_left, true);

    /* Eixo secundario Y (direita, ex: REE ate 4 digitos) */
    lv_obj_t * scale_right = lv_scale_create(tab);
    lv_scale_set_mode(scale_right, LV_SCALE_MODE_VERTICAL_RIGHT);
    lv_obj_set_pos(scale_right, coords.x1 + coords.x2, coords.y1);
    lv_obj_set_size(scale_right, CHART_Y_LABEL_ROOM_4, coords.y2);
    lv_scale_set_range(scale_right, 0, range2Max);
    lv_scale_set_total_tick_count(scale_right, 5);
    lv_scale_set_major_tick_every(scale_right, 2);
    lv_scale_set_label_show(scale_right, true);

    lv_chart_set_update_mode(card->chart, LV_CHART_UPDATE_MODE_CIRCULAR);
    lv_obj_refresh_ext_draw_size(card->chart);

    card->serie  = lv_chart_add_series(card->chart, color1, LV_CHART_AXIS_PRIMARY_Y);
    card->serie2 = lv_chart_add_series(card->chart, color2, LV_CHART_AXIS_SECONDARY_Y);
}


/**
 * @brief Cria um chart de onda com 1 curva.
 *
 * @param yMin/yMax Fundo de escala do eixo Y. Cada sinal tem a sua faixa: EtCO2 em mmHg
 *                  (0-60) e o pletismograma de SpO2 em contagem crua (0-127). Antes esta
 *                  função fixava 0-240 para todos, achatando o capnograma.
 */
/**
 * @brief Faz o chart desenhar LINHA continua em vez de pontos soltos.
 *
 * No LVGL 9 a espessura da linha e o tamanho do marcador ficam em partes
 * diferentes do widget:
 *   LV_PART_ITEMS      -> a linha que liga os pontos (line_width)
 *   LV_PART_INDICATOR  -> o marcador desenhado em cada ponto (width/height)
 *
 * O tema padrao da v9 desenha o marcador e deixa a linha com espessura zero, o
 * que na tela aparece como uma sequencia de bolinhas em vez da curva. Aqui
 * invertemos: linha de 2px e marcador desligado.
 */
static void applyChartLineStyle(lv_obj_t *chart)
{
    lv_obj_set_style_line_width(chart, 2, LV_PART_ITEMS);
    lv_obj_set_style_width(chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_height(chart, 0, LV_PART_INDICATOR);
}

void createChart(lv_obj_t *tab, monitorCard_t *card, lv_color_t color, lv_coord_t yMin, lv_coord_t yMax, lv_area_t coords)
{
    card->chart = lv_chart_create(tab);
    applyChartLineStyle(card->chart);

    lv_obj_set_pos(card->chart, coords.x1, coords.y1);
    lv_obj_set_size(card->chart, coords.x2, coords.y2);

    lv_chart_set_point_count(card->chart, 200);
    lv_chart_set_range(card->chart, LV_CHART_AXIS_PRIMARY_Y, yMin, yMax);

    /* Eixo Y com lv_scale */
    lv_obj_t * scale = lv_scale_create(tab);
    lv_scale_set_mode(scale, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_obj_set_pos(scale, coords.x1 - CHART_Y_LABEL_ROOM, coords.y1);
    lv_obj_set_size(scale, CHART_Y_LABEL_ROOM, coords.y2);
    lv_scale_set_range(scale, yMin, yMax);
    lv_scale_set_total_tick_count(scale, 5);
    lv_scale_set_major_tick_every(scale, 2);
    lv_scale_set_label_show(scale, true);

    lv_chart_set_update_mode(card->chart, LV_CHART_UPDATE_MODE_CIRCULAR);
    lv_obj_refresh_ext_draw_size(card->chart);

    card->serie = lv_chart_add_series(card->chart, color , LV_CHART_AXIS_PRIMARY_Y);

    card->chartInfo  = lv_label_create(card->chart);
    lv_obj_align(card->chartInfo, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_label_set_text(card->chartInfo, "12 mm/s");
    lv_obj_set_style_text_font(card->chartInfo, &lv_font_tt_12, 0);
}

/**
 * @brief Cria um chart com 2 curvas sobrepostas (ex: VO2 + VCO2, ou RQ + EE).
 *
 * @param range Fundo de escala (Y) comum às duas curvas, ex: 0-800 mL/min.
 */
void createChartDual(lv_obj_t *tab, monitorCard_t *card, lv_color_t color1, lv_color_t color2,
                      lv_coord_t range, uint16_t pointCount, lv_area_t coords)
{
    card->chart = lv_chart_create(tab);
    applyChartLineStyle(card->chart);

    lv_obj_set_pos(card->chart, coords.x1, coords.y1);
    lv_obj_set_size(card->chart, coords.x2, coords.y2);

    lv_chart_set_point_count(card->chart, pointCount);
    lv_chart_set_range(card->chart, LV_CHART_AXIS_PRIMARY_Y, 0, range);

    /* Eixo Y com lv_scale */
    lv_obj_t * scale = lv_scale_create(tab);
    lv_scale_set_mode(scale, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_obj_set_pos(scale, coords.x1 - CHART_Y_LABEL_ROOM, coords.y1);
    lv_obj_set_size(scale, CHART_Y_LABEL_ROOM, coords.y2);
    lv_scale_set_range(scale, 0, range);
    lv_scale_set_total_tick_count(scale, 5);
    lv_scale_set_major_tick_every(scale, 2);
    lv_scale_set_label_show(scale, true);

    lv_chart_set_update_mode(card->chart, LV_CHART_UPDATE_MODE_CIRCULAR);
    lv_obj_refresh_ext_draw_size(card->chart);

    card->serie  = lv_chart_add_series(card->chart, color1, LV_CHART_AXIS_PRIMARY_Y);
    card->serie2 = lv_chart_add_series(card->chart, color2, LV_CHART_AXIS_PRIMARY_Y);
}



/**
 * @brief Card compacto de tamanho livre, para grades densas (estilo Q-NRG).
 *
 * Ao contrário de createCardSmall/Mid1/Mid2/Big, que têm dimensões fixas, este recebe
 * largura e altura. O padding é fixado em 4px (o tema usa 20px por padrão, que numa
 * célula de ~92px consumiria quase metade da altura útil).
 *
 * Layout interno: título em cima à esquerda, valor grande à direita, unidade em baixo
 * à direita — a mesma hierarquia visual usada pelo Q-NRG.
 */
void createCardTile(lv_obj_t *tab, monitorCard_t *card, cardParams_t *params,
                    lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h)
{
    card->widget = lv_obj_create(tab);
    lv_obj_set_size(card->widget, w, h);
    lv_obj_set_pos(card->widget, x, y);
    lv_obj_add_style(card->widget, &tabWdigetStyle, 0);
    lv_obj_clear_flag(card->widget, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(card->widget, 4, 0);

    card->title = lv_label_create(card->widget);
    lv_obj_align(card->title, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_label_set_text(card->title, params->title);
    lv_obj_set_style_text_color(card->title, params->color, 0);

    card->value = lv_label_create(card->widget);
    lv_obj_align(card->value, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_text_font(card->value, cardValueFont(params), 0);
    lv_label_set_text_static(card->value, params->value.strValue);
    lv_obj_set_style_text_color(card->value, params->color, 0);

    card->unit = lv_label_create(card->widget);
    lv_obj_align(card->unit, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_text_color(card->unit, params->color, 0);
    lv_label_set_text(card->unit, params->unit);
}

void createCardSmall(lv_obj_t * tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y)
{
    card->widget = lv_obj_create(tab);
    lv_obj_set_size(card->widget, 152, 196);
    lv_obj_set_pos(card->widget, x, y);
    lv_obj_add_style(card->widget, &tabWdigetStyle, 0);
    lv_obj_clear_flag(card->widget, LV_OBJ_FLAG_SCROLLABLE);

    card->title = lv_label_create(card->widget);
    lv_obj_align(card->title, LV_ALIGN_TOP_LEFT, 0, -12);
    lv_label_set_text(card->title, params->title);

    card->icon = lv_label_create(card->widget);
    lv_obj_align(card->icon, LV_ALIGN_TOP_RIGHT, 0, -12);
    lv_label_set_text(card->icon, params->icon);

    card->value = lv_label_create(card->widget);
    lv_obj_align(card->value, LV_ALIGN_LEFT_MID, -16, -26);
    lv_obj_set_style_text_font(card->value, cardValueFont(params), 0);

    lv_label_set_text_static(card->value, params->value.strValue);
    lv_obj_set_style_text_color(card->value, params->color, 0);

    card->unit = lv_label_create(card->widget);
    lv_obj_align(card->unit, LV_ALIGN_BOTTOM_LEFT, 0, -40);
    lv_obj_set_style_text_color(card->unit, params->color, 0);
    lv_label_set_text(card->unit, params->unit);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 0, -16);
    lv_label_set_text(card->alarm, ICON_BELL);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 20, -2);
    lv_label_set_text_static(card->alarm, params->value.strAlarm);
    lv_label_set_long_mode(card->alarm, LV_LABEL_LONG_CLIP);     /*Circular scroll*/
    lv_obj_set_width(card->alarm, 240);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

}

void createCardMid1(lv_obj_t * tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y)
{
    card->widget = lv_obj_create(tab);
    lv_obj_set_size(card->widget, 244, 196);
    lv_obj_set_pos(card->widget, x, y);
    lv_obj_add_style(card->widget, &tabWdigetStyle, 0);
    lv_obj_clear_flag(card->widget, LV_OBJ_FLAG_SCROLLABLE);

    card->title = lv_label_create(card->widget);
    lv_obj_align(card->title, LV_ALIGN_TOP_LEFT, 0, -12);
    lv_label_set_text(card->title, params->title);

    card->icon = lv_label_create(card->widget);
    lv_obj_align(card->icon, LV_ALIGN_TOP_RIGHT, 0, -12);
    lv_label_set_text(card->icon, params->icon);

    card->value = lv_label_create(card->widget);
    lv_obj_align(card->value, LV_ALIGN_LEFT_MID, -6, -26);
    lv_obj_set_style_text_font(card->value, cardValueFont(params), 0);

    lv_label_set_text_static(card->value, params->value.strValue);
    lv_obj_set_style_text_color(card->value, params->color, 0);

    card->unit = lv_label_create(card->widget);
    lv_obj_align(card->unit, LV_ALIGN_BOTTOM_LEFT, 0, -40);
    lv_obj_set_style_text_color(card->unit, params->color, 0);
    lv_label_set_text(card->unit, params->unit);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 0, -16);
    lv_label_set_text(card->alarm, ICON_BELL);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 20, -2);
    lv_label_set_text_static(card->alarm, params->value.strAlarm);
    lv_label_set_long_mode(card->alarm, LV_LABEL_LONG_CLIP);     /*Circular scroll*/
    lv_obj_set_width(card->alarm, 240);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->info = lv_label_create(card->widget);
    lv_obj_align(card->info, LV_ALIGN_CENTER, 50, 0);
    lv_label_set_text_static(card->info, params->value.strInfo);
}

void createCardMid2(lv_obj_t * tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y)
{
    card->widget = lv_obj_create(tab);
    lv_obj_set_size(card->widget, 370, 196);
    lv_obj_set_pos(card->widget, x, y);
    lv_obj_add_style(card->widget, &tabWdigetStyle, 0);

    card->title = lv_label_create(card->widget);
    lv_obj_align(card->title, LV_ALIGN_TOP_LEFT, 0, -12);
    lv_label_set_text(card->title, params->title);

    card->icon = lv_label_create(card->widget);
    lv_obj_align(card->icon, LV_ALIGN_TOP_RIGHT, 0, -12);
    lv_label_set_text(card->icon, params->icon);

    card->value = lv_label_create(card->widget);
    lv_obj_align(card->value, LV_ALIGN_RIGHT_MID, -40, -30);
    lv_obj_set_style_text_font(card->value, cardValueFont(params), 0);


    lv_label_set_text_static(card->value, params->value.strValue);
    lv_obj_set_style_text_color(card->value, params->color, 0);

    card->unit = lv_label_create(card->widget);
    lv_obj_align(card->unit, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_text_color(card->unit, params->color, 0);
    lv_label_set_text(card->unit, params->unit);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 0, -16);
    lv_label_set_text(card->alarm, ICON_BELL);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 20, -2);
    lv_label_set_text_static(card->alarm, params->value.strAlarm);
    lv_label_set_long_mode(card->alarm, LV_LABEL_LONG_CLIP);     /*Circular scroll*/
    lv_obj_set_width(card->alarm, 240);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->info = lv_label_create(card->widget);
    lv_obj_align(card->info, LV_ALIGN_BOTTOM_LEFT, 0, -30);
    lv_label_set_text_static(card->info, params->value.strInfo);
}



void createCardBig(lv_obj_t * tab, monitorCard_t *card, cardParams_t *params, lv_coord_t x, lv_coord_t y)
{
    card->widget = lv_obj_create(tab);
    lv_obj_set_size(card->widget, 370, 400);
    lv_obj_set_pos(card->widget, x, y);
    lv_obj_add_style(card->widget, &tabWdigetStyle, 0);

    card->title = lv_label_create(card->widget);
    lv_obj_align(card->title, LV_ALIGN_TOP_LEFT, 0, -12);
    lv_label_set_text(card->title, params->title);

    card->icon = lv_label_create(card->widget);
    lv_obj_align(card->icon, LV_ALIGN_TOP_RIGHT, 0, -12);
    lv_label_set_text(card->icon, params->icon);

    card->value = lv_label_create(card->widget);
    lv_obj_align(card->value, LV_ALIGN_RIGHT_MID, 0, -30);
    lv_obj_set_style_text_font(card->value, cardValueFont(params), 0);


    lv_label_set_text_static(card->value, params->value.strValue);
    lv_obj_set_style_text_color(card->value, params->color, 0);

    card->unit = lv_label_create(card->widget);
    lv_obj_align(card->unit, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_text_color(card->unit, params->color, 0);
    lv_label_set_text(card->unit, params->unit);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 0, -16);
    lv_label_set_text(card->alarm, ICON_BELL);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->alarm = lv_label_create(card->widget);
    lv_obj_align(card->alarm, LV_ALIGN_BOTTOM_LEFT, 20, -2);
    lv_label_set_text_static(card->alarm, params->value.strAlarm);
    lv_label_set_long_mode(card->alarm, LV_LABEL_LONG_CLIP);     /*Circular scroll*/
    lv_obj_set_width(card->alarm, 240);
    lv_obj_set_style_text_font(card->alarm, &lv_font_tt_16, 0);

    card->info = lv_label_create(card->widget);
    lv_obj_align(card->info, LV_ALIGN_BOTTOM_LEFT, 0, -30);
    lv_label_set_text_static(card->info, params->value.strInfo);
}

void monitorTranslateWidgets()
{

}
