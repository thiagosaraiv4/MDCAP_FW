/**
 * @file calHome.c
 * @brief Tela inicial do calorimetro — desenho 1b.
 *
 * Substitui home.c. Mantem o que fazia a tela do capnografo funcionar — poucos
 * destinos grandes e um cartao de estado — e troca a lista vertical de botoes
 * estreitos por alvos largos, porque o alvo aqui e um dedo com luva e nao um
 * cursor.
 *
 * DESENHO 1b (15/09/2026): os tres destinos empilham numa COLUNA A ESQUERDA e
 * o estado do aparelho ocupa um PAINEL A DIREITA. O desenho anterior punha os
 * tres cartoes lado a lado e sobrava uma faixa de 72 px no rodape para o
 * estado — espaco onde nao cabia mais do que uma linha de texto. Aqui o estado
 * ganha area de painel, e com ela as leituras que o operador confere antes de
 * comecar: gases, fluxo, bateria e a idade da calibracao.
 *
 * O painel inteiro e o que muda sozinho: com exame em andamento ele vira o
 * botao de retomar. Sem isso, sair da monitoracao para consultar uma
 * configuracao deixaria o operador sem caminho de volta visivel, com o exame
 * gravando por tras.
 *
 * ⚠ O QUE AS CELULAS MOSTRAM, E O QUE ELAS NAO SAO. O mockup pedia "O2
 * ambiente", "CO2 ambiente" e "fluxo do soprador". O aparelho NAO mede ar
 * ambiente e NAO expoe fluxo do soprador: nao ha fonte para nenhum dos tres. O
 * que existe e a leitura corrente do sensor de gas, e e ela que esta aqui, com
 * o nome do que ela e. Escrever "ambiente" sobre uma leitura de FiO2 seria
 * inventar uma medida, que num aparelho medico e o defeito, nao o detalhe.
 * Quando o MAG4 entregar ambiente, e trocar a linha da tabela metrics[].
 */

#include "calHome.h"

#include "app.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "examFlow.h"
#include "examList.h"
#include "examStore.h"
#include "calSettings.h"
#include "calCalib.h"
#include "testFlow.h"
#include "sensors.h"
#include "alarms.h"
#include "i18n.h"

/* POR ULTIMO: daqui para baixo, regravar o mesmo texto ou a mesma cor nao pede
 * desenho. Ver guiSame.h (bancada 2, 11/11/2026). */
#include "guiSame.h"

lv_obj_t * wd_calHomePage;

static lv_obj_t * bt_newExam;
static lv_obj_t * bt_exams;
static lv_obj_t * bt_settings;

static lv_obj_t * lb_newExam;
static lv_obj_t * lb_exams;
static lv_obj_t * lb_settings;
static lv_obj_t * lb_newExamHint;
static lv_obj_t * lb_examsHint;
static lv_obj_t * lb_settingsHint;

static lv_obj_t * wd_state;
static lv_obj_t * ic_state;
static lv_obj_t * lb_state;
static lv_obj_t * lb_stateHint;

/** As quatro celulas do painel. Rotulo fixo, valor e unidade redesenhados. */
#define METRIC_N 4
static lv_obj_t * lb_metricName[METRIC_N];
static lv_obj_t * lb_metricVal[METRIC_N];
static lv_obj_t * lb_metricUnit[METRIC_N];

static lv_obj_t * lb_cal;
static lv_obj_t * bt_cal;
static lv_obj_t * lb_calBtn;

/* Declaradas aqui porque calHomeInit() cria o temporizador e
 * calHomeTranslateWidgets() redesenha o painel, e as duas vem antes das
 * definicoes. */
static void refreshState(void);
static void stateTask(lv_timer_t * t);

/* ---------------------------------------------------------------------------
 * Grade
 *
 * A pagina tem 800x440 (SCR_H), ja descontada a StatusBar. A coluna da
 * esquerda e a largura de tres cartoes empilhados; o painel fica com o resto.
 * ------------------------------------------------------------------------- */

#define PAD        28
#define COL_GAP    20
#define LEFT_W    300
#define RIGHT_X   (PAD + LEFT_W + COL_GAP)
#define RIGHT_W   (800 - RIGHT_X - PAD)

#define ROW_Y      20
#define CARD_H    122
#define CARD_GAP   14
#define PANEL_H   (3 * CARD_H + 2 * CARD_GAP)

/** Recuo interno do painel, e a grade 2x2 das celulas dentro dele. */
#define PANEL_PAD  18
#define TILE_W    ((RIGHT_W - 2 * PANEL_PAD - 12) / 2)
#define TILE_H     92
#define TILE_Y     62

/* ---------------------------------------------------------------------------
 * Formatacao
 * ------------------------------------------------------------------------- */

/**
 * Uma casa decimal, com virgula — o printf do LVGL nao tem %f.
 *
 * ⚠ E A TERCEIRA COPIA desta conta no projeto: calCalib.c tem fmtNum() e
 * calorimeter.c tem formatBR(), as duas estaticas. Se o desenho 1b for
 * adotado, as tres viram uma so num cabecalho comum; deixar assim seria
 * garantir que um arredondamento seja corrigido em dois lugares de tres.
 */
static void fmtDec(char * buf, size_t n, float v, uint8_t dec)
{
    bool neg = (v < 0.0f);
    if(neg) v = -v;
    if(dec >= 2) {
        uint32_t s = (uint32_t)(v * 100.0f + 0.5f);
        lv_snprintf(buf, n, "%s%u,%02u", neg ? "-" : "",
                    (unsigned)(s / 100u), (unsigned)(s % 100u));
        return;
    }
    uint32_t s = (uint32_t)(v * 10.0f + 0.5f);
    lv_snprintf(buf, n, "%s%u,%u", neg ? "-" : "",
                (unsigned)(s / 10u), (unsigned)(s % 10u));
}

/* ---------------------------------------------------------------------------
 * Navegacao
 * ------------------------------------------------------------------------- */

static void newExamEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* StartSetup e nao EnterSetup: partir da tela inicial e comecar exame novo,
     * e um exame em curso deve ser descartado explicitamente aqui. */
    examFlowStartSetup();
}

static void examsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadExamListScreen();
}

static void settingsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalSettingsScreen();
}

/**
 * Leva aos FATORES de calibracao, e nao a uma calibracao de gas avulsa.
 *
 * A calibracao dos tres sensores so existe dentro do fluxo de exame
 * (loadCalibrationScreen, em testFlow.c): ela termina em "Iniciar teste" e
 * pressupoe paciente cadastrado. Abri-la a partir da tela inicial deixaria o
 * operador num fluxo que ele nao comecou. Ate existir uma calibracao avulsa, o
 * botao leva a tela que mostra os fatores e as referencias do cilindro.
 */
static void calEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalCalibScreen();
}

static void resumeEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* So faz sentido com exame vivo; o estado visual ja diz quando nao ha, mas
     * a guarda evita abrir a monitoracao a partir de IDLE. */
    const examContext_t ctx = examFlowContext();
    if(ctx == EXAM_CTX_LIVE || ctx == EXAM_CTX_DONE)
        examFlowEnterMonitoring();
}

/* ---------------------------------------------------------------------------
 * Construcao
 * ------------------------------------------------------------------------- */

/**
 * Cartao de destino: icone a esquerda, titulo e uma linha de explicacao.
 *
 * @param primary o cartao da acao principal, pintado com a cor de acento. A
 *                tinta e COL_ON_ACCENT, o papel de cor que existe so para
 *                isto. A primeira versao usava COL_BG_APP, no raciocinio de
 *                que o fundo do app e sempre o oposto do acento — MEDIDO,
 *                da 3,98 no tema claro e reprova. Ver mdiTheme.h.
 */
static lv_obj_t * makeCard(lv_coord_t y, const char * icon, bool primary,
                           lv_obj_t ** outTitle, lv_obj_t ** outHint)
{
    lv_obj_t * bt = lv_button_create(wd_calHomePage);
    lv_obj_set_size(bt, LEFT_W, CARD_H);
    lv_obj_set_pos(bt, PAD, y);
    lv_obj_set_style_radius(bt, 8, 0);
    lv_obj_set_style_bg_color(bt, primary ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt, primary ? COL_ACCENT : COL_BORDER, 0);
    lv_obj_set_style_border_width(bt, 1, 0);
    /* O pressionado muda a borda e nao so o fundo: no painel do leito, com a
     * tela de lado, diferenca de luminancia some antes de diferenca de contorno.
     * No cartao primario a borda vira a cor do texto — trocar o FUNDO dele
     * apagaria a unica coisa que o distingue dos outros dois. */
    lv_obj_set_style_border_color(bt, primary ? COL_TEXT : COL_ACCENT,
                                  LV_STATE_PRESSED);
    lv_obj_set_style_border_width(bt, 2, LV_STATE_PRESSED);
    if(!primary) lv_obj_set_style_bg_color(bt, COL_BG_SURFACE, LV_STATE_PRESSED);

    lv_obj_t * ic = lv_label_create(bt);
    lv_label_set_text(ic, icon);
    lv_obj_set_style_text_font(ic, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(ic, primary ? COL_ON_ACCENT : COL_ACCENT, 0);
    lv_obj_align(ic, LV_ALIGN_LEFT_MID, 2, 0);

    lv_obj_t * ti = lv_label_create(bt);
    lv_obj_set_style_text_font(ti, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(ti, primary ? COL_ON_ACCENT : COL_TEXT, 0);
    lv_obj_align(ti, LV_ALIGN_TOP_LEFT, 52, 24);

    lv_obj_t * hi = lv_label_create(bt);
    lv_obj_set_style_text_font(hi, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(hi, primary ? COL_ON_ACCENT : COL_TEXT_TER, 0);
    /* No cartao primario a dica NAO e apagada: a hierarquia vem do tamanho
     * (28 px contra 16), e nao da opacidade. Medido como o painel mostra: a
     * 70% ela cai para 3,44 no tema claro, e o maximo que passa nos tres temas
     * e 90% (4,68) — apagamento que ninguem enxerga. Nao vale a pena trocar
     * legibilidade por isso. */
    lv_obj_set_width(hi, LEFT_W - 76);
    lv_label_set_long_mode(hi, LV_LABEL_LONG_WRAP);
    /* Do TOPO, e nao do meio: a dica quebra em duas linhas em portugues
     * ("Intervalo de amostra, brilho e volume."), e ancorada pelo meio a
     * segunda linha empurrava a primeira para cima do titulo. */
    lv_obj_align(hi, LV_ALIGN_TOP_LEFT, 52, 60);

    *outTitle = ti;
    *outHint  = hi;
    return bt;
}

/** Celula de leitura: rotulo em cima, valor grande e unidade na mesma linha. */
static void makeTile(uint32_t i, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * t = lv_obj_create(wd_state);
    lv_obj_set_size(t, TILE_W, TILE_H);
    lv_obj_set_pos(t, x, y);
    lv_obj_remove_flag(t, LV_OBJ_FLAG_SCROLLABLE);
    /* Sem clique proprio: o toque tem de atravessar ate o painel, que e quem
     * retoma o exame. Celula clicavel engoliria o toque em silencio. */
    lv_obj_remove_flag(t, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(t, 6, 0);
    lv_obj_set_style_bg_color(t, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(t, COL_BORDER, 0);
    lv_obj_set_style_border_width(t, 1, 0);
    lv_obj_set_style_pad_all(t, 12, 0);

    lb_metricName[i] = lv_label_create(t);
    lv_obj_set_style_text_font(lb_metricName[i], &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_metricName[i], COL_TEXT_TER, 0);
    lv_obj_align(lb_metricName[i], LV_ALIGN_TOP_LEFT, 0, 0);

    /* Valor e unidade numa linha flex, alinhada pela BASE: assim a unidade
     * acompanha a largura do numero sem realinhamento a cada leitura — e a
     * largura muda toda hora, de "9,9" para "20,9". */
    lv_obj_t * row = lv_obj_create(t);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(row, TILE_W - 24, 40);
    lv_obj_align(row, LV_ALIGN_BOTTOM_LEFT, 0, 4);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END,
                          LV_FLEX_ALIGN_END);

    lb_metricVal[i] = lv_label_create(row);
    lv_obj_set_style_text_font(lb_metricVal[i], &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_metricVal[i], COL_TEXT, 0);

    lb_metricUnit[i] = lv_label_create(row);
    lv_obj_set_style_text_font(lb_metricUnit[i], &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_metricUnit[i], COL_TEXT_TER, 0);
    lv_obj_set_style_pad_left(lb_metricUnit[i], 4, 0);
    lv_obj_set_style_pad_bottom(lb_metricUnit[i], 4, 0);
}

void calHomeInit(void)
{
    wd_calHomePage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calHomePage, 800, SCR_H);
    lv_obj_set_pos(wd_calHomePage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calHomePage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calHomePage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calHomePage, 0, 0);
    lv_obj_set_style_radius(wd_calHomePage, 0, 0);
    lv_obj_set_style_pad_all(wd_calHomePage, 0, 0);
    lv_obj_add_flag(wd_calHomePage, LV_OBJ_FLAG_HIDDEN);

    /* O titulo e o subtitulo sairam da pagina no desenho 1b: "Metabolix M1" ja
     * esta na StatusBar, oito pixels acima, e repeti-lo custava 80 px de altura
     * — os mesmos 80 que agora sao a terceira celula do painel. */

    bt_newExam  = makeCard(ROW_Y, ICON_USER, true,
                           &lb_newExam, &lb_newExamHint);
    /* Calendario e nao disquete: a fonte nao tem icone de documento, e exame
     * gravado e um registro datado — e por data que se procura na lista. */
    bt_exams    = makeCard(ROW_Y + CARD_H + CARD_GAP, ICON_CALENDAR, false,
                           &lb_exams, &lb_examsHint);
    bt_settings = makeCard(ROW_Y + 2 * (CARD_H + CARD_GAP), ICON_COG, false,
                           &lb_settings, &lb_settingsHint);

    lv_obj_add_event_cb(bt_newExam,  newExamEvent,  LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(bt_exams,    examsEvent,    LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(bt_settings, settingsEvent, LV_EVENT_CLICKED, NULL);

    /* lv_obj e nao lv_button: o tema tinge LV_STATE_DISABLED com um cinza quente
     * que sai da paleta, e estilo local nao venceu esse tingimento. Como o
     * painel passa a maior parte do tempo sem exame para retomar, o estado
     * desabilitado e a aparencia normal dele — nao pode ser o feio. Sem o
     * widget de botao nao ha estado DISABLED para tingir; a guarda de quando o
     * toque vale fica em resumeEvent(), onde ja estava. */
    wd_state = lv_obj_create(wd_calHomePage);
    lv_obj_remove_flag(wd_state, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(wd_state, RIGHT_W, PANEL_H);
    lv_obj_set_pos(wd_state, RIGHT_X, ROW_Y);
    lv_obj_set_style_radius(wd_state, 8, 0);
    lv_obj_set_style_bg_color(wd_state, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_state, COL_BORDER, 0);
    lv_obj_set_style_border_width(wd_state, 1, 0);
    lv_obj_set_style_border_color(wd_state, COL_ACCENT, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(wd_state, 2, LV_STATE_PRESSED);
    lv_obj_set_style_pad_all(wd_state, PANEL_PAD, 0);
    lv_obj_add_event_cb(wd_state, resumeEvent, LV_EVENT_CLICKED, NULL);

    ic_state = lv_label_create(wd_state);
    lv_obj_set_style_text_font(ic_state, &lv_font_tt_20, 0);
    lv_obj_align(ic_state, LV_ALIGN_TOP_LEFT, 0, 0);

    lb_state = lv_label_create(wd_state);
    lv_obj_set_style_text_font(lb_state, &lv_font_tt_20, 0);
    lv_obj_align(lb_state, LV_ALIGN_TOP_LEFT, 30, 0);

    /* SEGUNDA LINHA, e nao a direita do estado. O mockup punha "autoteste
     * 14:28" naquele canto — carimbo curto, e carimbo que NAO existe: o
     * aparelho nao faz autoteste com hora. A dica que existe de verdade e
     * frase inteira ("Nenhum exame em andamento."), e alinhada a direita ela
     * escreveu POR CIMA de "Equipamento pronto" na primeira captura. */
    lb_stateHint = lv_label_create(wd_state);
    lv_obj_set_style_text_font(lb_stateHint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_stateHint, COL_TEXT_TER, 0);
    lv_obj_align(lb_stateHint, LV_ALIGN_TOP_LEFT, 30, 28);

    makeTile(0, 0,            TILE_Y);
    makeTile(1, TILE_W + 12,  TILE_Y);
    makeTile(2, 0,            TILE_Y + TILE_H + 10);
    makeTile(3, TILE_W + 12,  TILE_Y + TILE_H + 10);

    lv_obj_t * line = lv_obj_create(wd_state);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(line, RIGHT_W - 2 * PANEL_PAD, 1);
    lv_obj_set_pos(line, 0, TILE_Y + 2 * TILE_H + 10 + 32);
    lv_obj_set_style_radius(line, 0, 0);
    lv_obj_set_style_bg_color(line, COL_BORDER, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_pad_all(line, 0, 0);

    lb_cal = lv_label_create(wd_state);
    lv_obj_set_style_text_font(lb_cal, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_cal, COL_TEXT_SEC, 0);
    lv_obj_align(lb_cal, LV_ALIGN_BOTTOM_LEFT, 0, -14);

    bt_cal = lv_button_create(wd_state);
    lv_obj_set_size(bt_cal, 148, TOUCH_MIN + 4);
    lv_obj_align(bt_cal, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_radius(bt_cal, 6, 0);
    lv_obj_set_style_bg_color(bt_cal, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_cal, COL_ACCENT, 0);
    lv_obj_set_style_border_width(bt_cal, 1, 0);
    lv_obj_set_style_border_width(bt_cal, 2, LV_STATE_PRESSED);
    lv_obj_add_event_cb(bt_cal, calEvent, LV_EVENT_CLICKED, NULL);

    lb_calBtn = lv_label_create(bt_cal);
    lv_obj_set_style_text_font(lb_calBtn, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_calBtn, COL_ACCENT, 0);
    lv_obj_center(lb_calBtn);

    calHomeTranslateWidgets();

    lv_timer_create(stateTask, 500, NULL);
}

void calHomeTranslateWidgets(void)
{
    lv_label_set_text(lb_newExam,      TXT(STR_NEW_EXAM));
    lv_label_set_text(lb_newExamHint,  TXT(STR_NEW_EXAM_HINT));
    lv_label_set_text(lb_exams,        TXT(STR_EXAMS));
    lv_label_set_text(lb_settings,     TXT(STR_SETTINGS_CARD));
    lv_label_set_text(lb_settingsHint, TXT(STR_SETTINGS_HINT));
    lv_label_set_text(lb_calBtn,       TXT(STR_HOME_CALIBRATE));

    /* Os rotulos das celulas reaproveitam os nomes de sensor da tela de
     * calibracao: sao o mesmo sensor, e uma segunda traducao para o mesmo
     * termo e como as duas divergem. */
    lv_label_set_text(lb_metricName[0], TXT(STR_SENSOR_O2));
    lv_label_set_text(lb_metricName[1], TXT(STR_SENSOR_CO2));
    lv_label_set_text(lb_metricName[2], TXT(STR_SENSOR_FLOW));
    lv_label_set_text(lb_metricName[3], TXT(STR_HOME_BATTERY));

    /* Unidades nao entram na tabela de traducao — ver i18n.h. */
    lv_label_set_text(lb_metricUnit[0], "%");
    lv_label_set_text(lb_metricUnit[1], "%");
    lv_label_set_text(lb_metricUnit[2], "L/min");
    lv_label_set_text(lb_metricUnit[3], "%");

    /* O painel tambem: os textos dele sao escolhidos por estado, entao trocar
     * de idioma sem redesenha-lo o deixaria no idioma anterior. Custa uma
     * chamada e fecha o mesmo buraco que ja apareceu em outras telas. */
    refreshState();
}

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

/**
 * Uma celula: valor, ou "--" quando nao ha leitura.
 *
 * @param dec casas decimais. A bateria vai com ZERO: o BQ27441 reporta carga
 *            em ponto percentual inteiro, e "76,0 %" anunciaria uma resolucao
 *            de um decimo que o medidor nao tem.
 */
static void setMetric(uint32_t i, bool valid, float v, uint8_t dec)
{
    if(!valid) {
        /* "--" e nao "0,0": zero e uma leitura, e ausencia de leitura nao e
         * zero. O mesmo criterio de batt.valido em app.h. */
        lv_label_set_text(lb_metricVal[i], "--");
        lv_obj_set_style_text_color(lb_metricVal[i], COL_TEXT_TER, 0);
        return;
    }
    char buf[16];
    if(dec == 0) lv_snprintf(buf, sizeof(buf), "%d", (int)(v + 0.5f));
    else         fmtDec(buf, sizeof(buf), v, dec);
    lv_label_set_text(lb_metricVal[i], buf);
    lv_obj_set_style_text_color(lb_metricVal[i], COL_TEXT, 0);
}

/** A idade da calibracao de gas, em horas, ou o aviso de que nunca houve. */
static void refreshCal(void)
{
    uint32_t cal = calibrationLastEpoch();
    uint32_t now = appNowEpoch();
    char buf[64];

    if(cal == 0) {
        /* Sem data nao se escreve data. Ver calibration.h: dizer "calibrado"
         * sobre valores de fabrica e a pior mentira de uma tela de servico. */
        lv_label_set_text(lb_cal, TXT(STR_CAL_NEVER));
        lv_obj_set_style_text_color(lb_cal, COL_WARN, 0);
        return;
    }

    /* A guarda existe porque appNowEpoch() devolve 0 sem hora valida, e 0
     * menos um epoch qualquer, em unsigned, viraria milhares de horas. */
    if(now == 0 || now < cal) {
        lv_label_set_text(lb_cal, TXT(STR_CAL_LAST));
        lv_obj_set_style_text_color(lb_cal, COL_TEXT_TER, 0);
        return;
    }

    lv_snprintf(buf, sizeof(buf), "%s: %uh", TXT(STR_HOME_CAL_GAS),
                (unsigned)((now - cal) / 3600u));
    lv_label_set_text(lb_cal, buf);
    lv_obj_set_style_text_color(lb_cal, COL_TEXT_SEC, 0);
}

/**
 * Desenha o painel de estado.
 *
 * Separado do loadCalHomeScreen porque tambem roda por temporizador: um alarme
 * tecnico pode aparecer com a tela inicial ja na frente, e ate 14/08 o cartao
 * so era lido na entrada. Desde o desenho 1b as leituras de sensor vem junto,
 * pelo mesmo caminho.
 */
static void refreshState(void)
{
    examState_t st = examFlowState();
    bool live = (examFlowContext() == EXAM_CTX_LIVE || examFlowContext() == EXAM_CTX_DONE);

    if(st == EXAM_RECORDING) {
        lv_label_set_text(ic_state, ICON_HEARTBEAT);
        lv_obj_set_style_text_color(ic_state, COL_ACCENT, 0);
        lv_label_set_text(lb_state, TXT(STR_EXAM_RUNNING));
        lv_obj_set_style_text_color(lb_state, COL_ACCENT, 0);
        lv_label_set_text(lb_stateHint, TXT(STR_EXAM_RUNNING_HINT));
    }
    else if(live) {
        lv_label_set_text(ic_state, ICON_HEARTBEAT);
        lv_obj_set_style_text_color(ic_state, COL_TEXT_SEC, 0);
        if(st == EXAM_FINISHED && examFlowAutoFinished()) {
            /* O teto de 24 h encerrou o exame (P-23). Se o aparelho ficou nesta
             * tela, e aqui que o operador le que a gravacao parou sozinha. */
            lv_label_set_text(lb_state, TXT(STR_AUTO_FINISHED_HOME));
            lv_obj_set_style_text_color(lb_state, COL_WARN, 0);
            lv_label_set_text(lb_stateHint, TXT(STR_AUTO_FINISHED_HINT));
        }
        else {
            lv_label_set_text(lb_state, TXT(st == EXAM_FINISHED ? STR_EXAM_FINISHED
                                                                : STR_READY_TO_START));
            lv_obj_set_style_text_color(lb_state, COL_TEXT, 0);
            lv_label_set_text(lb_stateHint, TXT(STR_RESUME_HINT));
        }
    }
    else if(examFlowInterruptedId() != 0u) {
        /* EXAME INTERROMPIDO POR REINICIO (R16-07, decisao D-14 de 16/10/2026).
         * Do jeito do aviso do teto, logo acima: texto e cor de aviso, sem som.
         * Ate aqui o aparelho voltava parado e esta tela dizia "Pronto", como se
         * nada tivesse acontecido no meio de um exame de dias. Fica ate comecar
         * outro exame; a faixa de alarme, se houver, segue na barra de status. */
        lv_label_set_text(ic_state, ICON_HEARTBEAT);
        lv_obj_set_style_text_color(ic_state, COL_TEXT_SEC, 0);
        lv_label_set_text(lb_state, TXT(STR_INTERRUPTED_HOME));
        lv_obj_set_style_text_color(lb_state, COL_WARN, 0);
        char quando[32] = "";
        struct tm tmv;
        if(appLocalTimeFromEpoch(examFlowInterruptedLastEpoch(), &tmv)) {
            char hora[16];
            appFormatClock(&tmv, hora, sizeof(hora), false);
            lv_snprintf(quando, sizeof(quando), " %02d/%02d %s", tmv.tm_mday, tmv.tm_mon + 1, hora);
        }
        /* Sem a hora da ultima amostra (relogio sem hora, ou o cabecalho
         * ilegivel do B-1 de 24/11/2026), so a nota: "Ultima amostra." sem
         * data nao diz nada. */
        if(quando[0])
            lv_label_set_text_fmt(lb_stateHint, "%s%s. %s", TXT(STR_INTERRUPTED_LAST), quando,
                                  TXT(STR_INTERRUPTED_NOTE));
        else
            lv_label_set_text(lb_stateHint, TXT(STR_INTERRUPTED_NOTE));
    }
    else {
        /* SO AS TECNICAS. Fisiologico diz que o PACIENTE saiu da faixa, nao que
         * o aparelho parou de servir — e neste ramo nao ha paciente. */
        alarmPriority_t tech = alarmsHighestTech();

        if(tech == ALARM_PRIO_HIGH) {
            /* Sem comunicacao ou sensor em falha: nao ha o que medir, e dizer
             * isso e correto. Vermelho reservado para este caso e o que o
             * mantem significativo. */
            lv_label_set_text(ic_state, ICON_CANCEL_CIRCLED);
            lv_obj_set_style_text_color(ic_state, COL_ALARM, 0);
            lv_label_set_text(lb_state, TXT(STR_NOT_READY));
            lv_obj_set_style_text_color(lb_state, COL_ALARM, 0);
            lv_label_set_text(lb_stateHint, TXT(STR_NOT_READY_HINT));
        }
        else if(tech != ALARM_PRIO_NONE) {
            /* Baixa ou media: o exame PODE comecar. Retira-se o visto verde,
             * que afirmava aptidao sem ter conferido nada, sem dizer "nao
             * pronto" — que seria mentira para calibracao vencida ou limites
             * perdidos, e mentira que ensina a ignorar o cartao. */
            lv_label_set_text(ic_state, ICON_ATTENTION);
            lv_obj_set_style_text_color(ic_state, COL_WARN, 0);
            lv_label_set_text(lb_state, TXT(STR_READY_CHECK));
            lv_obj_set_style_text_color(lb_state, COL_TEXT, 0);
            lv_label_set_text(lb_stateHint, TXT(STR_READY_CHECK_HINT));
        }
        else {
            lv_label_set_text(ic_state, ICON_OK_CIRCLED);
            lv_obj_set_style_text_color(ic_state, COL_OK, 0);
            lv_label_set_text(lb_state, TXT(STR_READY));
            lv_obj_set_style_text_color(lb_state, COL_TEXT, 0);
            lv_label_set_text(lb_stateHint, TXT(STR_READY_HINT));
        }
    }

    /* As leituras. Sem medida de agora as tres de gas ficam em "--": o quadro
     * que esta em hmbl.sensorData e o ULTIMO aceito, e exibi-lo como leitura
     * corrente seria mostrar um valor velho como se fosse de agora. Quadro
     * recusado com o enlace de pe conta igual (AUD-CORE-APP-038). */
    bool up = sensorsReadingCurrent();
    setMetric(0, up, hmbl.sensorData.FiO2,  1);
    /* CO2 com DUAS casas desde 22/09/2026: sem paciente o sensor le o CO2 do
     * ar, na casa dos centesimos (0,03 %), e com uma casa isso viraria "0,0",
     * que e outra leitura. Com paciente continua legivel (3,41). */
    setMetric(1, up, hmbl.sensorData.FeCO2, 2);
    setMetric(2, up, hmbl.sensorData.VE,    1);
    setMetric(3, hmbl.batt.valido, (float)hmbl.batt.soc, 0);

    /* A contagem de exames vive no cartao da esquerda, e nao no painel: e
     * atributo do destino "Exames", nao do estado do aparelho. */
    char buf[48];
    const uint32_t nExames = examStoreCount();
    lv_snprintf(buf, sizeof(buf), "%u %s", (unsigned)nExames, txtExams(nExames));
    lv_label_set_text(lb_examsHint, buf);

    refreshCal();

    /* Sem exame vivo o painel continua desenhado igual, so deixa de reagir ao
     * toque: e um indicador de estado, e some-lo seria perder a informacao. */
    if(live) lv_obj_add_flag(wd_state, LV_OBJ_FLAG_CLICKABLE);
    else     lv_obj_remove_flag(wd_state, LV_OBJ_FLAG_CLICKABLE);
}

/**
 * Sai cedo enquanto a tela esta escondida, em vez de ser pausado na saida.
 *
 * O padrao da casa e criar pausado e retomar no loader (calService.c faz
 * assim), mas aquela tela tem UMA saida e esta tem cinco — tres cartoes, o
 * painel de retomar e o botao de calibracao. Pausar em cada uma e a armadilha
 * numero 1 do ESTADO_DO_PROJETO esperando a sexta saida que alguem acrescentar.
 *
 * 500 ms nao atrasa nada que importe: o motor de alarme reavalia a cada 100 ms
 * e este painel nao e o anunciador — quem anuncia e a barra de status.
 */
static void stateTask(lv_timer_t * t)
{
    LV_UNUSED(t);
    if(lv_obj_has_flag(wd_calHomePage, LV_OBJ_FLAG_HIDDEN)) return;
    refreshState();
}

/* Um disparo do timer de 500 ms, como o LVGL o faria (bancada 2, 11/11/2026). */
void calHomeStateTaskForTest(void) { stateTask(NULL); }

lv_obj_t * calHomeStateLabel(void) { return lb_state; }
lv_obj_t * calHomeStateHint(void)    { return lb_stateHint; }
lv_obj_t * calHomeStateIcon(void)  { return ic_state; }
lv_obj_t * calHomeExamsHint(void)  { return lb_examsHint; }
lv_obj_t * calHomeMetricLabel(uint32_t i) { return (i < METRIC_N) ? lb_metricVal[i] : NULL; }

void loadCalHomeScreen(void)
{
    refreshState();

    /* Raiz: chegar aqui zera a pilha. Sem isso, ir e voltar varias vezes
     * acumularia caminho de volta para dentro da propria tela inicial. */
    guiEnterRoot(loadCalHomeScreen);
    guiShowPage(wd_calHomePage);
}
