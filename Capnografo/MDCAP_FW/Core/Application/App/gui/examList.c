/**
 * @file examList.c
 * @brief Tela de exames salvos e exportacao CSV (FW05, SW06).
 */

#include "app.h"
#include "examList.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "examStore.h"
#include "calorimeter.h"
#include "calHome.h"
#include "i18n.h"

#include <time.h>

/* Era 6, o que cabia na tela sem rolagem — e exame alem do sexto simplesmente
 * sumia da listagem, sem aviso. Com a lista rolavel o limite passa a ser so
 * quanto se quer manter em RAM: 32 linhas custam ~2,6 KB de examInfo_t. */
#define MAX_ROWS  32
#define ROW_H     52
#define LIST_Y    56
/* Termina acima do rotulo de status, que fica em BOTTOM_LEFT -84 e ocupa a
 * faixa 336..356 da pagina. Com 300 a lista invadia essa faixa e a mensagem
 * "Exportado: ..." saia por baixo das linhas — a confirmacao da acao ficava
 * invisivel justamente depois de exportar. */
#define LIST_H    268

lv_obj_t * wd_examListPage;

static lv_obj_t * rowBtn[MAX_ROWS];
static lv_obj_t * rowLabel[MAX_ROWS];
static examInfo_t rows[MAX_ROWS];
static uint32_t   rowCount;
static int        selected = -1;

static lv_obj_t * wd_list;
static lv_obj_t * lb_title;
static lv_obj_t * lb_back;
static lv_obj_t * lb_status;
static lv_obj_t * bt_export;
static lv_obj_t * lb_export;

static void refreshSelection(void)
{
    for(uint32_t i = 0; i < MAX_ROWS; i++) {
        bool sel = ((int)i == selected);
        lv_obj_set_style_bg_color(rowBtn[i], sel ? COL_BG_SURFACE : COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(rowBtn[i], sel ? COL_ACCENT : COL_BORDER, 0);
        lv_obj_set_style_border_width(rowBtn[i], sel ? 2 : 1, 0);
    }

    /* Exportar so faz sentido com exame escolhido. Desabilitado de verdade e
     * nao apenas apagado, pela mesma razao do "Iniciar teste" da calibracao. */
    bool on = (selected >= 0);
    if(on) lv_obj_remove_state(bt_export, LV_STATE_DISABLED);
    else   lv_obj_add_state(bt_export, LV_STATE_DISABLED);
    lv_obj_set_style_bg_color(bt_export, on ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_text_color(lb_export, on ? COL_BG_APP : COL_TEXT_TER, 0);
}

static void rowEvent(lv_event_t * e)
{
    lv_obj_t * t = lv_event_get_target(e);
    for(uint32_t i = 0; i < rowCount; i++) {
        if(rowBtn[i] == t) { selected = (int)i; break; }
    }
    refreshSelection();
}

/* Volta para quem abriu: tela inicial ou monitoracao, conforme o caminho.
 * Era fixo em loadCalorimeterScreen(), o que jogava na monitoracao mesmo quem
 * tinha entrado pelo cartao "Exames" da tela inicial. */
static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(guiCanGoBack()) guiBack();
    else               loadCalHomeScreen();
}

static void exportEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(selected < 0) return;

    /* Nome com o id do exame: dois exames do mesmo paciente no mesmo dia nao
     * podem se sobrescrever no pendrive. */
    char path[64];
    lv_snprintf(path, sizeof(path), "/exame-%06u.csv", (unsigned)rows[selected].id);

    if(examStoreExportCsv(rows[selected].id, path)) {
        /* Mostra so o nome do arquivo: o caminho completo do simulador nao
         * cabe na linha e nao diz nada ao operador. */
        lv_label_set_text_fmt(lb_status, "%s: %s", TXT(STR_EXPORTED), path + 1);
        lv_obj_set_style_text_color(lb_status, COL_OK, 0);
    }
    else {
        /* Mensagem diz o que fazer, nao so que falhou (regra de conteudo do
         * design system: alarmes e erros sao literais e acionaveis). */
        lv_label_set_text(lb_status, TXT(STR_EXPORT_FAIL));
        lv_obj_set_style_text_color(lb_status, COL_ALARM, 0);
    }
}

void examListInit(void)
{
    wd_examListPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_examListPage, 800, SCR_H);
    lv_obj_set_pos(wd_examListPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_examListPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_examListPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_examListPage, 0, 0);
    lv_obj_set_style_radius(wd_examListPage, 0, 0);
    lv_obj_set_style_pad_all(wd_examListPage, 0, 0);
    lv_obj_add_flag(wd_examListPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_examListPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 14);

    /* Container rolavel: as linhas eram posicionadas direto na pagina, entao a
     * setima em diante caia por baixo dos botoes ou fora da tela. */
    wd_list = lv_obj_create(wd_examListPage);
    lv_obj_set_size(wd_list, 752, LIST_H);
    lv_obj_set_pos(wd_list, 24, LIST_Y);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wd_list, 0, 0);
    lv_obj_set_style_pad_all(wd_list, 0, 0);
    lv_obj_set_style_pad_row(wd_list, 4, 0);
    lv_obj_set_flex_flow(wd_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(wd_list, LV_DIR_VER);
    /* Rolagem por linha inteira: parar no meio de um exame deixa duas metades
     * na tela e nenhuma legivel. */
    lv_obj_set_scroll_snap_y(wd_list, LV_SCROLL_SNAP_START);
    lv_obj_set_style_bg_color(wd_list, COL_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(wd_list, 6, LV_PART_SCROLLBAR);

    for(uint32_t i = 0; i < MAX_ROWS; i++) {
        rowBtn[i] = lv_button_create(wd_list);
        lv_obj_set_size(rowBtn[i], 740, ROW_H);
        lv_obj_set_style_radius(rowBtn[i], 6, 0);
        lv_obj_set_style_bg_color(rowBtn[i], COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(rowBtn[i], COL_BORDER, 0);
        lv_obj_set_style_border_width(rowBtn[i], 1, 0);
        lv_obj_add_event_cb(rowBtn[i], rowEvent, LV_EVENT_CLICKED, NULL);

        rowLabel[i] = lv_label_create(rowBtn[i]);
        lv_obj_set_style_text_font(rowLabel[i], &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(rowLabel[i], COL_TEXT, 0);
        lv_obj_align(rowLabel[i], LV_ALIGN_LEFT_MID, 12, 0);

        lv_obj_add_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN);
    }

    lb_status = lv_label_create(wd_examListPage);
    lv_label_set_text(lb_status, "");
    lv_obj_set_style_text_font(lb_status, &lv_font_tt_20, 0);
    lv_obj_align(lb_status, LV_ALIGN_BOTTOM_LEFT, 24, -84);

    lv_obj_t * bt_back = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    bt_export = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_export, 240, TOUCH_MIN);
    lv_obj_align(bt_export, LV_ALIGN_BOTTOM_RIGHT, -24, -24);
    lv_obj_set_style_radius(bt_export, 6, 0);
    lb_export = lv_label_create(bt_export);
    lv_obj_set_style_text_font(lb_export, &lv_font_tt_20, 0);
    lv_obj_center(lb_export);
    lv_obj_add_event_cb(bt_export, exportEvent, LV_EVENT_CLICKED, NULL);

    examListTranslateWidgets();
    refreshSelection();
}

void examListTranslateWidgets(void)
{
    lv_label_set_text(lb_title,  TXT(STR_EXAMS_TITLE));
    lv_label_set_text(lb_back,   TXT(STR_BACK));
    lv_label_set_text(lb_export, TXT(STR_EXPORT_CSV));
}

void loadExamListScreen(void)
{
    rowCount = examStoreList(rows, MAX_ROWS);
    selected = -1;

    for(uint32_t i = 0; i < MAX_ROWS; i++) {
        if(i >= rowCount) { lv_obj_add_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN); continue; }

        time_t t = (time_t)rows[i].startEpoch;
        struct tm tmv;
#ifdef _WIN32
        localtime_s(&tmv, &t);
#else
        localtime_r(&t, &tmv);
#endif
        /* Duracao vem da contagem de amostras vezes o intervalo; nao precisa
         * abrir o exame para saber. */
        uint32_t minutes = (rows[i].sampleCount * 10u) / 60u;

        lv_label_set_text_fmt(rowLabel[i], "%02d/%02d/%04d %02d:%02d   %s   %s   %u %s",
                              tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900,
                              tmv.tm_hour, tmv.tm_min,
                              rows[i].patientName[0] ? rows[i].patientName
                                                     : TXT(STR_UNIDENTIFIED),
                              TXT(rows[i].testMode == 0 ? STR_MODE_VENT : STR_MODE_SPONT),
                              (unsigned)minutes, TXT(STR_MIN_SHORT));
        lv_obj_remove_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN);
    }

    if(rowCount == 0) {
        lv_label_set_text(lb_status, TXT(STR_NO_EXAMS));
        lv_obj_set_style_text_color(lb_status, COL_TEXT_TER, 0);
    }
    else {
        lv_label_set_text(lb_status, "");
    }

    /* Volta ao topo: reabrir mostrando o meio da lista esconderia justamente o
     * exame recem-salvo, que e o primeiro. */
    lv_obj_scroll_to_y(wd_list, 0, LV_ANIM_OFF);

    refreshSelection();
    guiEnter(loadExamListScreen);
    guiShowPage(wd_examListPage);
}
