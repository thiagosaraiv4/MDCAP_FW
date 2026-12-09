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
#include "examStore.h"
#include "calCharts.h"
#include "calResults.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calorimeter.h"
#include "i18n.h"
#include "perf_measure.h"   /* a duracao do espelho, para a bancada 2 */
/* Internos do LVGL, para desenhar a escala num buffer proprio (ver "Escalas
 * como imagem"). Conferir ao atualizar o LVGL: lv_layer_t, layer_head do
 * display, lv_refr_set_disp_refreshing e a lista das unidades de desenho. */
#include "src/draw/lv_draw_private.h"
#include "src/core/lv_refr_private.h"
#include "src/display/lv_display_private.h"
#include "src/core/lv_global.h"
#include <string.h>

/* POR ULTIMO: daqui para baixo, regravar o mesmo texto ou a mesma cor nao pede
 * desenho. Ver guiSame.h (bancada 2, 11/11/2026). */
#include "guiSame.h"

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
static lv_obj_t * lb_who;
static lv_obj_t * lb_back;
static const char * tileTitle[CAL_CHART_COUNT];
static lv_obj_t * dot[CAL_CHART_COUNT];
static lv_timer_t * mirrorTimer;

/* ----- janela deslizante no tempo -----
 *
 * O buffer da tela guarda 60 pontos: nao ha como voltar nele. O historico
 * inteiro esta NO ARQUIVO DO EXAME, e e de la que o arrasto le — o que resolve
 * de graca duas coisas. Primeira, os marcadores: o bit EXAM_FLAG_MARKER esta em
 * cada amostra gravada, entao a barra verde aparece no passado sem precisar
 * guardar nada. Segunda, a internacao de dias: o arquivo cobre os quatro dias,
 * o buffer cobre dez minutos.
 *
 * `viewBack` conta AMOSTRAS a partir do fim: 0 e o agora. `viewExamId` diz de
 * qual exame se le: o que QUEM ABRIU a tela disse (calChartsSetSource), e toda
 * abertura diz. Zero e o exame em gravacao, perguntado na hora (viewExam).
 *
 * Ate 30/10/2026 a monitoracao nao dizia, e o id ficava o da ultima visita: o
 * grafico do paciente B abria nas curvas do paciente A, sem nada na tela dizer
 * de quem eram (AUD-CORE-APP-002). A bateria nao via porque chamava
 * calChartsSetSource(0) a mao, chamada que o aparelho nao fazia.
 *
 * Ao vivo (viewBack 0 com exame gravando) continua espelhando o buffer, e nao
 * lendo o arquivo: a amostra mais recente so vai para o disco no tick seguinte,
 * e ler dali atrasaria a tela em ate um intervalo inteiro. */
static uint32_t viewExamId;
/* A fonte era o exame que a monitoracao estava gravando (PEN-127): so entao a
 * tela acompanha a monitoracao se esse exame se desfaz. Ver segueMonitoracao. */
static bool     viewDaGravacao;
static uint32_t viewBack;
static int32_t  dragStartX;
static uint32_t dragStartBack;
static lv_obj_t * bt_live;
static lv_obj_t * lb_live;

/* Marcas da janela historica, derivadas do bit gravado em cada amostra.
 *
 * Dimensionados por CAL_TREND_POINTS_MAX e nao por um 64 escrito a mao: o
 * desenho das barras percorre TREND_POINTS pontos sobre estes vetores, e os dois
 * numeros precisam concordar. Ate 19/08/2026 concordavam por folga, e um
 * static_assert em calorimeter.c passou a cobrar. */
static uint8_t viewMark[CAL_TREND_POINTS_MAX];
static uint8_t viewBad[CAL_TREND_POINTS_MAX];

/* ----- niveis de afastamento -----
 *
 * A janela era sempre 60 amostras — dez minutos a 10 s. Numa internacao de
 * quatro dias isso e 0,17 % do exame: para ver a forma dos dias era preciso
 * arrastar cem vezes.
 *
 * Os niveis sao em MINUTOS e nao em amostras, porque o que o operador pensa e
 * "quero ver as ultimas seis horas", nao "quero ver 2160 amostras" — e porque
 * o intervalo de amostragem e configuravel, entao um numero de amostras
 * significaria duracoes diferentes conforme o ajuste.
 *
 * O ultimo nivel e o exame inteiro, seja ele de meia hora ou de uma semana.
 */
static const uint16_t spanMin[] = { 10u, 60u, 360u, 1440u };
#define SPAN_LEVELS (sizeof(spanMin) / sizeof(spanMin[0]))
static uint8_t viewSpanIdx;      /**< indice em spanMin, ou SPAN_LEVELS = tudo */
static lv_obj_t * bt_span;
static lv_obj_t * lb_span;

/* O botao de afastamento precisa mexer nos tres, e e definido antes deles. */
static void refreshLive(void);
static void mirrorTick(lv_timer_t * t);
static void attachPan(lv_obj_t * chart);
static bool segueMonitoracao(void);

/* ---------------------------------------------------------------------------
 * Escalas como imagem
 *
 * POR QUE (bancada 4, 13/11/2026, medido no kit com o Thiago no painel). As
 * duas escalas do RQ/EE prendiam a troca de graficos em 31,3 quadros/s: todo
 * deslize que passava pelo tile do RQ ficava 76-90 % dos quadros em 2 varreduras
 * do painel, e o par FiO2/Energia, com uma escala de cada lado, 75 % em 1. Uma
 * lv_scale se redesenha inteira a cada quadro do deslize: os tracos, os 5
 * rotulos medidos e escritos de novo, cada letra uma ida e volta a GPU.
 *
 * As escalas destes quatro graficos nao mudam: faixa fixa, numeros, e o tema so
 * muda no arranque (ver themeSet). Entao cada uma e desenhada UMA vez, na
 * primeira abertura da tela, num buffer RGB565 sobre o fundo da pagina, e uma
 * lv_image com esse buffer toma o lugar dela. A escala fica escondida.
 *
 * Medido no kit, deslizando pelos quatro: 34 % dos quadros a 62,6 q/s e 57 % a
 * 31,3 com as escalas desenhadas; 83 % e 8 % com as imagens. A tela baixada por
 * SWD saiu IGUAL pixel a pixel nas quatro escalas (RQ, EE, VO2, FiO2).
 *
 * A escala da ENERGIA fica de fora: o topo dela muda com o exame
 * (refreshEnergy), e a imagem teria de ser refeita.
 *
 * A MEMORIA E UM VETOR FIXO, e nao o pool do LVGL. Sao 177 KB; o pool do
 * simulador, de ponteiros de 8 bytes, tem 43 KB livres com todas as telas
 * criadas (lv_conf.h), e no aparelho o pool subiria de ~230 para ~400 KB dos
 * 512. Num vetor proprio nao ha alocacao que possa falhar com a tela em uso. Se
 * a conta do tamanho estiver errada, a escala que nao couber continua sendo
 * desenhada como antes: mais lenta, nunca errada.
 *
 * Tres detalhes que a tela baixada do kit mostrou:
 *  - lv_snapshot_take nao serve: lv_scale declara 100 px de margem de desenho
 *    para cada lado (lv_scale.c, LV_EVENT_REFR_EXT_DRAW_SIZE), e a captura teria
 *    242 x 570 px. Aqui a area e a da escala com folga so onde os rotulos passam:
 *    16 px em cima e embaixo, 24 px para fora na escala da direita ("4000"), 8
 *    para fora na da esquerda, e 1 px para dentro (metade da linha vertical);
 *  - a imagem e FLUTUANTE: com 16 px a mais em cima e embaixo ela passava da
 *    altura do tile, que virava rolavel -- barra de rolagem na borda e o risco de
 *    o tile roubar o deslize vertical do tileview;
 *  - sem sistema operacional o LVGL nao espera a GPU terminar (ver flush_cb, em
 *    main.c); a espera aqui e a mesma de la. */
#define ESC_IMG_MAX   4u
#define ESC_IMG_H     (PLOT_H + 32)
#define ESC_IMG_W_ESQ ((SCALE_W2 - 4) + 8 + 1)
#define ESC_IMG_W_DIR ((SCALE_W2 - 4) + 24 + 1)
/* tres escalas a esquerda (VO2, RQ, FiO2) e uma a direita (EE), em RGB565 */
#define ESC_IMG_BYTES (2u * (uint32_t)ESC_IMG_H * (3u * ESC_IMG_W_ESQ + 1u * ESC_IMG_W_DIR))

static uint8_t       escMem[ESC_IMG_BYTES] __attribute__((aligned(4)));
static uint32_t      escMemUsado;
static lv_obj_t *    escObj[ESC_IMG_MAX];
static lv_obj_t *    escImg[ESC_IMG_MAX];
static lv_draw_buf_t escBuf[ESC_IMG_MAX];
static uint32_t      escN;
static bool          escFeitas;

static lv_obj_t * escGuarda(lv_obj_t * sc)
{
    if(escN < ESC_IMG_MAX) escObj[escN++] = sc;
    return sc;
}

/** Desenha a escala, sobre o fundo da pagina, em `b`. Devolve a area na tela. */
static bool escDesenha(lv_obj_t * sc, lv_draw_buf_t * b, lv_area_t * area)
{
    lv_obj_update_layout(sc);
    lv_area_t ar;
    lv_obj_get_coords(sc, &ar);
    if(lv_scale_get_mode(sc) == LV_SCALE_MODE_VERTICAL_RIGHT) { ar.x2 += 24; ar.x1 -= 1; }
    else                                                      { ar.x1 -= 8;  ar.x2 += 1; }
    ar.y1 -= 16;
    ar.y2 += 16;

    const uint32_t w = (uint32_t)lv_area_get_width(&ar);
    const uint32_t h = (uint32_t)lv_area_get_height(&ar);
    const uint32_t stride = lv_draw_buf_width_to_stride(w, LV_COLOR_FORMAT_RGB565);
    const uint32_t tam = stride * h;
    if(escMemUsado + tam > sizeof(escMem)) return false;
    if(lv_draw_buf_init(b, w, h, LV_COLOR_FORMAT_RGB565, stride, &escMem[escMemUsado], tam) != LV_RESULT_OK) {
        return false;
    }
    escMemUsado += tam;

    lv_layer_t layer;
    lv_layer_init(&layer);
    layer.draw_buf = b;
    layer.buf_area = ar;
    layer.color_format = LV_COLOR_FORMAT_RGB565;
    layer._clip_area = ar;
    layer.phy_clip_area = ar;
    lv_draw_unit_send_event(NULL, LV_EVENT_CHILD_CREATED, &layer);

    lv_display_t * dAntes = lv_refr_get_disp_refreshing();
    lv_display_t * d = lv_obj_get_display(sc);
    lv_layer_t * lAntes = d->layer_head;
    d->layer_head = &layer;
    lv_refr_set_disp_refreshing(d);

    lv_draw_rect_dsc_t fundo;
    lv_draw_rect_dsc_init(&fundo);
    fundo.bg_color = COL_BG_APP;   /* o que esta atras da escala: a pagina */
    fundo.bg_opa = LV_OPA_COVER;
    lv_draw_rect(&layer, &fundo, &ar);
    lv_obj_redraw(&layer, sc);

    layer.all_tasks_added = true;
    while(layer.draw_task_head) {
        lv_draw_dispatch_wait_for_request();
        lv_draw_dispatch();
    }
    for(lv_draw_unit_t * u = LV_GLOBAL_DEFAULT()->draw_info.unit_head; u != NULL; u = u->next) {
        if(u->wait_for_finish_cb) u->wait_for_finish_cb(u);
    }

    d->layer_head = lAntes;
    lv_refr_set_disp_refreshing(dAntes);
    lv_draw_unit_send_event(NULL, LV_EVENT_SCREEN_LOAD_START, &layer);
    lv_draw_unit_send_event(NULL, LV_EVENT_CHILD_DELETED, &layer);
    *area = ar;
    return true;
}

/** Troca as escalas fixas por imagens. Uma vez so: na primeira abertura. */
static void escFazImagens(void)
{
    if(escFeitas) return;
    escFeitas = true;
    for(uint32_t i = 0; i < escN; i++) {
        lv_obj_t * sc = escObj[i];
        lv_area_t ar;
        if(!escDesenha(sc, &escBuf[i], &ar)) continue;   /* nao coube: fica a escala */
        lv_area_t sca;
        lv_obj_get_coords(sc, &sca);
        escImg[i] = lv_image_create(lv_obj_get_parent(sc));
        lv_obj_remove_flag(escImg[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(escImg[i], LV_OBJ_FLAG_FLOATING);
        lv_image_set_src(escImg[i], &escBuf[i]);
        lv_obj_set_pos(escImg[i], lv_obj_get_x(sc) + (ar.x1 - sca.x1),
                                  lv_obj_get_y(sc) + (ar.y1 - sca.y1));
        lv_obj_add_flag(sc, LV_OBJ_FLAG_HIDDEN);
    }
}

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

    /* A escala e DECORACAO: sem o clique, o arrasto que comeca sobre os numeros
     * atravessa para o tile, que anda no tempo. Com ele, a faixa de 46 px ficava
     * muda -- o dedo caia aqui e nada acontecia. */
    lv_obj_remove_flag(sc, LV_OBJ_FLAG_CLICKABLE);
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
    lv_obj_set_style_size(b->chart, 5, 5, LV_PART_INDICATOR);   /* = MARCADOR_PX */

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

/* ----- so manda redesenhar o que mudou (bancada 2, 11/11/2026) -----
 *
 * O espelho roda a cada 500 ms e chamava lv_chart_refresh nos graficos em todo
 * disparo. lv_chart_refresh e invalidar o grafico inteiro: uns 722 x 370 px,
 * 70 % da tela, com grade, duas linhas e 60 marcadores redondos por serie,
 * duas vezes por segundo -- e o dado so muda quando entra ponto na tendencia
 * (10 s por padrao) ou quando a vista anda. Era o redesenho mais caro da tela
 * mais pesada, pedido sem haver nada novo para mostrar.
 *
 * Aqui fica guardado o que cada grafico mostrava na ultima vez em que foi
 * mandado redesenhar: as duas series, as marcas e as faixas -- tudo o que o
 * desenho le (as series pelo lv_chart; as marcas e faixas pelos eventos de
 * desenho de calorimeter.c). O disparo compara e so manda redesenhar se algo
 * diferir. Compara o RESULTADO, e nao quem o escreveu: nao ha lista de
 * "lugares que mudam a curva" para alguem esquecer de atualizar.
 *
 * TODO PEDIDO DE DESENHO DOS GRAFICOS PASSA POR AQUI, o arrasto inclusive. Um
 * lv_chart_refresh por fora deixaria o guardado diferente do que esta na tela,
 * e uma volta ao valor guardado sairia sem desenho. Abrir a tela, trocar a
 * escala e voltar ao agora (mirrorTick(NULL)) forcam, por garantia.
 *
 * A copia ocupa 4 x 640 bytes. Comparar e byte a byte, e nao por resumo: um
 * resumo que coincidisse deixaria uma curva velha na tela de um aparelho
 * medico, e nada o acusaria.
 */
typedef struct {
    int32_t  y1[CAL_TREND_POINTS_MAX];
    int32_t  y2[CAL_TREND_POINTS_MAX];
    uint8_t  mark[CAL_TREND_POINTS_MAX];
    uint8_t  bad[CAL_TREND_POINTS_MAX];
    uint32_t n;                     /**< 0 = nada guardado: o proximo desenha */
} chartShown_t;

static chartShown_t shownGases, shownMetab, shownFio2, shownEnergy;

static void showIfChanged(bigChart_t * b, chartShown_t * s, const uint8_t * mk,
                          const uint8_t * bd, bool forca)
{
    static const uint8_t nenhuma[CAL_TREND_POINTS_MAX];
    if(mk == NULL) mk = nenhuma;
    if(bd == NULL) bd = nenhuma;

    uint32_t n = calorimeterTrendPoints();
    if(n > CAL_TREND_POINTS_MAX) n = CAL_TREND_POINTS_MAX;
    const int32_t * y1 = lv_chart_get_y_array(b->chart, b->s1);
    const int32_t * y2 = lv_chart_get_y_array(b->chart, b->s2);

    const bool igual = !forca && s->n == n &&
                       memcmp(s->y1, y1, n * sizeof(int32_t)) == 0 &&
                       memcmp(s->y2, y2, n * sizeof(int32_t)) == 0 &&
                       memcmp(s->mark, mk, n) == 0 &&
                       memcmp(s->bad, bd, n) == 0;
    if(igual) return;

    memcpy(s->y1, y1, n * sizeof(int32_t));
    memcpy(s->y2, y2, n * sizeof(int32_t));
    memcpy(s->mark, mk, n);
    memcpy(s->bad, bd, n);
    s->n = n;
    lv_chart_refresh(b->chart);
}

static const uint8_t * viewMarksGet(void);
static const uint8_t * viewBadGet(void);

/** Os tres graficos de janela, que dividem marcas e faixas. */
static void showWindowCharts(bool forca)
{
    const uint8_t * mk = viewMarksGet();
    const uint8_t * bd = viewBadGet();
    showIfChanged(&gases, &shownGases, mk, bd, forca);
    showIfChanged(&metab, &shownMetab, mk, bd, forca);
    showIfChanged(&fio2,  &shownFio2,  mk, bd, forca);
}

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

/** O exame mostrado: o que a tela recebeu, ou o que esta gravando agora. */
static uint32_t viewExam(void)
{
    return viewExamId != 0u ? viewExamId : examStoreRecordingId();
}

/** A tela mostra o que o buffer da monitoracao esta recebendo agora? */
static bool viewIsLive(void)
{
    return viewExamId == 0u || viewExamId == examStoreRecordingId();
}

/**
 * Se a tela esta lendo do ARQUIVO em vez de espelhar o buffer ao vivo.
 *
 * UMA funcao, e nao a condicao repetida: ela decide o preenchimento das curvas
 * E a origem das marcas, e as duas TEM de concordar. Enquanto eram duas
 * condicoes escritas separadamente, a janela larga no agora desenhava a curva
 * do arquivo com as marcas do buffer ao vivo — barras e faixas em cima de dado
 * que nao era aquele.
 */
static bool usingFile(void)
{
    /* O exame salvo le SEMPRE do arquivo (AUD-CORE-APP-003): em "10 min" ele
     * caia no ramo do buffer, e o primeiro toque na janela trocava a curva dele
     * pela do paciente da monitoracao, sem nada dizer. */
    return !viewIsLive() || viewBack > 0u || viewSpanIdx > 0u;
}

/** De onde saem as marcas: do buffer ao vivo, ou do trecho lido do arquivo. */
static const uint8_t * viewMarksGet(void)
{
    return usingFile() ? viewMark : calorimeterTrendMarks();
}

/** O mesmo para os trechos invalidos. */
static const uint8_t * viewBadGet(void)
{
    return usingFile() ? viewBad : calorimeterTrendBad();
}

/**
 * O intervalo, em segundos, do exame que a tela mostra (R16-24, revisao de
 * 16/10/2026).
 *
 * Os rotulos ("1 h", "-6 min") usavam o ajuste corrente: um exame gravado a
 * 10 s, aberto com o ajuste em 60 s, dizia "-6 min" onde eram 60 s. O exame
 * salvo diz o dele no cabecalho; o em gravacao, o examFlow ja da o congelado.
 * Le o cabecalho a cada chamada, sem guardar por id: um id volta a ser usado
 * depois de apagar o exame mais recente, e o guardado seria o de outro exame.
 */
static uint32_t viewIntervalSec(void)
{
    examHeader_t h;
    if(viewExamId != 0u && viewExamId != examStoreRecordingId() &&
       examStoreReadHeader(viewExamId, &h) && h.sampleIntervalMs >= 1000u)
        return h.sampleIntervalMs / 1000u;
    uint32_t ivl = examFlowSampleIntervalMs() / 1000u;
    return ivl ? ivl : 10u;
}

/** Quantas amostras o exame que estamos vendo ja tem. */
static uint32_t viewTotal(void)
{
    const uint32_t id = viewExam();
    return id ? examStoreSampleCount(id) : 0u;
}

/** Quantas amostras a janela corrente cobre. */
static uint32_t viewSpanSamples(void)
{
    uint32_t pts   = calorimeterTrendPoints();
    uint32_t total = viewTotal();

    if(viewSpanIdx >= SPAN_LEVELS) {             /* "tudo" */
        return (total > pts) ? total : pts;
    }

    uint32_t seg = (uint32_t)spanMin[viewSpanIdx] * 60u;
    uint32_t ivl = viewIntervalSec();   /* o do exame mostrado (R16-24) */

    uint32_t n = seg / ivl;
    return (n > pts) ? n : pts;   /* nunca menos de um ponto por amostra */
}

/**
 * Preenche os tres graficos de janela com um trecho lido do ARQUIVO.
 *
 * CADA PONTO E UM GRUPO. Enquanto a janela cabe em 60 amostras, o grupo tem
 * uma so e o ponto e o instante — igual ao modo ao vivo, e igual ao que o
 * arquivo guarda. Passando disso, o ponto vira a MEDIA do grupo.
 *
 * Media e nao amostragem: pegar uma amostra a cada N esconde justamente o que
 * se quer ver quando se afasta a lente. Numa janela de quatro dias, cada ponto
 * vale ~576 amostras, e uma desconexao de vinte minutos cabe INTEIRA entre duas
 * amostras escolhidas — sumiria da tela enquanto o CSV a registra.
 *
 * As invalidas NAO entram na media, pela mesma razao do resultado: uma aspiracao
 * dentro do grupo puxaria o ponto. Mas o grupo continua MARCADO como tendo
 * trecho invalido, para a faixa cinza aparecer — o operador precisa saber que
 * ali dentro houve interrupcao, mesmo que a media dos minutos bons esteja certa.
 *
 * A energia fica de fora: ela nao e grandeza gravada por amostra e sim o
 * acumulado desde o inicio, e o tile dela ja mostra a internacao inteira.
 */
/**
 * A amostra invalida ainda contem MEDIDA em que se pode desenhar?
 *
 * Os motivos de `invalidWhy` nao sao todos da mesma natureza, e tratar todos
 * igual foi o que apagou os graficos afastados:
 *
 *   CALIB e FIO2_HIGH  — o gas foi medido e o numero existe; o que esta em duvida
 *                        e a exatidao dele. Desenhar a curva informa; apagar
 *                        esconde a forma que o operador foi justamente ver.
 *   NO_FLOW, SENSOR,
 *   IMPLAUSIBLE        — nao ha medida de que falar. Desconexao nao produz um
 *                        VO2 ruim, produz um VO2 que nao quer dizer nada, e
 *                        desenha-lo seria afirmar o que nao foi medido.
 *
 * Motivo DESCONHECIDO (0, que e o que os exames gravados antes de 21/08/2026
 * trazem) cai no lado conservador: fica de fora.
 */
#define WHY_MEDIDA_EXISTE  ((uint16_t)(EXAM_WHY_CALIB | EXAM_WHY_FIO2_HIGH))

static bool medidaExiste(uint16_t why)
{
    return why != 0u && (why & (uint16_t)~WHY_MEDIDA_EXISTE) == 0u;
}

static void fillFromFile(void)
{
    uint32_t pts   = calorimeterTrendPoints();
    uint32_t total = viewTotal();
    if(pts > (uint32_t)(sizeof(viewMark) / sizeof(viewMark[0])))
        pts = (uint32_t)(sizeof(viewMark) / sizeof(viewMark[0]));

    uint32_t span = viewSpanSamples();
    uint32_t fim  = (viewBack < total) ? (total - viewBack) : 0u;
    uint32_t ini  = (fim > span) ? (fim - span) : 0u;
    uint32_t n    = fim - ini;

    /* O grupo sai da JANELA e nao das amostras que existem.
     *
     * Com `n` no lugar de `span`, um exame mais curto que a janela era esticado
     * para ocupar a largura inteira: vinte minutos de exame preenchiam a tela
     * com o rotulo dizendo "1 h", e o eixo do tempo deixava de valer o que
     * prometia. Reportado por uso em 19/08/2026 — "tinha 20 min de teste e ja
     * estava na metade, entao a escala esta errada".
     *
     * Dividindo pela janela, o eixo representa SEMPRE a duracao anunciada e o
     * exame ocupa a fracao dela que de fato viveu. */
    uint32_t grupo = (span + pts - 1u) / pts;
    if(grupo == 0u) grupo = 1u;

    int32_t * vo2  = lv_chart_get_y_array(gases.chart, gases.s1);
    int32_t * vco2 = lv_chart_get_y_array(gases.chart, gases.s2);
    int32_t * rq   = lv_chart_get_y_array(metab.chart, metab.s1);
    int32_t * ree  = lv_chart_get_y_array(metab.chart, metab.s2);
    int32_t * fi   = lv_chart_get_y_array(fio2.chart,  fio2.s1);

    /* Acumuladores por ponto, em DOIS jogos: `a*` junta as amostras validas e
     * `b*` as invalidas. O segundo jogo existe para o grupo que so tem
     * invalidas — ver a decisao la embaixo, onde o ponto e escrito. */
    static double aV[CAL_TREND_POINTS_MAX], aC[CAL_TREND_POINTS_MAX];
    static double aR[CAL_TREND_POINTS_MAX], aE[CAL_TREND_POINTS_MAX];
    static double aF[CAL_TREND_POINTS_MAX];
    static uint32_t aN[CAL_TREND_POINTS_MAX];
    static double bV[CAL_TREND_POINTS_MAX], bC[CAL_TREND_POINTS_MAX];
    static double bR[CAL_TREND_POINTS_MAX], bE[CAL_TREND_POINTS_MAX];
    static double bF[CAL_TREND_POINTS_MAX];
    static uint32_t bN[CAL_TREND_POINTS_MAX];
    for(uint32_t i = 0; i < pts; i++) {
        aV[i] = aC[i] = aR[i] = aE[i] = aF[i] = 0.0;
        bV[i] = bC[i] = bR[i] = bE[i] = bF[i] = 0.0;
        aN[i] = bN[i] = 0u;
        viewMark[i] = 0u;
        viewBad[i]  = 0u;
    }

    /* Quantos pontos a janela realmente ocupa. Janela incompleta (comeco do
     * exame) alinha a DIREITA, como no modo ao vivo: enchendo da esquerda, a
     * curva sairia no lugar errado do eixo do tempo. */
    uint32_t usados = (n + grupo - 1u) / grupo;
    uint32_t vazio  = pts - usados;

    /* Le em blocos e distribui. Um bloco por vez, e nao a janela inteira: aos
     * quatro dias sao 34.560 amostras, que nao cabem em pilha nenhuma. */
    /* Bloco de leitura. Nao precisa acompanhar os pontos — e so o tamanho do
     * pedaco lido de cada vez —, mas usar a mesma constante evita um segundo
     * numero solto no arquivo. */
    examSample_t buf[CAL_TREND_POINTS_MAX];
    uint32_t lido = 0;
    while(lido < n) {
        uint32_t quer = n - lido;
        if(quer > (uint32_t)(sizeof(buf) / sizeof(buf[0])))
            quer = (uint32_t)(sizeof(buf) / sizeof(buf[0]));

        uint32_t got = examStoreReadSamples(viewExam(), ini + lido, quer, buf);
        if(got == 0u) break;

        for(uint32_t k = 0; k < got; k++) {
            uint32_t p = vazio + (lido + k) / grupo;
            if(p >= pts) continue;
            const examSample_t * s = &buf[k];

            if(s->flags & EXAM_FLAG_MARKER)  viewMark[p] = 1u;
            /* Nem na media nem na curva (AUD-CORE-APP-013): disco estragado nao
             * e medida, e o (int32_t) de NaN nem resultado definido tem. */
            if(!examSampleMeasurable(s)) { viewBad[p] = 1u; continue; }
            if(s->flags & EXAM_FLAG_SUSPECT) {
                viewBad[p] = 1u;
                /* Guarda a invalida SO se o motivo for de validade, e nao de
                 * medida — ver WHY_MEDIDA_EXISTE. */
                if(medidaExiste(s->invalidWhy)) {
                    bV[p] += s->VO2;  bC[p] += s->VCO2;
                    bR[p] += s->RQ;   bE[p] += s->REE;
                    bF[p] += s->FiO2;
                    bN[p]++;
                }
                continue;
            }

            aV[p] += s->VO2;  aC[p] += s->VCO2;
            aR[p] += s->RQ;   aE[p] += s->REE;
            aF[p] += s->FiO2;
            aN[p]++;
        }
        lido += got;
    }

    for(uint32_t i = 0; i < pts; i++) {
        if(aN[i] == 0u && bN[i] == 0u) {
            /* Grupo sem amostra NENHUMA: nao desenha ponto. Media de nada e
             * zero, e um zero no grafico de VO2 e uma afirmacao clinica falsa —
             * buraco diz "aqui nao ha medida", que e a verdade. */
            vo2[i] = vco2[i] = rq[i] = ree[i] = fi[i] = LV_CHART_POINT_NONE;
            continue;
        }

        /* SO INVALIDAS no grupo, e todas por motivo de VALIDADE: a curva vem
         * delas.
         *
         * Tirar a invalida da media existe para uma aspiracao nao puxar o ponto
         * de um grupo que tem minutos bons — nao para apagar o grafico. Quando o
         * trecho inteiro e invalido, e e o que a CALIBRACAO VENCIDA faz (ela
         * marca todas as amostras do exame), "nao desenha" deixava 1 h, 6 h,
         * 24 h e "tudo" em branco, enquanto os 10 min mostravam a curva — porque
         * aquele le o buffer ao vivo, que nao filtra. Mesma medida, duas telas
         * contando historias diferentes. Reportado por uso em 21/08/2026.
         *
         * A faixa cinza continua marcando o trecho, entao o operador ve a forma
         * da curva E que aquilo nao vale para calculo. Perder a forma e pior:
         * quem abre o afastamento vai justamente olhar a forma.
         *
         * Desconexao NAO entra aqui, e e por isso que a distincao existe: ali o
         * buraco continua sendo a resposta certa. */
        const bool soInvalidas = (aN[i] == 0u);
        const double * sV = soInvalidas ? bV : aV;
        const double * sC = soInvalidas ? bC : aC;
        const double * sR = soInvalidas ? bR : aR;
        const double * sE = soInvalidas ? bE : aE;
        const double * sF = soInvalidas ? bF : aF;

        double d = (double)(soInvalidas ? bN[i] : aN[i]);
        vo2[i]  = (int32_t)(sV[i] / d);
        vco2[i] = (int32_t)(sC[i] / d);
        /* RAZAO DAS SOMAS, e nao media das razoes (auditoria de 16/11/2026):
         * e a conta do resultado e do CSV (computeRange, em examResults.c).
         * Duas amostras, 100/100 e 300/210 mL/min: a media das razoes da
         * 0,85 e o RQ do trecho e 310/400 = 0,775. Sem VO2 somado (amostra
         * antiga, ou grupo no ar), fica a media do RQ gravado, como antes. */
        /* Arredondado, e nao truncado (PEN-124): 57/100 da 56,999... em double,
         * e o (int32_t) puro desenhava 0,56 onde o resultado diz 0,57. */
        rq[i]   = (sV[i] > 0.0) ? (int32_t)((sC[i] / sV[i]) * 100.0 + 0.5)
                                : (int32_t)((sR[i] / d) * 100.0 + 0.5);
        ree[i]  = (int32_t)(sE[i] / d);
        fi[i]   = (int32_t)((sF[i] / d) + 0.5);
    }
}

/** Valor cronologico i do anel ao vivo — mesma desenrolada de copySeries(). */
static int32_t liveAt(calTrendId_t id, uint32_t i, uint32_t n)
{
    const int32_t * src = calorimeterTrendData(id);
    if(!src || n == 0u) return LV_CHART_POINT_NONE;
    return src[(calorimeterTrendStart(id) + i) % n];
}

/**
 * Preenche a janela afastada a partir do BUFFER AO VIVO, quando nao ha arquivo.
 *
 * Monitorando SEM GRAVAR nao existe exame em disco: `viewExamId` e zero,
 * `fillFromFile()` nao tem de onde ler e devolvia a tela em branco. Os 10 min
 * continuavam mostrando a curva, porque aquele ramo espelha o buffer — e o
 * operador via 1 h, 6 h, 24 h e "tudo" vazios com dado na tela ao lado.
 * Reportado por uso em 21/08/2026, na segunda leva de fotos.
 *
 * E causa DIFERENTE do defeito da calibracao vencida, corrigido no mesmo dia,
 * com o mesmo sintoma: um era "todas as amostras invalidas", este e "nao ha
 * amostra em lugar nenhum". Corrigir o primeiro nao tocava neste.
 *
 * O buffer tem TREND_POINTS pontos na cadencia da tendencia, entao numa janela
 * de 1 h ele cobre o ultimo sexto dela. Os pontos vao para a DIREITA e o resto
 * fica vazio — que e a verdade: a janela promete uma hora e so existem dez
 * minutos de medida.
 *
 * As series ja vem na escala do grafico (RQ x100, e por diante), como
 * copySeries() as copia, entao a media sai na mesma unidade sem conversao.
 */
static void fillFromLive(void)
{
    uint32_t pts = calorimeterTrendPoints();
    if(pts > (uint32_t)(sizeof(viewMark) / sizeof(viewMark[0])))
        pts = (uint32_t)(sizeof(viewMark) / sizeof(viewMark[0]));
    if(pts == 0u) return;

    const uint32_t anel = calorimeterTrendPoints();
    const uint8_t * mk = calorimeterTrendMarks();
    const uint8_t * bd = calorimeterTrendBad();

    /* Quantos pontos ja existem. O anel nasce cheio de LV_CHART_POINT_NONE e o
     * modo SHIFT enche do fim para o comeco, entao a historia sao os ULTIMOS
     * `vivos` da ordem cronologica.
     *
     * CONTADOS DO PRIMEIRO PONTO CHEIO, e nao um a um (R16-02, 16/10/2026).
     * Desde que a falta de medida entra como ponto vazio, ha buraco NO MEIO
     * da historia; contando so os cheios, a janela comecava depois do
     * primeiro ponto e perdia o comeco do exame. */
    uint32_t vivos = 0;
    for(uint32_t i = 0; i < anel; i++)
        if(liveAt(CAL_TREND_VO2, i, anel) != LV_CHART_POINT_NONE) { vivos = anel - i; break; }

    uint32_t span  = viewSpanSamples();
    uint32_t grupo = (span + pts - 1u) / pts;
    if(grupo == 0u) grupo = 1u;

    uint32_t fim = (viewBack < vivos) ? (vivos - viewBack) : 0u;
    uint32_t ini = (fim > span) ? (fim - span) : 0u;
    uint32_t cnt = fim - ini;

    uint32_t usados = (cnt + grupo - 1u) / grupo;
    uint32_t vazio  = (usados < pts) ? (pts - usados) : 0u;

    int32_t * saida[5];
    saida[0] = lv_chart_get_y_array(gases.chart, gases.s1);
    saida[1] = lv_chart_get_y_array(gases.chart, gases.s2);
    saida[2] = lv_chart_get_y_array(metab.chart, metab.s1);
    saida[3] = lv_chart_get_y_array(metab.chart, metab.s2);
    saida[4] = lv_chart_get_y_array(fio2.chart,  fio2.s1);

    static const calTrendId_t serie[5] = {
        CAL_TREND_VO2, CAL_TREND_VCO2, CAL_TREND_RQ, CAL_TREND_REE,
        CAL_TREND_FIO2
    };

    static double acc[5][CAL_TREND_POINTS_MAX];
    static uint32_t cont[5][CAL_TREND_POINTS_MAX];
    for(uint32_t k = 0; k < 5u; k++)
        for(uint32_t i = 0; i < pts; i++) { acc[k][i] = 0.0; cont[k][i] = 0u; }
    for(uint32_t i = 0; i < pts; i++) { viewMark[i] = 0u; viewBad[i] = 0u; }

    /* Deslocamento do primeiro valido dentro do anel cronologico. */
    const uint32_t base = anel - vivos;

    for(uint32_t j = 0; j < cnt; j++) {
        uint32_t p = vazio + j / grupo;
        if(p >= pts) continue;
        const uint32_t idx = base + ini + j;

        if(mk && mk[idx % anel]) viewMark[p] = 1u;
        if(bd && bd[idx % anel]) viewBad[p]  = 1u;

        for(uint32_t k = 0; k < 5u; k++) {
            int32_t v = liveAt(serie[k], idx, anel);
            if(v == LV_CHART_POINT_NONE) continue;
            acc[k][p] += (double)v;
            cont[k][p]++;
        }
    }

    for(uint32_t k = 0; k < 5u; k++) {
        for(uint32_t i = 0; i < pts; i++) {
            saida[k][i] = (cont[k][i] == 0u)
                        ? LV_CHART_POINT_NONE
                        : (int32_t)(acc[k][i] / (double)cont[k][i]
                                    + ((k == 2u || k == 4u) ? 0.5 : 0.0));
            /* RQ (2) e FiO2 (4) arredondados, como em fillFromFile (PEN-124);
             * os outros truncam la tambem. */
        }
    }
}

/**
 * Quanto tempo a janela cobre — no botao E nas legendas dos tiles.
 *
 * Os tres saem da MESMA conta de propósito. As legendas eram calculadas por
 * fora, a partir de "60 pontos vezes o intervalo", e isso valia enquanto a
 * janela era sempre 60 amostras. Com o afastamento, elas passariam a dizer
 * "10 min" com o botao dizendo "tudo" — duas afirmacoes contraditorias sobre o
 * mesmo eixo, na mesma tela.
 */
static void refreshSpan(void)
{
    char txt[16];

    if(viewSpanIdx >= SPAN_LEVELS) {
        lv_snprintf(txt, sizeof(txt), "%s", TXT(STR_SPAN_ALL));
    }
    else {
        /* O tempo que a janela COBRE, e nao o nome do nivel (02/12/2026). O
         * primeiro nivel nunca tem menos de um ponto por amostra: com 30 ou
         * 60 s sao 60 amostras, meia hora ou uma hora, e o botao dizia
         * "10 min" enquanto o grafico pequeno da monitoracao dizia "30 min"
         * para a mesma curva. */
        uint32_t m = viewSpanSamples() * viewIntervalSec() / 60u;
        if(m < 60u)             lv_snprintf(txt, sizeof(txt), "%u %s", (unsigned)m,
                                            TXT(STR_MIN_SHORT));
        else if(m % 60u == 0u)  lv_snprintf(txt, sizeof(txt), "%u h", (unsigned)(m / 60u));
        else                    lv_snprintf(txt, sizeof(txt), "%uh%02u", (unsigned)(m / 60u),
                                            (unsigned)(m % 60u));
    }

    lv_label_set_text(lb_span, txt);
    if(lb_window)     lv_label_set_text(lb_window, txt);
    if(lb_fio2Window) lv_label_set_text(lb_fio2Window, txt);
}

static void spanEvent(lv_event_t * e)
{
    LV_UNUSED(e);

    /* Cicla e volta ao comeco. Um botao so, e nao mais/menos: sao cinco niveis
     * e o operador quase sempre quer o proximo, nao um ponto arbitrario da
     * escala. E ele DIZ o nivel em que esta, entao nao vira botao cego. */
    viewSpanIdx = (uint8_t)((viewSpanIdx + 1u) % (SPAN_LEVELS + 1u));

    /* Afastar a lente com a janela no passado embaralharia a referencia: o
     * ponto que o operador estava olhando sai do lugar porque a escala mudou
     * debaixo dele. Voltar ao agora deixa claro qual e o novo enquadramento. */
    viewBack = 0u;

    refreshSpan();
    refreshLive();
    mirrorTick(NULL);
}

/** Rotulo do botao: quanto tempo atras a janela esta. */
static void refreshLive(void)
{
    if(viewBack == 0u) {
        lv_obj_add_flag(bt_live, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_remove_flag(bt_live, LV_OBJ_FLAG_HIDDEN);

    uint32_t seg = viewBack * viewIntervalSec();   /* R16-24 */
    if(seg < 3600u)
        lv_label_set_text_fmt(lb_live, "-%u %s", (unsigned)(seg / 60u),
                              TXT(STR_MIN_SHORT));
    else
        lv_label_set_text_fmt(lb_live, "-%uh%02u", (unsigned)(seg / 3600u),
                              (unsigned)((seg / 60u) % 60u));
}

/**
 * O tile da energia, em todo disparo e nao so no modo ao vivo.
 *
 * O total nao e grandeza gravada por amostra: so a monitoracao o conhece, e so
 * do exame dela. De outro exame ele nao se reconstroi aqui, e a tela diz "--"
 * (AUD-CORE-APP-003): mostrava o total do ultimo exame visto ao vivo, e quem
 * prescreve dieta le esse numero.
 */
static void refreshEnergy(bool forca)
{
    const bool doExame = (viewExamId == 0u || viewExamId == examFlowMonitorExamId());
    if(!doExame) {
        lv_obj_add_flag(energy.chart, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(sc_energy, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(lb_energyNow, "--");
        return;
    }
    lv_obj_remove_flag(energy.chart, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(sc_energy, LV_OBJ_FLAG_HIDDEN);
    copySeries(energy.chart, energy.s1, CAL_TREND_ENERGY);

    /* O eixo da energia cresce com o exame, em degraus fixos: eixo que se
     * reajusta a cada ponto faz a curva parecer parada, porque o desenho se
     * reescala junto com o dado. Dentro de um exame o total so sobe, e o
     * degrau tambem. Ele so desce quando o total volta a zero, num exame
     * novo: antes o eixo "nunca descia", e o exame seguinte herdava o topo
     * do anterior ate reiniciar o aparelho (PEN-118). */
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
    if(topo != energyTop) {
        energyTop = topo;
        lv_chart_set_range(energy.chart, LV_CHART_AXIS_PRIMARY_Y, 0, energyTop);
        lv_scale_set_range(sc_energy, 0, energyTop);
    }
    lv_label_set_text_fmt(lb_energyNow, "%d kcal %s",
                          (int)(k + 0.5f), TXT(STR_ACCUMULATED));
    showIfChanged(&energy, &shownEnergy, calorimeterEnergyMarks(), NULL, forca);
}

static void mirrorTick(lv_timer_t * t)
{
    /* SO COM A TELA A FRENTE (R16-15, 16/10/2026). O timer e retomado ao
     * abrir (loadCalChartsScreen) e nunca era pausado ao sair: com a vista no
     * passado ou afastada, ele relia o arquivo do exame a cada 500 ms, para
     * sempre e em qualquer tela -- no alvo, uns 30 ms por vez. Achando a tela
     * escondida, ele se pausa; abrir de novo o retoma. A chamada direta da
     * abertura (t NULL) vem antes de a tela aparecer, e por isso fica de fora. */
    if(t != NULL && lv_obj_has_flag(wd_calChartsPage, LV_OBJ_FLAG_HIDDEN)) {
        lv_timer_pause(mirrorTimer);
        return;
    }

    /* Quanto dura um espelho (g_perf.charts_us, bancada 2): com a vista no
     * arquivo ele rele e soma a janela inteira. */
    const uint32_t perfInicio = perf_start();

    /* O exame que a tela seguia se desfez (PEN-127): volta ao da monitoracao,
     * e desenha tudo, como se a tela tivesse sido aberta agora. */
    const bool seguiu = segueMonitoracao();

    /* Chamado direto (abrir a tela, trocar a escala, voltar ao agora), desenha
     * sempre; pelo timer, so o que mudou. Ver showIfChanged(). */
    const bool forca = (t == NULL) || seguiu;

    refreshEnergy(forca);

    /* Do arquivo quando se esta no passado OU afastado — ver usingFile().
     *
     * O buffer ao vivo tem 60 amostras e so serve para a janela de 60 amostras.
     * Afastado, mesmo no agora, o que se quer sao horas, e horas so existem no
     * arquivo. */
    if(usingFile()) {
        /* Ha exame em disco? Monitorando sem gravar nao ha, e ai a janela sai
         * do buffer ao vivo em vez de sair vazia. Um exame salvo sem amostras
         * sai vazio mesmo: o buffer e de outro. */
        if(viewTotal() > 0u || !viewIsLive()) fillFromFile();
        else                                  fillFromLive();
        showWindowCharts(forca);
        perf_note(&g_perf.charts_us, &g_perf.charts_max_us, perf_stop_us(perfInicio));
        return;
    }

    copySeries(gases.chart, gases.s1, CAL_TREND_VO2);
    copySeries(gases.chart, gases.s2, CAL_TREND_VCO2);
    copySeries(metab.chart, metab.s1, CAL_TREND_RQ);
    copySeries(metab.chart, metab.s2, CAL_TREND_REE);
    copySeries(fio2.chart,  fio2.s1,  CAL_TREND_FIO2);

    showWindowCharts(forca);
    perf_note(&g_perf.charts_us, &g_perf.charts_max_us, perf_stop_us(perfInicio));
}

static void refreshDots(void)
{
    lv_obj_t * act = lv_tileview_get_tile_active(tileview);
    /* Indice pela LINHA desde que os tiles viraram coluna. Era pela coluna
     * (x/800) e continuava compilando depois da mudanca, devolvendo sempre
     * zero — o titulo travaria no primeiro grafico e os pontinhos nunca
     * acenderiam o certo. */
    uint32_t idx = act ? (uint32_t)(lv_obj_get_y(act) / (PLOT_H + 8)) : 0u;
    if(idx >= CAL_CHART_COUNT) idx = CAL_CHART_COUNT - 1u;

    for(uint32_t i = 0; i < CAL_CHART_COUNT; i++)
        lv_obj_set_style_bg_color(dot[i], i == idx ? COL_ACCENT : COL_BORDER, 0);

    if(tileTitle[idx]) lv_label_set_text(lb_title, tileTitle[idx]);
}

/* ----- os marcadores somem enquanto o grafico desliza (13/11/2026) -----
 *
 * POR QUE. Cada marcador de ponto e uma tarefa de desenho; com a tendencia
 * cheia sao 120 por grafico, e na troca de grafico aparecem dois: 240 por
 * quadro. Medido no kit com a tendencia cheia: alternando os graficos, o pior
 * quadro caiu de 48,8 para 35,0 ms e o deslize passou a andar a 31 quadros por
 * segundo estaveis. O marcador serve para ler o ponto com o grafico PARADO, que
 * e quando ele esta na tela.
 *
 * COMO. O tileview manda LV_EVENT_SCROLL a cada passo da rolagem, tanto do
 * arraste quanto da animacao de encaixe. SCROLL_BEGIN/END nao servem: o fim
 * chega ao soltar o dedo, com a animacao ainda andando (a primeira tentativa
 * usava os dois e os marcadores nunca sumiam, visto pelo Thiago). Os marcadores
 * somem no primeiro passo e voltam MARCADOR_VOLTA_MS depois do ultimo. */
#define MARCADOR_VOLTA_MS 150
#define MARCADOR_PX       5      /* o tamanho de buildBig() */
static lv_timer_t * marcadorTimer;
static bool marcadorEscondido;

static void marcadorTamanho(int32_t t)
{
    bigChart_t * todos[] = { &gases, &metab, &fio2, &energy };
    for(uint32_t i = 0; i < sizeof(todos) / sizeof(todos[0]); i++) {
        if(todos[i]->chart) lv_obj_set_style_size(todos[i]->chart, t, t, LV_PART_INDICATOR);
    }
}

static void marcadorVolta(lv_timer_t * t)
{
    lv_timer_pause(t);
    if(marcadorEscondido) {
        marcadorEscondido = false;
        marcadorTamanho(MARCADOR_PX);
    }
}

/* A abertura da tela posiciona o tileview no grafico pedido, e isso tambem e
 * uma rolagem: sem esta trava, abrir num grafico diferente do ultimo escondia
 * os marcadores por 150 ms sem ninguem ter deslizado, com um redesenho a mais
 * no meio do esmaecimento da pagina (revisao independente de 13/11/2026). */
static bool rolagemDaAbertura;

static void rolagemEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(rolagemDaAbertura) return;
    if(!marcadorEscondido) {
        marcadorEscondido = true;
        marcadorTamanho(0);
    }
    lv_timer_reset(marcadorTimer);
    lv_timer_resume(marcadorTimer);
}

static void tileEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    refreshDots();
}

/**
 * Arrasto horizontal = andar no tempo.
 *
 * Converte pixels em AMOSTRAS pela mesma escala do desenho: um ponto vale
 * (largura / (pontos-1)) pixels. Assim o dedo acompanha a curva — arrastar o
 * pico de VO2 ate o meio da tela o deixa no meio da tela, e nao a duas vezes a
 * distancia.
 *
 * Sentido: arrastar para a DIREITA traz o passado, como se a fita corresse sob
 * o dedo. O contrario e o que se faz numa barra de rolagem, e aqui nao ha barra
 * nenhuma — o que se manipula e o dado.
 */
/**
 * Move a janela `dx` pixels a partir de onde o arrasto comecou.
 *
 * Separada do evento para ter como exercitar a CONTA sem fabricar toque: o que
 * pode errar aqui e a conversao de pixel para amostra e o limite no comeco do
 * exame, e nenhum dos dois precisa de dedo para ser conferido.
 */
static void panBy(int32_t dx, int32_t w)
{
    uint32_t span = viewSpanSamples();
    if(w <= 0 || span < 2u) return;

    /* O passo segue o AFASTAMENTO e nao os 60 pontos: numa janela de 24 h,
     * atravessar a tela com o dedo tem de andar 24 h. Com a conta fixa nos 60,
     * o dedo andaria dez minutos e a curva mal se mexeria. */
    int32_t nova = (int32_t)dragStartBack + (dx * (int32_t)(span - 1u)) / w;
    if(nova < 0) nova = 0;

    /* Nao passa do comeco do exame: a janela para quando a amostra zero encosta
     * na borda esquerda. Deixar rolar alem mostraria tela vazia e faria pensar
     * que o exame acabou ali. */
    int32_t teto = (int32_t)viewTotal() - (int32_t)span;
    if(teto < 0) teto = 0;
    if(nova > teto) nova = teto;

    if((uint32_t)nova == viewBack) return;
    viewBack = (uint32_t)nova;

    fillFromFile();
    showWindowCharts(false);   /* a janela andou: a curva e outra, e o guardado acompanha */
    refreshLive();
}

/* UM GESTO, UM SENTIDO (14/11/2026, revisoes independentes de 13/11).
 *
 * O LVGL manda PRESSING ao objeto tocado mesmo com o tileview rolando
 * (lv_indev.c, antes do tratamento da rolagem). Sem trava, todo tremor
 * horizontal de um deslize VERTICAL (trocar de grafico) andava no tempo: com
 * exame maior que a janela, uns 12 a 14 px bastavam na janela de 10 min, e 1 ou
 * 2 px na de 24 h. O grafico saia do "ao vivo" sem o operador pedir, e
 * continuava fora ao soltar (viewBack nao volta sozinho). E cada PRESSING lia o
 * cabecalho do exame ate tres vezes, com o dedo parado ou nao.
 *
 * Agora quem passa primeiro de GESTO_LIMIAR fica com o gesto ate soltar:
 *  - horizontal: anda no tempo, e o tileview perde a rolagem ate soltar (um
 *    tremor vertical de 20 px no meio do arraste nao troca mais de grafico);
 *  - vertical, ou o tileview ja rolando: troca de grafico, e o tempo nao anda.
 * O limiar e metade do TOUCH_SCROLL_LIMIT (20 px, em que o tileview comeca a
 * rolar), para a intencao horizontal se decidir antes de a vertical rolar.
 *
 * DOIS CUIDADOS (revisao de 16/11/2026), para a trava nao atrapalhar a troca
 * de grafico, que e o gesto de todo dia:
 *  - o tempo so fica com o gesto quando a intencao horizontal e CLARA: o
 *    deslocamento de lado e pelo menos o dobro do de cima/baixo. Gesto na
 *    diagonal fica livre ate um dos dois se decidir; no empate ganha a troca
 *    de grafico, que se ve e se desfaz, e nao a saida do "ao vivo";
 *  - e so quando HA PASSADO PARA VER (exame maior que a janela, ou a vista ja
 *    no passado). Com exame curto o arraste nao anda para lugar nenhum, e
 *    tirar a rolagem do tileview so faria um deslize meio torto nao trocar de
 *    grafico. Conferido uma vez, no aperto: ler o cabecalho do exame a cada
 *    passo do dedo era parte do defeito. */
#define GESTO_LIMIAR (TOUCH_SCROLL_LIMIT / 2)
typedef enum { GESTO_LIVRE, GESTO_TEMPO, GESTO_GRAFICO } gesto_t;
static gesto_t gesto;
static int32_t dragStartY;
static int32_t dragUltimoDx;
static bool    dragHaPassado;

static void gestoTermina(void)
{
    if(gesto == GESTO_TEMPO) lv_obj_add_flag(tileview, LV_OBJ_FLAG_SCROLLABLE);
    gesto = GESTO_LIVRE;
}

static void panEvent(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ch = (lv_obj_t *)lv_event_get_target(e);
    lv_indev_t * indev = lv_indev_active();

    /* INDEV_RESET tambem solta a trava (PEN-128, B-4 da revisao de 18/11/2026):
     * o lv_indev_reset() zera o objeto apertado e manda so este evento, sem
     * PRESS_LOST; ao soltar o dedo nao sai RELEASED, e o tileview ficava sem
     * rolagem ate o proximo aperto. Hoje so o arnes da bateria chama o reset;
     * fica a porta fechada para quem o puser numa troca de tela ou num alarme. */
    if(code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST ||
       code == LV_EVENT_INDEV_RESET) {
        gestoTermina();
        return;
    }
    if(!indev) return;

    lv_point_t p;
    lv_indev_get_point(indev, &p);

    if(code == LV_EVENT_PRESSED) {
        gestoTermina();
        dragStartX    = p.x;
        dragStartY    = p.y;
        dragStartBack = viewBack;
        dragUltimoDx  = 0;
        dragHaPassado = (viewBack > 0u) || (viewTotal() > viewSpanSamples());
        return;
    }
    if(code != LV_EVENT_PRESSING) return;
    if(!dragHaPassado) return;   /* nada a mostrar: o gesto e todo do tileview */

    const int32_t dx = p.x - dragStartX;
    const int32_t dy = p.y - dragStartY;
    if(gesto == GESTO_LIVRE) {
        const int32_t ax = LV_ABS(dx), ay = LV_ABS(dy);
        if(lv_indev_get_scroll_obj(indev) != NULL || (ay >= GESTO_LIMIAR && ay >= ax)) {
            gesto = GESTO_GRAFICO;
        }
        else if(ax >= GESTO_LIMIAR && ax >= 2 * ay) {
            gesto = GESTO_TEMPO;
            lv_obj_remove_flag(tileview, LV_OBJ_FLAG_SCROLLABLE);
        }
    }
    if(gesto != GESTO_TEMPO) return;
    if(dx == dragUltimoDx) return;   /* dedo parado: nada a reler */
    dragUltimoDx = dx;

    uint32_t pts = calorimeterTrendPoints();
    int32_t  w   = lv_obj_get_content_width(ch);
    if(w <= 0 || pts < 2u) return;

    panBy(dx, w);
}

static void liveEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    viewBack = 0u;
    refreshLive();
    mirrorTick(NULL);
}

/** Faz um grafico aceitar o arrasto no tempo. */
static void attachPan(lv_obj_t * chart)
{
    /* lv_chart nasce sem CLICKABLE, e sem ela o widget nao recebe PRESSED nem
     * PRESSING — o arrasto simplesmente nao chegaria. */
    lv_obj_add_flag(chart, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(chart, panEvent, LV_EVENT_PRESSED,  NULL);
    lv_obj_add_event_cb(chart, panEvent, LV_EVENT_PRESSING, NULL);
    /* para devolver a rolagem ao tileview ao fim de um arraste no tempo */
    lv_obj_add_event_cb(chart, panEvent, LV_EVENT_RELEASED,   NULL);
    lv_obj_add_event_cb(chart, panEvent, LV_EVENT_PRESS_LOST, NULL);
    lv_obj_add_event_cb(chart, panEvent, LV_EVENT_INDEV_RESET, NULL);   /* PEN-128 */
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

    /* De quem e a curva (AUD-CORE-APP-002). A barra de status diz o paciente da
     * monitoracao, que num exame salvo nao e o da curva. Mora no rodape, na
     * faixa abaixo do grafico: o cabecalho nao tem largura para o nome ao lado
     * de "Energia acumulada" e dos botoes. */
    lb_who = lv_label_create(wd_calChartsPage);
    lv_obj_set_width(lb_who, 760);
    /* Uma linha: com altura automatica o LONG_DOT quebra em vez de cortar. O
     * texto ja vem encurtado por guiFitTail; isto e so a rede de baixo. */
    lv_obj_set_height(lb_who, lv_font_get_line_height(&lv_font_tt_14));
    lv_label_set_long_mode(lb_who, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_who, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(lb_who, COL_TEXT_SEC, 0);
    lv_obj_align(lb_who, LV_ALIGN_BOTTOM_LEFT, 12, -3);
    lv_label_set_text(lb_who, "");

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

    /* Volta ao agora. So aparece quando ha passado sendo olhado — botao que
     * some quando nao serve e melhor que botao apagado, que ocupa o mesmo
     * espaco e ainda pede para ser tocado.
     *
     * Ele tambem DIZ ONDE SE ESTA ("-12 min"), que e a informacao que falta
     * quando a curva sozinha nao distingue passado de presente. */
    bt_live = lv_button_create(wd_calChartsPage);
    lv_obj_set_size(bt_live, 132, 32);
    lv_obj_align(bt_live, LV_ALIGN_TOP_RIGHT, -140, 4);
    lv_obj_set_style_radius(bt_live, 6, 0);
    lv_obj_set_style_bg_color(bt_live, COL_ACCENT, 0);
    lv_obj_set_style_border_width(bt_live, 0, 0);
    lb_live = lv_label_create(bt_live);
    lv_obj_set_style_text_font(lb_live, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_live, COL_ON_ACCENT, 0);
    lv_obj_center(lb_live);
    lv_obj_add_event_cb(bt_live, liveEvent, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(bt_live, LV_OBJ_FLAG_HIDDEN);

    /* Afastamento. Sempre visivel, ao contrario do "ao vivo": ele nao e um
     * aviso de estado excepcional, e o enquadramento corrente — e o operador
     * precisa poder mudar de escala sem antes descobrir que da para mudar. */
    bt_span = lv_button_create(wd_calChartsPage);
    lv_obj_set_size(bt_span, 110, 32);
    lv_obj_align(bt_span, LV_ALIGN_TOP_RIGHT, -282, 4);
    lv_obj_set_style_radius(bt_span, 6, 0);
    lv_obj_set_style_bg_color(bt_span, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_span, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_span, 1, 0);
    lb_span = lv_label_create(bt_span);
    lv_obj_set_style_text_font(lb_span, &lv_font_tt_20, 0);
    lv_obj_center(lb_span);
    lv_obj_add_event_cb(bt_span, spanEvent, LV_EVENT_CLICKED, NULL);

    /* ----- tileview ----- */
    tileview = lv_tileview_create(wd_calChartsPage);
    lv_obj_set_size(tileview, 800, PLOT_H + 8);
    lv_obj_set_pos(tileview, 0, HDR_H);
    lv_obj_set_style_bg_opa(tileview, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(tileview, 0, 0);
    /* Sem barra de rolagem: quem indica que ha outra tela sao os pontinhos. */
    lv_obj_set_scrollbar_mode(tileview, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(tileview, tileEvent, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(tileview, rolagemEvent, LV_EVENT_SCROLL, NULL);
    marcadorTimer = lv_timer_create(marcadorVolta, MARCADOR_VOLTA_MS, NULL);
    lv_timer_pause(marcadorTimer);

    /* EM COLUNA, e nao em linha — mudou em 18/08/2026.
     *
     * Os quatro graficos eram trocados arrastando na HORIZONTAL, que e o mesmo
     * gesto que agora anda no tempo. Dois significados no mesmo eixo nao
     * convivem: ou o dedo troca de grandeza ou volta no tempo, e o operador nao
     * teria como escolher qual.
     *
     * A horizontal ficou com o tempo porque e onde o tempo esta: o eixo X do
     * grafico. Trocar de grandeza subiu para a vertical, e os pontinhos foram
     * do rodape para a lateral, acompanhando.
     *
     * Os do meio aceitam arraste nos dois sentidos; as pontas so para dentro. */
    lv_obj_t * t0 = lv_tileview_add_tile(tileview, 0, 0, LV_DIR_BOTTOM);
    lv_obj_t * t1 = lv_tileview_add_tile(tileview, 0, 1, LV_DIR_VER);
    lv_obj_t * t2 = lv_tileview_add_tile(tileview, 0, 2, LV_DIR_VER);
    lv_obj_t * t3 = lv_tileview_add_tile(tileview, 0, 3, LV_DIR_TOP);
    /* Sem rolagem horizontal no tileview: e o arrasto do tempo que a usa. */
    lv_obj_set_scroll_dir(tileview, LV_DIR_VER);
    lv_obj_set_style_pad_all(t0, 0, 0);
    lv_obj_set_style_pad_all(t1, 0, 0);
    lv_obj_set_style_pad_all(t2, 0, 0);
    lv_obj_set_style_pad_all(t3, 0, 0);

    /* O TEMPO ANDA ARRASTANDO EM QUALQUER PONTO DO TILE, e nao so dentro do
     * retangulo do grafico.
     *
     * A faixa da escala (46 px de numeros, a esquerda), a legenda e a margem
     * ficavam mudas ao arrasto: ali o dedo cai no tile, e o tile so rola na
     * vertical -- trocando de grafico. Quem tentasse puxar o passado por ali
     * via a tela trocar de grandeza e concluia que o arrasto nao existe.
     * Relatado por uso em 17/09/2026.
     *
     * A ENERGIA (t3) fica de fora de proposito: a curva dela e acumulada, e
     * fillFromFile() nao a reconstroi do arquivo -- arrastar ali moveria a
     * janela sem mover a curva, que e pior que nao arrastar. */
    attachPan(t0);
    attachPan(t1);
    attachPan(t2);

    /* ----- grafico 1: VO2 / VCO2 ----- */
    buildBig(&gases, t0, 100, 500, false, COL_ACCENT, COL_ACCENT_2);
    calorimeterAttachBadBandsFrom(gases.chart, viewBadGet);
    calorimeterAttachMarkerBarsFrom(gases.chart, viewMarksGet);
    attachPan(gases.chart);
    escGuarda(makeScale(t0, 100, 500, false, NULL));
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
    /* O RQ no violeta dele, como no grafico pequeno: a mesma grandeza nao
     * pode trocar de cor ao ampliar. Ver COL_CURVE_RQ. */
    /* EE na cor dele, a mesma da monitoracao: ver COL_CURVE_EE. */
    buildBig(&metab, t1, 60, 140, true, COL_CURVE_RQ, COL_CURVE_EE);
    calorimeterAttachBadBandsFrom(metab.chart, viewBadGet);
    calorimeterAttachMarkerBarsFrom(metab.chart, viewMarksGet);
    attachPan(metab.chart);
    lv_chart_set_range(metab.chart, LV_CHART_AXIS_SECONDARY_Y, 1000, 4000);

    /* Mesma razao da tela pequena: o lv_scale rotula em inteiros e a RQ tem uma
     * casa decimal, entao os rotulos sao texto. Sao 5 (9 tracos, major a cada
     * 2) e precisam cobrir 0,6..1,4 em passos de 0,2. */
    static const char * rqBigTicks[] = {"0,6", "0,8", "1,0", "1,2", "1,4", NULL};
    escGuarda(makeScale(t1, 60, 140, false, rqBigTicks));

    /* Encostada no grafico e nao na borda da tela: alinhada a direita do tile
     * sobrava um vao de ~28px entre a moldura e os numeros, e escala longe da
     * grade obriga o olho a atravessar espaco vazio para casar valor com
     * linha. align_to usa a geometria real, sem repetir a conta da largura. */
    lv_obj_t * scEE = makeScale(t1, 1000, 4000, true, NULL);
    lv_obj_align_to(scEE, metab.chart, LV_ALIGN_OUT_RIGHT_MID, 2, 0);
    escGuarda(scEE);
    legend(t1, "RQ",       COL_CURVE_RQ, SCALE_W2 + 8);
    legend(t1, "/",        COL_TEXT_TER, SCALE_W2 + 36);
    legend(t1, "EE",       COL_CURVE_EE, SCALE_W2 + 48);
    lb_kcalDayLeg = legend(t1, TXT(STR_KCAL_DAY), COL_TEXT_TER, SCALE_W2 + 78);

    /* ----- grafico 3: FiO2 com a linha dos 60% -----
     *
     * A linha e uma SEGUNDA SERIE presa em 60, e nao um desenho por cima: assim
     * ela e escalada, recortada e redesenhada pelo proprio grafico, e continua
     * no lugar certo se o eixo mudar. */
    buildBig(&fio2, t2, 20, 100, false, COL_ACCENT, COL_ALARM);
    calorimeterAttachBadBandsFrom(fio2.chart, viewBadGet);
    calorimeterAttachMarkerBarsFrom(fio2.chart, viewMarksGet);
    attachPan(fio2.chart);
    escGuarda(makeScale(t2, 20, 100, false, NULL));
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
        /* Na LATERAL, empilhados, porque a troca de grafico virou vertical: o
         * indicador tem de apontar para o eixo em que o gesto acontece, senao
         * ensina o gesto errado. */
        lv_obj_align(dot[i], LV_ALIGN_RIGHT_MID,
                     -5, (lv_coord_t)(-24 + (int)i * 16));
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

    /* As legendas de janela dos tiles saem de refreshSpan(), junto com o botao:
     * a conta de "60 pontos vezes o intervalo" que vivia aqui deixou de valer
     * quando a janela passou a ser afastavel. */

    lv_label_set_text_fmt(lb_fio2Limit, "60%% - %s", TXT(STR_FIO2_LIMIT));
    lv_label_set_text(lb_energyLeg, "kcal");   /* unidade, igual em todo idioma */
    lv_label_set_text(lb_kcalDayLeg, TXT(STR_KCAL_DAY));   /* "dia" traduz */
    refreshSpan();   /* o nivel "tudo" traduz */
    refreshDots();   /* o titulo depende de qual grafico esta visivel */
}

/* ----- ganchos de teste e captura ----- */
uint32_t calChartsViewBack(void) { return viewBack; }

void calChartsPanForTest(int32_t dxPixels)
{
    dragStartBack = viewBack;
    panBy(dxPixels, lv_obj_get_content_width(gases.chart));
}

lv_obj_t * calChartsLiveButton(void) { return bt_live; }
lv_obj_t * calChartsGasesChart(void) { return gases.chart; }
lv_obj_t * calChartsSpanButton(void) { return bt_span; }

uint16_t calChartsSpanMinutes(void)
{
    return (viewSpanIdx >= SPAN_LEVELS) ? 0u : spanMin[viewSpanIdx];
}

const uint8_t * calChartsViewBadForTest(void) { return viewBadGet(); }

const char * calChartsSpanText(int qual)
{
    lv_obj_t * l = (qual == 0) ? lb_span : (qual == 1) ? lb_window : lb_fio2Window;
    return l ? lv_label_get_text(l) : "";
}

bool calChartsMirrorRunning(void)
{
    return mirrorTimer != NULL && !lv_timer_get_paused(mirrorTimer);
}

/* Um disparo do timer, como o LVGL o faria (R16-15). */
void calChartsMirrorTickForTest(void) { mirrorTick(mirrorTimer); }

void calChartsSetSource(uint32_t examId)
{
    viewExamId = examId;
    viewBack   = 0u;   /* abre sempre no fim, que e o dado mais recente */

    /* O enquadramento inicial depende de o exame estar CORRENDO ou nao.
     *
     * Em gravacao a pergunta e "o que esta acontecendo": o detalhe de dez
     * minutos. Num exame encerrado a pergunta e "o que aconteceu": a internacao
     * inteira. Abrir um exame de quatro dias mostrando os ultimos dez minutos
     * dele — que sao o momento em que o aparelho foi desligado — nao responde
     * nada.
     *
     * Zero significa "o exame em gravacao" (ver o header), e nao "exame
     * nenhum": tratar zero como encerrado abria a tela ao vivo em "tudo" e
     * desligava o espelho do buffer, deixando os graficos parados. */
    bool encerrado = (examId != 0u && examId != examStoreRecordingId());
    viewSpanIdx = encerrado ? (uint8_t)SPAN_LEVELS : 0u;
    viewDaGravacao = (examId != 0u && examId == examStoreRecordingId());
}

/**
 * Diz de quem e a curva (AUD-CORE-APP-002, auditoria de 30/10/2026): do cabecalho
 * do exame mostrado, que e a mesma fonte das curvas; sem exame, do paciente da
 * monitoracao, que e de quem e o buffer ao vivo.
 *
 * So na abertura: o exame mostrado nao muda com a tela aberta, e este texto le
 * o armazenamento.
 */
static void refreshWho(void)
{
    char buf[EXAM_NAME_LEN + 40];
    /* Encurta o nome e deixa a data inteira (08/12/2026, nome de 49 letras). */
    if(!calResultsWhoFit(viewExam(), buf, sizeof(buf), &lv_font_tt_14, lv_obj_get_width(lb_who))) {
        guiFitTail(buf, sizeof(buf), hmbl.patient.name[0] ? hmbl.patient.name : TXT(STR_UNIDENTIFIED),
                   "", &lv_font_tt_14, lv_obj_get_width(lb_who));
    }
    lv_label_set_text(lb_who, buf);
}

/**
 * O exame que a tela seguia deixou de existir: volta ao da monitoracao (PEN-127).
 *
 * Aberta durante um "Repetir" que o MAG recusou, a tela ficava no exame
 * desfeito -- sem curva, sem energia ("--") -- enquanto a monitoracao ja tinha
 * devolvido o encerrado (a4fbea6); so sair e entrar trazia o exame de volta.
 * Agora faz o mesmo que sair e entrar faria: a fonte que o toque no grafico
 * pequeno daria (calorimeter.c, chartTapEvent), com o enquadramento dela.
 *
 * Decide UMA vez, quando a gravacao que a tela seguia deixa de ser a gravacao:
 *  - se ela e o exame da monitoracao, encerrou e ficou salva (o Finalizar, o
 *    teto de 24 h): a tela fica com ela, no enquadramento em que estava;
 *  - se nao e, foi desfeita (recusa do MAG, descarte): segue a monitoracao.
 * A tela aberta pelo Resultado (um exame salvo) nunca segue nada.
 */
static bool segueMonitoracao(void)
{
    if(!viewDaGravacao || viewExamId == examStoreRecordingId()) return false;
    const uint32_t monitor = examFlowMonitorExamId();
    viewDaGravacao = false;
    if(viewExamId == monitor) return false;

    calChartsSetSource(monitor);
    /* Um arraste no tempo em curso partia do exame desfeito: solta a trava, e o
     * resto do gesto nao anda (o proximo aperto recomeca do zero). */
    gestoTermina();
    dragHaPassado = false;
    refreshWho();
    refreshSpan();
    refreshLive();
    return true;
}

void calChartsSegueMonitoracao(void)
{
    if(tileview == NULL) return;   /* antes do calChartsInit nao ha tela */
    if(segueMonitoracao()) mirrorTick(NULL);
}

void loadCalChartsScreen(calChartTile_t tile)
{
    if(tile >= CAL_CHART_COUNT) tile = CAL_CHART_GASES;

    /* A fonte NAO se define aqui: esta funcao tambem e a entrada do guiBack(),
     * e voltar a tela tem de reencontrar o que estava nela. Quem abre diz de
     * quem e, com calChartsSetSource (AUD-CORE-APP-002). */

    /* ANIM_OFF: a tela ja entra com o fade do guiShowPage, e deslizar por cima
     * disso da a impressao de que o toque errou de destino. */
    /* (coluna 0, linha = grafico): os tiles viraram coluna. */
    gestoTermina();            /* um arraste que nao soltou nao leva a trava junto */
    rolagemDaAbertura = true;
    lv_tileview_set_tile_by_index(tileview, 0, (uint32_t)tile, LV_ANIM_OFF);
    rolagemDaAbertura = false;

    mirrorTick(NULL);          /* ja abre com o historico, nao em branco */
    lv_timer_resume(mirrorTimer);
    escFazImagens();           /* na primeira abertura; ver "Escalas como imagem" */
    refreshWho();
    refreshDots();
    refreshSpan();
    refreshLive();

    guiEnter(loadCalChartsGases);
    guiShowPage(wd_calChartsPage);
}

lv_obj_t * calChartsTitle(void) { return lb_title; }
lv_obj_t * calChartsEnergyLabel(void) { return lb_energyNow; }
lv_obj_t * calChartsWhoLabel(void) { return lb_who; }
bool calChartsViewIsLive(void) { return viewIsLive(); }

const int32_t * calChartsGasesArray(void)
{
    return lv_chart_get_y_array(gases.chart, gases.s1);
}

const int32_t * calChartsRqArray(void)
{
    return lv_chart_get_y_array(metab.chart, metab.s1);
}

int32_t calChartsEnergyScaleTop(void)
{
    return lv_scale_get_range_max_value(sc_energy);
}

void loadCalChartsGases(void)  { loadCalChartsScreen(CAL_CHART_GASES);  }
void loadCalChartsMetab(void)  { loadCalChartsScreen(CAL_CHART_METAB);  }
void loadCalChartsFiO2(void)   { loadCalChartsScreen(CAL_CHART_FIO2);   }
void loadCalChartsEnergy(void) { loadCalChartsScreen(CAL_CHART_ENERGY); }

/* Para a bateria: as escalas que viram imagem, e a imagem de cada uma. */
uint32_t   calChartsScaleCount(void)         { return escN; }
lv_obj_t * calChartsScale(uint32_t i)        { return (i < escN) ? escObj[i] : NULL; }
lv_obj_t * calChartsScaleImage(uint32_t i)   { return (i < escN) ? escImg[i] : NULL; }
lv_obj_t * calChartsTileview(void)           { return tileview; }
