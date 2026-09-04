/**
 * @file calHome.c
 * @brief Tela inicial do calorimetro.
 *
 * Substitui home.c. Mantem o que fazia a tela do capnografo funcionar — titulo,
 * poucos destinos grandes, cartao de estado — e troca a lista vertical de
 * botoes estreitos por tres cartoes largos, porque o alvo aqui e um dedo com
 * luva e nao um cursor.
 *
 * A faixa de estado no rodape e o unico elemento que muda sozinho: quando ha
 * exame em andamento ela vira botao de retomar. Sem isso, sair da monitoracao
 * para consultar uma configuracao deixaria o operador sem caminho de volta
 * visivel, com o exame gravando por tras.
 */

#include "calHome.h"

#include "app.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "examFlow.h"
#include "examList.h"
#include "calSettings.h"
#include "alarms.h"
#include "i18n.h"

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

static lv_obj_t * lb_title;
static lv_obj_t * lb_sub;
static lv_obj_t * wd_state;
static lv_obj_t * ic_state;
static lv_obj_t * lb_state;
static lv_obj_t * lb_stateHint;

/* Declaradas aqui porque calHomeInit() cria o temporizador e
 * calHomeTranslateWidgets() redesenha a faixa, e as duas vem antes das
 * definicoes. */
static void refreshState(void);
static void stateTask(lv_timer_t * t);

#define CARD_W   232
#define CARD_H   168
#define CARD_Y   104
#define CARD_GAP  20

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

static void resumeEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* So faz sentido com exame vivo; o estado visual ja diz quando nao ha, mas
     * a guarda evita abrir a monitoracao a partir de IDLE. */
    examState_t st = examFlowState();
    if(st == EXAM_RECORDING || st == EXAM_READY || st == EXAM_FINISHED)
        examFlowEnterMonitoring();
}

/** Cartao grande: icone, titulo e uma linha de explicacao. */
static lv_obj_t * makeCard(lv_coord_t x, const char * icon,
                           lv_obj_t ** outTitle, lv_obj_t ** outHint)
{
    lv_obj_t * bt = lv_button_create(wd_calHomePage);
    lv_obj_set_size(bt, CARD_W, CARD_H);
    lv_obj_set_pos(bt, x, CARD_Y);
    lv_obj_set_style_radius(bt, 8, 0);
    lv_obj_set_style_bg_color(bt, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt, 1, 0);
    /* O pressionado muda a borda e nao so o fundo: no painel do leito, com a
     * tela de lado, diferenca de luminancia some antes de diferenca de contorno. */
    lv_obj_set_style_border_color(bt, COL_ACCENT, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(bt, 2, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(bt, COL_BG_SURFACE, LV_STATE_PRESSED);

    lv_obj_t * ic = lv_label_create(bt);
    lv_label_set_text(ic, icon);
    lv_obj_set_style_text_font(ic, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(ic, COL_ACCENT, 0);
    lv_obj_align(ic, LV_ALIGN_TOP_LEFT, 4, 4);

    lv_obj_t * ti = lv_label_create(bt);
    lv_obj_set_style_text_font(ti, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(ti, COL_TEXT, 0);
    lv_obj_align(ti, LV_ALIGN_TOP_LEFT, 4, 56);

    lv_obj_t * hi = lv_label_create(bt);
    lv_obj_set_style_text_font(hi, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(hi, COL_TEXT_TER, 0);
    lv_obj_set_width(hi, CARD_W - 40);
    lv_label_set_long_mode(hi, LV_LABEL_LONG_WRAP);
    lv_obj_align(hi, LV_ALIGN_TOP_LEFT, 4, 94);

    *outTitle = ti;
    *outHint  = hi;
    return bt;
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

    /* O nome do produto nao entra na tabela: marca nao se traduz. */
    lb_title = lv_label_create(wd_calHomePage);
    lv_label_set_text(lb_title, "Metabolix M1");
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_set_pos(lb_title, 32, 22);

    lb_sub = lv_label_create(wd_calHomePage);
    lv_obj_set_style_text_font(lb_sub, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_sub, COL_TEXT_TER, 0);
    lv_obj_set_pos(lb_sub, 32, 58);

    bt_newExam  = makeCard(32, ICON_USER, &lb_newExam, &lb_newExamHint);
    /* Calendario e nao disquete: a fonte nao tem icone de documento, e exame
     * gravado e um registro datado — e por data que se procura na lista. */
    bt_exams    = makeCard(32 + CARD_W + CARD_GAP, ICON_CALENDAR,
                           &lb_exams, &lb_examsHint);
    bt_settings = makeCard(32 + 2 * (CARD_W + CARD_GAP), ICON_COG,
                           &lb_settings, &lb_settingsHint);

    lv_obj_add_event_cb(bt_newExam,  newExamEvent,  LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(bt_exams,    examsEvent,    LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(bt_settings, settingsEvent, LV_EVENT_CLICKED, NULL);

    /* lv_obj e nao lv_button: o tema tinge LV_STATE_DISABLED com um cinza quente
     * que sai da paleta, e estilo local nao venceu esse tingimento. Como a
     * faixa passa a maior parte do tempo sem exame para retomar, o estado
     * desabilitado e a aparencia normal dela — nao pode ser o feio. Sem o
     * widget de botao nao ha estado DISABLED para tingir; a guarda de quando o
     * toque vale fica em resumeEvent(), onde ja estava. */
    wd_state = lv_obj_create(wd_calHomePage);
    lv_obj_remove_flag(wd_state, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wd_state, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(wd_state, 736, 72);
    lv_obj_set_pos(wd_state, 32, CARD_Y + CARD_H + 24);
    lv_obj_set_style_radius(wd_state, 8, 0);
    lv_obj_set_style_bg_color(wd_state, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_state, COL_BORDER, 0);
    lv_obj_set_style_border_width(wd_state, 1, 0);
    lv_obj_set_style_border_color(wd_state, COL_ACCENT, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(wd_state, 2, LV_STATE_PRESSED);
    lv_obj_add_event_cb(wd_state, resumeEvent, LV_EVENT_CLICKED, NULL);

    ic_state = lv_label_create(wd_state);
    lv_obj_set_style_text_font(ic_state, &lv_font_tt_28, 0);
    lv_obj_align(ic_state, LV_ALIGN_LEFT_MID, 4, 0);

    lb_state = lv_label_create(wd_state);
    lv_obj_set_style_text_font(lb_state, &lv_font_tt_20, 0);
    lv_obj_align(lb_state, LV_ALIGN_LEFT_MID, 44, -11);

    lb_stateHint = lv_label_create(wd_state);
    lv_obj_set_style_text_font(lb_stateHint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_stateHint, COL_TEXT_TER, 0);
    lv_obj_align(lb_stateHint, LV_ALIGN_LEFT_MID, 44, 11);

    lv_obj_t * ver = lv_label_create(wd_state);
    lv_label_set_text(ver, "v1.0");
    lv_obj_set_style_text_font(ver, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(ver, COL_TEXT_TER, 0);
    lv_obj_align(ver, LV_ALIGN_RIGHT_MID, -8, 0);

    calHomeTranslateWidgets();

    lv_timer_create(stateTask, 500, NULL);
}

void calHomeTranslateWidgets(void)
{
    lv_label_set_text(lb_sub,          TXT(STR_SUBTITLE));
    lv_label_set_text(lb_newExam,      TXT(STR_NEW_EXAM));
    lv_label_set_text(lb_newExamHint,  TXT(STR_NEW_EXAM_HINT));
    lv_label_set_text(lb_exams,        TXT(STR_EXAMS));
    lv_label_set_text(lb_examsHint,    TXT(STR_EXAMS_HINT));
    lv_label_set_text(lb_settings,     TXT(STR_SETTINGS_CARD));
    lv_label_set_text(lb_settingsHint, TXT(STR_SETTINGS_HINT));

    /* A faixa de estado tambem: os tres textos dela sao escolhidos por estado,
     * entao trocar de idioma sem redesenha-la a deixaria no idioma anterior.
     * Custa uma chamada e fecha o mesmo buraco que ja apareceu em outras telas. */
    refreshState();
}

/**
 * Desenha a faixa de estado.
 *
 * Separado do loadCalHomeScreen porque agora tambem roda por temporizador: um
 * alarme tecnico pode aparecer com a tela inicial ja na frente, e ate 14/08 o
 * cartao so era lido na entrada.
 */
static void refreshState(void)
{
    examState_t st = examFlowState();
    bool live = (st == EXAM_RECORDING || st == EXAM_READY || st == EXAM_FINISHED);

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
        lv_label_set_text(lb_state, TXT(st == EXAM_FINISHED ? STR_EXAM_FINISHED
                                                            : STR_READY_TO_START));
        lv_obj_set_style_text_color(lb_state, COL_TEXT, 0);
        lv_label_set_text(lb_stateHint, TXT(STR_RESUME_HINT));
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

    /* Sem exame vivo a faixa continua desenhada igual, so deixa de reagir ao
     * toque: e um indicador de estado, e some-lo seria perder a informacao. */
    if(live) lv_obj_add_flag(wd_state, LV_OBJ_FLAG_CLICKABLE);
    else     lv_obj_remove_flag(wd_state, LV_OBJ_FLAG_CLICKABLE);
}

/**
 * Sai cedo enquanto a tela esta escondida, em vez de ser pausado na saida.
 *
 * O padrao da casa e criar pausado e retomar no loader (calService.c faz
 * assim), mas aquela tela tem UMA saida e esta tem quatro — tres cartoes e a
 * faixa de retomar. Pausar em cada uma e a armadilha numero 1 do
 * ESTADO_DO_PROJETO esperando a quinta saida que alguem acrescentar.
 *
 * 500 ms nao atrasa nada que importe: o motor de alarme reavalia a cada 100 ms
 * e este cartao nao e o anunciador — quem anuncia e a barra de status.
 */
static void stateTask(lv_timer_t * t)
{
    LV_UNUSED(t);
    if(lv_obj_has_flag(wd_calHomePage, LV_OBJ_FLAG_HIDDEN)) return;
    refreshState();
}

lv_obj_t * calHomeStateLabel(void) { return lb_state; }
lv_obj_t * calHomeStateIcon(void)  { return ic_state; }

void loadCalHomeScreen(void)
{
    refreshState();

    /* Raiz: chegar aqui zera a pilha. Sem isso, ir e voltar varias vezes
     * acumularia caminho de volta para dentro da propria tela inicial. */
    guiEnterRoot(loadCalHomeScreen);
    guiShowPage(wd_calHomePage);
}
