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

#include "mdiTheme.h"
#include "guiNav.h"
#include "calHome.h"
#include "calCharts.h"
#include "i18n.h"
#include "predicted.h"
#include "calResults.h"
#include "lucide.h"
#include "examFlow.h"
#include "examStore.h"
#include "examList.h"
#include <math.h>
#include "calibration.h"   /* calFactorsIsMeasurable: o predicado de nao-finito do projeto */
#include <string.h>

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

/* Periodo do calorimeterTask. Estava escrito 500 em tres lugares — na criacao
 * do timer, no examFlowTick e no comentario que os ligava. */
#define CAL_TASK_MS   500

#define TREND_POINTS  60

/* Quem espelha esta serie declara vetor com CAL_TREND_POINTS_MAX. Aumentar
 * TREND_POINTS alem dele faria a tela de graficos ampliados ler fora do vetor,
 * calada — aqui isso vira erro de compilacao. Conferido por mutacao: com 100
 * aqui, a compilacao para com esta mensagem. */
_Static_assert(TREND_POINTS <= CAL_TREND_POINTS_MAX,
               "TREND_POINTS passou do teto que calCharts.c usa para dimensionar");

/* Um ponto a cada 10 s: com TREND_POINTS pontos, a janela e de 10 minutos.
 *
 * Era um ponto por tick de 500 ms, ou seja 30 s de historia — e a legenda dizia
 * "10 min", errando o eixo do tempo por vinte vezes. Trinta segundos nao servem
 * para calorimetria indireta: o criterio de estado estacionario sao 5 minutos,
 * entao a janela precisa comportar pelo menos isso para o operador ver a
 * medida assentando.
 *
 * O valor 10 s nao e arbitrario — e o mesmo SAMPLE_INTERVAL_MS com que
 * examFlowTick grava no arquivo. Assim a curva na tela e as linhas do CSV
 * falam do mesmo instante, e nao ha duas historias do mesmo exame.
 *
 * Empilha o valor instantaneo daquele instante, e nao a media dos 20 ticks.
 * Media na tela com instantaneo no arquivo faria a tela e o CSV discordarem,
 * que e exatamente o que este projeto ja pagou caro para evitar. Se um dia se
 * quiser media, tem de mudar nos DOIS lugares junto.
 *
 * ATUALIZADO EM 14/08/2026: o passo deixou de ser constante e passa a seguir
 * examFlowSampleIntervalMs(), justamente para continuar valendo o de cima com
 * o intervalo configuravel. O valor abaixo e so o ponto de partida, antes do
 * primeiro tick reavaliar. A JANELA, portanto, tambem varia: TREND_POINTS
 * pontos vezes o passo — 10 min a 10 s, 30 min a 30 s —, e por isso o rotulo
 * dela e calculado e nao escrito. */
#define TREND_STEP_DEFAULT_MS 10000u

/* Passo inicial da serie de energia acumulada.
 *
 * As outras series sao roladas a cada tick de 500 ms, entao 60 pontos cobrem
 * 30 s — janela curta, mas elas mostram valor instantaneo e o que importa e a
 * forma recente. Acumulado e outra coisa: a curva so faz sentido se cobrir o
 * exame INTEIRO, senao o comeco sai da tela e o operador ve uma reta subindo
 * sem saber de onde. Por isso esta serie decima: quando enche, joga fora um
 * ponto sim outro nao e dobra o passo. Sessenta pontos passam a cobrir sempre
 * o exame todo, com resolucao caindo pela metade a cada dobra. */
#define ENERGY_STEP_MS0 10000u
#define SCALE_W       38   /**< Faixa reservada a escala numerica do eixo Y. */
/* 70 e nao 76. Os seis pixels vao para os graficos, que sao flex-grow e
 * crescem sozinhos. Nao sai de graca: o rotulo do arco ficava em y=60 com
 * fonte de 16px, ou seja exigia os 76 — baixar a faixa sem mexer nele cortava
 * "VO2" e "VCO2" pela metade. O arco encolheu de 56 para 50 e os dois rotulos
 * subiram junto. */
#define BAND_H        70   /**< Faixa de qualidade da medida, sob os graficos. */

/** Janela da variabilidade: 5 minutos a 500 ms.
 *
 *  Nao e um numero escolhido por conveniencia de memoria. O criterio classico
 *  de estado estacionario em calorimetria indireta e CINCO MINUTOS consecutivos
 *  com coeficiente de variacao abaixo de 10% em VO2 e VCO2 — e um paciente leva
 *  minutos para acomodar, nao segundos.
 *
 *  A janela era de 30 amostras, ou seja 15 segundos, e o teste de estabilidade
 *  aceitava a partir de DUAS amostras. Com isso todo exame saia com "estavel"
 *  desde a primeira linha do CSV, inclusive no instante em que o paciente
 *  acabava de ser conectado. O proprio gerador do simulador ja contrariava o
 *  codigo real, marcando estavel so depois de tres minutos.
 *
 *  Custo: 600 amostras x 4 bytes x 2 grandezas = 4,8 KB de SRAM. */
#define VAR_WINDOW    600

/** Limite classico de estado estacionario em calorimetria indireta: com
 *  coeficiente de variacao abaixo de 10%, o REE medido e considerado confiavel. */
#define VAR_STEADY_PCT 10.0f

/* Faixas de plausibilidade fisiologica. Fora delas o sinal nao e "ruim", e
 * impossivel: RQ so pode estar entre oxidacao de gordura pura e de carboidrato
 * puro, e VO2 negativo ou zero significa sensor desconectado, nao paciente sem
 * consumo. Serve como criterio de "sinal comprometido" enquanto o MAG4 nao
 * informa estado proprio — e continua valendo depois, como segunda barreira. */
#define PLAUS_VO2_MIN    30.0f
#define PLAUS_VO2_MAX  1200.0f
#define PLAUS_RQ_MIN     0.60f
#define PLAUS_RQ_MAX     1.30f
#define PLAUS_FIO2_MIN  15.0f
#define PLAUS_FIO2_MAX 100.0f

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

/* Quanto tempo a confirmacao do marcador ainda tem de ficar na tela.
 *
 * Ela ocupa o mesmo rotulo do tempo decorrido, que calorimeterTask reescreve a
 * cada 500 ms — sem esta contagem a mensagem sumia antes de ser lida, e o
 * operador concluia que o botao nao fazia nada. */
static uint32_t markerMsgMs;
static lv_obj_t * bt_avgToggle;
static lv_obj_t * lb_avgToggle;
static lv_obj_t * ic_avgToggle;
static lv_obj_t * lb_info;
static lv_obj_t * lb_marker;
static lv_obj_t * lb_substTitle;
static lv_obj_t * lb_record;
static lv_obj_t * bt_record;
static lv_obj_t * bt_info;
static lv_obj_t * bt_marker;

static lv_obj_t * chartTop;
static lv_obj_t * chartBottom;
static lv_chart_series_t * srVO2;
static lv_chart_series_t * srVCO2;
static lv_chart_series_t * srRQ;
static lv_chart_series_t * srREE;

static lv_timer_t * calTimer;

/** Arco de variabilidade: anel, o valor no centro e a grandeza embaixo. */
typedef struct
{
    lv_obj_t * arc;
    lv_obj_t * lb_value;
    lv_obj_t * lb_name;
} varArc_t;

static varArc_t arcVO2;
static varArc_t arcVCO2;

static lv_obj_t * segBar[3];    /**< FAT, CHO, PRO — segmentos da barra. */
static lv_obj_t * segLabel[3];

/* Historico curto para o coeficiente de variacao. Circular, sem realocacao. */
static float varHistVO2[VAR_WINDOW];
static float varHistVCO2[VAR_WINDOW];
/* uint16_t e nao uint8_t: 600 nao cabe em 255, e o contador daria a volta
 * silenciosamente no meio da janela. */
static uint16_t varIdx;
static uint32_t trendSinceMs;
/** Passo com que a tendencia esta andando agora. Espelha o intervalo do exame;
 *  ver o bloco em calorimeterTask que o reavalia. */
static uint32_t trendStepMs = TREND_STEP_DEFAULT_MS;
static lv_obj_t * lb_trendWindow;   /**< Rotulo "N min" da janela do grafico. */

/* Series proprias, fora dos lv_chart da tela pequena.
 *
 * VO2/VCO2/RQ/EE moram no array do proprio grafico, porque ha um grafico
 * pequeno para cada um. FiO2 e energia nao tem grafico pequeno — so existem nas
 * telas ampliadas — entao os dados moram aqui e a tela de graficos copia, que e
 * a mesma regra de sempre: uma fonte so. */
static int32_t  trendFiO2[TREND_POINTS];
static int32_t  trendEnergy[TREND_POINTS];

/* Quais pontos da tendencia caem sobre um marcador de evento.
 *
 * Um por ponto e nao um por amostra: a barra e desenhada na grade do grafico,
 * e e la que ela precisa cair. LINEAR (indice 0 = o mais antigo, a esquerda),
 * ao contrario das series de VO2/VCO2, que o LVGL mantem circulares — para
 * desenhar, a posicao na tela e o indice deste vetor sao a mesma coisa.
 *
 * A deteccao e por DIFERENCA de examFlowMarkerCount() entre dois pontos, e nao
 * por uma flag que a tela levantaria sozinha: o marcador entra no examFlow,
 * cujo relogio de amostragem e outro timer, com o mesmo periodo mas fase
 * propria. Comparar a contagem prende a barra a amostra que de fato foi
 * marcada, sem acumular deslocamento ao longo de um exame de uma hora. */
static uint8_t  trendMark[TREND_POINTS];
static uint16_t trendMarkSeen;

/* Quais pontos da tendencia caem em trecho que NAO vale para media.
 *
 * Mesma cadencia e mesmo vetor-espelho do trendMark, pelo mesmo motivo: a
 * invalidez e uma propriedade do INSTANTE, e o instante da tela tem de ser o
 * mesmo do arquivo. Sem isto a curva desenharia uma aspiracao como se fosse
 * metabolismo, e quem olhasse a tela veria um vale que o CSV descartou. */
static uint8_t  trendBad[TREND_POINTS];

/* Marcas da serie de ENERGIA, que tem eixo proprio.
 *
 * A energia nao rola: ela acumula do indice 0 para a frente e, ao encher,
 * DECIMA — fica com um ponto sim outro nao e dobra o passo, para continuar
 * cobrindo o exame inteiro. Ou seja, o ponto 20 da energia e o ponto 20 da
 * tendencia sao instantes diferentes. Reusar trendMark aqui punha a barra num
 * lugar que nao tem nada a ver com o dado: em 18/08/2026 o grafico de energia
 * apareceu com as duas barras la na direita e a curva parando no primeiro
 * terco, e foi assim que o defeito chegou — por foto do uso. */
static uint8_t  energyMark[TREND_POINTS];
static uint16_t energyMarkSeen;
static float    energyKcal;
static uint32_t energyCount;
static uint32_t energyStepMs = ENERGY_STEP_MS0;
static uint32_t energySinceMs;
static uint16_t varCount;
static float lastCvVO2, lastCvVCO2;
static bool  signalOk = true;

static void calorimeterTask(lv_timer_t * timer);
static void calorimeterResetTrends(void);
static void refreshTrendLegend(void);
static bool valuesPlausible(void);

/* ---------------------------------------------------------------------------
 * Idade e gasto energetico predito
 * ------------------------------------------------------------------------- */

/**
 * Idade em anos a partir de hmbl.patient.dateOfBirth ("dd/mm/aaaa").
 * Zero quando a data nao foi preenchida ou nao e plausivel.
 */

/**
 * Gasto energetico predito por Harris-Benedict revisada (Roza e Shizgal, 1984).
 * Zero quando falta qualquer parcela — predito errado orienta prescricao
 * errada, e um numero inventado e pior que campo vazio.
 *
 * O predito serve de referencia, NAO de meta: e justamente por ele ser pouco
 * confiavel no paciente critico que existe a calorimetria indireta. A tela de
 * informacoes diz isso ao lado do numero.
 */
/* patientAgeYears() e predictedREE() foram para App/predicted.c: agora sao
 * seis equacoes selecionaveis, e a escolha e clinica e nao da tela. */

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

/** Anel de variabilidade, 56px. Sem o "botao" de arrastar do lv_arc: isto e
 *  indicador, nao controle — deixar o knob visivel convida a arrastar. */
static void buildVarArc(varArc_t * v, lv_obj_t * parent, const char * name, lv_coord_t x)
{
    v->arc = lv_arc_create(parent);
    lv_obj_set_size(v->arc, 50, 50);
    lv_obj_set_pos(v->arc, x + 3, 2);
    lv_arc_set_rotation(v->arc, 135);
    lv_arc_set_bg_angles(v->arc, 0, 270);
    lv_arc_set_range(v->arc, 0, 20);   /* acima de 20% a leitura ja nao importa */
    lv_arc_set_value(v->arc, 0);
    lv_obj_remove_flag(v->arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_style(v->arc, NULL, LV_PART_KNOB);
    lv_obj_set_style_arc_width(v->arc, 5, LV_PART_MAIN);
    lv_obj_set_style_arc_width(v->arc, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(v->arc, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_arc_color(v->arc, COL_ACCENT, LV_PART_INDICATOR);

    v->lb_value = lv_label_create(parent);
    lv_label_set_text(v->lb_value, "--");
    lv_obj_set_style_text_font(v->lb_value, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(v->lb_value, COL_TEXT, 0);
    /* Largura igual a do arco com texto centralizado: assim "1%" e "12%"
     * ficam ambos no meio, sem recalcular posicao a cada atualizacao. */
    lv_obj_set_width(v->lb_value, 56);
    lv_obj_set_style_text_align(v->lb_value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(v->lb_value, x, 20);

    v->lb_name = lv_label_create(parent);
    lv_label_set_text(v->lb_name, name);
    lv_obj_set_style_text_font(v->lb_name, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(v->lb_name, COL_TEXT_TER, 0);
    lv_obj_set_width(v->lb_name, 56);
    lv_obj_set_style_text_align(v->lb_name, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(v->lb_name, x, 54);
}

/* ---------------------------------------------------------------------------
 * Painel de informacoes
 *
 * O botao Info existia desenhado e sem funcao. Carrega o que a tela de
 * monitoracao nao comporta sem tirar espaco dos numeros: quem e o paciente,
 * como o exame esta indo, e quanto a medida merece confianca.
 *
 * E sobreposicao e nao tela nova de proposito — consultar isto no meio de uma
 * medida nao pode tirar as curvas da frente do operador.
 * ------------------------------------------------------------------------- */

static lv_obj_t * wd_info;
static lv_obj_t * wd_note;      /* painel da nota do marcador */
static lv_obj_t * ta_note;
static lv_obj_t * kb_note;
static lv_obj_t * lb_noteTitle;
static lv_obj_t * lb_noteHint;
static lv_obj_t * lb_noteSave;
static lv_obj_t * lb_noteSkip;
static lv_obj_t * lb_infoBody;
static lv_obj_t * lb_infoClose;
static lv_obj_t * lb_kcalDayLeg;

static void infoCloseEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_info, LV_OBJ_FLAG_HIDDEN);
}

/** Monta o texto do painel no momento da abertura. */
static void infoRefresh(void)
{
    /* 800 e nao 640: as traducoes en/es sao mais longas que o portugues, e o
     * nome do paciente sozinho pode levar 50. No pior caso o texto dava ~540,
     * e o que o lv_snprintf cortaria em silencio seria a ULTIMA linha — a que
     * diz se o sinal esta plausivel. Truncar ali e pior que gastar 160 bytes. */
    char buf[800];
    char tmp[48];

    uint16_t age = patientAgeYears();
    float    pred = predictedREE();
    uint32_t el  = examFlowElapsedSec();

    int n = 0;
    n += lv_snprintf(buf + n, sizeof(buf) - n, "%s\n%s\n", TXT(STR_INFO_PATIENT),
                     hmbl.patient.name[0] ? hmbl.patient.name
                                           : TXT(STR_INFO_NOT_ID));

    if(age) lv_snprintf(tmp, sizeof(tmp), "%u %s", (unsigned)age, TXT(STR_INFO_AGE));
    else    lv_snprintf(tmp, sizeof(tmp), "%s", TXT(STR_INFO_NO_AGE));
    n += lv_snprintf(buf + n, sizeof(buf) - n, "%s   %s   %u kg   %u cm\n\n",
                     TXT(hmbl.patient.gender == FEMALE ? STR_SEX_FEMALE :
                         hmbl.patient.gender == MALE   ? STR_SEX_MALE
                                                        : STR_SEX_UNKNOWN),
                     tmp,
                     (unsigned)hmbl.patient.weightKg, (unsigned)hmbl.patient.heightCm);

    n += lv_snprintf(buf + n, sizeof(buf) - n, "%s\n", TXT(STR_INFO_ENERGY));
    if(pred > 0.0f) {
        n += lv_snprintf(buf + n, sizeof(buf) - n,
                         "%s %d kcal/d   %s %d kcal/d   (%d%%)\n",
                         TXT(STR_INFO_MEASURED), (int)(hmbl.sensorData.REE + 0.5f),
                         TXT(STR_INFO_PREDICTED), (int)(pred + 0.5f),
                         (int)((hmbl.sensorData.REE / pred) * 100.0f + 0.5f));
        n += lv_snprintf(buf + n, sizeof(buf) - n, "%s\n\n",
                         TXT(STR_INFO_PRED_NOTE));
    }
    else {
        n += lv_snprintf(buf + n, sizeof(buf) - n, "%s %d kcal/d\n%s\n\n",
                         TXT(STR_INFO_MEASURED),
                         (int)(hmbl.sensorData.REE + 0.5f),
                         TXT(STR_INFO_PRED_MISSING));
    }

    n += lv_snprintf(buf + n, sizeof(buf) - n,
                     "%s\n%s %02u:%02u   %s %u s\n%s: %u\n\n",
                     TXT(STR_INFO_EXAM),
                     TXT(STR_INFO_ELAPSED),
                     (unsigned)(el / 60), (unsigned)(el % 60),
                     TXT(STR_INFO_INTERVAL),
                     /* Do EXAME, e nao do ajuste. Enquanto grava, o ajuste pode
                      * ja ter sido mudado para o proximo exame — mostrar ele
                      * aqui faria o painel descrever um exame que nao e este. */
                     (unsigned)(examFlowSampleIntervalMs() / 1000u),
                     TXT(STR_INFO_MARKERS),
                     (unsigned)examFlowMarkerCount());

    n += lv_snprintf(buf + n, sizeof(buf) - n,
                     "%s\n%s VO2 %d%%   VCO2 %d%%\n%s\n%s",
                     TXT(STR_INFO_QUALITY),
                     TXT(STR_INFO_VARIATION),
                     (int)(lastCvVO2 + 0.5f), (int)(lastCvVCO2 + 0.5f),
                     TXT(calorimeterIsSteady() ? STR_INFO_STEADY
                                               : STR_INFO_NOT_STEADY),
                     TXT(signalOk ? STR_INFO_SIGNAL_OK : STR_INFO_SIGNAL_BAD));

    lv_label_set_text(lb_infoBody, buf);
}

static void infoEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    infoRefresh();
    lv_obj_remove_flag(wd_info, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_info);
}

static void buildInfoPanel(void)
{
    wd_info = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_info, 560, 340);
    lv_obj_center(wd_info);
    lv_obj_remove_flag(wd_info, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_info, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_info, COL_ACCENT, 0);
    lv_obj_set_style_border_width(wd_info, 2, 0);
    lv_obj_set_style_radius(wd_info, 8, 0);
    lv_obj_set_style_pad_all(wd_info, 16, 0);
    lv_obj_add_flag(wd_info, LV_OBJ_FLAG_HIDDEN);

    lb_infoBody = lv_label_create(wd_info);
    lv_obj_set_width(lb_infoBody, 528);
    lv_label_set_long_mode(lb_infoBody, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lb_infoBody, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_infoBody, COL_TEXT, 0);
    lv_obj_align(lb_infoBody, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t * bt = lv_button_create(wd_info);
    lv_obj_set_size(bt, 140, TOUCH_MIN);
    lv_obj_align(bt, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_radius(bt, 6, 0);
    lv_obj_set_style_bg_color(bt, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt, 1, 0);
    lb_infoClose = lv_label_create(bt);
    lv_label_set_text(lb_infoClose, TXT(STR_CLOSE));
    lv_obj_set_style_text_font(lb_infoClose, &lv_font_tt_20, 0);
    lv_obj_center(lb_infoClose);
    lv_obj_add_event_cb(bt, infoCloseEvent, LV_EVENT_CLICKED, NULL);
}

#define MARKER_MSG_MS 2500
/* Falha fica mais tempo que confirmacao: quem ve "marcador registrado" ja
 * esperava, quem ve "falha ao salvar" precisa ler duas vezes. */
#define FAIL_MSG_MS   5000

/* Mensagem passageira no lugar do cronometro. Um so caminho para isso, senao
 * cada chamador escolhe sua cor e seu tempo e a tela fica incoerente. */
static void headerMsg(strId_t id, lv_color_t col, uint32_t ms)
{
    lv_label_set_text(lb_headerElapsed, TXT(id));
    lv_obj_set_style_text_color(lb_headerElapsed, col, 0);
    markerMsgMs = ms;
}

/* ----- nota do marcador -----
 *
 * O painel abre DEPOIS de o marcador ja estar registrado, nunca antes. Marcar
 * e digitar sao coisas diferentes: o marcador precisa entrar no instante em
 * que o evento acontece, e obrigar a digitar primeiro atrasaria justamente o
 * que se quer datar. Fechar sem escrever nao desfaz nada — por isso o botao
 * de sair diz "Sem nota" e nao "Cancelar".
 *
 * NAO cobre a barra superior: com o teclado aberto durante a gravacao, a barra
 * de alarme continua sendo o unico anunciador da tela, e escondê-la para pedir
 * um texto opcional contraria a IEC 60601-1-8. */
static void noteClose(void)
{
    lv_keyboard_set_textarea(kb_note, NULL);
    guiSlideOut(kb_note, 232);
    lv_obj_add_flag(wd_note, LV_OBJ_FLAG_HIDDEN);
}

static void noteSkipEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    noteClose();
}

static void noteSaveEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    const char * txt = lv_textarea_get_text(ta_note);

    /* Campo vazio nao e erro nem nota: e o mesmo que "Sem nota". Avisar aqui
     * seria repreender quem so tocou no botao errado. */
    if(!txt || txt[0] == 0) {
        noteClose();
        return;
    }

    bool ok = examFlowMarkerNote(txt);
    noteClose();

    /* O desfecho SEMPRE aparece. Sem isto, uma nota recusada por lotacao
     * sumiria sem deixar rastro, e o operador so descobriria abrindo o CSV
     * depois do exame — quando nao ha mais como reescrever. */
    if(ok) {
        headerMsg(STR_NOTE_SAVED, COL_OK, MARKER_MSG_MS);
    }
    else {
        headerMsg(examStoreNoteCount() >= EXAM_NOTE_MAX ? STR_NOTE_FULL
                                                        : STR_NOTE_FAILED,
                  COL_WARN, FAIL_MSG_MS);
    }
}

static void noteOpen(void)
{
    lv_textarea_set_text(ta_note, "");
    lv_obj_remove_flag(wd_note, LV_OBJ_FLAG_HIDDEN);
    /* O teclado sobe deslizando; o painel aparece de uma vez, no alto. Sao
     * papeis diferentes: o painel e o que se le, e texto que desliza para
     * dentro se le pior; o teclado e o que ocupa metade da tela e precisa
     * dizer de onde veio. */
    guiSlideIn(kb_note, 232);
    lv_obj_move_foreground(wd_note);
    lv_obj_move_foreground(kb_note);
    lv_keyboard_set_textarea(kb_note, ta_note);
}

/* Um so caminho para os textos do painel: usado na criacao E na retraducao.
 *
 * Escrever so na retraducao e a terceira armadilha registrada neste projeto —
 * o rotulo nasce vazio e so aparece depois que alguem troca o idioma. Escrever
 * so na criacao e o espelho dela: o painel fica no idioma em que a tela
 * nasceu. */
static void noteApplyTexts(void)
{
    lv_label_set_text(lb_noteTitle, TXT(STR_NOTE_TITLE));
    lv_label_set_text(lb_noteHint,  TXT(STR_NOTE_HINT));
    lv_label_set_text(lb_noteSave,  TXT(STR_NOTE_SAVE));
    lv_label_set_text(lb_noteSkip,  TXT(STR_NOTE_SKIP));
}

static void buildNotePanel(void)
{
    wd_note = lv_obj_create(wd_calorimeterPage);
    /* 184 e nao 176, e o preenchimento 10 e nao 14 — as duas medidas foram
     * CORRIGIDAS em 29/08/2026 depois de uso real na placa: "os botoes Sem
     * nota e Anotar estao invadindo um pouco o espaco da escrita".
     *
     * Estava invadindo por DOIS PIXELS, e a conta explica o "um pouco":
     *
     *   util = 176 - 2*14 (pad) - 2*2 (borda) = 144
     *   o campo ocupa    50..98
     *   os botoes, alinhados ao rodape, 144-48 = 96..144
     *
     * O campo e os botoes foram posicionados um por cima e outro por baixo,
     * sem ninguem conferir se as duas contas se encontravam. Com 184/10 a
     * util vira 160, os botoes caem em 112..160 e sobram 14 px de folga.
     *
     * O mesmo erro tinha um irmao na horizontal: a util era 688 e o campo tem
     * 690 — dois pixels para fora, do outro lado. Com pad 10 a util vira 696.
     *
     * ⚠ O TETO CONTINUA SENDO O TECLADO. O painel comeca por volta de y=52 e o
     * teclado em 480-232=248: com 184 ele termina em 236, doze pixels acima.
     * Nao cresca mais sem mexer no teclado junto. */
    lv_obj_set_size(wd_note, 720, 184);
    /* Encostado abaixo da barra de status, e nao centralizado: com o teclado
     * ocupando 232 px embaixo, o centro da tela ficaria atras dele.
     *
     * O 8 e medido, nao escolhido: a area util da pagina ja comeca abaixo da
     * barra de status, entao o painel nasce por volta de y=52 e termina em
     * 228 — vinte pixels acima do teclado, que comeca em 480-232=248. Com o
     * 52 que estava aqui antes, a borda de baixo do painel ficava ATRAS do
     * teclado, e os dois botoes encostavam na primeira fileira de teclas. */
    lv_obj_align(wd_note, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_remove_flag(wd_note, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_note, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_note, COL_OK, 0);
    lv_obj_set_style_border_width(wd_note, 2, 0);
    lv_obj_set_style_radius(wd_note, 8, 0);
    lv_obj_set_style_pad_all(wd_note, 10, 0);   /* ver a conta no set_size */
    lv_obj_add_flag(wd_note, LV_OBJ_FLAG_HIDDEN);

    lb_noteTitle = lv_label_create(wd_note);
    lv_obj_set_style_text_font(lb_noteTitle, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_noteTitle, COL_TEXT, 0);
    lv_obj_align(lb_noteTitle, LV_ALIGN_TOP_LEFT, 0, 0);

    lb_noteHint = lv_label_create(wd_note);
    lv_obj_set_width(lb_noteHint, 690);
    lv_label_set_long_mode(lb_noteHint, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lb_noteHint, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(lb_noteHint, COL_TEXT_SEC, 0);
    lv_obj_align(lb_noteHint, LV_ALIGN_TOP_LEFT, 0, 26);

    ta_note = lv_textarea_create(wd_note);
    lv_obj_set_size(ta_note, 690, 48);
    lv_obj_align(ta_note, LV_ALIGN_TOP_LEFT, 0, 50);
    lv_textarea_set_one_line(ta_note, true);
    /* O teto e o do arquivo, cobrado aqui: deixar digitar 200 caracteres para
     * cortar em 59 na gravacao entrega um texto pela metade sem avisar. */
    lv_textarea_set_max_length(ta_note, EXAM_NOTE_LEN - 1);
    lv_obj_set_style_text_font(ta_note, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(ta_note, COL_BG_PANEL, 0);
    lv_obj_set_style_text_color(ta_note, COL_TEXT, 0);
    lv_obj_set_style_border_color(ta_note, COL_BORDER, 0);

    /* 48 px de altura: o minimo de toque do projeto e 44. */
    lv_obj_t * bt = lv_button_create(wd_note);
    lv_obj_set_size(bt, 200, 48);
    lv_obj_align(bt, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(bt, COL_OK, 0);
    lb_noteSave = lv_label_create(bt);
    lv_obj_set_style_text_font(lb_noteSave, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_noteSave, COL_ON_OK, 0);
    lv_obj_center(lb_noteSave);
    lv_obj_add_event_cb(bt, noteSaveEvent, LV_EVENT_CLICKED, NULL);

    bt = lv_button_create(wd_note);
    lv_obj_set_size(bt, 200, 48);
    lv_obj_align(bt, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_color(bt, COL_BG_PANEL, 0);
    lb_noteSkip = lv_label_create(bt);
    lv_obj_set_style_text_font(lb_noteSkip, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_noteSkip, COL_TEXT, 0);
    lv_obj_center(lb_noteSkip);
    lv_obj_add_event_cb(bt, noteSkipEvent, LV_EVENT_CLICKED, NULL);

    kb_note = lv_keyboard_create(wd_calorimeterPage);
    lv_obj_set_size(kb_note, 800, 232);
    lv_obj_align(kb_note, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(kb_note, COL_BG_SURFACE, 0);
    lv_obj_set_style_text_font(kb_note, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(kb_note, COL_BG_PANEL, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb_note, COL_TEXT, LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb_note, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_border_width(kb_note, 1, LV_PART_ITEMS);
    lv_keyboard_set_textarea(kb_note, NULL);
    lv_obj_add_flag(kb_note, LV_OBJ_FLAG_HIDDEN);

    /* O ✓ DO TECLADO PRECISA DE DONO.
     *
     * Reportado em uso real na placa, em 29/08/2026: "ao adicionar o nome dado
     * a Nota do evento, o botao check nao funciona". Nao funcionava mesmo — o
     * kb_note nao tinha manipulador de evento NENHUM.
     *
     * O teclado do LVGL trata o ✓ mandando LV_EVENT_READY para si mesmo, e o
     * ✗ mandando LV_EVENT_CANCEL. Sem ninguem escutando, apertar ✓ nao fazia
     * nada e o operador ficava com a nota digitada e sem jeito de guardar,
     * exceto achando o botao "Anotar" atras do teclado.
     *
     * A tela de cadastro sempre ligou esses dois eventos; esta ficou de fora.
     * ✓ salva, que e o que qualquer um espera dele. */
    lv_obj_add_event_cb(kb_note, noteSaveEvent, LV_EVENT_READY,  NULL);
    lv_obj_add_event_cb(kb_note, noteSkipEvent, LV_EVENT_CANCEL, NULL);

    noteApplyTexts();
}


/* ----- acoes do rodape -----
 *
 * A tela nao decide nada sobre o exame: ela chama examFlow e volta a se
 * desenhar. Manter a regra num lugar so evita que "estamos gravando?" tenha
 * duas respostas possiveis. */
static void recordEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(examFlowState() == EXAM_RECORDING) {
        /* O retorno E lido. Zero quer dizer que a escrita do cabecalho falhou,
         * e e nela que a contagem de amostras entra: sem ela o arquivo fica
         * ilegivel. Antes o retorno era descartado e a tela navegava para a
         * listagem do mesmo jeito — o operador procurava o exame que acabara
         * de fazer, nao achava, e nao tinha como saber por que.
         *
         * Nao navega: o estado continua RECORDING, as amostras continuam
         * entrando e o botao continua sendo "Salvar / Finalizar", entao da
         * para tentar de novo quando a causa passar. */
        if(examFlowFinish() == 0) {
            headerMsg(STR_SAVE_FAIL, COL_ALARM, FAIL_MSG_MS);
            return;
        }
        /* Ao finalizar, leva ao RESULTADO e nao direto a listagem.
         *
         * Ia direto para a lista, e o REE que o operador levava era o
         * instantaneo do ultimo segundo do exame. A tela de resultado abre nos
         * melhores 5 minutos e deixa ajustar o intervalo — que e o numero que
         * vira prescricao.
         *
         * A pilha e refeita com a tela inicial na base, e nao empilhada sobre
         * esta tela. Voltar da listagem para os graficos de um exame ja
         * encerrado e beco sem saida: os botoes de la sao "Abortar" e
         * "Finalizar", e nenhum dos dois se aplica mais. */
        guiEnterRoot(loadCalHomeScreen);
        loadCalResultsScreenFor(examFlowLastExamId());
        return;
    }
    /* Idem: falhar aqui deixava um botao morto. Aperta "Iniciar gravacao", a
     * tela se redesenha identica, e nada diz que a memoria recusou. */
    if(!examFlowStartRecording()) headerMsg(STR_REC_FAIL, COL_ALARM, FAIL_MSG_MS);
    calorimeterTranslateWidgets();
}

/* Botao da esquerda: descarta durante a gravacao, sai da tela fora dela.
 *
 * Antes era so "Abortar" e a tela nao tinha saida nenhuma — entrando nela pela
 * faixa "Teste finalizado" da tela inicial, ficava-se preso: abortar nao
 * navegava e os demais botoes so mexem no exame. Fora da gravacao, "Abortar"
 * ainda era pior que inutil: oferecia descartar o que ja tinha sido salvo. */
/* Tocar no grafico pequeno abre o ampliado correspondente. E a unica entrada
 * para aquelas telas: um botao a mais no rodape tiraria largura de "Marcador
 * de evento" sem dizer nada que o proprio grafico nao diga. */
static void chartTapEvent(lv_event_t * e)
{
    loadCalChartsScreen((calChartTile_t)(uintptr_t)lv_event_get_user_data(e));
}

static void abortEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(examFlowState() == EXAM_RECORDING) examFlowAbort();
    guiEnterRoot(loadCalHomeScreen);
    loadCalHomeScreen();
}

static void markerEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    examFlowMarker();

    if(examFlowState() == EXAM_RECORDING) {
        /* Diz tambem QUANDO entra. O marcador vai para a proxima amostra, nao
         * para o instante do toque, e sem essa frase o operador olha o CSV
         * logo depois, nao encontra a marca, e conclui que o botao falhou. */
        headerMsg(STR_MARKER_NEXT, COL_ACCENT, MARKER_MSG_MS);
        /* A nota vem em seguida, com o marcador ja registrado. Nao abre quando
         * o exame ja tem o teto de notas: pedir um texto para depois recusa-lo
         * e desperdicio do tempo de quem esta ao lado do paciente. */
        if(examStoreNoteCount() < EXAM_NOTE_MAX) noteOpen();
    }
    else {
        /* Fora da gravacao nao ha o que marcar. Antes o toque era engolido em
         * silencio, que e o mesmo que estar quebrado do ponto de vista de quem
         * aperta. */
        headerMsg(STR_MARKER_NEED_REC, COL_WARN, MARKER_MSG_MS);
    }
}

/** Botao do rodape: icone a esquerda do rotulo, o par centralizado no botao.
 *  Chamar ANTES de criar o label — o flex ordena pela ordem de criacao. */
static lv_obj_t * footerIcon(lv_obj_t * btn, const lv_image_dsc_t * icon, lv_color_t color)
{
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(btn, 8, 0);
    /* A cor entra aqui e nao no dado: o A8 guarda so o alfa, entao o mesmo
     * icone serve o vermelho do abortar e a tinta sobre o botao de acento.
     * Essa tinta e COL_ON_ACCENT, e nao COL_BG_APP: ate 15/09/2026 este
     * comentario dizia "o escuro", que e verdade so no ardosia — no tema claro
     * a tinta sobre o acento e quase branca. */
    return lucideIcon(btn, icon, color);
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

    /* Ancorado a ESQUERDA, encostado na escala. Estava alinhado a direita com
     * a largura ja descontando as duas escalas — entao a folga reservada para a
     * escala da DIREITA aparecia como uma faixa vazia a esquerda, entre os
     * rotulos e a moldura. So o grafico de cima escapava, porque a largura dele
     * e sobrescrita depois. */
    lv_obj_t * ch = lv_chart_create(wrap);
    lv_obj_set_size(ch, CHART_W - 8 - (SCALE_W - 4) - (SCALE_W + 6), LV_PCT(100));
    lv_obj_align(ch, LV_ALIGN_LEFT_MID, SCALE_W - 4, 0);
    lv_chart_set_type(ch, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(ch, TREND_POINTS);
    lv_chart_set_range(ch, LV_CHART_AXIS_PRIMARY_Y, yMin, yMax);
    lv_chart_set_update_mode(ch, LV_CHART_UPDATE_MODE_SHIFT);
    calorimeterAttachMarkerBars(ch);
    calorimeterAttachBadBands(ch);
    /* 5 e nao 4, para casar com a escala.
     *
     * O LVGL espaca as linhas em h*i/(hdiv-1) e o lv_scale espaca os tracos em
     * i/(ticks-1). Com hdiv=4 e 5 tracos, a grade caia em 0/33/67/100% e os
     * rotulos em 0/50/100% — so as pontas coincidiam, e o valor do meio ficava
     * flutuando entre duas linhas. Com hdiv=5 cada traco tem a sua linha. */
    lv_chart_set_div_line_count(ch, 5, 6);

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
/* Devolve o rotulo: a maioria das legendas e simbolo (VO2, RQ, mL/min) e nao
 * precisa de ponteiro, mas "kcal/dia" tem prosa dentro e traduz. */
static lv_obj_t * chartLegend(lv_obj_t * chart, const char * txt, lv_color_t c, lv_coord_t xOfs)
{
    lv_obj_t * l = lv_label_create(chart);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, xOfs, -2);
    return l;
}

void calorimeterInit(void)
{
    /* POINT_NONE e nao zero: com zero as duas series desenhariam uma reta no
     * fundo do grafico antes de existir qualquer medida, e reta no fundo se le
     * como "medi e deu zero", que e diferente de "ainda nao medi". */
    for(uint32_t i = 0; i < TREND_POINTS; i++) trendFiO2[i] = LV_CHART_POINT_NONE;
    memset(trendMark, 0, sizeof(trendMark));
    memset(trendBad, 0, sizeof(trendBad));
    trendMarkSeen = examFlowMarkerCount();
    calorimeterResetEnergy();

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

    /* O modo, e nao o paciente. A identificacao subiu para a barra de status,
     * que aparece em todas as telas; mante-la aqui tambem punha o mesmo nome
     * duas vezes, uma embaixo da outra.
     *
     * O modo ganha o lugar porque decide QUAIS parametros a tela mostra —
     * VT/VE/RF so existem com ventilador — e ate agora so aparecia de relance
     * no texto de estado, quando nao havia exame em curso. */
    lb_headerPatient = lv_label_create(header);
    lv_obj_set_style_text_font(lb_headerPatient, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_headerPatient, COL_TEXT_SEC, 0);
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

    /* Mesmo criterio do grafico de baixo, que ficou faltando aqui: a faixa
     * cobre onde a grandeza vive, nao onde ela caberia. VO2 e VCO2 de adulto em
     * UTI ficam entre ~150 e ~350 mL/min; comecando em zero, quase metade da
     * altura era grade vazia e as duas curvas andavam coladas la em cima, onde
     * a variacao entre elas fica ilegivel.
     *
     * O preco e que valor fora de 100..400 encosta na borda. E aceitavel:
     * plausibilidade ja e vigiada a parte (PLAUS_VO2_*) e o numero exato esta
     * na celula ao lado — este grafico existe para mostrar tendencia. */
    lv_obj_t * scVO2 = NULL;
    chartTop = buildChart(chartCol, 100, 400, &scVO2);
    LV_UNUSED(scVO2);
    srVO2  = lv_chart_add_series(chartTop, COL_ACCENT,   LV_CHART_AXIS_PRIMARY_Y);
    srVCO2 = lv_chart_add_series(chartTop, COL_ACCENT_2, LV_CHART_AXIS_PRIMARY_Y);
    /* Titulo diz a grandeza, a unidade e a janela. Sem isso a curva mostra
     * forma mas nao diz de que nem de quando — e "ultimos 10 min" muda a
     * leitura tanto quanto o proprio desenho. */
    /* Em 300px nao cabe titulo mais legenda separada. Entao o titulo E a
     * legenda: cada grandeza pintada com a cor da sua propria curva. Ocupa uma
     * linha so e dispensa o bloco de amostras de cor. */
    /* So o grafico de baixo tem escala a direita (REE); o de cima nao precisa
     * reservar esse espaco e recebe a largura de volta. Os dois comecam no
     * mesmo x; o de baixo termina 44px antes, que e onde a escala do REE mora. */
    lv_obj_set_width(chartTop, CHART_W - 8 - (SCALE_W - 4));

    chartLegend(chartTop, "VO2",      COL_ACCENT,   4);
    chartLegend(chartTop, "/",        COL_TEXT_TER, 40);
    chartLegend(chartTop, "VCO2",     COL_ACCENT_2, 52);
    chartLegend(chartTop, "mL/min",   COL_TEXT_TER, 104);
    /* A janela aparece so no grafico de cima: os dois compartilham a mesma, e
     * repetir embaixo colidia com a escala da direita. */
    /* Sem texto aqui: refreshTrendLegend() escreve a janela real, que depende
     * do passo. Escrever "10 min" nesta linha foi o defeito que o comentario do
     * TREND_STEP ja registrava — rotulo fixo sobre cadencia variavel. */
    lb_trendWindow = chartLegend(chartTop, "", COL_TEXT_TER, 208);

    /* RQ (adimensional, 0..1,6) e REE (kcal/d, 0..4000) nao cabem num eixo so.
     * Forcar as duas na mesma escala — que era o que este grafico fazia —
     * produz um eixo que nao descreve nenhuma das duas. Cada uma ganha o seu:
     * RQ a esquerda, REE a direita. */
    /* Faixas escolhidas pelo que a grandeza faz, nao pelo que ela poderia
     * fazer. RQ fisiologico vai de 0,7 (gordura pura) a 1,0 (carboidrato puro);
     * 0,6 a 1,4 cobre isso com folga e ainda mostra o valor implausivel quando
     * ele aparece. Comecar em zero gastaria mais de um terco da altura numa
     * faixa onde a curva nunca entra, achatando justamente a variacao que
     * interessa ler.
     *
     * REE de UTI fica entre ~1000 e ~2500 kcal/d. O teto de 4000 deixava a
     * curva rastejando no terco de baixo. */
    lv_obj_t * scRQ = NULL;
    chartBottom = buildChart(chartCol, 60, 140, &scRQ);
    lv_chart_set_range(chartBottom, LV_CHART_AXIS_SECONDARY_Y, 0, 3000);
    srRQ  = lv_chart_add_series(chartBottom, COL_ACCENT,   LV_CHART_AXIS_PRIMARY_Y);
    srREE = lv_chart_add_series(chartBottom, COL_ACCENT_2, LV_CHART_AXIS_SECONDARY_Y);
    chartLegend(chartBottom, "RQ",       COL_ACCENT,   4);
    chartLegend(chartBottom, "/",        COL_TEXT_TER, 32);
    chartLegend(chartBottom, "EE",       COL_ACCENT_2, 44);
    lb_kcalDayLeg = chartLegend(chartBottom, TXT(STR_KCAL_DAY), COL_TEXT_TER, 74);

    /* O lv_scale rotula em inteiros e a RQ e lida com uma casa decimal, entao
     * a serie anda em centesimos e os rotulos sao texto fixo.
     *
     * Sao 5 ticks com major a cada 2 = tres rotulos, e eles precisam
     * corresponder a faixa: com 0..160 no grafico e esta lista comecando em
     * "0.0", o topo do desenho (1,6) aparecia rotulado como 0,8 e o eixo
     * mentia sobre onde a curva estava. Virgula decimal como no resto da
     * interface. */
    static const char * rqTicks[] = {"0,6", "1,0", "1,4", NULL};
    lv_scale_set_text_src(scRQ, rqTicks);

    lv_obj_t * scREE = lv_scale_create(lv_obj_get_parent(chartBottom));
    lv_scale_set_mode(scREE, LV_SCALE_MODE_VERTICAL_RIGHT);
    lv_scale_set_range(scREE, 0, 3000);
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

    buildInfoPanel();
    buildNotePanel();

    lv_obj_add_flag(chartTop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(chartTop, chartTapEvent, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)CAL_CHART_GASES);
    lv_obj_add_flag(chartBottom, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(chartBottom, chartTapEvent, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)CAL_CHART_METAB);

    /* ----- faixa de qualidade da medida -----
     *
     * Entra sob os graficos, do lado das tendencias e nao dos numeros
     * instantaneos, porque as duas coisas aqui descrevem a MEDIDA e nao o
     * paciente: quanto ela variou e de que substrato veio a energia.
     *
     * Como os dois graficos sao flex-grow, acrescentar esta faixa de altura
     * fixa faz os dois encolherem sozinhos. */
    lv_obj_t * band = lv_obj_create(chartCol);
    lv_obj_remove_flag(band, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(band, LV_PCT(100), BAND_H);
    lv_obj_set_style_bg_color(band, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(band, COL_BORDER, 0);
    lv_obj_set_style_border_width(band, 1, 0);
    lv_obj_set_style_radius(band, 6, 0);
    lv_obj_set_style_pad_all(band, 0, 0);

    buildVarArc(&arcVO2,  band, "VO2",  6);
    buildVarArc(&arcVCO2, band, "VCO2", 72);

    lb_substTitle = lv_label_create(band);
    lv_obj_set_style_text_font(lb_substTitle, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_substTitle, COL_TEXT_TER, 0);
    lv_obj_set_pos(lb_substTitle, 146, 6);

    /* Barra empilhada de tres segmentos. A largura de cada um e definida em
     * porcentagem, entao a soma preenche a barra sem calculo de pixel. */
    lv_obj_t * bar = lv_obj_create(band);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar, 190, 14);
    lv_obj_set_pos(bar, 146, 26);
    lv_obj_set_style_bg_color(bar, COL_BG_APP, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 7, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_set_style_clip_corner(bar, true, 0);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);

    /* PRO fica em cinza, nao num terceiro acento: o design system permite dois,
     * e a proteina e a fracao que o aparelho nao mede (ver abaixo). */
    const lv_color_t segColor[3] = { COL_ACCENT, COL_ACCENT_2, COL_TEXT_TER };
    for(int i = 0; i < 3; i++) {
        segBar[i] = lv_obj_create(bar);
        lv_obj_remove_flag(segBar[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_height(segBar[i], LV_PCT(100));
        lv_obj_set_style_bg_color(segBar[i], segColor[i], 0);
        lv_obj_set_style_border_width(segBar[i], 0, 0);
        lv_obj_set_style_radius(segBar[i], 0, 0);
        lv_obj_set_style_pad_all(segBar[i], 0, 0);

        segLabel[i] = lv_label_create(band);
        lv_obj_set_style_text_font(segLabel[i], &lv_font_tt_16, 0);
        lv_obj_set_style_text_color(segLabel[i], segColor[i], 0);
        lv_obj_set_pos(segLabel[i], 146 + i * 79, 46);
    }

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

    /* REE e RQ ganham linha de contexto: o numero sozinho nao decide nada.
     * 1800 kcal/dia e muito ou pouco conforme o predito do paciente, e um RQ
     * de 0,88 so significa algo contra a faixa fisiologica. */
    for(int i = 0; i < 2; i++) {
        calCell_t id = (i == 0) ? CELL_REE : CELL_RQ;
        cell[id].lb_sub = lv_label_create(cell[id].box);
        lv_obj_set_style_text_font(cell[id].lb_sub, &lv_font_tt_16, 0);
        lv_obj_set_style_text_color(cell[id].lb_sub, COL_TEXT_TER, 0);
        lv_obj_align(cell[id].lb_sub, LV_ALIGN_BOTTOM_LEFT, 10, -6);
    }
    lv_label_set_text(cell[CELL_RQ].lb_sub, TXT(STR_RQ_NORMAL));

    /* A REE e o parametro que orienta a prescricao (ERU-P01). Ganha borda de
     * acento para se destacar sem precisar de cor no numero — assim o valor
     * continua em texto primario e vermelho/ambar seguem livres para alarme. */
    lv_obj_set_style_border_color(cell[CELL_REE].box, COL_ACCENT, 0);
    lv_obj_set_style_border_width(cell[CELL_REE].box, 2, 0);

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

    /* Abortar tem contorno vermelho, nao preenchimento: descarta o exame
     * inteiro e nao deve ser o botao mais chamativo da barra. Quem domina e
     * "Salvar / Finalizar", que e a acao esperada ao fim de um teste. */
    /* As larguras cresceram ~20px em relacao ao layout so-texto para acomodar
     * o icone e o espaco entre ele e o rotulo; os X foram reajustados para
     * manter os 8px de respiro entre botoes. */
    bt_avgToggle = lv_button_create(footer);
    lv_obj_set_size(bt_avgToggle, 150, 44);
    lv_obj_align(bt_avgToggle, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_set_style_bg_color(bt_avgToggle, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_avgToggle, COL_ALARM, 0);
    lv_obj_set_style_border_width(bt_avgToggle, 1, 0);
    lv_obj_set_style_radius(bt_avgToggle, 6, 0);
    ic_avgToggle = footerIcon(bt_avgToggle, lucide_square, COL_ALARM);
    lb_avgToggle = lv_label_create(bt_avgToggle);
    lv_label_set_text(lb_avgToggle, TXT(STR_ABORT));
    lv_obj_set_style_text_font(lb_avgToggle, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_avgToggle, COL_ALARM, 0);
    lv_obj_add_event_cb(bt_avgToggle, abortEvent, LV_EVENT_CLICKED, NULL);

    bt_info = lv_button_create(footer);
    lv_obj_set_size(bt_info, 120, 44);
    lv_obj_align(bt_info, LV_ALIGN_LEFT_MID, 166, 0);
    lv_obj_set_style_bg_color(bt_info, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_info, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_info, 1, 0);
    lv_obj_set_style_radius(bt_info, 6, 0);
    footerIcon(bt_info, lucide_info, COL_TEXT);
    lb_info = lv_label_create(bt_info);
    lv_obj_set_style_text_font(lb_info, &lv_font_tt_20, 0);
    lv_obj_add_event_cb(bt_info, infoEvent, LV_EVENT_CLICKED, NULL);

    bt_marker = lv_button_create(footer);
    lv_obj_set_size(bt_marker, 230, 44);
    lv_obj_align(bt_marker, LV_ALIGN_LEFT_MID, 294, 0);
    lv_obj_set_style_bg_color(bt_marker, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_marker, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_marker, 1, 0);
    lv_obj_set_style_radius(bt_marker, 6, 0);
    footerIcon(bt_marker, lucide_flag, COL_TEXT);
    lb_marker = lv_label_create(bt_marker);
    lv_obj_set_style_text_font(lb_marker, &lv_font_tt_20, 0);
    lv_obj_add_event_cb(bt_marker, markerEvent, LV_EVENT_CLICKED, NULL);

    bt_record = lv_button_create(footer);
    lv_obj_set_size(bt_record, 260, 44);
    lv_obj_align(bt_record, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_set_style_bg_color(bt_record, COL_ACCENT, 0);
    lv_obj_set_style_radius(bt_record, 6, 0);
    footerIcon(bt_record, lucide_save, COL_ON_ACCENT);
    lb_record = lv_label_create(bt_record);
    lv_obj_set_style_text_font(lb_record, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_record, COL_ON_ACCENT, 0);
    lv_obj_add_event_cb(bt_record, recordEvent, LV_EVENT_CLICKED, NULL);

    calorimeterSetMode(MODE_VENTILATOR);
    calorimeterTranslateWidgets();

    calTimer = lv_timer_create(calorimeterTask, CAL_TASK_MS, NULL);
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
    hmbl.monitor.testMode = mode;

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
    /* O centro do cabecalho comunica ESTADO, nao modo. O modo ja aparece pelo
     * conjunto de parametros na tela (VT/VE/RF so existem com ventilador),
     * enquanto o estado nao aparece em lugar nenhum — e e ele que diz se os
     * numeros valem. Os tres estados vem do mockup Metabolix. */
    const char * txt;
    lv_color_t   col;

    if(!signalOk) {
        /* Precede o estado de gravacao: se o sinal nao presta, saber que
         * estamos coletando e irrelevante — o que importa e que o numero na
         * tela nao deve orientar conduta. Mensagem literal e acionavel. */
        txt = TXT(STR_SIGNAL_BAD);
        col = COL_ALARM;
    }
    else switch(examFlowState()) {
        case EXAM_RECORDING: txt = TXT(STR_COLLECTING);     col = COL_ACCENT;   break;
        case EXAM_FINISHED:  txt = TXT(STR_TEST_DONE);      col = COL_OK;       break;
        case EXAM_READY:     txt = TXT(STR_READY_TO_START); col = COL_TEXT_SEC; break;
        default:             txt = TXT(hmbl.monitor.testMode == MODE_VENTILATOR
                                          ? STR_MODE_VENT_HDR : STR_MODE_SPONT_HDR);
                             col = COL_TEXT_SEC;       break;
    }

    lv_label_set_text(lb_headerMode, txt);
    lv_obj_set_style_text_color(lb_headerMode, col, 0);

    /* O botao primario muda de significado com o estado: antes de gravar ele
     * inicia, durante ele finaliza. Dois botoes separados dariam ao operador a
     * chance de finalizar um exame que nunca comecou. */
    /* Tres textos, um por situacao: gravando, ja salvo, e pronto para comecar.
     * Sem o "Novo exame" o operador nao teria pista de que o botao volta a
     * funcionar depois de finalizar. */
    lv_label_set_text(lb_record,
                      TXT(examFlowState() == EXAM_RECORDING ? STR_SAVE_FINISH :
                          examFlowState() == EXAM_FINISHED  ? STR_NEW_EXAM_BTN :
                                                              STR_START_REC));

    /* Gravando, o botao da esquerda descarta e por isso e vermelho. Fora da
     * gravacao ele so sai da tela: vermelho ali sugeriria perda de dado onde
     * nao ha nenhuma. */
    bool rec = (examFlowState() == EXAM_RECORDING);
    lv_color_t abortCol = rec ? COL_ALARM : COL_TEXT_SEC;

    lv_label_set_text(lb_avgToggle, TXT(rec ? STR_ABORT : STR_HOME));
    lv_obj_set_style_text_color(lb_avgToggle, abortCol, 0);
    lv_obj_set_style_border_color(bt_avgToggle, rec ? COL_ALARM : COL_BORDER, 0);
    lv_obj_set_style_image_recolor(ic_avgToggle, abortCol, 0);

    lv_label_set_text(lb_info,       TXT(STR_INFO));
    lv_label_set_text(lb_marker,     TXT(STR_MARKER));
    lv_label_set_text(lb_substTitle, TXT(STR_SUBSTRATES));

    /* Estes dois sao escritos na criacao dos widgets e nao por nenhuma tarefa
     * periodica, entao sem reaplicar aqui ficariam no idioma em que a tela
     * nasceu. A dica do RQ traz a vantagem extra de acertar o separador
     * decimal: "normal 0,70-1,00" em portugues, "normal 0.70-1.00" em ingles. */
    lv_label_set_text(cell[CELL_RQ].lb_sub, TXT(STR_RQ_NORMAL));
    lv_label_set_text(lb_infoClose,         TXT(STR_CLOSE));
    lv_label_set_text(lb_kcalDayLeg,        TXT(STR_KCAL_DAY));
    noteApplyTexts();

    /* A janela leva "min" traduzido, entao ela tambem se refaz aqui. */
    refreshTrendLegend();
}

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

/**
 * Formata um numero no padrao brasileiro: virgula decimal e ponto como
 * separador de milhar. "2.675", "0,88", "18,9".
 *
 * Feito a mao porque o printf embarcado do LVGL nao traz %f nem locale. E
 * feito porque o equipamento e brasileiro: um REE de 2675 kcal/dia escrito
 * "2,675" para um leitor pt-BR e dois virgula seis, tres ordens de grandeza
 * de diferenca num numero que orienta prescricao.
 */
static void formatBR(char * buf, size_t n, float v, int decimals)
{
    int32_t mult = 1;
    for(int i = 0; i < decimals; i++) mult *= 10;

    bool neg = (v < 0);
    if(neg) v = -v;

    /* Arredonda uma vez so, sobre o valor ja escalado, para a parte inteira
     * acompanhar quando a fracao transborda (0,96 com 1 casa vira 1,0). */
    uint32_t scaled = (uint32_t)(v * mult + 0.5f);
    uint32_t ip = scaled / mult;
    uint32_t fp = scaled % mult;

    /* Parte inteira com ponto a cada tres casas, montada de tras para frente. */
    char ints[16];
    int k = 0;
    if(ip == 0) {
        ints[k++] = '0';
    }
    else {
        int digits = 0;
        while(ip > 0 && k < (int)sizeof(ints) - 1) {
            if(digits > 0 && digits % 3 == 0) ints[k++] = '.';
            ints[k++] = (char)('0' + (ip % 10));
            ip /= 10;
            digits++;
        }
    }

    char out[24];
    int o = 0;
    if(neg) out[o++] = '-';
    while(k > 0 && o < (int)sizeof(out) - 1) out[o++] = ints[--k];

    if(decimals > 0 && o < (int)sizeof(out) - 4) {
        out[o++] = ',';
        for(int i = decimals - 1; i >= 0; i--) {
            uint32_t d = fp;
            for(int j = 0; j < i; j++) d /= 10;
            out[o++] = (char)('0' + (d % 10));
        }
    }
    out[o] = '\0';

    lv_snprintf(buf, n, "%s", out);
}

static void setValue(calCell_t id, float v, int decimals)
{
    char buf[24];
    formatBR(buf, sizeof(buf), v, decimals);
    lv_label_set_text(cell[id].lb_value, buf);
}

/** Coeficiente de variacao (desvio padrao / media, em %) da janela. */
static float coefVariation(const float * hist, uint16_t n)
{
    if(n < 2) return 0.0f;

    float sum = 0.0f;
    for(uint16_t i = 0; i < n; i++) sum += hist[i];
    float mean = sum / n;
    if(mean <= 0.0f) return 0.0f;

    float acc = 0.0f;
    for(uint16_t i = 0; i < n; i++) {
        float d = hist[i] - mean;
        acc += d * d;
    }
    return (sqrtf(acc / n) / mean) * 100.0f;
}

static void updateVarArc(varArc_t * v, float cv)
{
    lv_arc_set_value(v->arc, (int32_t)(cv + 0.5f));

    /* Verde-azulado ate 10%: o exame esta em estado estacionario e o REE vale.
     * Acima disso vira ambar — nao e defeito do aparelho, e aviso de que o
     * paciente ainda nao estabilizou e o numero nao deve orientar prescricao. */
    lv_color_t c = (cv <= VAR_STEADY_PCT) ? COL_ACCENT : COL_WARN;
    lv_obj_set_style_arc_color(v->arc, c, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(v->lb_value, c, 0);

    char buf[12];
    formatBR(buf, sizeof(buf), cv, 0);
    lv_label_set_text_fmt(v->lb_value, "%s%%", buf);
}

/**
 * Composicao de substratos a partir do RQ nao proteico.
 *
 * RQ 0,707 = oxidacao de gordura pura; RQ 1,00 = carboidrato puro. A fracao de
 * carboidrato e a posicao do RQ medido entre os dois extremos.
 *
 * PRO fica sempre em 0: a fracao proteica exige nitrogenio urinario, que este
 * aparelho nao mede. Mostrar zero e honesto — estimar sem a coleta produziria
 * um numero que parece medido e nao e. O rotulo diz "n/d" para nao passar por
 * "o paciente nao oxida proteina", que seria falso.
 */
static void updateSubstrates(float rq)
{
    if(rq < 0.707f) rq = 0.707f;
    if(rq > 1.000f) rq = 1.000f;

    int cho = (int)(((rq - 0.707f) / (1.000f - 0.707f)) * 100.0f + 0.5f);
    int fat = 100 - cho;
    int pro = 0;

    lv_obj_set_width(segBar[0], LV_PCT(fat));
    lv_obj_set_width(segBar[1], LV_PCT(cho));
    lv_obj_set_width(segBar[2], LV_PCT(pro));

    lv_label_set_text_fmt(segLabel[0], "%s %d%%", TXT(STR_FAT), fat);
    lv_label_set_text_fmt(segLabel[1], "%s %d%%", TXT(STR_CARB), cho);
    lv_label_set_text(segLabel[2], TXT(STR_PROT_NA));
}

/** Zera as quatro series de tendencia e a de FiO2, sem tocar na de energia.
 *
 *  Chamada quando o passo muda: os pontos ja desenhados sao de outra cadencia
 *  e nao podem dividir eixo com os novos. A de energia fica de fora porque ela
 *  acumula desde o inicio do exame e tem passo proprio, que ja se adapta. */
static void calorimeterResetTrends(void)
{
    lv_chart_set_all_value(chartTop,    srVO2,  LV_CHART_POINT_NONE);
    lv_chart_set_all_value(chartTop,    srVCO2, LV_CHART_POINT_NONE);
    lv_chart_set_all_value(chartBottom, srRQ,   LV_CHART_POINT_NONE);
    lv_chart_set_all_value(chartBottom, srREE,  LV_CHART_POINT_NONE);
    for(uint32_t i = 0; i < TREND_POINTS; i++) trendFiO2[i] = LV_CHART_POINT_NONE;
    memset(trendMark, 0, sizeof(trendMark));
    memset(trendBad, 0, sizeof(trendBad));
    trendMarkSeen = examFlowMarkerCount();
}

/** Escreve a janela real do grafico: TREND_POINTS pontos vezes o passo. */
static void refreshTrendLegend(void)
{
    if(!lb_trendWindow) return;

    uint32_t minutes = (TREND_POINTS * trendStepMs) / 60000u;
    lv_label_set_text_fmt(lb_trendWindow, "%u %s",
                          (unsigned)minutes, TXT(STR_MIN_SHORT));
}

static void calorimeterTask(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    varHistVO2[varIdx]  = hmbl.sensorData.VO2;
    varHistVCO2[varIdx] = hmbl.sensorData.VCO2;
    varIdx = (uint16_t)((varIdx + 1) % VAR_WINDOW);
    if(varCount < VAR_WINDOW) varCount++;

    /* Valores implausiveis derrubam a confianca ANTES de qualquer calculo:
     * variabilidade de um sinal invalido nao significa nada. */
    bool prevOk = signalOk;
    signalOk = valuesPlausible();
    if(signalOk != prevOk) calorimeterTranslateWidgets();

    lastCvVO2  = coefVariation(varHistVO2,  varCount);
    lastCvVCO2 = coefVariation(varHistVCO2, varCount);
    updateVarArc(&arcVO2,  lastCvVO2);
    updateVarArc(&arcVCO2, lastCvVCO2);
    updateSubstrates(hmbl.sensorData.RQ);

    setValue(CELL_REE,  hmbl.sensorData.REE,  0);
    setValue(CELL_RQ,   hmbl.sensorData.RQ,   2);

    /* Aqui a cor comunica ESTADO, nao identidade do parametro — que e o uso
     * que o design system permite. RQ fora de 0,70-1,00 e achado clinico
     * (hiperventilacao, cetose, erro de coleta), entao o numero muda de cor. */
    {
        float rq = hmbl.sensorData.RQ;
        lv_color_t c = (rq >= 0.70f && rq <= 1.00f) ? COL_TEXT : COL_WARN;
        lv_obj_set_style_text_color(cell[CELL_RQ].lb_value, c, 0);
    }
    setValue(CELL_VO2,  hmbl.sensorData.VO2,  0);
    setValue(CELL_VCO2, hmbl.sensorData.VCO2, 0);

    if(hmbl.monitor.testMode == MODE_VENTILATOR) {
        setValue(CELL_S1, hmbl.sensorData.FiO2, 1);
        setValue(CELL_S2, (float)hmbl.sensorData.VT, 0);
        setValue(CELL_S3, hmbl.sensorData.VE, 1);
        setValue(CELL_S4, (float)hmbl.sensorData.FR, 0);
    }
    else {
        setValue(CELL_S1, hmbl.sensorData.FiO2,  1);
        setValue(CELL_S2, hmbl.sensorData.FeO2,  1);
        setValue(CELL_S3, hmbl.sensorData.FeCO2, 1);
    }

    if(cell[CELL_REE].lb_sub) {
        /* Harris-Benedict exige peso, altura, idade e sexo. Faltando qualquer
         * um, a linha diz que nao ha predito em vez de mostrar um numero
         * inventado: predito errado orienta prescricao errada. */
        float pred = predictedREE();
        if(pred > 0.0f)
            lv_label_set_text_fmt(cell[CELL_REE].lb_sub, "%d%% %s",
                                  (int)((hmbl.sensorData.REE / pred) * 100.0f + 0.5f),
                                  TXT(STR_PRED_PCT));
        else
            lv_label_set_text(cell[CELL_REE].lb_sub, TXT(STR_PRED_NA));
    }

    /* ----- energia acumulada ----- */
    {
        static examState_t prevState = EXAM_IDLE;
        examState_t st = examFlowState();

        /* Gravacao nova zera o acumulado. O numero e "energia DESTE exame":
         * carregar o total do exame anterior seria pior que nao ter o numero. */
        if(st == EXAM_RECORDING && prevState != EXAM_RECORDING)
            calorimeterResetEnergy();
        prevState = st;

        if(st == EXAM_RECORDING) {
            /* REE vem em kcal/dia; 86400 s no dia. */
            energyKcal += hmbl.sensorData.REE * (CAL_TASK_MS / 1000.0f) / 86400.0f;

            energySinceMs += CAL_TASK_MS;
            if(energySinceMs >= energyStepMs) {
                energySinceMs -= energyStepMs;

                if(energyCount >= TREND_POINTS) {
                    /* Decima: fica com um ponto sim outro nao e dobra o passo.
                     * A curva continua cobrindo o exame inteiro. */
                    for(uint32_t i = 0; i < TREND_POINTS / 2; i++)
                        trendEnergy[i] = trendEnergy[i * 2];
                    for(uint32_t i = TREND_POINTS / 2; i < TREND_POINTS; i++)
                        trendEnergy[i] = LV_CHART_POINT_NONE;
                    /* As marcas decimam JUNTO, e por OU e nao por copia: o
                     * ponto descartado pode ser o marcado, e uma marca que
                     * some na decimacao apagaria da tela um evento que o
                     * operador registrou. Vale a pena aceitar o erro de meio
                     * passo em vez de perder a marca. */
                    for(uint32_t i = 0; i < TREND_POINTS / 2; i++)
                        energyMark[i] = (uint8_t)(energyMark[i * 2] |
                                                  energyMark[i * 2 + 1]);
                    for(uint32_t i = TREND_POINTS / 2; i < TREND_POINTS; i++)
                        energyMark[i] = 0;
                    energyCount   = TREND_POINTS / 2;
                    energyStepMs *= 2u;
                }
                /* Trava dura, alem da decimacao acima.
                 *
                 * A decimacao ja garante que energyCount cabe, mas quando ela
                 * foi desligada de proposito para testar, isto aqui virou
                 * escrita fora do array: no PC passou disfarcado de dado
                 * estranho, no MCU seria corrupcao de memoria em cima de outra
                 * variavel. Limite de indice nao pode depender de outra parte
                 * do codigo estar certa. */
                if(energyCount < TREND_POINTS) {
                    uint16_t mc = examFlowMarkerCount();
                    energyMark[energyCount] = (mc != energyMarkSeen) ? 1u : 0u;
                    energyMarkSeen = mc;
                    trendEnergy[energyCount++] = (int32_t)energyKcal;
                }
            }
        }
    }

    /* Todas as series de tendencia avancam JUNTAS, no mesmo passo: uma que
     * andasse noutra cadencia poria pontos de instantes diferentes na mesma
     * coluna, e comparar VO2 com RQ na vertical deixaria de valer. */
    /* O passo vem do exame, nao de uma constante (decisao de 14/08/2026).
     *
     * Se ele mudou desde o ultimo avanco — o operador trocou o ajuste fora de
     * uma gravacao —, a janela e limpa antes de andar. Sem isto a mesma curva
     * guardaria pontos de 10 s ao lado de pontos de 30 s, com o eixo do tempo
     * dizendo que sao equidistantes. */
    uint32_t stepMs = examFlowSampleIntervalMs();
    if(stepMs != trendStepMs) {
        trendStepMs  = stepMs;
        trendSinceMs = 0;
        calorimeterResetTrends();
        refreshTrendLegend();
    }

    trendSinceMs += CAL_TASK_MS;
    if(trendSinceMs >= trendStepMs) {
        trendSinceMs -= trendStepMs;

        lv_chart_set_next_value(chartTop, srVO2,  (int32_t)hmbl.sensorData.VO2);
        lv_chart_set_next_value(chartTop, srVCO2, (int32_t)hmbl.sensorData.VCO2);
        lv_chart_set_next_value(chartBottom, srRQ,  (int32_t)(hmbl.sensorData.RQ * 100.0f));
        lv_chart_set_next_value(chartBottom, srREE, (int32_t)(hmbl.sensorData.REE));

        for(uint32_t i = 1; i < TREND_POINTS; i++) trendFiO2[i - 1] = trendFiO2[i];
        trendFiO2[TREND_POINTS - 1] = (int32_t)(hmbl.sensorData.FiO2 + 0.5f);

        uint16_t mc = examFlowMarkerCount();
        for(uint32_t i = 1; i < TREND_POINTS; i++) trendMark[i - 1] = trendMark[i];
        trendMark[TREND_POINTS - 1] = (mc != trendMarkSeen) ? 1u : 0u;
        trendMarkSeen = mc;

        for(uint32_t i = 1; i < TREND_POINTS; i++) trendBad[i - 1] = trendBad[i];
        trendBad[TREND_POINTS - 1] = examFlowWhyInvalid() ? 1u : 0u;
    }

    examFlowTick(CAL_TASK_MS);

    hmbl.monitor.elapsedSec++;
    /* A confirmacao do marcador tem prioridade sobre o relogio enquanto durar:
     * o tempo decorrido volta sozinho e nao se perde nada, mas a confirmacao
     * so aparece uma vez. */
    if(markerMsgMs > CAL_TASK_MS) {
        markerMsgMs -= CAL_TASK_MS;
    }
    else {
        markerMsgMs = 0;
        lv_obj_set_style_text_color(lb_headerElapsed, COL_TEXT_SEC, 0);
        /* O relogio do exame CRESCE DE FORMATO com a duracao.
         *
         * Era sempre mm:ss, e `elapsedSec` conta meios-segundos: num exame de
         * quatro dias o rotulo viraria "5760:00" — quatro digitos onde cabiam
         * dois, sem nocao de hora nem de dia, e o operador teria de dividir por
         * 60 de cabeca para saber ha quanto tempo o paciente esta sendo medido.
         *
         * Tres faixas, porque nenhuma serve as tres: abaixo de uma hora o que
         * importa sao os segundos (o exame ainda esta assentando); passando
         * dela, as horas; passando de um dia, o dia.
         *
         * O "d" nao passa pelo i18n: dia, day e dia comecam com d nos tres
         * idiomas, e um rotulo de tres caracteres que muda de largura por causa
         * do idioma desalinha o cabecalho inteiro. */
        uint32_t seg = hmbl.monitor.elapsedSec / 2u;
        if(seg < 3600u)
            lv_label_set_text_fmt(lb_headerElapsed, "%02u:%02u",
                                  (unsigned)(seg / 60u), (unsigned)(seg % 60u));
        else if(seg < 86400u)
            lv_label_set_text_fmt(lb_headerElapsed, "%u:%02u:%02u",
                                  (unsigned)(seg / 3600u),
                                  (unsigned)((seg / 60u) % 60u),
                                  (unsigned)(seg % 60u));
        else
            lv_label_set_text_fmt(lb_headerElapsed, "%ud %u:%02u",
                                  (unsigned)(seg / 86400u),
                                  (unsigned)((seg / 3600u) % 24u),
                                  (unsigned)((seg / 60u) % 60u));
    }

    /* Sem guarda de nome: o modo vale mesmo sem paciente cadastrado. A guarda
     * era do tempo em que este rotulo mostrava a identificacao. */
    lv_label_set_text(lb_headerPatient,
                      TXT(hmbl.monitor.testMode == MODE_VENTILATOR
                              ? STR_MODE_VENT_HDR : STR_MODE_SPONT_HDR));
}

/**
 * Plausibilidade dos valores recebidos. Nao julga qualidade do sinal em si —
 * julga se o numero pode existir. Fora destas faixas o problema e de conexao
 * ou de sensor, nao do paciente.
 */
static bool valuesPlausible(void)
{
    float vo2  = hmbl.sensorData.VO2;
    float rq   = hmbl.sensorData.RQ;
    float fio2 = hmbl.sensorData.FiO2;

    /* NAO-FINITO PRIMEIRO, E A ORDEM E O PONTO.
     *
     * Comparacao com NaN e SEMPRE falsa, inclusive `NaN < MIN` e `NaN > MAX`.
     * As tres checagens de faixa abaixo reprovam as duas pontas, o `if` nao
     * dispara, e a leitura era declarada PLAUSIVEL ate 06/09/2026.
     *
     * A consequencia nao era um numero feio na tela -- era ALARME QUE NAO TOCA.
     * O comparador de limites do alarms.c usa `v < min` / `v > max`, que com NaN
     * tambem sao ambos falsos: signalOk ficava true, o ALARM_TECH_SIGNAL_BAD nao
     * subia, e nenhum alarme fisiologico de VO2/VCO2/RQ/REE disparava. Perda
     * silenciosa de cobertura, com REE=nan gravado no exame.
     *
     * Este e o MESMO padrao corrigido em calibration.c e calStore.c em 05/09, e
     * que ficou aberto aqui por mais um dia: corrigir dois arquivos nao fecha o
     * defeito quando o predicado se repete num terceiro. Achado por auditoria
     * independente em 06/09/2026.
     *
     * Predicado compartilhado, e nao um isfinite() solto: o
     * calFactorsIsMeasurable() vive atras de um #error contra -ffast-math, que
     * podaria a checagem em silencio. Ver calibration.c.
     *
     * ⚠ ESTA GUARDA NAO TEM COBERTURA DE TESTE, e o registro e honesto: ela e
     * DEFESA EM PROFUNDIDADE, nao a barreira que atua. Quem barra o NaN hoje e
     * o leituraFinita() do sensors.c, na raiz -- o valor nem chega a
     * hmbl.sensorData. Medido por controle negativo em 06/09/2026: removendo
     * ESTA guarda e mantendo a da raiz, as 654 asserções continuam VERDES;
     * removendo a da raiz, 9 ficam vermelhas.
     *
     * Ela fica porque o sensors.c e o unico escritor de hmbl.sensorData HOJE.
     * No dia em que houver um segundo -- outro backend, um modo de demonstracao,
     * uma tela que escreva de volta --, esta linha e a que segura. Nao a apague
     * por parecer redundante: ela e a rede, e rede so parece inutil ate cair
     * alguem nela. */
    if(!calFactorsIsMeasurable(vo2))  return false;
    if(!calFactorsIsMeasurable(rq))   return false;
    if(!calFactorsIsMeasurable(fio2)) return false;

    if(vo2  < PLAUS_VO2_MIN  || vo2  > PLAUS_VO2_MAX)  return false;
    if(rq   < PLAUS_RQ_MIN   || rq   > PLAUS_RQ_MAX)   return false;
    if(fio2 < PLAUS_FIO2_MIN || fio2 > PLAUS_FIO2_MAX) return false;
    return true;
}

bool calorimeterSignalOk(void)
{
    return signalOk;
}

bool calorimeterIsSteady(void)
{
    if(!signalOk) return false;   /* sinal invalido nunca e "estavel" */
    /* Janela CHEIA, e nao "pelo menos duas amostras": estado estacionario e uma
     * afirmacao sobre cinco minutos de historia, e declara-lo com um segundo de
     * dados seria dizer algo que nao se sabe.
     *
     * Exige as duas grandezas dentro do limiar, porque RQ sai de VCO2/VO2 e uma
     * so estavel nao garante que o quociente esteja. */
    return varCount >= VAR_WINDOW &&
           lastCvVO2 <= VAR_STEADY_PCT && lastCvVCO2 <= VAR_STEADY_PCT;
}

void calorimeterSeedTrend(void)
{
    for(uint32_t i = 0; i < TREND_POINTS; i++) {
        float t = (float)i / (float)TREND_POINTS;
        float ramp = 0.55f + 0.45f * t;   /* sobe ate o patamar, como um teste real */
        lv_chart_set_next_value(chartTop, srVO2,  (int32_t)(hmbl.sensorData.VO2 * ramp));
        lv_chart_set_next_value(chartTop, srVCO2, (int32_t)(hmbl.sensorData.VCO2 * ramp));
        lv_chart_set_next_value(chartBottom, srRQ,  (int32_t)(hmbl.sensorData.RQ * 100.0f * (0.85f + 0.15f * t)));
        lv_chart_set_next_value(chartBottom, srREE, (int32_t)(hmbl.sensorData.REE * ramp));

        /* FiO2 junto: sem isto a tela ampliada de FiO2 abriria em branco na
         * captura, porque a 10 s por ponto uma corrida inteira de captura mal
         * empilha dois. */
        for(uint32_t j = 1; j < TREND_POINTS; j++) trendFiO2[j - 1] = trendFiO2[j];
        trendFiO2[TREND_POINTS - 1] = (int32_t)(hmbl.sensorData.FiO2 + 0.5f);
    }
}

uint32_t calorimeterTrendPoints(void)
{
    return TREND_POINTS;
}

void calorimeterResetEnergy(void)
{
    energyKcal    = 0.0f;
    energyCount   = 0;
    energyStepMs  = ENERGY_STEP_MS0;
    memset(energyMark, 0, sizeof(energyMark));
    energyMarkSeen = examFlowMarkerCount();
    energySinceMs = 0;
    for(uint32_t i = 0; i < TREND_POINTS; i++) trendEnergy[i] = LV_CHART_POINT_NONE;
}

float    calorimeterEnergyKcal(void)  { return energyKcal; }
uint32_t calorimeterEnergyCount(void) { return energyCount; }

uint32_t calorimeterTrendStart(calTrendId_t id)
{
    switch(id) {
    case CAL_TREND_VO2:  return lv_chart_get_x_start_point(chartTop,    srVO2);
    case CAL_TREND_VCO2: return lv_chart_get_x_start_point(chartTop,    srVCO2);
    case CAL_TREND_RQ:   return lv_chart_get_x_start_point(chartBottom, srRQ);
    case CAL_TREND_REE:  return lv_chart_get_x_start_point(chartBottom, srREE);
    default:             return 0;   /* series proprias sao lineares */
    }
}

/* ----- barra vertical do marcador de evento -----
 *
 * VERDE, e nao amarelo. A IEC 60601-1-8 reserva o amarelo para alarme de
 * prioridade media, e esta interface ja usa ambar em aviso tecnico: uma barra
 * amarela atravessando o grafico seria lida como alarme por quem foi treinado
 * na norma. Marcador nao e alarme — e anotacao do operador.
 *
 * Desenhada em DRAW_POST, depois das series, para a barra nao ficar por baixo
 * da curva. Nao e uma segunda serie presa a um valor, truque que esta tela usa
 * para a linha dos 60% de FiO2: aquilo resolve linha HORIZONTAL, que e funcao
 * do eixo Y. Uma barra vertical e funcao do indice do ponto, e serie nenhuma
 * expressa isso. */
static void markerBarsEvent(lv_event_t * e)
{
    lv_obj_t * chart = (lv_obj_t *)lv_event_get_target(e);
    lv_layer_t * layer = lv_event_get_layer(e);
    if(!layer) return;

    /* Uma FUNCAO e nao um ponteiro fixo, porque a fonte das marcas pode mudar
     * enquanto a tela esta aberta.
     *
     * Qual vetor vale depende do eixo do grafico — a energia acumula e decima,
     * as demais rolam — e, desde o arrasto no tempo, tambem de ONDE a janela
     * esta: parada no passado, as marcas saem do arquivo e nao do buffer ao
     * vivo. Ponteiro amarrado na criacao nao acompanha isso. */
    const uint8_t * (*fonte)(void) = (const uint8_t * (*)(void))lv_event_get_user_data(e);
    const uint8_t * marcas = fonte ? fonte() : trendMark;
    if(!marcas) return;

    lv_area_t co;
    lv_obj_get_content_coords(chart, &co);
    int32_t w = lv_area_get_width(&co);
    if(w <= 0) return;

    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.color = COL_OK;
    dsc.width = 2;
    /* Translucida de proposito: a barra atravessa a curva inteira, e opaca ela
     * apagaria o ponto do dado justamente no instante que interessa ver. */
    dsc.opa   = LV_OPA_60;

    for(uint32_t i = 0; i < TREND_POINTS; i++) {
        if(!marcas[i]) continue;
        int32_t x = co.x1 + (w * (int32_t)i) / (int32_t)(TREND_POINTS - 1);
        dsc.p1.x = x;
        dsc.p1.y = co.y1;
        dsc.p2.x = x;
        dsc.p2.y = co.y2;
        lv_draw_line(layer, &dsc);
    }
}

/* ----- faixa dos trechos que nao valem -----
 *
 * NEUTRA, e nao vermelha nem ambar: as duas sao cores de alarme pela
 * IEC 60601-1-8, e trecho invalido nao e alarme — e um pedaco da curva que o
 * calculo ignorou. Uma lavagem cinza diz "isto aqui nao conta" sem competir com
 * o anunciador.
 *
 * Desenha o TRECHO INTEIRO e nao ponto a ponto: o operador precisa ver a
 * duracao da aspiracao, e vinte marquinhas soltas nao somam a ideia de periodo.
 */
static void badBandsEvent(lv_event_t * e)
{
    lv_obj_t * chart = (lv_obj_t *)lv_event_get_target(e);
    lv_layer_t * layer = lv_event_get_layer(e);
    if(!layer) return;

    const uint8_t * (*fonte)(void) = (const uint8_t * (*)(void))lv_event_get_user_data(e);
    const uint8_t * bad = fonte ? fonte() : trendBad;
    if(!bad) return;

    lv_area_t co;
    lv_obj_get_content_coords(chart, &co);
    int32_t w = lv_area_get_width(&co);
    if(w <= 0) return;

    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = COL_TEXT_TER;
    dsc.bg_opa   = LV_OPA_20;
    dsc.border_width = 0;
    dsc.radius = 0;

    uint32_t i = 0;
    while(i < TREND_POINTS) {
        if(!bad[i]) { i++; continue; }

        uint32_t ini = i;
        while(i < TREND_POINTS && bad[i]) i++;

        /* Meio passo para cada lado: a faixa cobre a vizinhanca dos pontos
         * invalidos e nao so os centros deles, senao um trecho de um ponto so
         * sairia como um risco de largura zero. */
        int32_t passo = w / (int32_t)(TREND_POINTS - 1u);
        int32_t x1 = co.x1 + (w * (int32_t)ini) / (int32_t)(TREND_POINTS - 1u) - passo / 2;
        int32_t x2 = co.x1 + (w * (int32_t)(i - 1u)) / (int32_t)(TREND_POINTS - 1u) + passo / 2;
        if(x1 < co.x1) x1 = co.x1;
        if(x2 > co.x2) x2 = co.x2;

        lv_area_t faixa = { x1, co.y1, x2, co.y2 };
        lv_draw_rect(layer, &dsc, &faixa);
    }
}

void calorimeterAttachBadBandsFrom(lv_obj_t * chart,
                                   const uint8_t * (*fonte)(void))
{
    /* DRAW_MAIN_END e nao POST: a faixa fica ATRAS da curva. Por cima, ela
     * lavaria justamente o dado que o operador quer inspecionar para entender
     * o que aconteceu ali. */
    lv_obj_add_event_cb(chart, badBandsEvent, LV_EVENT_DRAW_MAIN_END,
                        (void *)fonte);
}

static const uint8_t * trendMarksGet(void)  { return trendMark; }
static const uint8_t * energyMarksGet(void) { return energyMark; }
static const uint8_t * trendBadGet(void)    { return trendBad; }

void calorimeterAttachBadBands(lv_obj_t * chart)
{
    calorimeterAttachBadBandsFrom(chart, trendBadGet);
}

void calorimeterAttachMarkerBarsFrom(lv_obj_t * chart,
                                     const uint8_t * (*fonte)(void))
{
    lv_obj_add_event_cb(chart, markerBarsEvent, LV_EVENT_DRAW_POST_END,
                        (void *)fonte);
}

void calorimeterAttachMarkerBars(lv_obj_t * chart)
{
    calorimeterAttachMarkerBarsFrom(chart, trendMarksGet);
}

void calorimeterAttachEnergyMarkerBars(lv_obj_t * chart)
{
    calorimeterAttachMarkerBarsFrom(chart, energyMarksGet);
}

const uint8_t * calorimeterTrendMarks(void)
{
    return trendMark;
}

const uint8_t * calorimeterTrendBad(void)
{
    return trendBad;
}

const int32_t * calorimeterTrendData(calTrendId_t id)
{
    switch(id) {
    case CAL_TREND_FIO2:   return trendFiO2;
    case CAL_TREND_ENERGY: return trendEnergy;
    case CAL_TREND_VO2:  return lv_chart_get_y_array(chartTop,    srVO2);
    case CAL_TREND_VCO2: return lv_chart_get_y_array(chartTop,    srVCO2);
    case CAL_TREND_RQ:   return lv_chart_get_y_array(chartBottom, srRQ);
    case CAL_TREND_REE:  return lv_chart_get_y_array(chartBottom, srREE);
    default:             return NULL;
    }
}

lv_obj_t * calorimeterHeaderMsg(void)   { return lb_headerElapsed; }
lv_obj_t * calorimeterRecordButton(void)
{
    return bt_record;
}

void calorimeterTaskForTest(void) { calorimeterTask(NULL); }

uint16_t calorimeterVarCount(void)  { return varCount; }
uint16_t calorimeterVarWindow(void) { return VAR_WINDOW; }

lv_obj_t * calorimeterMarkerButton(void) { return bt_marker; }
lv_obj_t * calorimeterInfoButton(void) { return bt_info; }
lv_obj_t * calorimeterInfoPanel(void)  { return wd_info; }

/* Para o teste olhar o WIDGET e nao so o modelo: um caso que confere apenas
 * examFlowMarkerCount() passa verde com o painel da nota nunca abrindo. */
lv_obj_t * calorimeterNotePanel(void)     { return wd_note; }
lv_obj_t * calorimeterNoteTextarea(void)  { return ta_note; }
lv_obj_t * calorimeterNoteKeyboard(void)  { return kb_note; }

void loadCalorimeterScreen(void)
{
    if(wd_info) lv_obj_add_flag(wd_info, LV_OBJ_FLAG_HIDDEN);
    /* O painel da nota fecha pelo mesmo motivo do de Info, e com um agravante:
     * ele vem acompanhado de um teclado de 232 px. Sair da tela com ele aberto
     * e voltar deixaria metade da monitoracao coberta por um pedido de texto
     * que ninguem mais lembra ter comecado. */
    if(wd_note) noteClose();
    guiEnter(loadCalorimeterScreen);
    guiShowPage(wd_calorimeterPage);
    lv_timer_resume(calTimer);
    /* Sem isto o cabecalho e o botao ficam com o texto do momento da
     * inicializacao: a tela abria em EXAM_READY dizendo "Modo Espontaneo" e o
     * operador nao tinha como saber em que estado estava. */
    calorimeterTranslateWidgets();
    calorimeterTask(NULL);
}
