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
#include "mag.h"           /* magPodeIniciar: o MAG ainda zera? */
#include "examStore.h"
#include "examList.h"
#include <math.h>
#include "calibration.h"   /* calFactorsIsMeasurable: o predicado de nao-finito do projeto */
#include "alarms.h"        /* alarmsHighest: quem divide a barra com o modo */
#include "examDaily.h"     /* o resumo diario do botao Info */
#include "sensors.h"       /* sensorsReadingCurrent: ha medida de agora? (R16-02) */
#include "substrates.h"    /* a composicao da energia, com e sem nitrogenio (D-20) */
#include "nitroPanel.h"    /* o painel do nitrogenio urinario (D-20) */
#include "calAlarms.h"     /* os limites, alcancaveis gravando (decisao 4) */
#include <string.h>
#include "perf_measure.h"   /* a duracao do tique, para a bancada 2 */

/* POR ULTIMO: daqui para baixo, regravar o mesmo texto ou a mesma cor nao pede
 * desenho. Ver guiSame.h (bancada 2, 11/11/2026). */
#include "guiSame.h"

/* Geometria. A StatusBar ocupa os 40px do topo; sobram 440.
 *
 * O arranjo e o do desenho do William, em
 * HM_BL/Docs/desenho-william/02-monitoracao-painel.jpg: os dois graficos a
 * esquerda, uma coluna de numeros a direita do alto ao pe, e a linha de
 * identificacao do paciente ocupando SO a largura dos graficos — a coluna da
 * direita comeca colada no topo da area util.
 *
 * O RODAPE DEIXOU DE EXISTIR. Os dois botoes de acao (marcar evento e gravar)
 * foram para o pe da coluna direita; os dois de navegacao (inicio/abortar e
 * info) subiram para a BARRA DE STATUS, por decisao do Thiago em 17/09/2026.
 * A barra aparece em todas as telas, entao botao dela tem de dizer a qual
 * pagina pertence — ver guiRegisterChrome, no fim de calorimeterInit.
 *
 * Os 48px do rodape e os 34 do cabecalho voltaram para os graficos e para os
 * cartoes: o grafico de cima era 145px de altura e agora e 191. */
#define CAL_Y0        40
#define CAL_H         440
/* 38 desde 22/09/2026. Era 58, pela medida do desenho do William (o bloco do
 * paciente comeca em y=62 nos dois desenhos). Pedido da revisao de 22/09: a
 * tela e lida a 1,5 m num painel de 7", e de longe o que se le e o grafico;
 * sexo, idade, altura e peso so interessam de perto. Os 20 px foram para os
 * dois graficos. Rotulo em 12 px, valor em 16, e as pilulas da vista larga
 * (36 px) continuam cabendo na linha. */
#define PAT_H         38    /**< Linha paciente/sexo/idade/altura/peso.        */
/* 440 e nao 452: e onde a coluna da direita comeca NO DESENHO, medido com
 * tools/fidelidade-desenho.py. Com 452 a medida acusava 16 px de desvio. */
#define CHART_W       440   /**< Coluna esquerda: os dois graficos.            */
#define CHART_H       (CAL_H - PAT_H)                 /* 402 */
#define PANEL_W       (800 - CHART_W)                 /* 348 */

/* As seis faixas da coluna direita. Somam 412; com os cinco vaos de 4px e os
 * 4px de recuo em cima e embaixo fecham exatamente os 440 da area util. A
 * conta esta aqui porque uma faixa a mais sem tirar de outra nao estoura nada
 * visivel — ela simplesmente empurra a ultima para fora da tela, calada. */
#define PROW0_H        24   /**< estado do exame e cronometro                  */
#define PROW1_H       122   /**< REE e RQ                                      */
#define PROW2_H        86   /**< VO2 e VCO2                                    */
#define PROW3_H        66   /**< os quatro arcos                               */
#define PROW4_H        64   /**< FiO2/VT/VE/RF, ou FiO2/FeO2/FeCO2             */
#define PROW5_H        50   /**< marcar evento e gravar                        */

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
/* 32 desde 22/09/2026 (era 38). Os numeros das escalas foram de 20 para 12 px,
 * a pedido — "minimizar bastante, para dar mais espaco para o grafico, mais no
 * estilo do William" —, e a faixa encolheu junto: os 6 px de cada lado voltam
 * para a curva. 28 cortava o primeiro algarismo de "500", "300" e "100" na
 * escala da esquerda (visto na captura, ampliada). So nos graficos da
 * monitoracao; no ampliado a escala continua em 20, porque la o grafico ja tem
 * a tela toda. */
#define SCALE_W       32   /**< Faixa reservada a escala numerica do eixo Y. */
#define SCALE_FONT    (&lv_font_tt_12)
/* A faixa de qualidade sob os graficos (BAND_H, 70px) saiu em 17/09/2026: os
 * dois arcos de variabilidade e a barra empilhada dos substratos passaram para
 * a fileira de arcos da coluna direita, que e onde o desenho do William os
 * poe. Quem procurar o histerico dela: era um painel com dois arcos de 50px e
 * uma barra de tres segmentos com rotulo proprio. */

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
 *  coeficiente de variacao abaixo de 10%, o REE medido e considerado confiavel.
 *  O valor mora em app.h desde 16/10/2026, porque a tela de resultado passou a
 *  usar a mesma regra (D-11). */
#define VAR_STEADY_PCT APP_STEADY_CV_PCT
/* CV "sem dado" (R-5, 08/10/2026). Zero e um CV legitimo, e o melhor que ha:
 * devolve-lo quando a janela esta vazia, ou quando a media e de quem nao tem
 * paciente, punha "0 %" em verde na tela, que se le como estado estacionario.
 * O sentinela e negativo porque nenhum CV de verdade e. */
#define CV_NO_DATA    (-1.0f)
#define VAR_MEAN_MIN   1.0f    /* mL/min: abaixo disso nao ha consumo a variar */
#define CV_SHOW_MAX  999.0f    /* teto do que vai para a tela e para o inteiro */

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

/* Onde cada um desses tres mora, depois de 17/09/2026:
 *
 * - lb_barMode  vai para a BARRA DE STATUS, no lugar onde o desenho do William
 *               escreve "Modo ventilador".
 * - lb_state    fica na coluna da direita, na faixa fina do topo. E o rotulo
 *               que diz se os numeros valem ("Coletando", "SINAL RUIM").
 * - lb_elapsed  ao lado dele, a direita.
 *
 * Os NOMES mudaram junto: ate esta data lb_headerPatient guardava o MODO (a
 * identificacao ja tinha subido para a barra em agosto) e lb_headerMode
 * guardava o ESTADO. Com o modo indo para a barra e o estado ficando na
 * pagina, os dois nomes passariam a apontar para o lugar errado ao mesmo
 * tempo — e o comentario que explicava a troca ja tinha sido escrito uma vez. */
static lv_obj_t * lb_barMode;
static lv_obj_t * lb_state;
static lv_obj_t * lb_elapsed;

/* Linha de identificacao: cinco pares rotulo/valor, nesta ordem. */
enum { PAT_NAME, PAT_SEX, PAT_AGE, PAT_HEIGHT, PAT_WEIGHT, PAT_FIELDS };

static lv_obj_t * lb_patTag[PAT_FIELDS];
static lv_obj_t * lb_patVal[PAT_FIELDS];

/* O rotulo de cada campo, na ordem do enum. "Sexo" reaproveita a string da
 * tela de cadastro de proposito: o desenho do William escreve "Genero", e o
 * mesmo campo com dois nomes diferentes em duas telas do mesmo aparelho e pior
 * que divergir do desenho. */
static const strId_t patTagId[PAT_FIELDS] = {
    STR_HDR_PATIENT, STR_SEX, STR_HDR_AGE, STR_HDR_HEIGHT, STR_HDR_WEIGHT
};

/* Quanto tempo a confirmacao do marcador ainda tem de ficar na tela.
 *
 * Ela ocupa o mesmo rotulo do tempo decorrido, que calorimeterTask reescreve a
 * cada 500 ms — sem esta contagem a mensagem sumia antes de ser lida, e o
 * operador concluia que o botao nao fazia nada. */
static uint32_t markerMsgMs;
static lv_obj_t * bt_avgToggle;   /**< Inicio / Abortar, na barra de status. */
static lv_obj_t * ic_avgHome;     /**< Glifo de casa (fonte).                 */
static lv_obj_t * ic_avgToggle;   /**< Imagem de parar (lucide).              */
static lv_obj_t * bt_info;        /**< Info, tambem na barra de status.       */
static lv_obj_t * lb_marker;
static lv_obj_t * lb_record;
static lv_obj_t * bt_record;
static lv_obj_t * bt_marker;

/* Trava do toque duplo no botao de gravar (R16-22, decisao D-17): a funcao
 * que o botao tinha no ultimo redesenho (-1 = tela recem-aberta), e quando
 * ela trocou. */
#define RECORD_LOCK_MS 1000u
static int      recordFuncao = -1;
static uint32_t recordMudouEm;
static bool     recordTravado;

static lv_obj_t * chartGas;
static lv_obj_t * chartMetab;
static lv_chart_series_t * srVO2;
static lv_chart_series_t * srVCO2;
static lv_chart_series_t * srRQ;
static lv_chart_series_t * srREE;

static lv_timer_t * calTimer;

/** Arco de variabilidade: anel, o valor no centro e a grandeza embaixo. */
typedef struct
{
    lv_obj_t * cel;        /**< a celula inteira: o alvo de toque do PROT */
    lv_obj_t * arc;
    lv_obj_t * lb_value;
    lv_obj_t * lb_name;
} varArc_t;

static varArc_t arcVO2;
static varArc_t arcVCO2;
/* Os substratos eram uma barra empilhada de tres segmentos (FAT, CHO, PRO).
 * Viraram arcos do mesmo tipo dos de variabilidade. Em 17/09/2026 ficaram so
 * DOIS, porque o aparelho nao mede oxidacao proteica sozinho; desde a D-20 do
 * Thiago (27/10/2026) sao TRES: o PROT sai do nitrogenio urinario de 24 h,
 * digitado pelo operador tocando no proprio arco. Sem ele, o PROT mostra "--"
 * e GORD e CARB continuam somando 100 %. */
static varArc_t arcFat;
static varArc_t arcCho;
static varArc_t arcProt;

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
/* DOUBLE, e nao float (24/09/2026, R4-03 da segunda revisao).
 *
 * Cada tique soma REE x 0,5 s, uns 0,007 kcal, a um total que em dias chega a
 * milhares. Em float32 a parcela fica perto do passo da mantissa do total, e o
 * arredondamento de cada soma acumula: medido em simulacao, -1,3 % a +0,7 % em
 * 4 a 10 dias, sem nada errado no REE. Em double o mesmo erro fica abaixo de
 * 1e-9. O custo no M33, que so tem FPU simples, e uma soma e uma multiplicacao
 * em software a cada 500 ms. */
static double   energyKcal;
static uint32_t energyCount;
static uint32_t energyStepMs = ENERGY_STEP_MS0;
static uint32_t energySinceMs;
static uint16_t varCount;
static float lastCvVO2 = CV_NO_DATA, lastCvVCO2 = CV_NO_DATA;
static bool  signalOk = true;

/* ----- a vista larga (desenho 01-monitoracao-larga) -----
 *
 * NAO e outra tela: e o MESMO conjunto de graficos e numeros com a coluna da
 * direita recolhida. Tela separada exigiria graficos duplicados — duas copias
 * de cada serie para manter iguais, que e a situacao que a regra "uma fonte
 * so" existe para evitar. Aqui os mesmos objetos mudam de largura. */
static bool       s_wide;
static lv_obj_t * wd_patRow;
static lv_obj_t * wd_chartCol;
static lv_obj_t * wd_panelCol;
static lv_obj_t * wd_strip;       /* estado + cronometro; muda de pai na larga */
static lv_obj_t * scVO2R;         /* escala da direita do grafico de cima, so na larga */
static lv_obj_t * pillREE;
static lv_obj_t * pillRQ;
static lv_obj_t * lb_pillREE;
static lv_obj_t * lb_pillRQ;
static lv_obj_t * dot_record;     /* ponto vermelho de "gravar", fora da gravacao */
static lv_obj_t * ic_record;      /* disquete de "finalizar", durante */

static void calorimeterTask(lv_timer_t * timer);
static void calorimeterStep(uint32_t dtMs, bool tela);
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

/**
 * Reempilha uma celula para caber em faixa baixa: rotulo em cima a esquerda,
 * valor a direita logo abaixo, unidade no rodape a direita.
 *
 * O arranjo padrao do buildCell centraliza o valor na vertical e poe a unidade
 * no canto inferior direito — os dois ALINHADOS A DIREITA. Isso so funciona
 * com cartao alto: com os 86px da fileira de VO2/VCO2 o valor de 44px ocupa de
 * 26 a 70 e a unidade comeca em 66, e os dois se sobrepoem no canto. Empilhar
 * e o que o desenho do William ja fazia.
 */
static void stackCell(metricCell_t * c, const lv_font_t * labelFont, lv_coord_t valueY)
{
    lv_obj_set_style_text_font(c->lb_label, labelFont, 0);
    lv_obj_align(c->lb_label, LV_ALIGN_TOP_LEFT, 8, 2);
    lv_obj_align(c->lb_value, LV_ALIGN_TOP_RIGHT, -8, valueY);
    lv_obj_set_style_text_font(c->lb_unit, &lv_font_tt_16, 0);
    lv_obj_align(c->lb_unit, LV_ALIGN_BOTTOM_RIGHT, -8, -2);
}

/** Anel indicador de 46px, com o valor dentro e o nome embaixo. Sem o "botao"
 *  de arrastar do lv_arc: isto e indicador, nao controle — deixar o knob
 *  visivel convida a arrastar.
 *
 *  Cada arco mora numa celula transparente de largura igual dentro da fileira,
 *  em vez de receber um x em pixel. Assim acrescentar ou tirar um arco nao
 *  exige recalcular a posicao dos outros — que foi exatamente o que aconteceu
 *  quando o quinto arco do desenho (PROT) nao entrou, e de novo quando
 *  entrou, em 27/10/2026 (D-20).
 *
 *  @param max faixa do arco: 20 para coeficiente de variacao (acima disso a
 *             leitura ja nao importa), 100 para fracao de substrato.
 */
static void buildVarArc(varArc_t * v, lv_obj_t * row, const char * name,
                        int32_t max, lv_color_t col)
{
    lv_obj_t * cel = lv_obj_create(row);
    v->cel = cel;
    lv_obj_remove_flag(cel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_height(cel, LV_PCT(100));
    lv_obj_set_flex_grow(cel, 1);
    lv_obj_set_style_bg_opa(cel, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cel, 0, 0);
    lv_obj_set_style_pad_all(cel, 0, 0);

    v->arc = lv_arc_create(cel);
    lv_obj_set_size(v->arc, 46, 46);
    lv_obj_align(v->arc, LV_ALIGN_TOP_MID, 0, 0);
    lv_arc_set_rotation(v->arc, 135);
    lv_arc_set_bg_angles(v->arc, 0, 270);
    lv_arc_set_range(v->arc, 0, max);
    lv_arc_set_value(v->arc, 0);
    lv_obj_remove_flag(v->arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_style(v->arc, NULL, LV_PART_KNOB);
    lv_obj_set_style_arc_width(v->arc, 5, LV_PART_MAIN);
    lv_obj_set_style_arc_width(v->arc, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(v->arc, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_arc_color(v->arc, col, LV_PART_INDICATOR);

    v->lb_value = lv_label_create(cel);
    lv_label_set_text(v->lb_value, "--");
    lv_obj_set_style_text_font(v->lb_value, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(v->lb_value, COL_TEXT, 0);
    lv_obj_align(v->lb_value, LV_ALIGN_TOP_MID, 0, 15);

    v->lb_name = lv_label_create(cel);
    lv_label_set_text(v->lb_name, name);
    lv_obj_set_style_text_font(v->lb_name, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(v->lb_name, COL_TEXT_TER, 0);
    lv_obj_align(v->lb_name, LV_ALIGN_TOP_MID, 0, 50);
}

/** Um par rotulo/valor da linha de identificacao, na posicao x e com a largura
 *  dada. So o valor muda depois; o rotulo muda com o idioma. */
static void patPair(lv_obj_t * parent, int i, lv_coord_t x, lv_coord_t w)
{
    lb_patTag[i] = lv_label_create(parent);
    /* 12 e 16 px desde 22/09/2026 (eram 16 e 20): ver PAT_H. */
    lv_obj_set_style_text_font(lb_patTag[i], &lv_font_tt_12, 0);
    lv_obj_set_style_text_color(lb_patTag[i], COL_TEXT_TER, 0);
    lv_obj_set_pos(lb_patTag[i], x, 3);

    lb_patVal[i] = lv_label_create(parent);
    lv_label_set_text(lb_patVal[i], "--");
    lv_obj_set_style_text_font(lb_patVal[i], &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_patVal[i], COL_TEXT, 0);
    /* Largura fixa com reticencias: nome de paciente nao tem tamanho maximo, e
     * sem isto ele atravessa os outros quatro campos. Mesma licao da barra de
     * status, onde o nome passava por cima do relogio. */
    lv_obj_set_width(lb_patVal[i], w);
    /* Altura de uma linha, e nao automatica: com altura automatica o
     * LV_LABEL_LONG_DOT QUEBRA a linha em vez de cortar, e o nome
     * "Demo Ventilador" virou "Demo" com o resto escondido embaixo da linha —
     * sem reticencia nenhuma para avisar. Fixando a altura, o corte aparece. */
    lv_obj_set_height(lb_patVal[i], 18);
    lv_label_set_long_mode(lb_patVal[i], LV_LABEL_LONG_DOT);
    lv_obj_set_pos(lb_patVal[i], x, 18);
}

/**
 * Reescreve a linha de identificacao.
 *
 * Chamada por calorimeterTranslateWidgets, que roda ao ENTRAR na tela e a cada
 * troca de idioma. Nao entra no ciclo de 500 ms porque o paciente nao muda com
 * esta tela aberta: trocar de paciente passa pela tela de cadastro, e voltar
 * de la reentra aqui.
 *
 * A altura sai em CENTIMETROS inteiros. O desenho do William escreve "1.63 cm",
 * que erra a unidade por duas ordens de grandeza; hmbl.patient.heightCm ja
 * guarda 163.
 */
static void refreshPatientRow(void)
{
    for(int i = 0; i < PAT_FIELDS; i++)
        lv_label_set_text(lb_patTag[i], TXT(patTagId[i]));

    lv_label_set_text(lb_patVal[PAT_NAME],
                      hmbl.patient.name[0] ? hmbl.patient.name
                                           : TXT(STR_NO_PATIENT));

    /* "--" e nao "Nao informado": o campo tem 86px e a frase tem o dobro. Onde
     * cabe a frase inteira e no painel de Info, que ja a escreve. */
    lv_label_set_text(lb_patVal[PAT_SEX],
                      hmbl.patient.gender == FEMALE ? TXT(STR_SEX_FEMALE) :
                      hmbl.patient.gender == MALE   ? TXT(STR_SEX_MALE) : "--");

    uint16_t age = patientAgeYears();
    if(age) lv_label_set_text_fmt(lb_patVal[PAT_AGE], "%u", (unsigned)age);
    else    lv_label_set_text(lb_patVal[PAT_AGE], "--");

    if(hmbl.patient.heightCm)
        lv_label_set_text_fmt(lb_patVal[PAT_HEIGHT], "%u cm",
                              (unsigned)hmbl.patient.heightCm);
    else
        lv_label_set_text(lb_patVal[PAT_HEIGHT], "--");

    if(hmbl.patient.weightKg)
        lv_label_set_text_fmt(lb_patVal[PAT_WEIGHT], "%u kg",
                              (unsigned)hmbl.patient.weightKg);
    else
        lv_label_set_text(lb_patVal[PAT_WEIGHT], "--");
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
/* Resumo diario: o painel que o botao Info abre. Ver buildInfoPanel. */
static lv_obj_t * wd_infoScrim;
static lv_obj_t * dd_infoDay;
static lv_obj_t * lb_dTitle;
static lv_obj_t * lb_dHint;
static lv_obj_t * lb_dPatient;
lv_obj_t * calorimeterDailyPatientLabel(void);
lv_obj_t * calorimeterDailyPatientLabel(void) { return lb_dPatient; }
static lv_obj_t * lb_dDay;
static lv_obj_t * lb_dYear;
static lv_obj_t * lb_dEnergyT;
static lv_obj_t * lb_dEnergy;
static lv_obj_t * lb_dNote;
static lv_obj_t * lb_dExamT;
static lv_obj_t * lb_dExam;
static lv_obj_t * lb_dQualT;
static lv_obj_t * lb_dQual;
static lv_obj_t * ic_dStatus;
static lv_obj_t * lb_dStatus;
static lv_obj_t * lb_infoClose;
static lv_obj_t * lb_kcalDayLeg;

/* formatBR mora mais abaixo, junto da atualizacao dos numeros. */
static void formatBR(char * buf, size_t n, float v, int decimals);
/* O toque no arco PROT e o refresco dos arcos moram com a composicao. */
static void protTapEvent(lv_event_t * e);
static void updateSubstrates(float rq, float vo2, float vco2);

static void infoCloseEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_info, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(wd_infoScrim, LV_OBJ_FLAG_HIDDEN);
}

/* A opcao k do seletor e o dia (n - 1 - k): o mais recente vem PRIMEIRO, que e
 * o que se quer ver ao abrir. Sem dia nenhum ha uma opcao so, a de agora. */
static const examDay_t * dailyDayOf(uint32_t k)
{
    uint16_t n = examDailyCount();
    if(n == 0u || k >= n) return NULL;
    return examDailyDay((uint16_t)(n - 1u - k));
}

/* "24 abr", a partir da lista de meses que o seletor de data dos Ajustes ja
 * traduz. Tres letras, com a inicial minuscula como no desenho — os meses de
 * pt, en e es comecam todos com tres letras ASCII, entao cortar em tres bytes
 * nunca parte um caractere acentuado ao meio. */
static void monthAbbrev(uint8_t month, char * out, size_t n)
{
    const char * p = TXT(STR_GEN_MONTHS);
    for(uint8_t i = 1; i < month && *p; i++) {
        while(*p && *p != '\n') p++;
        if(*p == '\n') p++;
    }
    size_t k = 0;
    while(k < 3 && k + 1 < n && p[k] && p[k] != '\n') {
        char c = p[k];
        out[k] = (k == 0 && c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
        k++;
    }
    out[k] = 0;
}

/** Escreve o painel para a opcao k do seletor. */
static void dailyShow(uint32_t k)
{
    char tmp[160], a[24], b[24];
    const examDay_t * d = dailyDayOf(k);

    /* AO VIVO = nao ha dia gravado, ou e o dia de hoje de um exame que ainda
     * esta gravando. So nesse caso a variacao dos ultimos 5 minutos e o estado
     * do sinal descrevem o dia mostrado — num dia passado eles descreveriam
     * AGORA com a data de ontem em cima. */
    const bool gravando = (examFlowState() == EXAM_RECORDING);
    const bool aoVivo   = (d == NULL) || (k == 0u && gravando);

    /* ----- a data, na linha do tempo ----- */
    if(d != NULL && d->year != 0u) {
        char m[8];
        monthAbbrev(d->month, m, sizeof(m));
        lv_label_set_text_fmt(lb_dDay, "%u %s", (unsigned)d->mday, m);
        lv_label_set_text_fmt(lb_dYear, "%u", (unsigned)d->year);
    }
    else if(d != NULL) {
        lv_label_set_text_fmt(lb_dDay, "%s %u", TXT(STR_DAILY_DAY_N), (unsigned)d->dayNumber);
        lv_label_set_text(lb_dYear, "");
    }
    else {
        struct tm tmv;
        if(appLocalTimeFromEpoch(appNowEpoch(), &tmv)) {
            char m[8];
            monthAbbrev((uint8_t)(tmv.tm_mon + 1), m, sizeof(m));
            lv_label_set_text_fmt(lb_dDay, "%d %s", tmv.tm_mday, m);
            lv_label_set_text_fmt(lb_dYear, "%d", tmv.tm_year + 1900);
        }
        else {
            lv_label_set_text(lb_dDay, TXT(STR_DAILY_TODAY));
            lv_label_set_text(lb_dYear, "");
        }
    }

    /* ----- gasto energetico -----
     *
     * Num dia gravado, MEDIDO e a media do REE das amostras VALIDAS daquele
     * dia — e e esse o numero que conversa com a prescricao diaria. Sem dia
     * gravado so ha o valor instantaneo, e ele sai marcado "agora" para nao se
     * passar por media. */
    float med = 0.0f;
    bool temMed = false;
    bool instantaneo = false;
    /* O instantaneo so com medida de agora (R16-02): sem ela o REE e o ultimo
     * aceito, e "agora" ao lado dele seria falso. */
    if(d != NULL) temMed = examDailyMeanREE(d, &med);
    else if(signalOk && sensorsReadingCurrent()) {
        med = hmbl.sensorData.REE; temMed = true; instantaneo = true;
    }

    if(temMed) formatBR(a, sizeof(a), med, 0);
    else       lv_snprintf(a, sizeof(a), "--");

    const float pred = predictedREE();
    int n = lv_snprintf(tmp, sizeof(tmp), "%s%s%s %s kcal/d \xC2\xB7 ",
                        TXT(STR_INFO_MEASURED),
                        instantaneo ? " " : "", instantaneo ? TXT(STR_DAILY_NOW) : "",
                        a);
    if(pred > 0.0f) {
        formatBR(b, sizeof(b), pred, 0);
        /* predictedPercent, como as outras telas (AUD-CORE-APP-040): acima do
         * teto nao ha percentual, e a conta crua nem cabe num int. */
        const int pct = temMed ? predictedPercent(med, pred) : -1;
        if(pct >= 0)
            lv_snprintf(tmp + n, sizeof(tmp) - n, "%s %s kcal/d (%d%%)",
                        TXT(STR_INFO_PREDICTED), b, pct);
        else
            lv_snprintf(tmp + n, sizeof(tmp) - n, "%s %s kcal/d", TXT(STR_INFO_PREDICTED), b);
    }
    else {
        lv_snprintf(tmp + n, sizeof(tmp) - n, "%s", TXT(STR_PRED_NA));
    }
    lv_label_set_text(lb_dEnergy, tmp);

    lv_snprintf(tmp, sizeof(tmp), TXT(STR_DAILY_PRED_NOTE), predictedName(predictedSelected()));
    lv_label_set_text(lb_dNote, tmp);

    /* ----- exame ----- */
    char dur[24];
    uint32_t marcadores;
    if(d != NULL) {
        examListFormatDuration(examDailyCoveredSec(d), dur, sizeof(dur));
        marcadores = d->markers;
    }
    else {
        examListFormatDuration(examFlowElapsedSec(), dur, sizeof(dur));
        marcadores = examFlowMarkerCount();
    }
    const uint32_t intervaloS = (d != NULL ? examDailyIntervalMs()
                                           : examFlowSampleIntervalMs()) / 1000u;
    lv_label_set_text_fmt(lb_dExam, "%s %s \xC2\xB7 %s %u s \xC2\xB7 %s: %u",
                          TXT(STR_INFO_ELAPSED), dur,
                          TXT(STR_INFO_INTERVAL), (unsigned)intervaloS,
                          TXT(STR_INFO_MARKERS), (unsigned)marcadores);

    /* ----- qualidade da medida ----- */
    if(aoVivo) {
        /* "--" sem dado, e nao "0%" (R-5): ver CV_NO_DATA. */
        char cvA[8], cvB[8];
        if(lastCvVO2 < 0.0f)  lv_snprintf(cvA, sizeof(cvA), "--");
        else                  lv_snprintf(cvA, sizeof(cvA), "%d%%", (int)(lastCvVO2 + 0.5f));
        if(lastCvVCO2 < 0.0f) lv_snprintf(cvB, sizeof(cvB), "--");
        else                  lv_snprintf(cvB, sizeof(cvB), "%d%%", (int)(lastCvVCO2 + 0.5f));
        lv_label_set_text_fmt(lb_dQual, "%s VO2 %s \xC2\xB7 VCO2 %s",
                              TXT(STR_INFO_VARIATION), cvA, cvB);

        const bool estavel = calorimeterIsSteady();
        /* Sem enlace, "Sem comunicacao", e nao "Sinal dentro da faixa": os
         * valores julgados seriam os ultimos aceitos (R16-02). */
        const bool enlace = sensorsLinkUp();
        lv_label_set_text_fmt(lb_dStatus, "%s \xC2\xB7 %s",
                              TXT(estavel ? STR_INFO_STEADY : STR_INFO_NOT_STEADY),
                              TXT(!enlace  ? STR_LINK_DOWN :
                                  signalOk ? STR_INFO_SIGNAL_OK : STR_INFO_SIGNAL_BAD));
        /* Ambar quando ha o que olhar, verde quando nao ha. O icone de alerta
         * so aparece no primeiro caso: alerta em linha que diz "tudo certo"
         * ensina a ignorar o icone. */
        const bool bom = estavel && signalOk && enlace;
        lv_obj_set_style_text_color(lb_dStatus, bom ? COL_OK : COL_WARN, 0);
        if(bom) lv_obj_add_flag(ic_dStatus, LV_OBJ_FLAG_HIDDEN);
        else    lv_obj_remove_flag(ic_dStatus, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_x(lb_dStatus, bom ? 140 : 164);
        lv_obj_remove_flag(lb_dStatus, LV_OBJ_FLAG_HIDDEN);
    }
    else {
        /* Dia passado: o que se sabe dele e quanto dele vale e quanto dele foi
         * estavel — pelo MESMO criterio da tela (a flag da amostra), e nao por
         * um coeficiente de variacao sobre 24 h, que mistura sono, dieta e
         * banho e nao cabe no limite de 10% de ninguem. */
        const unsigned pv = d->samples ? (unsigned)((d->valid * 100u + d->samples / 2u) / d->samples) : 0u;
        const unsigned pe = d->valid   ? (unsigned)((d->steady * 100u + d->valid / 2u) / d->valid) : 0u;
        lv_label_set_text_fmt(lb_dQual, "%s %u%% \xC2\xB7 %s %u%%",
                              TXT(STR_DAILY_VALID), pv, TXT(STR_DAILY_STEADY), pe);
        lv_obj_add_flag(ic_dStatus, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(lb_dStatus, LV_OBJ_FLAG_HIDDEN);
    }
}

/* Refaz as opcoes do seletor. Chamado ao ABRIR o painel: o exame anda com ele
 * fechado, e um dia pode ter virado desde a ultima vez. */
static void dailyRefreshOptions(void)
{
    char opts[EXAM_DAILY_MAX * 12 + 16];
    int n = 0;
    uint16_t dias = examDailyCount();

    opts[0] = 0;
    if(dias == 0u) {
        struct tm tmv;
        if(appLocalTimeFromEpoch(appNowEpoch(), &tmv))
            n = lv_snprintf(opts, sizeof(opts), "%02d/%02d/%04d",
                            tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900);
        else
            n = lv_snprintf(opts, sizeof(opts), "%s", TXT(STR_DAILY_TODAY));
    }
    for(uint16_t k = 0; k < dias && n < (int)sizeof(opts) - 12; k++) {
        const examDay_t * d = dailyDayOf(k);
        if(d->year != 0u)
            n += lv_snprintf(opts + n, sizeof(opts) - n, "%s%02u/%02u/%04u",
                             k ? "\n" : "", (unsigned)d->mday, (unsigned)d->month,
                             (unsigned)d->year);
        else
            n += lv_snprintf(opts + n, sizeof(opts) - n, "%s%s %u", k ? "\n" : "",
                             TXT(STR_DAILY_DAY_N), (unsigned)d->dayNumber);
    }
    lv_dropdown_set_options(dd_infoDay, opts);
    lv_dropdown_set_selected(dd_infoDay, 0);
}

static void dailyPickEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    dailyShow(lv_dropdown_get_selected(dd_infoDay));
}

/** Monta o painel no momento da abertura. */
static void infoRefresh(void)
{
    /* Paciente: nome e tipo | sexo, idade, peso, altura — a linha do desenho. */
    char idade[24];
    uint16_t age = patientAgeYears();
    if(age) lv_snprintf(idade, sizeof(idade), "%u %s", (unsigned)age, TXT(STR_INFO_AGE));
    else    lv_snprintf(idade, sizeof(idade), "%s", TXT(STR_INFO_NO_AGE));

    /* O nome e o que encurta; tipo, sexo, idade, peso e altura ficam inteiros.
     * Com 49 letras a linha quebrava entre "60" e "kg" (kit, 08/12/2026). */
    char resto[96];
    lv_snprintf(resto, sizeof(resto),
                " \xC2\xB7 %s   |   %s \xC2\xB7 %s \xC2\xB7 %u kg \xC2\xB7 %u cm",
                TXT(hmbl.monitor.examType == EXAM_CONTINUOUS ? STR_TYPE_CONT
                                                             : STR_TYPE_SPOT),
                TXT(hmbl.patient.gender == FEMALE ? STR_SEX_FEMALE :
                    hmbl.patient.gender == MALE   ? STR_SEX_MALE
                                                   : STR_SEX_UNKNOWN),
                idade,
                (unsigned)hmbl.patient.weightKg, (unsigned)hmbl.patient.heightCm);
    char linha[sizeof(hmbl.patient.name) + sizeof(resto)];
    guiFitTail(linha, sizeof(linha), hmbl.patient.name[0] ? hmbl.patient.name : TXT(STR_INFO_NOT_ID),
               resto, &lv_font_tt_16, lv_obj_get_width(lb_dPatient));
    lv_label_set_text(lb_dPatient, linha);

    dailyRefreshOptions();
    dailyShow(0);
}

static void infoEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    infoRefresh();
    lv_obj_remove_flag(wd_infoScrim, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(wd_info, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_infoScrim);
    lv_obj_move_foreground(wd_info);
}

/* Titulo de secao do resumo, e o valor dela embaixo. */
static lv_obj_t * dailyLabel(lv_obj_t * p, lv_coord_t x, lv_coord_t y,
                             const lv_font_t * f, lv_color_t c)
{
    lv_obj_t * l = lv_label_create(p);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_obj_set_pos(l, x, y);
    return l;
}

/*
 * O painel do botao Info, no desenho do William: "Resumo diario"
 * (HM_BL/Docs/desenho-william/04-resumo-diario.jpg).
 *
 * Era um rotulo so com o texto inteiro em linhas. Virou um dialogo com
 * seletor de data, linha do paciente, uma linha do tempo a esquerda e tres
 * blocos — gasto energetico, exame, qualidade — e o seletor tem dado de verdade
 * por tras: examDaily.c acumula o exame dia a dia enquanto ele grava.
 *
 * 640x402, com o topo em y=8 da pagina (48 da tela). O desenho comeca em 30 e
 * termina em 450: a borda de baixo bate, a de cima fica 18 px abaixo porque a
 * barra de status NAO e coberta — e ela que carrega a faixa de alarme.
 */
static void buildInfoPanel(void)
{
    wd_infoScrim = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_infoScrim, 800, CAL_H);
    lv_obj_set_pos(wd_infoScrim, 0, 0);
    lv_obj_remove_flag(wd_infoScrim, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wd_infoScrim, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(wd_infoScrim, COL_BG_APP, 0);
    lv_obj_set_style_bg_opa(wd_infoScrim, LV_OPA_70, 0);
    lv_obj_set_style_border_width(wd_infoScrim, 0, 0);
    lv_obj_set_style_radius(wd_infoScrim, 0, 0);
    lv_obj_add_flag(wd_infoScrim, LV_OBJ_FLAG_HIDDEN);

    wd_info = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_info, 640, 402);
    lv_obj_align(wd_info, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_remove_flag(wd_info, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_info, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_info, COL_BORDER, 0);
    lv_obj_set_style_border_width(wd_info, 1, 0);
    lv_obj_set_style_radius(wd_info, 12, 0);
    lv_obj_set_style_pad_all(wd_info, 0, 0);
    lv_obj_add_flag(wd_info, LV_OBJ_FLAG_HIDDEN);

    lb_dTitle = dailyLabel(wd_info, 24, 14, &lv_font_tt_28, COL_TEXT);
    lb_dHint  = dailyLabel(wd_info, 24, 50, &lv_font_tt_14, COL_TEXT_SEC);

    /* ----- o seletor de data -----
     *
     * O icone de calendario e um rotulo DENTRO do campo, com recuo a esquerda
     * para o texto: posto nas opcoes ele apareceria tambem em cada linha da
     * lista aberta. */
    dd_infoDay = lv_dropdown_create(wd_info);
    lv_obj_set_size(dd_infoDay, 184, TOUCH_MIN);
    lv_obj_set_pos(dd_infoDay, 328, 18);
    lv_dropdown_set_symbol(dd_infoDay, ICON_DOWN_OPEN);
    lv_obj_set_style_bg_color(dd_infoDay, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(dd_infoDay, COL_BORDER, 0);
    lv_obj_set_style_border_width(dd_infoDay, 1, 0);
    lv_obj_set_style_radius(dd_infoDay, 8, 0);
    lv_obj_set_style_text_font(dd_infoDay, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(dd_infoDay, COL_TEXT, 0);
    lv_obj_set_style_pad_left(dd_infoDay, 40, 0);
    lv_obj_t * cal = lv_label_create(dd_infoDay);
    lv_label_set_text(cal, ICON_CALENDAR);
    lv_obj_set_style_text_font(cal, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(cal, COL_TEXT_SEC, 0);
    lv_obj_align(cal, LV_ALIGN_LEFT_MID, -28, 0);
    lv_obj_add_event_cb(dd_infoDay, dailyPickEvent, LV_EVENT_VALUE_CHANGED, NULL);
    /* A lista aberta e um objeto separado e nao herda o estilo do campo — a
     * mesma nota de general.c, onde isso ja tinha custado uma lista branca. */
    lv_obj_t * lista = lv_dropdown_get_list(dd_infoDay);
    if(lista) {
        lv_obj_set_style_bg_color(lista, COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(lista, COL_BORDER, 0);
        lv_obj_set_style_text_font(lista, &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(lista, COL_TEXT, 0);
        lv_obj_set_style_bg_color(lista, COL_ACCENT, LV_PART_SELECTED | LV_STATE_CHECKED);
        lv_obj_set_style_text_color(lista, COL_ON_ACCENT, LV_PART_SELECTED | LV_STATE_CHECKED);
    }

    lv_obj_t * bt = lv_button_create(wd_info);
    lv_obj_set_size(bt, 100, TOUCH_MIN);
    lv_obj_set_pos(bt, 522, 18);
    lv_obj_set_style_radius(bt, 8, 0);
    lv_obj_set_style_bg_color(bt, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(bt, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt, 1, 0);
    lb_infoClose = lv_label_create(bt);
    lv_label_set_text(lb_infoClose, TXT(STR_CLOSE));
    lv_obj_set_style_text_font(lb_infoClose, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_infoClose, COL_TEXT, 0);
    lv_obj_center(lb_infoClose);
    lv_obj_add_event_cb(bt, infoCloseEvent, LV_EVENT_CLICKED, NULL);

    /* ----- quem ----- */
    lv_obj_t * faixa = lv_obj_create(wd_info);
    lv_obj_remove_flag(faixa, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(faixa, 592, 34);
    lv_obj_set_pos(faixa, 24, 78);
    lv_obj_set_style_bg_color(faixa, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(faixa, 0, 0);
    lv_obj_set_style_radius(faixa, 6, 0);
    lv_obj_set_style_pad_all(faixa, 0, 0);
    lb_dPatient = lv_label_create(faixa);
    lv_obj_set_width(lb_dPatient, 568);
    /* Uma linha: com altura automatica o LONG_DOT quebra em vez de cortar. */
    lv_obj_set_height(lb_dPatient, lv_font_get_line_height(&lv_font_tt_16));
    lv_label_set_long_mode(lb_dPatient, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_dPatient, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_dPatient, COL_TEXT_SEC, 0);
    lv_obj_align(lb_dPatient, LV_ALIGN_LEFT_MID, 14, 0);

    /* ----- a linha do tempo: o dia, um ponto, e o fio descendo ----- */
    lb_dDay = lv_label_create(wd_info);
    lv_obj_set_width(lb_dDay, 92);
    lv_obj_set_style_text_align(lb_dDay, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(lb_dDay, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_dDay, COL_ACCENT, 0);
    lv_obj_set_pos(lb_dDay, 16, 134);

    lb_dYear = lv_label_create(wd_info);
    lv_obj_set_width(lb_dYear, 92);
    lv_obj_set_style_text_align(lb_dYear, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(lb_dYear, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(lb_dYear, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_dYear, 16, 160);

    lv_obj_t * ponto = lv_obj_create(wd_info);
    lv_obj_remove_flag(ponto, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(ponto, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(ponto, 12, 12);
    lv_obj_set_pos(ponto, 56, 186);
    lv_obj_set_style_radius(ponto, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(ponto, COL_ACCENT, 0);
    lv_obj_set_style_border_width(ponto, 0, 0);

    lv_obj_t * fio = lv_obj_create(wd_info);
    lv_obj_remove_flag(fio, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(fio, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(fio, 2, 196);
    lv_obj_set_pos(fio, 61, 200);
    lv_obj_set_style_radius(fio, 0, 0);
    lv_obj_set_style_bg_color(fio, COL_BORDER, 0);
    lv_obj_set_style_border_width(fio, 0, 0);

    /* ----- gasto energetico: o bloco em destaque ----- */
    lv_obj_t * card = lv_obj_create(wd_info);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(card, 492, 98);
    lv_obj_set_pos(card, 124, 130);
    lv_obj_set_style_bg_color(card, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_all(card, 0, 0);

    lb_dEnergyT = dailyLabel(card, 16, 10, &lv_font_tt_16, COL_TEXT);
    lb_dEnergy  = dailyLabel(card, 16, 32, &lv_font_tt_20, COL_TEXT);
    lv_obj_set_width(lb_dEnergy, 464);
    /* Uma linha: com altura automatica o LONG_DOT quebra em vez de cortar, e a
     * segunda linha cairia em cima da nota de baixo (revisao de 08/12/2026). */
    lv_obj_set_height(lb_dEnergy, lv_font_get_line_height(&lv_font_tt_20));
    lv_label_set_long_mode(lb_dEnergy, LV_LABEL_LONG_DOT);
    lb_dNote    = dailyLabel(card, 16, 58, &lv_font_tt_14, COL_TEXT_SEC);
    lv_obj_set_width(lb_dNote, 464);
    lv_label_set_long_mode(lb_dNote, LV_LABEL_LONG_WRAP);

    /* ----- exame e qualidade ----- */
    lb_dExamT = dailyLabel(wd_info, 140, 244, &lv_font_tt_16, COL_TEXT);
    lb_dExam  = dailyLabel(wd_info, 140, 268, &lv_font_tt_16, COL_TEXT_SEC);
    lb_dQualT = dailyLabel(wd_info, 140, 302, &lv_font_tt_16, COL_TEXT);
    lb_dQual  = dailyLabel(wd_info, 140, 326, &lv_font_tt_16, COL_TEXT_SEC);

    ic_dStatus = dailyLabel(wd_info, 140, 354, &lv_font_tt_16, COL_WARN);
    lv_label_set_text(ic_dStatus, ICON_ATTENTION);
    lb_dStatus = dailyLabel(wd_info, 164, 356, &lv_font_tt_14, COL_WARN);
    lv_obj_set_width(lb_dStatus, 452);
    lv_label_set_long_mode(lb_dStatus, LV_LABEL_LONG_DOT);
}

/* Textos fixos do resumo, no idioma corrente. */
static void dailyApplyTexts(void)
{
    lv_label_set_text(lb_dTitle,   TXT(STR_DAILY_TITLE));
    lv_label_set_text(lb_dHint,    TXT(STR_DAILY_HINT));
    lv_label_set_text(lb_dEnergyT, TXT(STR_DAILY_ENERGY));
    lv_label_set_text(lb_dExamT,   TXT(STR_DAILY_EXAM));
    lv_label_set_text(lb_dQualT,   TXT(STR_DAILY_QUALITY));
}

#define MARKER_MSG_MS 2500
/* Falha fica mais tempo que confirmacao: quem ve "marcador registrado" ja
 * esperava, quem ve "falha ao salvar" precisa ler duas vezes. */
#define FAIL_MSG_MS   5000

/* Mensagem passageira no lugar do cronometro. Um so caminho para isso, senao
 * cada chamador escolhe sua cor e seu tempo e a tela fica incoerente. */
static void headerMsg(strId_t id, lv_color_t col, uint32_t ms)
{
    lv_label_set_text(lb_elapsed, TXT(id));
    lv_obj_set_style_text_color(lb_elapsed, col, 0);
    /* O estado sai de cena enquanto a mensagem dura. Desde 17/09 os dois
     * dividem uma faixa de 348 px, e "marcador na proxima amostra" ao lado de
     * "Pronto para iniciar" nao cabe: a captura 27 mostrou as duas frases
     * encavaladas. Mesma regra do cabecalho antigo — a mensagem, que so
     * aparece uma vez, tem a prioridade; o estado volta sozinho. */
    lv_obj_add_flag(lb_state, LV_OBJ_FLAG_HIDDEN);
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
/* Geometria do desenho do William (HM_BL/Docs/desenho-william/
 * 05-nota-do-evento.jpg): 600x215, centrado na tela, SEM teclado.
 *
 * DOIS ARRANJOS, porque o desenho nao previa o teclado. Com ele aberto o
 * painel sobe para y=4 da pagina, e 4 + 215 passaria dos 208 onde o teclado
 * de 232 comeca. Entao, com teclado, os respiros encolhem e o painel fica com
 * 198 — termina em 202. A primeira versao usava 200 nos DOIS estados, e o
 * medidor de fidelidade acusou o botao Anotar 13 px acima do desenho.
 *
 * O desenho tambem escurece a barra de status. Aqui ela fica acesa, pelo mesmo
 * motivo do comentario acima: e ela que carrega a faixa de alarme. */
#define NOTE_W           600
#define NOTE_H           215   /* sem teclado: a do desenho */
#define NOTE_H_TECLADO   198   /* com teclado: termina em 202, acima dos 208 */
#define NOTE_Y_CALMO      93   /* sem teclado: y=133 da tela, o do desenho */
#define NOTE_Y_TECLADO     4
#define NOTE_KB_H        232

static lv_obj_t * wd_noteScrim;
static lv_obj_t * bt_noteSave;
static lv_obj_t * bt_noteSkip;

/* Confirmacao de abortar a gravacao (R-8); o painel esta mais abaixo. */
static lv_obj_t * wd_abort;
static lv_obj_t * wd_abortScrim;
static lv_obj_t * lb_abortAsk;
static lv_obj_t * lb_abortWarn;
static lv_obj_t * lb_abortWarnSub;
static lv_obj_t * bt_abortKeep;
static lv_obj_t * lb_abortKeep;
static lv_obj_t * bt_abortDiscard;
static lv_obj_t * lb_abortDiscard;
static lv_obj_t * wd_abortBand;
/* O mesmo painel faz a pergunta do "Repetir exame" (decisao 3). */
static bool       dlgRepetir;
static void       repeatDlgOpen(void);
/* O acesso aos limites de alarme (decisao 4). */
static lv_obj_t * bt_limits;
static lv_obj_t * lb_limits;

/** Posiciona o painel e o que ha dentro dele para um dos dois estados. */
static void noteLayout(bool teclado)
{
    const lv_coord_t yCampo = teclado ? 74 : 89;
    const lv_coord_t yBotao = teclado ? 134 : 150;

    lv_obj_set_height(wd_note, teclado ? NOTE_H_TECLADO : NOTE_H);
    lv_obj_align(wd_note, LV_ALIGN_TOP_MID, 0, teclado ? NOTE_Y_TECLADO : NOTE_Y_CALMO);
    lv_obj_set_y(ta_note, yCampo);
    lv_obj_set_y(bt_noteSave, yBotao);
    lv_obj_set_y(bt_noteSkip, yBotao);
}

static void noteClose(void)
{
    lv_keyboard_set_textarea(kb_note, NULL);
    lv_obj_remove_state(ta_note, LV_STATE_FOCUSED);
    if(!lv_obj_has_flag(kb_note, LV_OBJ_FLAG_HIDDEN)) guiSlideOut(kb_note, NOTE_KB_H);
    lv_obj_add_flag(wd_note, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(wd_noteScrim, LV_OBJ_FLAG_HIDDEN);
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

/* Tocar no campo sobe o teclado, e o painel sobe junto para nao ficar atras
 * dele. Mesmo cuidado da tela de cadastro com o deslize que ja estava saindo:
 * ver o terceiro caso em testFlow.c, achado na placa em 29/08/2026. */
static void noteFocusEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(lv_obj_has_flag(kb_note, LV_OBJ_FLAG_HIDDEN)) guiSlideIn(kb_note, NOTE_KB_H);
    else                                             guiSlideAbortOut(kb_note);
    noteLayout(true);
    lv_obj_move_foreground(kb_note);
    lv_keyboard_set_textarea(kb_note, ta_note);
}

/* O painel abre SEM teclado, como no desenho.
 *
 * ATE 21/09/2026 O TECLADO SUBIA JUNTO. Mudou com o desenho aprovado pelo
 * Paulo, e a troca tem custo e ganho que precisam ficar escritos: quem vai
 * digitar paga um toque a mais (no campo); quem nao vai — o caso comum, porque
 * a nota e opcional e o marcador ja entrou — decide "Sem nota" sem meia tela de
 * teclas por cima da monitoracao. */
static void noteOpen(void)
{
    lv_textarea_set_text(ta_note, "");
    noteLayout(false);
    lv_obj_remove_flag(wd_noteScrim, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(wd_note, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_noteScrim);
    lv_obj_move_foreground(wd_note);
    lv_obj_move_foreground(kb_note);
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
    /* Veu por cima da PAGINA, e nao da tela: escurece a monitoracao e, por ser
     * clicavel, engole o toque que chegaria nos graficos e nos botoes de tras.
     * Sem ele o painel parecia modal e nao era — mesma licao do dialogo de
     * apagar exame, em examList.c. */
    wd_noteScrim = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_noteScrim, 800, CAL_H);
    lv_obj_set_pos(wd_noteScrim, 0, 0);
    lv_obj_remove_flag(wd_noteScrim, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wd_noteScrim, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(wd_noteScrim, COL_BG_APP, 0);
    lv_obj_set_style_bg_opa(wd_noteScrim, LV_OPA_70, 0);
    lv_obj_set_style_border_width(wd_noteScrim, 0, 0);
    lv_obj_set_style_radius(wd_noteScrim, 0, 0);
    lv_obj_add_flag(wd_noteScrim, LV_OBJ_FLAG_HIDDEN);

    /* A ORDEM DOS FILHOS E CONTRATO: a bateria acha os dois botoes por
     * lv_obj_get_child(painel, 3) e (painel, 4). Titulo, dica, campo, Anotar,
     * Sem nota — e o icone por ULTIMO, para nao empurrar os indices. */
    wd_note = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_note, NOTE_W, NOTE_H);
    lv_obj_align(wd_note, LV_ALIGN_TOP_MID, 0, NOTE_Y_CALMO);
    lv_obj_remove_flag(wd_note, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_note, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_note, COL_BORDER, 0);
    lv_obj_set_style_border_width(wd_note, 1, 0);
    lv_obj_set_style_radius(wd_note, 12, 0);
    lv_obj_set_style_pad_all(wd_note, 0, 0);
    lv_obj_add_flag(wd_note, LV_OBJ_FLAG_HIDDEN);

    lb_noteTitle = lv_label_create(wd_note);                 /* filho 0 */
    lv_obj_set_style_text_font(lb_noteTitle, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_noteTitle, COL_TEXT, 0);
    lv_obj_set_pos(lb_noteTitle, 58, 16);

    lb_noteHint = lv_label_create(wd_note);                  /* filho 1 */
    lv_obj_set_width(lb_noteHint, 540);
    lv_label_set_long_mode(lb_noteHint, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_noteHint, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(lb_noteHint, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_noteHint, 30, 48);

    ta_note = lv_textarea_create(wd_note);                   /* filho 2 */
    lv_obj_set_size(ta_note, 550, 44);
    lv_obj_set_pos(ta_note, 25, 89);
    lv_textarea_set_one_line(ta_note, true);
    /* O teto e o do arquivo, cobrado aqui: deixar digitar 200 caracteres para
     * cortar em 59 na gravacao entrega um texto pela metade sem avisar. */
    lv_textarea_set_max_length(ta_note, EXAM_NOTE_LEN - 1);
    lv_obj_set_style_text_font(ta_note, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(ta_note, COL_BG_PANEL, 0);
    lv_obj_set_style_text_color(ta_note, COL_TEXT, 0);
    lv_obj_set_style_border_width(ta_note, 0, 0);
    lv_obj_set_style_radius(ta_note, 8, 0);
    lv_obj_set_style_pad_left(ta_note, 20, 0);
    lv_obj_add_event_cb(ta_note, noteFocusEvent, LV_EVENT_FOCUSED, NULL);

    /* 48 px de altura: o minimo de toque do projeto e 44. Mesma largura nos
     * dois, como no desenho. */
    lv_obj_t * bt = lv_button_create(wd_note);               /* filho 3 */
    bt_noteSave = bt;
    lv_obj_set_size(bt, 266, 48);
    lv_obj_set_pos(bt, 309, 150);
    lv_obj_set_style_radius(bt, 8, 0);
    lv_obj_set_style_bg_color(bt, COL_OK, 0);
    lb_noteSave = lv_label_create(bt);
    lv_obj_set_style_text_font(lb_noteSave, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_noteSave, COL_ON_OK, 0);
    lv_obj_center(lb_noteSave);
    lv_obj_add_event_cb(bt, noteSaveEvent, LV_EVENT_CLICKED, NULL);

    bt = lv_button_create(wd_note);                          /* filho 4 */
    bt_noteSkip = bt;
    lv_obj_set_size(bt, 268, 48);
    lv_obj_set_pos(bt, 25, 150);
    lv_obj_set_style_radius(bt, 8, 0);
    lv_obj_set_style_bg_color(bt, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(bt, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt, 1, 0);
    lb_noteSkip = lv_label_create(bt);
    lv_obj_set_style_text_font(lb_noteSkip, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_noteSkip, COL_TEXT, 0);
    lv_obj_center(lb_noteSkip);
    lv_obj_add_event_cb(bt, noteSkipEvent, LV_EVENT_CLICKED, NULL);

    lv_obj_t * ic = lucideIcon(wd_note, lucide_flag, COL_TEXT);   /* filho 5 */
    lv_obj_set_pos(ic, 30, 19);

    kb_note = lv_keyboard_create(wd_calorimeterPage);
    lv_obj_set_size(kb_note, 800, NOTE_KB_H);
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
    /* Primeiro segundo depois de o botao trocar de funcao: o toque e ignorado
     * (D-17). Ver a trava em calorimeterTranslateWidgets(). */
    if(recordTravado && lv_tick_elaps(recordMudouEm) < RECORD_LOCK_MS) return;
    recordTravado = false;

    /* O MAG ainda zera do exame anterior (01/12/2026): nem pergunta, diz. */
    if(examFlowState() != EXAM_RECORDING && !magPodeIniciar()) {
        headerMsg(STR_MAG_BUSY, COL_WARN, FAIL_MSG_MS);
        return;
    }

    /* DO ENCERRADO, PRIMEIRO PERGUNTA (decisao 3 do RT, 18/11/2026,
     * AUD-CORE-APP-009). Um toque gravava na hora um exame novo em nome do
     * paciente anterior, sem cadastro nem calibracao: com o paciente seguinte
     * ja ligado, o exame dele ia para o historico do outro. O botao mantem a
     * funcao da D-12, mas diz "Repetir exame" e confirma com o nome. */
    if(examFlowState() == EXAM_FINISHED) {
        repeatDlgOpen();
        return;
    }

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
            /* Fora de GRAVANDO nao foi a memoria: o MAG recusou o inicio, e o
             * proximo passo da tela diz. */
            if(examFlowState() == EXAM_RECORDING)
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
    /* A fonte vai junto, como no Tendencias do resultado: o exame desta tela,
     * e nao o que a tela de graficos viu por ultimo (AUD-CORE-APP-002). */
    calChartsSetSource(examFlowMonitorExamId());
    loadCalChartsScreen((calChartTile_t)(uintptr_t)lv_event_get_user_data(e));
}

/* ---------------------------------------------------------------------------
 * Confirmacao de abortar (R-8, decisao D-5 de 25/09/2026)
 *
 * Ate 07/10/2026 um toque no botao vermelho da barra apagava a gravacao em
 * curso: quarenta minutos de exame iam embora num esbarrao, e o LVGL ainda
 * entrega CLICKED depois de um toque longo. Agora o primeiro toque so PERGUNTA,
 * num painel modal no padrao do "Apagar este exame?" da lista, e o exame segue
 * gravando por tras enquanto a pergunta esta aberta. O destino de "Descartar"
 * continua o mesmo, apagar: guardar como "interrompido" pede mudar o formato do
 * arquivo, e ficou como debito.
 * ------------------------------------------------------------------------- */
static void abortDlgClose(void)
{
    lv_obj_add_flag(wd_abort, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(wd_abortScrim, LV_OBJ_FLAG_HIDDEN);
}

/* O PAINEL FAZ DUAS PERGUNTAS (18/11/2026): a de descartar a gravacao (R-8)
 * e a de repetir o exame encerrado (decisao 3). Mesmo leiaute, mesma faixa
 * ambar de cuidado; muda o texto e a cor do botao da direita: vermelho para
 * apagar, acento para gravar. */
static void dlgTexts(void)
{
    if(lb_abortAsk == NULL) return;
    if(dlgRepetir) {
        char ask[96];
        lv_snprintf(ask, sizeof(ask), TXT(STR_REPEAT_ASK),
                    hmbl.patient.name[0] ? hmbl.patient.name : TXT(STR_UNIDENTIFIED));
        lv_label_set_text(lb_abortAsk,     ask);
        lv_label_set_text(lb_abortWarn,    TXT(STR_REPEAT_WARN));
        lv_label_set_text(lb_abortWarnSub, TXT(STR_REPEAT_WARN_SUB));
        lv_label_set_text(lb_abortKeep,    TXT(STR_CANCEL));
        lv_label_set_text(lb_abortDiscard, TXT(STR_NEW_EXAM_BTN));
        lv_obj_set_style_bg_color(bt_abortDiscard, COL_ACCENT, 0);
        lv_obj_set_style_text_color(lb_abortDiscard, COL_ON_ACCENT, 0);
    }
    else {
        lv_label_set_text(lb_abortAsk,     TXT(STR_ABORT_ASK));
        lv_label_set_text(lb_abortWarn,    TXT(STR_DELETE_WARN));
        lv_label_set_text(lb_abortWarnSub, TXT(STR_ABORT_WARN_SUB));
        lv_label_set_text(lb_abortKeep,    TXT(STR_ABORT_KEEP));
        lv_label_set_text(lb_abortDiscard, TXT(STR_ABORT_DISCARD));
        lv_obj_set_style_bg_color(bt_abortDiscard, COL_ALARM, 0);
        lv_obj_set_style_text_color(lb_abortDiscard, COL_ON_ALARM, 0);
    }
}

static void repeatDlgOpen(void)
{
    dlgRepetir = true;
    dlgTexts();
    lv_obj_remove_flag(wd_abortScrim, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(wd_abort, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_abortScrim);
    lv_obj_move_foreground(wd_abort);
}

static void abortDlgOpen(void)
{
    dlgRepetir = false;
    dlgTexts();
    lv_obj_remove_flag(wd_abortScrim, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(wd_abort, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_abortScrim);
    lv_obj_move_foreground(wd_abort);
}

static void abortKeepEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    abortDlgClose();
}

static void abortDiscardEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    abortDlgClose();
    if(dlgRepetir) {
        /* So do encerrado: com a pergunta aberta nada muda o estado, mas a
         * guarda custa uma linha e a funcao do botao e gravar. */
        if(examFlowState() != EXAM_FINISHED) return;
        if(!examFlowStartRecording()) headerMsg(STR_REC_FAIL, COL_ALARM, FAIL_MSG_MS);
        calorimeterTranslateWidgets();
        return;
    }
    /* SO GRAVANDO. O exame pode ter terminado com a pergunta aberta (o teto de
     * 24 h o finaliza e salva): ali nao ha mais o que descartar, e sair para a
     * tela inicial como se houvesse esconderia do operador que o exame ficou
     * salvo. */
    if(examFlowState() != EXAM_RECORDING) return;
    examFlowAbort();
    guiEnterRoot(loadCalHomeScreen);
    loadCalHomeScreen();
}

static void buildAbortPanel(void)
{
    /* Veu por cima da pagina, clicavel: engole o toque que chegaria em
     * "Finalizar teste" e "Marcar evento". A barra de status fica de fora, de
     * proposito: a faixa de alarme mora nela, e a IEC 60601-1-8 quer o
     * sinalizador visivel com qualquer coisa aberta. */
    wd_abortScrim = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_abortScrim, 800, CAL_H);
    lv_obj_set_pos(wd_abortScrim, 0, 0);
    lv_obj_remove_flag(wd_abortScrim, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wd_abortScrim, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(wd_abortScrim, COL_BG_APP, 0);
    lv_obj_set_style_bg_opa(wd_abortScrim, LV_OPA_70, 0);
    lv_obj_set_style_border_width(wd_abortScrim, 0, 0);
    lv_obj_set_style_radius(wd_abortScrim, 0, 0);
    lv_obj_add_flag(wd_abortScrim, LV_OBJ_FLAG_HIDDEN);

    /* Mesma largura, mesmas margens e mesmos botoes do painel de apagar
     * (examList.c): o operador reconhece a pergunta antes de ler. */
    wd_abort = lv_obj_create(wd_calorimeterPage);
    lv_obj_set_size(wd_abort, 600, 220);
    lv_obj_align(wd_abort, LV_ALIGN_TOP_MID, 0, NOTE_Y_CALMO);
    lv_obj_remove_flag(wd_abort, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_abort, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_abort, COL_BORDER, 0);
    lv_obj_set_style_border_width(wd_abort, 1, 0);
    lv_obj_set_style_radius(wd_abort, 12, 0);
    lv_obj_set_style_pad_all(wd_abort, 0, 0);
    lv_obj_add_flag(wd_abort, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * ic = lv_label_create(wd_abort);
    lv_label_set_text(ic, ICON_ATTENTION);
    lv_obj_set_style_text_font(ic, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(ic, COL_TEXT, 0);
    lv_obj_set_pos(ic, 36, 30);

    lb_abortAsk = lv_label_create(wd_abort);
    lv_obj_set_style_text_font(lb_abortAsk, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_abortAsk, COL_TEXT, 0);
    lv_obj_set_pos(lb_abortAsk, 72, 30);
    /* Largura E ALTURA fixas: a pergunta do "Repetir" leva o nome do paciente.
     * Com a altura automatica o LONG_DOT nao corta (o label cresce), e um nome
     * longo quebrava em duas linhas, a segunda sob a faixa ambar (revisao de
     * 18/11/2026, E-M2). Numa linha, o nome longo termina em reticencias. */
    lv_obj_set_size(lb_abortAsk, 500, lv_font_get_line_height(&lv_font_tt_20));
    lv_label_set_long_mode(lb_abortAsk, LV_LABEL_LONG_DOT);

    /* A faixa de irreversibilidade: ambar escuro solido com tinta branca, a
     * mesma do painel de apagar (ver examList.c e mdiTheme.c). */
    lv_obj_t * band = lv_obj_create(wd_abort);
    wd_abortBand = band;
    lv_obj_remove_flag(band, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(band, 550, 48);
    lv_obj_set_pos(band, 25, 76);
    lv_obj_set_style_bg_color(band, COL_WARN_DEEP, 0);
    lv_obj_set_style_border_width(band, 0, 0);
    lv_obj_set_style_radius(band, 6, 0);
    lv_obj_set_style_pad_all(band, 0, 0);

    lv_obj_t * icW = lv_label_create(band);
    lv_label_set_text(icW, ICON_ATTENTION);
    lv_obj_set_style_text_font(icW, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(icW, COL_ON_DEEP, 0);
    lv_obj_align(icW, LV_ALIGN_LEFT_MID, 12, 0);

    lb_abortWarn = lv_label_create(band);
    lv_obj_set_style_text_font(lb_abortWarn, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_abortWarn, COL_ON_DEEP, 0);
    lv_obj_set_pos(lb_abortWarn, 46, 4);

    lb_abortWarnSub = lv_label_create(band);
    lv_obj_set_width(lb_abortWarnSub, 494);
    lv_label_set_long_mode(lb_abortWarnSub, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_abortWarnSub, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(lb_abortWarnSub, COL_ON_DEEP, 0);
    lv_obj_set_pos(lb_abortWarnSub, 46, 25);

    /* Manter a esquerda, neutro; descartar a direita, vermelho. Quem so quer
     * fechar a pergunta acerta sem ler; quem vai descartar precisa mirar. */
    bt_abortKeep = lv_button_create(wd_abort);
    lv_obj_set_size(bt_abortKeep, 266, 48);
    lv_obj_set_pos(bt_abortKeep, 25, 148);
    lv_obj_set_style_radius(bt_abortKeep, 8, 0);
    lv_obj_set_style_bg_color(bt_abortKeep, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(bt_abortKeep, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_abortKeep, 1, 0);
    lb_abortKeep = lv_label_create(bt_abortKeep);
    lv_obj_set_style_text_font(lb_abortKeep, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_abortKeep, COL_TEXT, 0);
    lv_obj_center(lb_abortKeep);
    lv_obj_add_event_cb(bt_abortKeep, abortKeepEvent, LV_EVENT_CLICKED, NULL);

    bt_abortDiscard = lv_button_create(wd_abort);
    lv_obj_set_size(bt_abortDiscard, 266, 48);
    lv_obj_set_pos(bt_abortDiscard, 309, 148);
    lv_obj_set_style_radius(bt_abortDiscard, 6, 0);
    lv_obj_set_style_bg_color(bt_abortDiscard, COL_ALARM, 0);
    lb_abortDiscard = lv_label_create(bt_abortDiscard);
    lv_obj_set_style_text_font(lb_abortDiscard, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_abortDiscard, COL_ON_ALARM, 0);
    lv_obj_center(lb_abortDiscard);
    lv_obj_add_event_cb(bt_abortDiscard, abortDiscardEvent, LV_EVENT_CLICKED, NULL);
}

static void abortEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* Os dois caminhos saem do assunto do painel: o botao mora na barra de
     * status, fora do veu dele (AUD-CORE-APP-005). */
    nitroPanelClose();
    /* Gravando, o botao PERGUNTA (R-8). O toque repetido com a pergunta aberta
     * so a mantem aberta: o botao mora na barra de status, fora do veu. */
    if(examFlowState() == EXAM_RECORDING) {
        abortDlgOpen();
        return;
    }
    abortDlgClose();   /* a pergunta do "Repetir" nao fica aberta para a volta */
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

/* OS LIMITES DE ALARME A PARTIR DA MONITORACAO (decisao 4 do RT, 18/11/2026,
 * AUD-CORE-APP-010, RS-ALM-04). Com o exame gravando a tela inicial e
 * inalcancavel, e com ela os ajustes: mudar um limite exigia finalizar ou
 * descartar o exame. Abre so a tela de limites, sem Service e sem apagar
 * exame; o Voltar dela volta para ca, e a gravacao segue por tras. */
static void limitsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    nitroPanelClose();
    loadCalAlarmsScreen();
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
    lv_obj_set_style_text_font(sc, SCALE_FONT, 0);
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

/** Pilula da vista larga: nome, valor e unidade numa fileira, 36 px de altura.
 *
 *  A area de toque estende 4 px para cada lado — 36 + 8 = 44, o minimo de toque
 *  do projeto. O desenho tem 36 de altura, e engordar a pilula para 44 a
 *  deixaria mais alta que o bloco do paciente ao lado. */
static lv_obj_t * buildPill(lv_obj_t * parent, lv_coord_t x, lv_coord_t w,
                            lv_color_t bg, lv_color_t tinta, lv_color_t tintaSec,
                            const char * nome, const char * unidade, lv_obj_t ** outValor)
{
    lv_obj_t * p = lv_obj_create(parent);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(p, w, 36);
    lv_obj_set_pos(p, x, (PAT_H - 36) / 2);
    lv_obj_set_style_bg_color(p, bg, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_set_style_radius(p, 6, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_set_style_pad_left(p, 12, 0);
    lv_obj_set_style_pad_column(p, 10, 0);
    lv_obj_set_flex_flow(p, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(p, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_ext_click_area(p, 4);

    lv_obj_t * l = lv_label_create(p);
    lv_label_set_text(l, nome);
    lv_obj_set_style_text_font(l, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(l, tintaSec, 0);

    *outValor = lv_label_create(p);
    lv_label_set_text(*outValor, "--");
    lv_obj_set_style_text_font(*outValor, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(*outValor, tinta, 0);

    if(unidade[0]) {
        l = lv_label_create(p);
        lv_label_set_text(l, unidade);
        lv_obj_set_style_text_font(l, &lv_font_tt_14, 0);
        lv_obj_set_style_text_color(l, tintaSec, 0);
    }
    lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
    return p;
}

/*
 * Troca entre a vista de painel (desenho 02) e a larga (desenho 01).
 *
 * COMO SE CHEGA NELA: tocando no bloco REE/RQ — nos cartoes grandes para
 * recolher, nas pilulas para voltar. O desenho nao diz; a escolha e minha, de
 * 21/09/2026, e tem dois motivos: nao pede botao novo numa barra que ja nao tem
 * folga durante alarme, e o gesto e simetrico — o que encolhe e o que se toca.
 * O toque nos GRAFICOS continua abrindo o grafico ampliado, nas duas vistas.
 *
 * Persiste enquanto o aparelho estiver ligado: quem escolheu a larga e sai
 * para os Ajustes volta para a larga.
 */
void calorimeterSetWide(bool wide)
{
    s_wide = wide;

    const lv_coord_t larguraCol = wide ? 800 : CHART_W;
    const lv_coord_t desenho = larguraCol - 8 - (SCALE_W - 4) - (SCALE_W + 6);

    lv_obj_set_width(wd_patRow, larguraCol);
    lv_obj_set_width(wd_chartCol, larguraCol);
    /* De painel, o grafico de gases nao tem escala a direita e ganha a largura
     * dela; na larga os dois tem, e ficam com o MESMO desenho. */
    lv_obj_set_width(chartGas, wide ? desenho : (CHART_W - 8 - (SCALE_W - 4)));
    lv_obj_set_width(chartMetab, desenho);

    if(wide) {
        lv_obj_add_flag(wd_panelCol, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(scVO2R, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(pillREE, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(pillRQ, LV_OBJ_FLAG_HIDDEN);
        /* Estado e cronometro vao para o canto de cima do grafico: a coluna
         * que os mostrava sumiu, e eles sao o que diz se os numeros valem. */
        lv_obj_set_parent(wd_strip, chartMetab);   /* o de cima desde 22/09 */
        lv_obj_set_size(wd_strip, 320, PROW0_H);
        lv_obj_align(wd_strip, LV_ALIGN_TOP_RIGHT, 0, -6);
        /* Encostado no cronometro: com a faixa de 320 e o estado alinhado a
         * esquerda, "Coletando dados" ficava solto no meio do grafico. */
        lv_obj_set_style_text_align(lb_state, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_style_pad_column(wd_strip, 14, 0);
    }
    else {
        lv_obj_remove_flag(wd_panelCol, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(scVO2R, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(pillREE, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(pillRQ, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_parent(wd_strip, wd_panelCol);
        lv_obj_move_to_index(wd_strip, 0);
        lv_obj_set_size(wd_strip, LV_PCT(100), PROW0_H);
        lv_obj_set_style_text_align(lb_state, LV_TEXT_ALIGN_LEFT, 0);
        lv_obj_set_style_pad_column(wd_strip, 4, 0);
    }
}

bool calorimeterIsWide(void)
{
    return s_wide;
}

static void wideToggleEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    calorimeterSetWide(!s_wide);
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

    /* ----- linha de identificacao: quem esta sendo medido -----
     *
     * Ocupa so a largura dos graficos, como no desenho: a coluna de numeros da
     * direita comeca colada no topo.
     *
     * A identificacao VOLTA para a pagina depois de ter subido para a barra em
     * agosto. O motivo de la era duplicacao — o cabecalho mostrava so o nome, e
     * o nome ja estava na barra. Aqui nao ha duplicacao, porque a barra deixa
     * de mostrar o paciente enquanto esta tela estiver na frente (ver o
     * registro de chrome no fim desta funcao) e porque a linha nao repete um
     * nome: ela traz sexo, idade, altura e peso, que sao o que faz um REE de
     * 1.800 kcal/dia ser alto ou baixo para ESTE paciente. */
    lv_obj_t * patRow = lv_obj_create(wd_calorimeterPage);
    wd_patRow = patRow;
    lv_obj_remove_flag(patRow, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(patRow, CHART_W, PAT_H);
    lv_obj_set_pos(patRow, 0, 0);
    lv_obj_set_style_bg_color(patRow, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_width(patRow, 0, 0);
    lv_obj_set_style_radius(patRow, 0, 0);
    lv_obj_set_style_pad_all(patRow, 0, 0);

    /* x e largura de cada campo. O ultimo termina em 446, seis pixels antes da
     * borda da coluna: os valores tem largura fixa, entao o que nao couber vira
     * reticencia dentro do proprio campo e nao invade o vizinho. */
    static const lv_coord_t patX[PAT_FIELDS] = {  12, 152, 244, 290, 364 };
    static const lv_coord_t patW[PAT_FIELDS] = { 134,  86,  40,  68,  70 };
    for(int i = 0; i < PAT_FIELDS; i++) patPair(patRow, i, patX[i], patW[i]);

    /* As duas pilulas da vista larga, onde o desenho 01 as poe: REE preenchida
     * de acento (como o cartao da vista de painel) e RQ neutra. Escondidas na
     * vista de painel — la os cartoes grandes dizem o mesmo. */
    pillREE = buildPill(patRow, 456, 174, COL_ACCENT_DEEP, COL_ON_DEEP, COL_ON_DEEP,
                        "REE", "kcal/d", &lb_pillREE);
    pillRQ  = buildPill(patRow, 636, 156, COL_BG_PANEL, COL_TEXT, COL_TEXT_SEC,
                        "RQ", "", &lb_pillRQ);

    /* ----- tendencias ----- */
    lv_obj_t * chartCol = lv_obj_create(wd_calorimeterPage);
    wd_chartCol = chartCol;
    lv_obj_remove_flag(chartCol, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(chartCol, CHART_W, CHART_H);
    lv_obj_set_pos(chartCol, 0, PAT_H);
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
     * 100..500 desde 22/09/2026 (era 100..400): no exame que passou a rodar no
     * simulador o VO2 vai de 310 a 463, e 20 das 56 amostras passavam de 400 —
     * a curva ficava cortada no teto um terco do tempo.
     *
     * O preco e que valor fora de 100..500 encosta na borda. E aceitavel:
     * plausibilidade ja e vigiada a parte (PLAUS_VO2_*) e o numero exato esta
     * na celula ao lado — este grafico existe para mostrar tendencia. */
    lv_obj_t * scVO2 = NULL;
    chartGas = buildChart(chartCol, 100, 500, &scVO2);
    LV_UNUSED(scVO2);
    srVO2  = lv_chart_add_series(chartGas, COL_ACCENT,   LV_CHART_AXIS_PRIMARY_Y);
    srVCO2 = lv_chart_add_series(chartGas, COL_ACCENT_2, LV_CHART_AXIS_PRIMARY_Y);
    /* Titulo diz a grandeza, a unidade e a janela. Sem isso a curva mostra
     * forma mas nao diz de que nem de quando — e "ultimos 10 min" muda a
     * leitura tanto quanto o proprio desenho. */
    /* Em 300px nao cabe titulo mais legenda separada. Entao o titulo E a
     * legenda: cada grandeza pintada com a cor da sua propria curva. Ocupa uma
     * linha so e dispensa o bloco de amostras de cor. */
    /* So o grafico de baixo tem escala a direita (REE); o de cima nao precisa
     * reservar esse espaco e recebe a largura de volta. Os dois comecam no
     * mesmo x; o de baixo termina 44px antes, que e onde a escala do REE mora. */
    lv_obj_set_width(chartGas, CHART_W - 8 - (SCALE_W - 4));

    chartLegend(chartGas, "VO2",      COL_ACCENT,   4);
    chartLegend(chartGas, "/",        COL_TEXT_TER, 40);
    chartLegend(chartGas, "VCO2",     COL_ACCENT_2, 52);
    chartLegend(chartGas, "mL/min",   COL_TEXT_TER, 104);
    /* A janela aparece so no grafico de cima: os dois compartilham a mesma, e
     * repetir embaixo colidia com a escala da direita. */
    /* Sem texto aqui: refreshTrendLegend() escreve a janela real, que depende
     * do passo. Escrever "10 min" nesta linha foi o defeito que o comentario do
     * TREND_STEP ja registrava — rotulo fixo sobre cadencia variavel. */
    /* (A janela mora no grafico de CIMA, que desde 22/09/2026 e o de
     * RQ/EE: e criada la, logo depois da legenda dele.) */

    /* A escala da DIREITA do grafico de cima, so na vista larga. O desenho 01
     * poe VO2 a esquerda e VCO2 a direita, ambas 0-800 — o mesmo eixo nos
     * dois lados. Aqui as duas curvas ja dividem o eixo da esquerda, entao a
     * da direita repete a mesma faixa: serve para os dois graficos terem a
     * MESMA largura de desenho e o tempo cair no mesmo x em cima e embaixo. */
    scVO2R = lv_scale_create(lv_obj_get_parent(chartGas));
    lv_scale_set_mode(scVO2R, LV_SCALE_MODE_VERTICAL_RIGHT);
    lv_scale_set_range(scVO2R, 100, 500);
    lv_scale_set_total_tick_count(scVO2R, 5);
    lv_scale_set_major_tick_every(scVO2R, 2);
    lv_scale_set_label_show(scVO2R, true);
    lv_obj_set_style_text_font(scVO2R, SCALE_FONT, 0);
    lv_obj_set_style_text_color(scVO2R, COL_TEXT_TER, 0);
    lv_obj_set_style_line_color(scVO2R, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_line_color(scVO2R, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_line_color(scVO2R, COL_BORDER, LV_PART_INDICATOR);
    lv_obj_set_style_pad_ver(scVO2R, 8, 0);
    lv_obj_set_size(scVO2R, SCALE_W + 6, LV_PCT(100));
    lv_obj_align(scVO2R, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_remove_flag(scVO2R, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(scVO2R, LV_OBJ_FLAG_HIDDEN);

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
     * curva rastejando no terco de baixo — com o chao em zero. Desde 22/09/2026
     * a faixa e 1000..4000: o exame do simulador vai de 2189 a 3218, e 9 das 56
     * amostras passavam do teto de 3000. Com o chao em 1000, os 4000 nao
     * achatam a curva, e o chao e o mesmo do desenho do William. */
    lv_obj_t * scRQ = NULL;
    chartMetab = buildChart(chartCol, 60, 140, &scRQ);
    lv_chart_set_range(chartMetab, LV_CHART_AXIS_SECONDARY_Y, 1000, 4000);
    /* RQ no seu proprio violeta, e nao mais no ACCENT: ver COL_CURVE_RQ. */
    srRQ  = lv_chart_add_series(chartMetab, COL_CURVE_RQ, LV_CHART_AXIS_PRIMARY_Y);
    /* EE na sua propria cor, e nao no azul do VCO2: ver COL_CURVE_EE. */
    srREE = lv_chart_add_series(chartMetab, COL_CURVE_EE, LV_CHART_AXIS_SECONDARY_Y);
    chartLegend(chartMetab, "RQ",       COL_CURVE_RQ, 4);
    chartLegend(chartMetab, "/",        COL_TEXT_TER, 32);
    chartLegend(chartMetab, "EE",       COL_CURVE_EE, 44);
    lb_kcalDayLeg = chartLegend(chartMetab, TXT(STR_KCAL_DAY), COL_TEXT_TER, 74);
    lb_trendWindow = chartLegend(chartMetab, "", COL_TEXT_TER, 208);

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

    lv_obj_t * scREE = lv_scale_create(lv_obj_get_parent(chartMetab));
    lv_scale_set_mode(scREE, LV_SCALE_MODE_VERTICAL_RIGHT);
    lv_scale_set_range(scREE, 1000, 4000);
    lv_scale_set_total_tick_count(scREE, 5);
    lv_scale_set_major_tick_every(scREE, 2);
    lv_scale_set_label_show(scREE, true);
    lv_obj_set_style_text_font(scREE, SCALE_FONT, 0);
    lv_obj_set_style_text_color(scREE, COL_TEXT_TER, 0);
    lv_obj_set_style_line_color(scREE, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_line_color(scREE, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_line_color(scREE, COL_BORDER, LV_PART_INDICATOR);
    lv_obj_set_style_pad_ver(scREE, 8, 0);
    lv_obj_set_size(scREE, SCALE_W + 6, LV_PCT(100));
    lv_obj_align(scREE, LV_ALIGN_RIGHT_MID, 0, 0);

    /* RQ/EE EM CIMA, VO2/VCO2 EMBAIXO, desde 22/09/2026 (pedido: "inverte os
     * graficos de posicao"). Os dois graficos continuam sendo o que eram —
     * series, escalas, o toque que abre o ampliado —; so a ordem na coluna
     * mudou. O de gases segue sem escala a direita na vista de painel. */
    lv_obj_move_to_index(lv_obj_get_parent(chartMetab), 0);

    buildInfoPanel();
    buildNotePanel();
    buildAbortPanel();

    lv_obj_add_flag(chartGas, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(chartGas, chartTapEvent, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)CAL_CHART_GASES);
    lv_obj_add_flag(chartMetab, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(chartMetab, chartTapEvent, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)CAL_CHART_METAB);

    /* ----- coluna dos numeros, a direita -----
     *
     * Ordem de leitura de cima para baixo, como no desenho do William: o que
     * decide conduta primeiro (REE e RQ), depois o que foi medido de fato
     * (VO2 e VCO2), depois quanto a medida merece confianca e de onde veio a
     * energia (os quatro arcos), e por ultimo os parametros de ventilacao. Os
     * dois botoes de acao fecham a coluna. */
    lv_obj_t * panelCol = lv_obj_create(wd_calorimeterPage);
    wd_panelCol = panelCol;
    lv_obj_remove_flag(panelCol, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(panelCol, PANEL_W, CAL_H);
    lv_obj_set_pos(panelCol, CHART_W, 0);
    lv_obj_set_style_bg_opa(panelCol, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(panelCol, 0, 0);
    lv_obj_set_style_pad_all(panelCol, 4, 0);
    lv_obj_set_style_pad_row(panelCol, 4, 0);
    lv_obj_set_flex_flow(panelCol, LV_FLEX_FLOW_COLUMN);

    /* Faixa fina de estado e cronometro.
     *
     * NAO esta no desenho, e entra assim mesmo. O desenho poe o relogio de
     * PAREDE na barra do topo, que nao diz ha quanto tempo o paciente esta
     * sendo medido, e nao tem onde dizer o estado ("Coletando", "SINAL RUIM") —
     * que e justamente o rotulo que informa se os numeros abaixo valem alguma
     * coisa. Vinte e quatro pixels e o preco. */
    lv_obj_t * strip = buildRow(panelCol, PROW0_H);
    wd_strip = strip;
    /* Nao clicavel: na vista larga esta faixa vai para dentro do grafico de
     * cima, e clicavel ela engoliria o toque que abre o grafico ampliado. */
    lv_obj_remove_flag(strip, LV_OBJ_FLAG_CLICKABLE);

    lb_state = lv_label_create(strip);
    lv_obj_set_style_text_font(lb_state, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_state, COL_TEXT_SEC, 0);
    lv_obj_set_flex_grow(lb_state, 1);

    lb_elapsed = lv_label_create(strip);
    lv_obj_set_style_text_font(lb_elapsed, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_elapsed, COL_TEXT_SEC, 0);

    /* ----- os dois parametros de decisao ----- */
    lv_obj_t * row1 = buildRow(panelCol, PROW1_H);
    buildCell(&cell[CELL_REE], row1, "REE", "kcal/d", &lv_font_tt_44);
    buildCell(&cell[CELL_RQ],  row1, "RQ",  "",       &lv_font_tt_44);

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

    /* A unidade sobe para debaixo do valor, em vez de ficar no rodape.
     *
     * No rodape ela divide a linha com a frase do predito, e "predito
     * indisponivel" tem 150px num cartao de 168: as duas se sobrepunham. Nao
     * era conta errada, era conta que eu nao fiz — apareceu na captura. */
    for(int i = 0; i < 2; i++) {
        calCell_t id = (i == 0) ? CELL_REE : CELL_RQ;
        lv_obj_set_style_text_font(cell[id].lb_label, &lv_font_tt_20, 0);
        lv_obj_align(cell[id].lb_label, LV_ALIGN_TOP_LEFT, 8, 2);
        lv_obj_align(cell[id].lb_value, LV_ALIGN_TOP_RIGHT, -8, 22);
        lv_obj_align(cell[id].lb_unit,  LV_ALIGN_TOP_RIGHT, -8, 68);
    }

    /* A REE e o parametro que orienta a prescricao (ERU-P01), e no desenho do
     * William ela e o unico cartao PREENCHIDO com a cor de acento — nao um
     * cartao escuro com borda colorida, que era como ela se destacava aqui.
     *
     * Tinta BRANCA, como no desenho, desde 22/09/2026 (pedido do William). Por
     * isso o preenchimento e o ACCENT_DEEP, e nao o ACCENT: branco sobre o
     * teal claro do ardosia dava 2,89. Tinta de papel ON_* e nao BG_APP — ver
     * o A-04 em AUDITORIA_TEMAS.md. */
    lv_obj_set_style_bg_color(cell[CELL_REE].box, COL_ACCENT_DEEP, 0);
    lv_obj_set_style_border_color(cell[CELL_REE].box, COL_ACCENT_DEEP, 0);
    lv_obj_set_style_text_color(cell[CELL_REE].lb_label, COL_ON_DEEP, 0);
    lv_obj_set_style_text_color(cell[CELL_REE].lb_value, COL_ON_DEEP, 0);
    lv_obj_set_style_text_color(cell[CELL_REE].lb_unit,  COL_ON_DEEP, 0);
    lv_obj_set_style_text_color(cell[CELL_REE].lb_sub,   COL_ON_DEEP, 0);

    /* ----- o par medido diretamente ----- */
    lv_obj_t * row2 = buildRow(panelCol, PROW2_H);
    buildCell(&cell[CELL_VO2],  row2, "VO2",  "mL/min", &lv_font_tt_44);
    buildCell(&cell[CELL_VCO2], row2, "VCO2", "mL/min", &lv_font_tt_44);
    stackCell(&cell[CELL_VO2],  &lv_font_tt_20, 20);
    stackCell(&cell[CELL_VCO2], &lv_font_tt_20, 20);

    /* ----- quanto a medida variou, e de onde veio a energia -----
     *
     * Os dois primeiros arcos sao COEFICIENTE DE VARIACAO, onde menor e melhor
     * e o limite de 10% troca a cor. Os dois ultimos sao COMPOSICAO, somam 100%
     * e nao tem limite para trocar cor nenhuma. Ficam lado a lado porque o
     * desenho os poe assim e porque as quatro leituras descrevem a MEDIDA, e
     * nao o paciente.
     *
     * Sao CINCO desde a D-20 (27/10/2026). Em 17/09/2026 o Thiago tirou o
     * quinto, "PROT 13", porque a oxidacao proteica exige nitrogenio
     * urinario de 24 horas, que o aparelho nao mede: numero ali seria medida
     * inventada. Agora o nitrogenio e DIGITADO, tocando no proprio arco, e
     * sem ele o PROT mostra "--". Cinza neutro: as cores que sobram no tema
     * sao reservadas (alarme, aviso, RQ, aprovado). */
    lv_obj_t * row3 = buildRow(panelCol, PROW3_H);
    buildVarArc(&arcVO2,  row3, "VO2",          20,  COL_ACCENT);
    buildVarArc(&arcVCO2, row3, "VCO2",         20,  COL_ACCENT);
    buildVarArc(&arcFat,  row3, TXT(STR_FAT),  100,  COL_ACCENT);
    buildVarArc(&arcCho,  row3, TXT(STR_CARB), 100,  COL_ACCENT_2);
    buildVarArc(&arcProt, row3, TXT(STR_PROT), 100,  COL_TEXT_SEC);
    /* A celula ja nasce clicavel (lv_obj); o flag fica explicito. Quem
     * deixa o toque chegar nela e o arco NAO ser clicavel (buildVarArc). */
    lv_obj_add_flag(arcProt.cel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(arcProt.cel, protTapEvent, LV_EVENT_CLICKED, NULL);

    /* ----- os quatro que mudam com o modo ----- */
    lv_obj_t * row4 = buildRow(panelCol, PROW4_H);
    buildCell(&cell[CELL_S1], row4, "", "", &lv_font_tt_28);
    buildCell(&cell[CELL_S2], row4, "", "", &lv_font_tt_28);
    buildCell(&cell[CELL_S3], row4, "", "", &lv_font_tt_28);
    buildCell(&cell[CELL_S4], row4, "", "", &lv_font_tt_28);
    for(int i = CELL_S1; i <= CELL_S4; i++)
        stackCell(&cell[i], &lv_font_tt_16, 13);

    /* ----- as duas acoes -----
     *
     * 44px de altura = 8,4mm na tela de 7". Os calorimetros de referencia usam
     * ~9mm nesta barra; abaixo disso fica ruim de acertar com luva. Por isso a
     * faixa tem 50: os botoes sao TOUCH_MIN e sobram 3px de respiro. */
    lv_obj_t * row5 = buildRow(panelCol, PROW5_H);

    /* Os limites (decisao 4): estreito e sem icone, para "Marcar evento" e o
     * botao de gravar continuarem cabendo inteiros. */
    bt_limits = lv_button_create(row5);
    lv_obj_set_height(bt_limits, TOUCH_MIN);
    lv_obj_set_width(bt_limits, 72);
    lv_obj_set_style_bg_color(bt_limits, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_limits, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_limits, 1, 0);
    lv_obj_set_style_radius(bt_limits, 6, 0);
    lv_obj_set_style_pad_hor(bt_limits, 4, 0);
    lb_limits = lv_label_create(bt_limits);
    lv_obj_set_style_text_font(lb_limits, &lv_font_tt_16, 0);
    lv_obj_center(lb_limits);
    lv_obj_add_event_cb(bt_limits, limitsEvent, LV_EVENT_CLICKED, NULL);

    bt_marker = lv_button_create(row5);
    lv_obj_set_height(bt_marker, TOUCH_MIN);
    lv_obj_set_flex_grow(bt_marker, 1);
    lv_obj_set_style_bg_color(bt_marker, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_marker, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_marker, 1, 0);
    lv_obj_set_style_radius(bt_marker, 6, 0);
    footerIcon(bt_marker, lucide_flag, COL_TEXT);
    lb_marker = lv_label_create(bt_marker);
    lv_obj_set_style_text_font(lb_marker, &lv_font_tt_16, 0);
    lv_obj_add_event_cb(bt_marker, markerEvent, LV_EVENT_CLICKED, NULL);

    bt_record = lv_button_create(row5);
    lv_obj_set_height(bt_record, TOUCH_MIN);
    lv_obj_set_flex_grow(bt_record, 1);
    lv_obj_set_style_bg_color(bt_record, COL_ACCENT, 0);
    lv_obj_set_style_radius(bt_record, 6, 0);
    /* O ponto vermelho do desenho: e o simbolo universal de GRAVAR, e fica so
     * enquanto nao se grava. Durante a gravacao o botao vira "Finalizar
     * teste", preenchido de acento e com o disquete — a acao principal da
     * hora. Tres objetos no mesmo botao e o flex centraliza os visiveis. */
    dot_record = lv_obj_create(bt_record);
    lv_obj_remove_flag(dot_record, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(dot_record, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(dot_record, 14, 14);
    lv_obj_set_style_radius(dot_record, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot_record, COL_ALARM, 0);
    lv_obj_set_style_border_width(dot_record, 0, 0);
    ic_record = footerIcon(bt_record, lucide_save, COL_ON_ACCENT);
    lb_record = lv_label_create(bt_record);
    lv_obj_set_style_text_font(lb_record, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_record, COL_ON_ACCENT, 0);
    lv_obj_add_event_cb(bt_record, recordEvent, LV_EVENT_CLICKED, NULL);

    /* ----- o que esta tela poe na barra de status -----
     *
     * Decisao do Thiago em 17/09/2026, e e o que o desenho mostra: o canto
     * superior esquerdo leva o botao de sair e a barra leva o modo do teste.
     *
     * A barra e o unico objeto que guiShowPage nunca esconde, entao quem poe
     * algo ali tem de dizer a qual pagina aquilo pertence — senao o Abortar da
     * monitoracao fica clicavel de dentro da tela de ajustes. Os tres nascem
     * escondidos porque esta funcao roda na partida, com outra tela na frente. */
    bt_avgToggle = lv_button_create(StatusBar);
    lv_obj_set_size(bt_avgToggle, 36, 30);
    lv_obj_align(bt_avgToggle, LV_ALIGN_LEFT_MID, 6, 0);
    lv_obj_set_style_bg_color(bt_avgToggle, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_avgToggle, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_avgToggle, 1, 0);
    lv_obj_set_style_radius(bt_avgToggle, 6, 0);
    lv_obj_set_style_pad_all(bt_avgToggle, 0, 0);
    /* Dois icones no mesmo botao, um visivel por vez: a casa e glifo de FONTE
     * (ICON_HOME) e o parar e IMAGEM (lucide_square) — nao ha casa no conjunto
     * lucide embarcado nem quadrado na fonte. Objeto escondido nao entra no
     * layout flex, entao o que sobra fica centralizado sozinho. */
    ic_avgHome = lv_label_create(bt_avgToggle);
    lv_label_set_text(ic_avgHome, ICON_HOME);
    lv_obj_set_style_text_font(ic_avgHome, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(ic_avgHome, COL_TEXT_SEC, 0);
    ic_avgToggle = footerIcon(bt_avgToggle, lucide_square, COL_ALARM);
    lv_obj_add_flag(ic_avgToggle, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(bt_avgToggle, abortEvent, LV_EVENT_CLICKED, NULL);

    bt_info = lv_button_create(StatusBar);
    lv_obj_set_size(bt_info, 36, 30);
    /* -136 e nao -96: o sino do silenciar mora em -96 e tem 20px de largura. */
    lv_obj_align(bt_info, LV_ALIGN_RIGHT_MID, -136, 0);
    lv_obj_set_style_bg_color(bt_info, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_info, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_info, 1, 0);
    lv_obj_set_style_radius(bt_info, 6, 0);
    lv_obj_set_style_pad_all(bt_info, 0, 0);
    footerIcon(bt_info, lucide_info, COL_TEXT);
    lv_obj_add_event_cb(bt_info, infoEvent, LV_EVENT_CLICKED, NULL);

    lb_barMode = lv_label_create(StatusBar);
    lv_obj_set_style_text_font(lb_barMode, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_barMode, COL_TEXT_SEC, 0);
    lv_obj_align(lb_barMode, LV_ALIGN_LEFT_MID, 52, 0);

    lv_obj_add_flag(bt_avgToggle, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(bt_info,      LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(lb_barMode,   LV_OBJ_FLAG_HIDDEN);

    guiRegisterChrome(wd_calorimeterPage, bt_avgToggle, true);
    guiRegisterChrome(wd_calorimeterPage, bt_info,      true);
    guiRegisterChrome(wd_calorimeterPage, lb_barMode,   true);
    /* E a identificacao do paciente SAI da barra enquanto esta tela estiver na
     * frente: aqui ela aparece inteira, com sexo, idade, altura e peso. Sem
     * isto o nome apareceria duas vezes — e por baixo do botao de sair, que
     * ocupa justamente o canto onde ele mora. */
    guiRegisterChrome(wd_calorimeterPage, appStatusPatientLabel(), false);

    /* O bloco REE/RQ alterna as vistas — ver calorimeterSetWide. */
    lv_obj_t * const alterna[] = { cell[CELL_REE].box, cell[CELL_RQ].box, pillREE, pillRQ };
    for(unsigned i = 0; i < sizeof(alterna) / sizeof(alterna[0]); i++) {
        lv_obj_add_flag(alterna[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(alterna[i], wideToggleEvent, LV_EVENT_CLICKED, NULL);
    }

    /* No simulador, ESPONTANEO desde 22/09/2026 (decisao do Thiago): o exame
     * que ele reproduz e de respiracao espontanea em ar ambiente e nao traz
     * frequencia respiratoria, entao no modo Ventilador VT e FR sairiam zero.
     * O aparelho continua abrindo em Ventilador. */
#ifdef QT_SIM
    calorimeterSetMode(MODE_SPONTANEOUS);
#else
    calorimeterSetMode(MODE_VENTILATOR);
#endif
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

    if(examFlowPatientConnected() && !sensorsLinkUp()) {
        /* SEM COMUNICACAO (R16-02, 16/10/2026). Precede tudo, pelo motivo do
         * sinal ruim logo abaixo: sem enlace nao ha numero. Ate aqui o
         * cabecalho dizia "Coletando dados" sobre os ultimos valores aceitos,
         * que sao plausiveis, com a faixa de alarme dizendo o contrario. Sem
         * paciente ligado fica o estado, como fica no sinal ruim: o exame
         * finalizado pelo operador continua dizendo que foi salvo, e a faixa
         * diz o resto. Depois do teto de 24 h o paciente segue ligado (D-10):
         * ali o problema do sinal vem antes do aviso do teto. */
        txt = TXT(STR_LINK_DOWN);
        col = COL_ALARM;
    }
    else if(!signalOk) {
        /* Precede o estado de gravacao: se o sinal nao presta, saber que
         * estamos coletando e irrelevante — o que importa e que o numero na
         * tela nao deve orientar conduta. Mensagem literal e acionavel. */
        txt = TXT(STR_SIGNAL_BAD);
        col = COL_ALARM;
    }
    else switch(examFlowState()) {
        case EXAM_RECORDING: txt = TXT(STR_COLLECTING);     col = COL_ACCENT;   break;
        case EXAM_FINISHED:
            /* ENCERRADO PELO TETO DE 24 H (P-23, 13/10/2026). O exame para
             * sozinho, salvo, e ate aqui a tela dizia "Teste finalizado" em
             * verde, como se alguem tivesse tocado em finalizar. Quem volta
             * horas depois precisa saber que a gravacao PAROU, e por que. */
            if(examFlowAutoFinished()) { txt = TXT(STR_AUTO_FINISHED); col = COL_WARN; }
            else                       { txt = TXT(STR_TEST_DONE);     col = COL_OK;   }
            break;
        case EXAM_READY:     txt = TXT(STR_READY_TO_START); col = COL_TEXT_SEC; break;
        default:             txt = TXT(hmbl.monitor.testMode == MODE_VENTILATOR
                                          ? STR_MODE_VENT_HDR : STR_MODE_SPONT_HDR);
                             col = COL_TEXT_SEC;       break;
    }

    lv_label_set_text(lb_state, txt);
    lv_obj_set_style_text_color(lb_state, col, 0);

    /* O botao primario muda de significado com o estado: antes de gravar ele
     * inicia, durante ele finaliza. Dois botoes separados dariam ao operador a
     * chance de finalizar um exame que nunca comecou. */
    /* Tres textos, um por situacao: gravando, ja salvo, e pronto para comecar.
     * Sem o "Novo exame" o operador nao teria pista de que o botao volta a
     * funcionar depois de finalizar. */
    const bool espera = examFlowState() != EXAM_RECORDING && !magPodeIniciar();
    lv_label_set_text(lb_record,
                      TXT(espera                            ? STR_MAG_WAIT_BTN :
                          examFlowState() == EXAM_RECORDING ? STR_SAVE_FINISH :
                          examFlowState() == EXAM_FINISHED  ? STR_NEW_EXAM_BTN :
                                                              STR_START_REC));

    /* Trava do toque duplo (R16-22, decisao D-17 do Thiago, 16/10/2026). O
     * botao troca de funcao no toque, e o segundo toque de um duplo caia na
     * funcao nova: comecava e encerrava o exame na hora, ou, vindo do
     * encerrado, gravava um exame vazio. A troca e vista AQUI, e nao no evento
     * do toque, porque o teto de 24 h tambem troca a funcao. Abrir a tela nao
     * conta como troca (recordFuncao volta a -1 em loadCalorimeterScreen). */
    {
        const int funcao = (examFlowState() == EXAM_RECORDING) ? 1
                         : (examFlowState() == EXAM_FINISHED)  ? 2 : 0;
        if(recordFuncao >= 0 && funcao != recordFuncao) {
            recordMudouEm = lv_tick_get();
            recordTravado = true;
        }
        recordFuncao = funcao;
    }

    /* Gravando, o botao da esquerda descarta e por isso e vermelho. Fora da
     * gravacao ele so sai da tela: vermelho ali sugeriria perda de dado onde
     * nao ha nenhuma. */
    bool rec = (examFlowState() == EXAM_RECORDING);

    /* Gravar e finalizar nao se parecem: fora da gravacao o botao e escuro com
     * o ponto vermelho (desenho 02); durante, preenchido de acento com o
     * disquete. Quem olha de relance sabe em que estado esta sem ler. */
    lv_obj_set_style_bg_color(bt_record, rec ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_record, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_record, rec ? 0 : 1, 0);
    lv_obj_set_style_text_color(lb_record, rec ? COL_ON_ACCENT : espera ? COL_TEXT_SEC : COL_TEXT, 0);
    if(rec) { lv_obj_add_flag(dot_record, LV_OBJ_FLAG_HIDDEN);
              lv_obj_remove_flag(ic_record, LV_OBJ_FLAG_HIDDEN); }
    else    { lv_obj_remove_flag(dot_record, LV_OBJ_FLAG_HIDDEN);
              lv_obj_add_flag(ic_record, LV_OBJ_FLAG_HIDDEN); }
    /* Esperando, o ponto de gravar sai: nao ha gravacao a comecar, e com ele
     * "Aguarde, zerando" encostava na borda do botao. */
    if(espera) lv_obj_add_flag(dot_record, LV_OBJ_FLAG_HIDDEN);
    lv_color_t abortCol = rec ? COL_ALARM : COL_TEXT_SEC;

    /* Na barra o botao troca de ICONE e nao de rotulo — nao cabe texto ali.
     * Casa quando ele so sai da tela; quadrado de parar quando ele descarta o
     * exame, e vermelho so nesse caso, que e o unico em que ha dado a perder. */
    if(rec) {
        lv_obj_add_flag(ic_avgHome, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(ic_avgToggle, LV_OBJ_FLAG_HIDDEN);
    }
    else {
        lv_obj_remove_flag(ic_avgHome, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(ic_avgToggle, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_style_text_color(ic_avgHome, abortCol, 0);
    lv_obj_set_style_border_color(bt_avgToggle, rec ? COL_ALARM : COL_BORDER, 0);
    lv_obj_set_style_image_recolor(ic_avgToggle, abortCol, 0);

    lv_label_set_text(lb_marker, TXT(STR_MARKER));
    lv_label_set_text(lb_limits, TXT(STR_LIMITS_BTN));

    dlgTexts();

    /* Os dois arcos de substrato levam rotulo traduzido; os de variabilidade
     * sao siglas de grandeza e nao mudam de idioma. */
    lv_label_set_text(arcFat.lb_name, TXT(STR_FAT));
    lv_label_set_text(arcCho.lb_name, TXT(STR_CARB));
    lv_label_set_text(arcProt.lb_name, TXT(STR_PROT));
    refreshPatientRow();

    /* Estes dois sao escritos na criacao dos widgets e nao por nenhuma tarefa
     * periodica, entao sem reaplicar aqui ficariam no idioma em que a tela
     * nasceu. A dica do RQ traz a vantagem extra de acertar o separador
     * decimal: "normal 0,70-1,00" em portugues, "normal 0.70-1.00" em ingles. */
    lv_label_set_text(cell[CELL_RQ].lb_sub, TXT(STR_RQ_NORMAL));
    lv_label_set_text(lb_infoClose,         TXT(STR_CLOSE));
    dailyApplyTexts();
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
    /* Sem duas leituras nao ha dispersao a medir, e sem media nao ha em relacao
     * a que medir: as duas saidas dizem "sem dado", e nao "zero" (R-5). */
    if(n < 2) return CV_NO_DATA;

    float sum = 0.0f;
    for(uint16_t i = 0; i < n; i++) sum += hist[i];
    float mean = sum / n;
    if(mean < VAR_MEAN_MIN) return CV_NO_DATA;

    float acc = 0.0f;
    for(uint16_t i = 0; i < n; i++) {
        float d = hist[i] - mean;
        acc += d * d;
    }
    const float cv = (sqrtf(acc / n) / mean) * 100.0f;
    /* O teto protege a conversao para inteiro do arco e do painel de Info. */
    return (cv > CV_SHOW_MAX) ? CV_SHOW_MAX : cv;
}

static void updateVarArc(varArc_t * v, float cv)
{
    if(cv < 0.0f) {
        /* SEM DADO: arco vazio, cor neutra e "--". Nem verde nem ambar: as duas
         * cores afirmam algo sobre o paciente, e aqui nao ha o que afirmar. */
        lv_arc_set_value(v->arc, 0);
        lv_obj_set_style_arc_color(v->arc, COL_TEXT_SEC, LV_PART_INDICATOR);
        lv_obj_set_style_text_color(v->lb_value, COL_TEXT_SEC, 0);
        lv_label_set_text(v->lb_value, "--");
        return;
    }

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
 * Composicao da energia nos tres arcos de substrato (substrates.h).
 *
 * SEM O NITROGENIO, o RQ medido e o RQ nao proteico, como desde a D-19, e
 * GORD + CARB somam 100 %; o PROT mostra "--" na cor neutra, que e "nao
 * informado" e nao "zero". COM O NITROGENIO (D-20), a proteina sai do VO2
 * e do VCO2 antes, e os tres somam 100 %.
 */
static void setSubstrato(varArc_t * v, bool ok, int pct)
{
    lv_arc_set_value(v->arc, ok ? pct : 0);
    lv_obj_set_style_text_color(v->lb_value, ok ? COL_TEXT : COL_TEXT_SEC, 0);
    if(ok) lv_label_set_text_fmt(v->lb_value, "%d%%", pct);
    else   lv_label_set_text(v->lb_value, "--");
}

static void updateSubstrates(float rq, float vo2, float vco2)
{
    /* SEM RQ (14/10/2026): derive() devolve RQ zero quando nao ha consumo
     * de oxigenio mensuravel (R-5), e o zero ja caiu no limite de baixo,
     * com "GORD 100 %" e "CARB 0 %" na tela. Sem composicao, arco vazio,
     * cor neutra e "--" nos tres. */
    const substrates_t c = substratesCompute(rq, vo2, vco2, hmbl.monitor.urineN_dg);
    setSubstrato(&arcFat,  c.ok, c.fat);
    setSubstrato(&arcCho,  c.ok, c.cho);
    setSubstrato(&arcProt, c.ok && c.hasProt, c.prot);
}

/** Os tres arcos ja, com o valor de agora (ou "--" sem medida de agora):
 *  depois de gravar o nitrogenio, sem esperar o proximo tique. */
static void refreshSubstrates(void)
{
    if(sensorsReadingCurrent())
        updateSubstrates(hmbl.sensorData.RQ, hmbl.sensorData.VO2, hmbl.sensorData.VCO2);
    else
        updateSubstrates(0.0f, 0.0f, 0.0f);
}

/** Grava o nitrogenio digitado no painel (D-20). */
static bool protSave(uint16_t dg)
{
    if(!examFlowSetUrineN(dg)) return false;
    refreshSubstrates();
    return true;
}

/** Toque no arco PROT: abre o painel do nitrogenio. Em exame encerrado de
 *  formato antigo ele abre para dizer que nao guarda (examStoreHasUrineN). */
static void protTapEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    bool pode = true;
    if(examFlowState() == EXAM_FINISHED && examFlowLastExamId() != 0u)
        pode = examStoreHasUrineN(examFlowLastExamId());
    nitroPanelOpen(wd_calorimeterPage, CAL_H, hmbl.monitor.urineN_dg, pode, protSave);
}

/**
 * SEM MEDIDA DE AGORA, "--" em tudo o que e numero (R16-02, 16/10/2026).
 *
 * Com o enlace caido, ou com o ultimo quadro recusado, o que esta em
 * hmbl.sensorData e o ultimo valor ACEITO. Ate aqui a monitoracao o mostrava
 * como de agora: REE e VO2 em cor normal, os arcos de CV em 0 % verde, e a
 * faixa de alarme dizendo "Sem comunicacao" logo acima. A tela inicial ja
 * punha "--" sem enlace (calHome.c); e a mesma regra, estendida ao quadro
 * recusado.
 *
 * A COR FICA A DE CADA CARTAO, de proposito: o "--" da REE continua na tinta do
 * preenchimento de acento, e tinta secundaria ali seria contraste que a
 * auditoria nao mediu (A-04). So o RQ muda, como ja mudava sem RQ (P-12).
 */
static void semMedidaNaTela(void)
{
    updateVarArc(&arcVO2,  CV_NO_DATA);
    updateVarArc(&arcVCO2, CV_NO_DATA);
    updateSubstrates(0.0f, 0.0f, 0.0f);     /* sem RQ: arcos vazios e "--" */

    static const calCell_t numeros[] = {
        CELL_REE, CELL_RQ, CELL_VO2, CELL_VCO2, CELL_S1, CELL_S2, CELL_S3, CELL_S4
    };
    for(uint32_t i = 0; i < sizeof(numeros) / sizeof(numeros[0]); i++)
        lv_label_set_text(cell[numeros[i]].lb_value, "--");
    lv_obj_set_style_text_color(cell[CELL_RQ].lb_value, COL_TEXT_SEC, 0);

    lv_label_set_text(lb_pillREE, "--");
    lv_label_set_text(lb_pillRQ,  "--");
    lv_obj_set_style_text_color(lb_pillRQ, COL_TEXT_SEC, 0);

    if(cell[CELL_REE].lb_sub)
        lv_label_set_text_fmt(cell[CELL_REE].lb_sub, "--%% %s", TXT(STR_PRED_PCT));
}

/** Zera as quatro series de tendencia e a de FiO2, sem tocar na de energia.
 *
 *  Chamada quando o passo muda: os pontos ja desenhados sao de outra cadencia
 *  e nao podem dividir eixo com os novos. A de energia fica de fora porque ela
 *  acumula desde o inicio do exame e tem passo proprio, que ja se adapta. */
static void calorimeterResetTrends(void)
{
    /* Pode ser chamada ao comecar a gravar antes de a tela existir (a semeadura
     * de demonstracao grava no arranque): sem grafico, so os vetores. */
    if(chartGas && chartMetab) {
    lv_chart_set_all_value(chartGas,    srVO2,  LV_CHART_POINT_NONE);
    lv_chart_set_all_value(chartGas,    srVCO2, LV_CHART_POINT_NONE);
    lv_chart_set_all_value(chartMetab, srRQ,   LV_CHART_POINT_NONE);
    lv_chart_set_all_value(chartMetab, srREE,  LV_CHART_POINT_NONE);
    }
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
    /* O timer da tela so REDESENHA (R-4, 06/10/2026). O exame anda por
     * examTimerTick(), chamado do laco principal com o tempo real. */
    const uint32_t perfInicio = perf_start();
    calorimeterStep(0u, true);
    perf_note(&g_perf.cal_us, &g_perf.cal_max_us, perf_stop_us(perfInicio));
}

/**
 * Um passo da monitoracao.
 *
 * @param dtMs milissegundos de tempo REAL desde o passo anterior do modelo. Zero
 *             quer dizer "nao passou tempo": so redesenha.
 * @param tela true para atualizar os widgets. O laco principal chama com false;
 *             o timer da tela e a entrada na tela, com dtMs zero e true.
 *
 * HISTORIA.
 *  - 24/09/2026 (R4-02): a entrada na tela deixou de andar o exame. Antes cada
 *    volta dos graficos ampliados somava 500 ms: 40 idas e voltas, 20 s e 2
 *    amostras a mais sem tempo nenhum ter passado.
 *  - 06/10/2026 (R-4, decisao D-4): o passo fixo de 500 ms saiu. O exame andava
 *    500 ms a cada disparo do timer da tela, e o timer do LVGL nao recupera
 *    atraso: medido no simulador, o exame registrava de 81 % a 100 % do tempo
 *    real, conforme o periodo do laco. Agora o tempo vem de quem chama.
 *
 * A JANELA DE 5 MIN continua recebendo uma leitura a cada CAL_TASK_MS de tempo
 * real, por um acumulador proprio: sao 600 leituras, e chamada a cada volta do
 * laco ela encheria em segundos. Uma leitura por chamada, no maximo: depois de
 * um atraso nao se repete a mesma leitura varias vezes (D-4).
 */
static void calorimeterStep(uint32_t dtMs, bool tela)
{
    /* Antes de a tela existir nao ha o que avancar nem o que desenhar: o laco
     * principal chama isto desde o arranque, e o splash monta as telas depois. */
    if(wd_calorimeterPage == NULL) return;

    const bool avanca = (dtMs > 0u);
    static uint32_t varAccMs;
    bool leituraNova = false;

    /* SEM EXAME, NADA ENTRA NO HISTORICO (22/09/2026). Esta tarefa nao para
     * depois da primeira visita a monitoracao, e o historico (tendencia e
     * janela de variabilidade) nao e zerado entre exames. Sem exame o sensor le
     * o ar: os pontos de VO2 zero entravam no grafico do exame seguinte como
     * uma queda ate o chao, e na janela de 5 min do estado estacionario como
     * zeros. Apareceu quando o simulador passou a mandar o ar sem exame.
     *
     * A PREPARACAO TAMBEM FICA DE FORA (P-25, decisao de 12/10/2026). No
     * cadastro e na calibracao o analisador le o ar ou o gas de referencia, e
     * esses pontos chegavam a tela de "Pronto" do exame novo como um trecho no
     * piso do grafico, logo antes do paciente. Entram no historico o exame ao
     * vivo e o encerrado; este ultimo como sempre entrou. */
    const examContext_t ctxHist = examFlowContext();
    const bool semExame = (ctxHist == EXAM_CTX_NONE || ctxHist == EXAM_CTX_PREP);

    /* HA MEDIDA DE AGORA? (R16-01 e R16-02, 16/10/2026). Com o enlace caido, ou
     * com o ultimo quadro recusado, hmbl.sensorData guarda o ultimo valor
     * ACEITO. Ate aqui tudo abaixo o tratava como leitura: a janela de 5 min o
     * recebia repetido, a energia o somava e as curvas o desenhavam. */
    const bool medidaAtual = sensorsReadingCurrent();

    if(!semExame && avanca && !medidaAtual) {
        /* A janela nao recebe o valor velho, e RECOMECA. Estado estacionario
         * sao cinco minutos CONSECUTIVOS de medida (ver VAR_WINDOW), e um
         * buraco no meio quebra a sequencia; o valor repetido, por sua vez,
         * levava o CV a 0 %: estabilidade perfeita, que ninguem mediu. */
        varIdx     = 0;
        varCount   = 0;
        varAccMs   = 0;
        lastCvVO2  = CV_NO_DATA;
        lastCvVCO2 = CV_NO_DATA;
    }
    else if(!semExame && avanca) {
        varAccMs += dtMs;
        if(varAccMs >= CAL_TASK_MS) {
            varAccMs %= CAL_TASK_MS;
            varHistVO2[varIdx]  = hmbl.sensorData.VO2;
            varHistVCO2[varIdx] = hmbl.sensorData.VCO2;
            varIdx = (uint16_t)((varIdx + 1) % VAR_WINDOW);
            if(varCount < VAR_WINDOW) varCount++;
            leituraNova = true;
        }
    }

    /* Valores implausiveis derrubam a confianca ANTES de qualquer calculo:
     * variabilidade de um sinal invalido nao significa nada. */
    bool prevOk = signalOk;
    /* SO COM EXAME AO VIVO (22/09/2026). Sem exame nao ha paciente, e o sensor
     * le o ar: VO2 zero ali e o esperado, e nao circuito desconectado. Julgar
     * essa leitura acendia "sinal implausivel", alarme tecnico MEDIO, na tela
     * inicial depois do primeiro exame -- esta tarefa nao para mais depois da
     * primeira visita a monitoracao. Apareceu quando o simulador passou a
     * mandar o ar sem exame; no aparelho, o MAG faria o mesmo com o paciente
     * desconectado. Com exame pronto ou gravando, a regra e a de sempre: a
     * bateria confere que o ar, ali, continua acendendo o alarme. A leitura
     * NAO-FINITA segue barrada em sensors.c em qualquer estado. */
    /* O QUADRO RECUSADO E SINAL RUIM (R16-01, 16/10/2026). Os valores em
     * hmbl.sensorData sao entao os ultimos aceitos, plausiveis, e julga-los
     * aprovava o que nao foi medido. O enlace caido fica de fora de proposito:
     * ele tem estado proprio no cabecalho e motivo proprio na amostra
     * (EXAM_WHY_SENSOR), e "valor implausivel" no arquivo diria algo que nao
     * houve. */
    /* E DEPOIS DO TETO DE 24 H (R16-03, decisao D-10 de 16/10/2026): o exame
     * encerra sozinho com o paciente ligado, os alarmes fisiologicos continuam,
     * e a plausibilidade continua com eles. Sem ela, um circuito solto ali daria
     * "VO2 abaixo do minimo" em vez de "sinal comprometido" -- a resposta a
     * causa errada que o P-05 descreve. */
    {
        const bool aoVivo = examFlowPatientConnected();   /* R-2, D-10 */
        signalOk = !aoVivo || (!sensorsFrameRejected() && valuesPlausible());
    }
    /* O cabecalho muda tambem com o enlace (R16-02): ver
     * calorimeterTranslateWidgets(). */
    {
        static bool enlaceNaTela = true;
        const bool enlace = sensorsLinkUp();
        if(signalOk != prevOk || enlace != enlaceNaTela) {
            enlaceNaTela = enlace;
            calorimeterTranslateWidgets();
        }
    }

    /* 600 leituras por grandeza: so quando a janela mudou, ou para a tela. */
    if(leituraNova || tela) {
        lastCvVO2  = coefVariation(varHistVO2,  varCount);
        lastCvVCO2 = coefVariation(varHistVCO2, varCount);
    }

    if(tela && !medidaAtual) semMedidaNaTela();
    else if(tela) {
    updateVarArc(&arcVO2,  lastCvVO2);
    updateVarArc(&arcVCO2, lastCvVCO2);
    updateSubstrates(hmbl.sensorData.RQ, hmbl.sensorData.VO2, hmbl.sensorData.VCO2);

    setValue(CELL_REE,  hmbl.sensorData.REE,  0);
    setValue(CELL_RQ,   hmbl.sensorData.RQ,   2);

    /* Aqui a cor comunica ESTADO, nao identidade do parametro — que e o uso
     * que o design system permite. RQ fora de 0,70-1,00 e achado clinico
     * (hiperventilacao, cetose, erro de coleta), entao o numero muda de cor. */
    {
        float rq = hmbl.sensorData.RQ;
        /* A cor julga o numero que a tela MOSTRA (R16-21, revisao de 16/10/2026):
         * RQ 1,004 saia "1,00" em ambar. Arredondado como o formatBR arredonda,
         * em centesimos. */
        const uint32_t rq100 = (rq > 0.0f) ? (uint32_t)(rq * 100.0f + 0.5f) : 0u;
        lv_color_t c = (rq100 >= 70u && rq100 <= 100u) ? COL_TEXT : COL_WARN;
        /* Sem RQ, "--" em cor neutra, e nao "0,00" em ambar: o ambar diz achado
         * clinico, e RQ zero aqui e so a falta de VO2 (ver updateSubstrates). */
        if(!(rq > 0.0f)) {
            lv_label_set_text(cell[CELL_RQ].lb_value, "--");
            c = COL_TEXT_SEC;
        }
        lv_obj_set_style_text_color(cell[CELL_RQ].lb_value, c, 0);
    }
    /* As pilulas COPIAM o texto dos cartoes, em vez de formatar de novo: uma
     * fonte so, e a mesma regra de "--" sem sinal que os cartoes ja seguem. */
    lv_label_set_text(lb_pillREE, lv_label_get_text(cell[CELL_REE].lb_value));
    lv_label_set_text(lb_pillRQ,  lv_label_get_text(cell[CELL_RQ].lb_value));
    lv_obj_set_style_text_color(lb_pillRQ,
                                lv_obj_get_style_text_color(cell[CELL_RQ].lb_value, 0), 0);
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
        /* Percentual absurdo vira "--" (R16-26, decisao D-18): cadastro de
         * 1 kg e 33 cm, aceito pelas faixas, dava "800000 %". */
        const int pct = predictedPercent(hmbl.sensorData.REE, pred);
        if(pct >= 0)
            lv_label_set_text_fmt(cell[CELL_REE].lb_sub, "%d%% %s", pct, TXT(STR_PRED_PCT));
        else if(pred > 0.0f)
            lv_label_set_text_fmt(cell[CELL_REE].lb_sub, "--%% %s", TXT(STR_PRED_PCT));
        else
            lv_label_set_text(cell[CELL_REE].lb_sub, TXT(STR_PRED_NA));
    }
    }   /* if(tela) */

    /* O painel Info aberto acompanha a medida (AUD-CORE-APP-034): so a abertura
     * o escrevia, e esquecido por cima da monitoracao ele seguia dizendo
     * "agora" e "Estavel" com o enlace caido. Sem refazer a escolha do dia. */
    if(tela && !lv_obj_has_flag(wd_info, LV_OBJ_FLAG_HIDDEN))
        dailyShow(lv_dropdown_get_selected(dd_infoDay));

    /* ----- energia acumulada ----- */
    {
        examState_t st = examFlowState();

        /* Gravacao nova zera o acumulado em examFlowStartRecording(), por
         * calorimeterRestartHistory() (R-3). Ate 06/10/2026 isto era detectado
         * aqui, vendo o estado mudar entre dois passos, e falhava quando duas
         * gravacoes vinham sem passo nenhum no meio. */
        if(avanca && st == EXAM_RECORDING) {
            /* REE vem em kcal/dia; 86400 s no dia.
             *
             * SO COM MEDIDA DE AGORA (R16-02, 16/10/2026). Sem ela o REE e o
             * ultimo aceito, e soma-lo inventava consumo: com o cabo solto a
             * energia crescia como se o paciente estivesse sendo medido. O
             * ponto da curva segue andando com o tempo, e o trecho sai plano:
             * nada medido foi somado. */
            if(medidaAtual)
                energyKcal += (double)hmbl.sensorData.REE * ((double)dtMs / 1000.0) / 86400.0;

            energySinceMs += dtMs;
            if(energySinceMs >= energyStepMs) {
                energySinceMs %= energyStepMs;   /* um ponto so, mesmo com atraso */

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

    if(!semExame && avanca) trendSinceMs += dtMs;   /* ver o comeco da tarefa */
    if(avanca && trendSinceMs >= trendStepMs) {
        trendSinceMs %= trendStepMs;   /* um ponto so, mesmo com atraso */

        /* Sem medida de agora o ponto sai VAZIO, e nao com o ultimo valor
         * (R16-02, 16/10/2026): a curva se interrompe no buraco, como o grafico
         * ampliado ja faz com a amostra gravada com motivo de sensor
         * (medidaExiste, em calCharts.c). O tempo anda igual: o buraco fica no
         * lugar em que houve. */
        const int32_t sem = LV_CHART_POINT_NONE;
        lv_chart_set_next_value(chartGas, srVO2,
                                medidaAtual ? (int32_t)hmbl.sensorData.VO2 : sem);
        lv_chart_set_next_value(chartGas, srVCO2,
                                medidaAtual ? (int32_t)hmbl.sensorData.VCO2 : sem);
        lv_chart_set_next_value(chartMetab, srRQ,
                                medidaAtual ? (int32_t)(hmbl.sensorData.RQ * 100.0f + 0.5f) : sem);  /* arredondado, como o resultado (PEN-124) */
        lv_chart_set_next_value(chartMetab, srREE,
                                medidaAtual ? (int32_t)(hmbl.sensorData.REE) : sem);

        for(uint32_t i = 1; i < TREND_POINTS; i++) trendFiO2[i - 1] = trendFiO2[i];
        trendFiO2[TREND_POINTS - 1] = medidaAtual ? (int32_t)(hmbl.sensorData.FiO2 + 0.5f)
                                                  : sem;

        uint16_t mc = examFlowMarkerCount();
        for(uint32_t i = 1; i < TREND_POINTS; i++) trendMark[i - 1] = trendMark[i];
        trendMark[TREND_POINTS - 1] = (mc != trendMarkSeen) ? 1u : 0u;
        trendMarkSeen = mc;

        for(uint32_t i = 1; i < TREND_POINTS; i++) trendBad[i - 1] = trendBad[i];
        trendBad[TREND_POINTS - 1] = examFlowWhyInvalid() ? 1u : 0u;
    }

    /* O tempo do exame e a amostra andam em examFlowTick(), que examTimerTick()
     * chama logo depois deste passo. */

    /* A confirmacao do marcador tem prioridade sobre o relogio enquanto durar:
     * o tempo decorrido volta sozinho e nao se perde nada, mas a confirmacao
     * so aparece uma vez. So o timer desconta o prazo dela; entrar na tela nao
     * e tempo passando. */
    if(avanca) {
        if(markerMsgMs > dtMs) markerMsgMs -= dtMs;
        else                   markerMsgMs = 0;
    }
    if(!tela) return;

    /* O exame pode mudar de estado sem toque nenhum (o teto de 24 h o finaliza):
     * os rotulos que dependem do estado acompanham. */
    {
        static examState_t estadoNaTela = EXAM_IDLE;
        static bool        podiaNaTela  = true;
        const examState_t agora = examFlowState();
        const bool        pode  = magPodeIniciar();
        if(agora != estadoNaTela || pode != podiaNaTela) {
            estadoNaTela = agora;
            podiaNaTela  = pode;
            calorimeterTranslateWidgets();
        }
        /* O que o MAG respondeu so se diz com a tela a vista: este timer roda
         * tambem com ela escondida, e a mensagem se gastaria sem ninguem ler. */
        if(!lv_obj_has_flag(wd_calorimeterPage, LV_OBJ_FLAG_HIDDEN)) {
            if(examFlowTomaInicioRecusado()) {
                /* Entre dois passos a gravacao pode comecar e se desfazer: o
                 * estado nao muda aqui, mas o botao ja dizia "Finalizar". */
                calorimeterTranslateWidgets();
                /* O Info aberto listava os dias do exame desfeito. */
                if(!lv_obj_has_flag(wd_info, LV_OBJ_FLAG_HIDDEN)) infoRefresh();
                headerMsg(STR_MAG_BUSY, COL_WARN, FAIL_MSG_MS);
            }
            else if(agora != EXAM_RECORDING && magTomaSemResposta())
                headerMsg(STR_MAG_NO_REPLY, COL_WARN, FAIL_MSG_MS);
        }
        /* Cada pergunta so existe no seu estado: a de abortar, GRAVANDO; a do
         * "Repetir" (decisao 3), ENCERRADO. Se o estado mudou com ela aberta,
         * ela sai: senao ficaria na tela um "Descartar Exame" sobre um exame
         * que ja esta salvo. Ate 18/11/2026 o teste era so "fora de GRAVANDO",
         * e a pergunta do Repetir fechava sozinha no tique seguinte (achado ao
         * capturar o E-M2 da revisao de 18/11). */
        const examState_t estadoDaPergunta = dlgRepetir ? EXAM_FINISHED : EXAM_RECORDING;
        if(agora != estadoDaPergunta && wd_abort &&
           !lv_obj_has_flag(wd_abort, LV_OBJ_FLAG_HIDDEN)) abortDlgClose();
        /* O painel da nota tambem, e diz o que aconteceu (AUD-CORE-APP-006):
         * o exame acabou no teto com o texto ainda sendo digitado, e nao ha mais
         * onde grava-lo. */
        if(agora != EXAM_RECORDING && wd_note &&
           !lv_obj_has_flag(wd_note, LV_OBJ_FLAG_HIDDEN)) {
            const char * digitado = lv_textarea_get_text(ta_note);
            const bool perdeu = digitado && digitado[0] != 0;
            noteClose();
            if(perdeu) headerMsg(STR_NOTE_FAILED, COL_WARN, FAIL_MSG_MS);
        }
    }
    if(markerMsgMs == 0) {
        lv_obj_remove_flag(lb_state, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_text_color(lb_elapsed, COL_TEXT_SEC, 0);
        /* O RELOGIO E O DO EXAME (24/09/2026, R3-05 da segunda revisao).
         *
         * Era um contador proprio da tela, hmbl.monitor.elapsedSec, que somava
         * um a cada tique em QUALQUER estado e nunca era zerado: com 10 s de
         * exame o cabecalho mostrava 06:55 num exame e 14:54 no seguinte, e
         * continuava correndo depois de abortar. O painel Info, na mesma tela,
         * ja usava examFlowElapsedSec(). Agora os dois dizem o mesmo: 00:00
         * pronto para gravar, o tempo do exame gravando, a duracao final
         * depois de finalizar. */
        char rel[24];
        calorimeterFormatElapsed(examFlowElapsedSec(), rel, sizeof(rel));
        lv_label_set_text(lb_elapsed, rel);
    }

    /* Sem guarda de nome: o modo vale mesmo sem paciente cadastrado. A guarda
     * era do tempo em que este rotulo mostrava a identificacao. */
    lv_label_set_text(lb_barMode,
                      TXT(hmbl.monitor.testMode == MODE_VENTILATOR
                              ? STR_MODE_VENT_HDR : STR_MODE_SPONT_HDR));

    /* DURANTE ALARME o modo sai da barra.
     *
     * A faixa de alarme comeca em x=200 e "Modo Espontaneo" chega justamente
     * la: na captura 34 as duas frases sairam emendadas, "Modo
     * EspontaneoCalibracao vencida". E a mesma regra que a identificacao do
     * paciente ja segue em appTask e pelo mesmo motivo — a IEC 60601-1-8 quer o
     * sinalizador legivel independentemente do que o operador esteja olhando. O
     * modo continua dedutivel pelo conjunto de parametros da tela: VT/VE/RF so
     * existem com ventilador.
     *
     * A guarda de visibilidade da pagina nao e enfeite: este timer NAO e pausado
     * ao sair da tela, entao sem ela o rotulo do modo voltaria a aparecer na
     * barra de todas as outras telas 500 ms depois de guiShowPage o esconder. */
    bool naFrente = !lv_obj_has_flag(wd_calorimeterPage, LV_OBJ_FLAG_HIDDEN);
    if(naFrente && alarmsHighest() == ALARM_PRIO_NONE)
        lv_obj_remove_flag(lb_barMode, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(lb_barMode, LV_OBJ_FLAG_HIDDEN);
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
    /* Nem sem medida de agora (R16-01): a janela recomeca sem ela, e isto so
     * diz explicitamente o que a janela vazia ja diria. */
    if(!sensorsReadingCurrent()) return false;
    /* Janela CHEIA, e nao "pelo menos duas amostras": estado estacionario e uma
     * afirmacao sobre cinco minutos de historia, e declara-lo com um segundo de
     * dados seria dizer algo que nao se sabe.
     *
     * Exige as duas grandezas dentro do limiar, porque RQ sai de VCO2/VO2 e uma
     * so estavel nao garante que o quociente esteja. */
    /* E CV de verdade: o sentinela de "sem dado" e negativo, e sem esta guarda
     * ele passaria por "abaixo do limiar". Era assim que uma janela cheia de
     * zeros dava estado estacionario fora do exame ao vivo (R-5). */
    return varCount >= VAR_WINDOW &&
           lastCvVO2 >= 0.0f && lastCvVCO2 >= 0.0f &&
           lastCvVO2 <= VAR_STEADY_PCT && lastCvVCO2 <= VAR_STEADY_PCT;
}

uint32_t calorimeterTrendPoints(void)
{
    return TREND_POINTS;
}

/* O relogio do exame CRESCE DE FORMATO com a duracao.
 *
 * Era sempre mm:ss, e num exame de quatro dias o rotulo viraria "5760:00" —
 * quatro digitos onde cabiam dois, sem nocao de hora nem de dia, e o operador
 * teria de dividir por 60 de cabeca para saber ha quanto tempo o paciente esta
 * sendo medido.
 *
 * Tres faixas, porque nenhuma serve as tres: abaixo de uma hora o que importa
 * sao os segundos (o exame ainda esta assentando); passando dela, as horas;
 * passando de um dia, o dia.
 *
 * O "d" nao passa pelo i18n: dia, day e dia comecam com d nos tres idiomas, e
 * um rotulo de tres caracteres que muda de largura por causa do idioma
 * desalinha o cabecalho inteiro. */
void calorimeterFormatElapsed(uint32_t seg, char * buf, size_t n)
{
    if(seg < 3600u)
        lv_snprintf(buf, n, "%02u:%02u",
                    (unsigned)(seg / 60u), (unsigned)(seg % 60u));
    else if(seg < 86400u)
        lv_snprintf(buf, n, "%u:%02u:%02u",
                    (unsigned)(seg / 3600u),
                    (unsigned)((seg / 60u) % 60u),
                    (unsigned)(seg % 60u));
    else
        lv_snprintf(buf, n, "%ud %u:%02u",
                    (unsigned)(seg / 86400u),
                    (unsigned)((seg / 3600u) % 24u),
                    (unsigned)((seg / 60u) % 60u));
}

void calorimeterResetEnergy(void)
{
    energyKcal    = 0.0;
    energyCount   = 0;
    energyStepMs  = ENERGY_STEP_MS0;
    memset(energyMark, 0, sizeof(energyMark));
    energyMarkSeen = examFlowMarkerCount();
    energySinceMs = 0;
    for(uint32_t i = 0; i < TREND_POINTS; i++) trendEnergy[i] = LV_CHART_POINT_NONE;
}

void calorimeterRestartHistory(void)
{
    /* varCount a zero basta para a janela: coefVariation() so le as varCount
     * primeiras posicoes, e varIdx volta ao inicio junto. */
    varIdx     = 0;
    varCount   = 0;
    lastCvVO2  = CV_NO_DATA;
    lastCvVCO2 = CV_NO_DATA;
    trendSinceMs = 0;
    calorimeterResetTrends();
    calorimeterResetEnergy();
}

static struct {
    int32_t  curva[4][TREND_POINTS];
    uint32_t inicio[4];
    int32_t  fio2[TREND_POINTS];
    uint8_t  marca[TREND_POINTS];
    uint8_t  ruim[TREND_POINTS];
    uint16_t marcaVista;
    int32_t  energia[TREND_POINTS];
    uint8_t  energiaMarca[TREND_POINTS];
    double   kcal;
    uint32_t energiaN;
} historia;

/* As quatro series moram nos graficos; i como em historia.curva. */
static lv_obj_t * historiaSerie(uint32_t i, lv_chart_series_t ** s)
{
    lv_chart_series_t * const ser[4] = { srVO2, srVCO2, srRQ, srREE };
    *s = ser[i];
    return (i < 2u) ? chartGas : chartMetab;
}

void calorimeterGuardaHistoria(void)
{
    if(chartGas && chartMetab) {
        for(uint32_t i = 0; i < 4u; i++) {
            lv_chart_series_t * s;
            lv_obj_t * c = historiaSerie(i, &s);
            memcpy(historia.curva[i], lv_chart_get_series_y_array(c, s), sizeof(historia.curva[i]));
            historia.inicio[i] = lv_chart_get_x_start_point(c, s);
        }
    }
    memcpy(historia.fio2,         trendFiO2,   sizeof(trendFiO2));
    memcpy(historia.marca,        trendMark,   sizeof(trendMark));
    memcpy(historia.ruim,         trendBad,    sizeof(trendBad));
    memcpy(historia.energia,      trendEnergy, sizeof(trendEnergy));
    memcpy(historia.energiaMarca, energyMark,  sizeof(energyMark));
    historia.marcaVista = trendMarkSeen;
    historia.kcal       = energyKcal;
    historia.energiaN   = energyCount;
}

void calorimeterDevolveHistoria(void)
{
    if(chartGas && chartMetab) {
        for(uint32_t i = 0; i < 4u; i++) {
            lv_chart_series_t * s;
            lv_obj_t * c = historiaSerie(i, &s);
            memcpy(lv_chart_get_series_y_array(c, s), historia.curva[i], sizeof(historia.curva[i]));
            lv_chart_set_x_start_point(c, s, historia.inicio[i]);
        }
        lv_chart_refresh(chartGas);
        lv_chart_refresh(chartMetab);
    }
    memcpy(trendFiO2,   historia.fio2,         sizeof(trendFiO2));
    memcpy(trendMark,   historia.marca,        sizeof(trendMark));
    memcpy(trendBad,    historia.ruim,         sizeof(trendBad));
    memcpy(trendEnergy, historia.energia,      sizeof(trendEnergy));
    memcpy(energyMark,  historia.energiaMarca, sizeof(energyMark));
    trendMarkSeen = historia.marcaVista;
    energyKcal    = historia.kcal;
    energyCount   = historia.energiaN;
    /* O passo da energia nao volta: so a gravacao o usa, e a seguinte o zera. */

    /* E o grafico ampliado, se estava aberto no exame desfeito (PEN-127):
     * mostrava o desfeito ate sair e entrar. Por ultimo, com a energia ja de
     * volta, que o tile dela le. */
    calChartsSegueMonitoracao();
}

float    calorimeterEnergyKcal(void)  { return (float)energyKcal; }
uint32_t calorimeterEnergyCount(void) { return energyCount; }

uint32_t calorimeterTrendStart(calTrendId_t id)
{
    switch(id) {
    case CAL_TREND_VO2:  return lv_chart_get_x_start_point(chartGas,    srVO2);
    case CAL_TREND_VCO2: return lv_chart_get_x_start_point(chartGas,    srVCO2);
    case CAL_TREND_RQ:   return lv_chart_get_x_start_point(chartMetab, srRQ);
    case CAL_TREND_REE:  return lv_chart_get_x_start_point(chartMetab, srREE);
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

/* As marcas da curva de energia, para quem espelha o grafico saber se o que
 * ele desenha mudou (calCharts.c, bancada 2). */
const uint8_t * calorimeterEnergyMarks(void) { return energyMark; }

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
    case CAL_TREND_VO2:  return lv_chart_get_y_array(chartGas,    srVO2);
    case CAL_TREND_VCO2: return lv_chart_get_y_array(chartGas,    srVCO2);
    case CAL_TREND_RQ:   return lv_chart_get_y_array(chartMetab, srRQ);
    case CAL_TREND_REE:  return lv_chart_get_y_array(chartMetab, srREE);
    default:             return NULL;
    }
}

lv_obj_t * calorimeterHeaderMsg(void)   { return lb_elapsed; }
lv_obj_t * calorimeterStateLabel(void)  { return lb_state; }
lv_obj_t * calorimeterElapsedLabel(void) { return lb_elapsed; }
lv_obj_t * calorimeterRecordButton(void)
{
    return bt_record;
}

lv_obj_t * calorimeterRecordLabel(void)
{
    return lb_record;
}

/* Um passo de CAL_TASK_MS pelo caminho de verdade, com o delta injetado: o
 * modelo e o exame por examTimerTick(), depois a tela. E assim que a bateria faz
 * o tempo andar de forma deterministica (decisao D-4). */
void calorimeterTaskForTest(void)
{
    examTimerTick(CAL_TASK_MS);
    const uint32_t perfInicio = perf_start();
    calorimeterStep(0u, true);
    perf_note(&g_perf.cal_us, &g_perf.cal_max_us, perf_stop_us(perfInicio));
}

void calorimeterModelTick(uint32_t dtMs) { calorimeterStep(dtMs, false); }

/* A caixa da fileira secundaria, para a bateria olhar o WIDGET: rotulo e
 * visibilidade. Um caso que so conferisse hmbl.monitor.testMode passaria com a
 * tela mostrando VT no modo Espontaneo. */
lv_obj_t * calorimeterSecondaryCell(uint32_t i)
{
    if(i > (uint32_t)(CELL_S4 - CELL_S1)) return NULL;
    return cell[CELL_S1 + i].box;
}

const char * calorimeterSecondaryLabel(uint32_t i)
{
    if(i > (uint32_t)(CELL_S4 - CELL_S1)) return "";
    return lv_label_get_text(cell[CELL_S1 + i].lb_label);
}

uint16_t calorimeterVarCount(void)  { return varCount; }
float    calorimeterCvVO2(void)     { return lastCvVO2; }
float    calorimeterCvVCO2(void)    { return lastCvVCO2; }
lv_obj_t * calorimeterVarLabel(uint32_t i)
{
    return (i == 0u) ? arcVO2.lb_value : (i == 1u) ? arcVCO2.lb_value : NULL;
}
lv_obj_t * calorimeterSubstrateLabel(uint32_t i)
{
    return (i == 0u) ? arcFat.lb_value : (i == 1u) ? arcCho.lb_value
         : (i == 2u) ? arcProt.lb_value : NULL;
}
lv_obj_t * calorimeterSubstrateArc(uint32_t i)
{
    return (i == 0u) ? arcFat.arc : (i == 1u) ? arcCho.arc
         : (i == 2u) ? arcProt.arc : NULL;
}
lv_obj_t * calorimeterProtCell(void) { return arcProt.cel; }
lv_obj_t * calorimeterRQValue(void) { return cell[CELL_RQ].lb_value; }
lv_obj_t * calorimeterPillRQ(void)  { return lb_pillRQ; }
lv_obj_t * calorimeterValueLabel(uint32_t i)
{
    return (i < (uint32_t)CELL_COUNT) ? cell[i].lb_value : NULL;
}

lv_obj_t * calorimeterREEPredLabel(void)
{
    return cell[CELL_REE].lb_sub;
}
lv_obj_t * calorimeterPillREEValue(void) { return lb_pillREE; }
uint16_t calorimeterVarWindow(void) { return VAR_WINDOW; }

lv_obj_t * calorimeterMarkerButton(void) { return bt_marker; }
lv_obj_t * calorimeterLimitsButton(void) { return bt_limits; }
lv_obj_t * calorimeterInfoButton(void) { return bt_info; }
lv_obj_t * calorimeterHomeButton(void) { return bt_avgToggle; }
lv_obj_t * calorimeterDailyDropdown(void) { return dd_infoDay; }
lv_obj_t * calorimeterDailyEnergy(void)   { return lb_dEnergy; }
lv_obj_t * calorimeterDailyQuality(void)  { return lb_dQual; }
lv_obj_t * calorimeterDailyStatus(void)   { return lb_dStatus; }
lv_obj_t * calorimeterPillREE(void)       { return pillREE; }
lv_obj_t * calorimeterREECard(void)       { return cell[CELL_REE].box; }
/* Pela POSICAO na tela: desde 22/09/2026 o de cima e o de RQ/EE. */
lv_obj_t * calorimeterTopChart(void)      { return chartMetab; }
lv_obj_t * calorimeterBottomChart(void)   { return chartGas; }
lv_obj_t * calorimeterGasChart(void)      { return chartGas; }
lv_obj_t * calorimeterMetabChart(void)    { return chartMetab; }
lv_obj_t * calorimeterPanelColumn(void)   { return wd_panelCol; }
lv_obj_t * calorimeterInfoPanel(void)  { return wd_info; }

/* Para o teste olhar o WIDGET e nao so o modelo: um caso que confere apenas
 * examFlowMarkerCount() passa verde com o painel da nota nunca abrindo. */
lv_obj_t * calorimeterNotePanel(void)     { return wd_note; }
lv_obj_t * calorimeterAbortPanel(void)    { return wd_abort; }
lv_obj_t * calorimeterAbortScrim(void)    { return wd_abortScrim; }
lv_obj_t * calorimeterAbortAsk(void)      { return lb_abortAsk; }
lv_obj_t * calorimeterAbortKeep(void)     { return bt_abortKeep; }
lv_obj_t * calorimeterAbortDiscard(void)  { return bt_abortDiscard; }
lv_obj_t * calorimeterNoteTextarea(void)  { return ta_note; }
lv_obj_t * calorimeterNoteKeyboard(void)  { return kb_note; }

void loadCalorimeterScreen(void)
{
    if(wd_info) lv_obj_add_flag(wd_info, LV_OBJ_FLAG_HIDDEN);
    if(wd_infoScrim) lv_obj_add_flag(wd_infoScrim, LV_OBJ_FLAG_HIDDEN);
    /* O painel da nota fecha pelo mesmo motivo do de Info, e com um agravante:
     * ele vem acompanhado de um teclado de 232 px. Sair da tela com ele aberto
     * e voltar deixaria metade da monitoracao coberta por um pedido de texto
     * que ninguem mais lembra ter comecado. */
    if(wd_note) noteClose();
    /* E a pergunta de abortar: voltar a tela com ela aberta seria reencontrar
     * um "Descartar Exame" que ninguem mais lembra ter pedido. */
    if(wd_abort) abortDlgClose();
    /* E o painel do nitrogenio (AUD-CORE-APP-005): o valor do paciente anterior,
     * pronto para salvar, por cima da monitoracao do seguinte, depois de o
     * modelo ja o ter esquecido. */
    nitroPanelClose();
    guiEnter(loadCalorimeterScreen);
    guiShowPage(wd_calorimeterPage);
    lv_timer_resume(calTimer);
    /* Abrir a tela nao e trocar a funcao do botao (D-17): a trava do toque
     * duplo so vale para a troca vista com a tela aberta. */
    recordFuncao  = -1;
    recordTravado = false;
    /* Sem isto o cabecalho e o botao ficam com o texto do momento da
     * inicializacao: a tela abria em EXAM_READY dizendo "Modo Espontaneo" e o
     * operador nao tinha como saber em que estado estava. */
    calorimeterTranslateWidgets();
    /* So a parte de tela: entrar na monitoracao nao e tempo de exame passando
     * (R4-02, ver calorimeterStep). */
    calorimeterStep(0u, true);
}
