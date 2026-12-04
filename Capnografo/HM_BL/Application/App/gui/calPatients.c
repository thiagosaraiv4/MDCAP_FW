/**
 * @file calPatients.c
 * @brief Busca de paciente no arquivo.
 *
 * Entra pelo botao "Buscar paciente" do cadastro. Escolher aqui preenche nome,
 * nascimento e sexo, e tambem o peso e a altura do exame mais novo que os
 * tinha (com a data deles), e devolve ao cadastro (ver patientArchiveSelect,
 * em patientArchive.c).
 */

#include "app.h"
#include "calPatients.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "patientArchive.h"
#include "examFlow.h"
#include "testFlow.h"
#include "calHome.h"
#include "i18n.h"

#include <time.h>
#include <string.h>

lv_obj_t * wd_calPatientsPage;

#define ROW_H   52
#define LIST_Y  118
#define LIST_H  244

static lv_obj_t * wd_list;
static lv_obj_t * lb_title;
static lv_obj_t * lb_back;
static lv_obj_t * bt_back;
static lv_obj_t * lb_status;
static lv_obj_t * ta_filter;
static lv_obj_t * kb;

static lv_obj_t * rowBtn[PATIENT_MAX];
static lv_obj_t * rowLb[PATIENT_MAX];

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

#define ROW_W       740
#define ROW_TXT_X   12      /* recuo do texto dentro da linha, dos dois lados */

static int32_t rowTextWidth(const char * s)
{
    lv_point_t tam;
    lv_text_get_size(&tam, s, &lv_font_tt_20, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return tam.x;
}

/* Largura em que o texto da linha cabe: a da linha menos borda, recuo interno
 * do botao (o align conta a partir dele) e ROW_TXT_X de cada lado. */
static int32_t rowTextRoom(lv_obj_t * btn)
{
    return ROW_W
           - 2 * lv_obj_get_style_border_width(btn, LV_PART_MAIN)
           - lv_obj_get_style_pad_left(btn, LV_PART_MAIN)
           - lv_obj_get_style_pad_right(btn, LV_PART_MAIN)
           - 2 * ROW_TXT_X;
}

/* PEN-119: o nome que cabe em `largura` px. Se nao couber, corta num limite de
 * caractere UTF-8 (o nome tem acento) e poe "...". O LV_LABEL_LONG_DOT nao
 * serve aqui: ele poria as reticencias no FIM da linha, comendo a data, que e
 * o que se queria proteger. */
static void fitName(char * dst, size_t cap, const char * nome, int32_t largura)
{
    lv_snprintf(dst, cap, "%s", nome);
    if(rowTextWidth(dst) <= largura) return;

    size_t n = strlen(nome);
    while(n > 0) {
        do { n--; } while(n > 0 && ((uint8_t)nome[n] & 0xC0u) == 0x80u);
        size_t m = n;
        while(m > 0 && nome[m - 1] == ' ') m--;     /* sem espaco antes do "..." */
        if(m + 4u > cap) continue;
        memcpy(dst, nome, m);
        memcpy(dst + m, "...", 4u);                 /* com o NUL */
        if(rowTextWidth(dst) <= largura) return;
    }
    lv_snprintf(dst, cap, "...");
}

static void refreshList(void)
{
    const char * filtro = lv_textarea_get_text(ta_filter);
    uint32_t n = patientArchiveScan(filtro);

    for(uint32_t i = 0; i < PATIENT_MAX; i++) {
        if(i >= n) { lv_obj_add_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN); continue; }

        const patientEntry_t * e = patientArchiveAt(i);
        char buf[160];

        /* Nome, nascimento, quantos exames e o mais recente. E o suficiente
         * para escolher entre dois homonimos sem abrir nenhum exame.
         *
         * Paciente cujo exame mais novo comecou sem hora no relogio (D-15)
         * tem lastEpoch 0 (PEN-123), e a conversao recusa e zera a struct: a linha saia
         * "00/01/1900" (revisao de 01/12/2026). Diz "sem data", como a lista
         * de exames (R16-11). */
        char quando[24];
        struct tm tmv;
        if(appLocalTimeFromEpoch(e->lastEpoch, &tmv))
            lv_snprintf(quando, sizeof(quando), "%02d/%02d/%04d",
                        tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900);
        else
            lv_snprintf(quando, sizeof(quando), "%s", TXT(STR_NO_DATE));
        /* PEN-119: o rotulo nao tinha largura nem modo de reticencias, e nome
         * longo empurrava a linha para fora do botao: a data, no fim, saia
         * cortada sem aviso. Agora o fim da linha (nascimento, exames e data)
         * sai sempre inteiro, e o nome fica com a largura que sobra, encurtado
         * com "...". O rotulo continua um so: a bateria le a linha inteira. */
        char cauda[80];
        lv_snprintf(cauda, sizeof(cauda), "   %s   %u %s   %s",
                    e->dob[0] ? e->dob : "--",
                    (unsigned)e->exams, txtExams(e->exams), quando);
        char nome[EXAM_NAME_LEN + 4];
        fitName(nome, sizeof(nome), e->name,
                rowTextRoom(rowBtn[i]) - rowTextWidth(cauda));
        lv_snprintf(buf, sizeof(buf), "%s%s", nome, cauda);
        lv_label_set_text(rowLb[i], buf);
        lv_obj_remove_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN);
    }

    if(n == 0) {
        lv_label_set_text(lb_status, TXT(filtro && filtro[0]
                                         ? STR_NO_PATIENT_MATCH
                                         : STR_NO_PATIENTS));
        lv_obj_set_style_text_color(lb_status, COL_TEXT_TER, 0);
    }
    else {
        lv_label_set_text(lb_status, "");
    }
    lv_obj_scroll_to_y(wd_list, 0, LV_ANIM_OFF);
}

/* ---------------------------------------------------------------------------
 * Eventos
 * ------------------------------------------------------------------------- */

static void rowEvent(lv_event_t * e)
{
    lv_obj_t * t = lv_event_get_target(e);
    for(uint32_t i = 0; i < PATIENT_MAX; i++) {
        if(rowBtn[i] != t) continue;

        /* O retorno E lido: indice invalido nao pode levar ao cadastro como se
         * um paciente tivesse sido carregado. */
        if(patientArchiveSelect(i)) examFlowEnterSetup();
        return;
    }
}

static void filterEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    refreshList();
}

static void kbEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_state(ta_filter, LV_STATE_FOCUSED);
}

static void focusEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_keyboard_set_textarea(kb, ta_filter);
    lv_obj_remove_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    /* A busca so abre pelo cadastro, e o cadastro nao entra na pilha: guiBack
     * levava a tela inicial, com o estado em SETUP e o digitado perdido
     * (AUD-CORE-APP-018). */
    if(examFlowState() == EXAM_SETUP) patientSetupResume();
    else if(guiCanGoBack())           guiBack();
    else                              loadCalHomeScreen();
}

/* ---------------------------------------------------------------------------
 * Init
 * ------------------------------------------------------------------------- */

void calPatientsInit(void)
{
    wd_calPatientsPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calPatientsPage, 800, SCR_H);
    lv_obj_set_pos(wd_calPatientsPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calPatientsPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calPatientsPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calPatientsPage, 0, 0);
    lv_obj_set_style_radius(wd_calPatientsPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calPatientsPage, 0, 0);
    lv_obj_add_flag(wd_calPatientsPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_calPatientsPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 12);

    ta_filter = lv_textarea_create(wd_calPatientsPage);
    lv_textarea_set_one_line(ta_filter, true);
    lv_obj_set_size(ta_filter, 500, TOUCH_MIN);
    lv_obj_set_pos(ta_filter, 24, 58);
    lv_obj_set_style_bg_color(ta_filter, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(ta_filter, COL_BORDER, 0);
    lv_obj_set_style_text_font(ta_filter, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(ta_filter, COL_TEXT, 0);
    lv_obj_add_event_cb(ta_filter, focusEvent, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(ta_filter, filterEvent, LV_EVENT_VALUE_CHANGED, NULL);

    wd_list = lv_obj_create(wd_calPatientsPage);
    lv_obj_set_size(wd_list, 752, LIST_H);
    lv_obj_set_pos(wd_list, 24, LIST_Y);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wd_list, 0, 0);
    lv_obj_set_style_pad_all(wd_list, 0, 0);
    lv_obj_set_style_pad_row(wd_list, 4, 0);
    lv_obj_set_flex_flow(wd_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(wd_list, LV_DIR_VER);
    lv_obj_set_scroll_snap_y(wd_list, LV_SCROLL_SNAP_START);
    lv_obj_set_style_bg_color(wd_list, COL_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(wd_list, 6, LV_PART_SCROLLBAR);

    for(uint32_t i = 0; i < PATIENT_MAX; i++) {
        rowBtn[i] = lv_button_create(wd_list);
        lv_obj_set_size(rowBtn[i], ROW_W, ROW_H);
        lv_obj_set_style_radius(rowBtn[i], 6, 0);
        lv_obj_set_style_bg_color(rowBtn[i], COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(rowBtn[i], COL_BORDER, 0);
        lv_obj_set_style_border_width(rowBtn[i], 1, 0);
        lv_obj_add_event_cb(rowBtn[i], rowEvent, LV_EVENT_CLICKED, NULL);

        rowLb[i] = lv_label_create(rowBtn[i]);
        lv_obj_set_style_text_font(rowLb[i], &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(rowLb[i], COL_TEXT, 0);
        lv_obj_align(rowLb[i], LV_ALIGN_LEFT_MID, 12, 0);

        lv_obj_add_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN);
    }

    lb_status = lv_label_create(wd_calPatientsPage);
    lv_label_set_text(lb_status, "");
    lv_obj_set_style_text_font(lb_status, &lv_font_tt_20, 0);
    lv_obj_set_pos(lb_status, 24, LIST_Y + 8);

    bt_back = lv_button_create(wd_calPatientsPage);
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

    /* Teclado por ultimo, para ficar acima de tudo na ordem de desenho. */
    kb = lv_keyboard_create(wd_calPatientsPage);
    lv_obj_set_size(kb, 800, 232);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(kb, COL_BG_SURFACE, 0);
    lv_obj_set_style_text_font(kb, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(kb, COL_BG_PANEL, LV_PART_ITEMS);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(kb, kbEvent, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(kb, kbEvent, LV_EVENT_CANCEL, NULL);

    calPatientsTranslateWidgets();
}

void calPatientsTranslateWidgets(void)
{
    lv_label_set_text(lb_title, TXT(STR_SEARCH_PATIENT));
    lv_label_set_text(lb_back,  TXT(STR_BACK));
    lv_textarea_set_placeholder_text(ta_filter, TXT(STR_FILTER_BY_NAME));
}

void loadCalPatientsScreen(void)
{
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    refreshList();

    guiEnter(loadCalPatientsScreen);
    guiShowPage(wd_calPatientsPage);
}

lv_obj_t * calPatientsRowLabel(uint32_t i) { return (i < PATIENT_MAX) ? rowLb[i] : NULL; }
lv_obj_t * calPatientsRow(uint32_t i) { return i < PATIENT_MAX ? rowBtn[i] : NULL; }
lv_obj_t * calPatientsFilter(void)    { return ta_filter; }
lv_obj_t * calPatientsBackButton(void) { return bt_back; }
