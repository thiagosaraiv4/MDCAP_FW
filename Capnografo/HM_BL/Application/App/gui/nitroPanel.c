/**
 * @file nitroPanel.c
 * @brief Painel do nitrogenio urinario de 24 h (D-20). Ver nitroPanel.h.
 */
#include "app.h"
#include "nitroPanel.h"
#include "mdiTheme.h"
#include "i18n.h"
#include "substrates.h"

#include <stdio.h>
#include <string.h>

/* Caixa no alto da pagina, e o teclado no fundo: os dois cabem juntos numa
 * pagina de 440 px sem se cobrir (a caixa termina em 204, o teclado comeca em
 * 208). */
#define BOX_W   480
#define BOX_H   200
#define BOX_Y     4
#define KB_H    232

/* Teclado so de digitos e virgula. A MESMA disposicao do teclado da data de
 * nascimento (testFlow.c): os digitos no mesmo lugar, para o operador nao
 * reaprender a posicao, com a virgula onde la fica a barra. */
static const char * const nitroKbMap[] = {
    "1", "2", "3", LV_SYMBOL_BACKSPACE, "\n",
    "4", "5", "6", LV_SYMBOL_OK, "\n",
    "7", "8", "9", ",", "\n",
    LV_SYMBOL_LEFT, "0", LV_SYMBOL_RIGHT, ""
};

static const lv_buttonmatrix_ctrl_t nitroKbCtrl[] = {
    1, 1, 1, 2,
    1, 1, 1, LV_KEYBOARD_CTRL_BUTTON_FLAGS | 2,
    1, 1, 1, 2,
    1, 1, 1
};

static lv_obj_t * scrim;
static lv_obj_t * box;
static lv_obj_t * ta;
static lv_obj_t * kb;
static lv_obj_t * lb_msg;
static lv_obj_t * bt_save;
static lv_obj_t * bt_remove;
static lv_obj_t * bt_cancel;
static nitroSaveCb_t saveCb;

bool nitroParse(const char * txt, uint16_t * dg)
{
    if(!txt || !dg) return false;
    uint32_t inteiro = 0, decimal = 0;
    int digInt = 0, digDec = 0;
    bool virgula = false;
    for(const char * p = txt; *p; p++) {
        if(*p == ',' || *p == '.') {
            if(virgula) return false;              /* duas virgulas */
            virgula = true;
        }
        else if(*p >= '0' && *p <= '9') {
            if(!virgula) {
                if(++digInt > 3) return false;     /* 1000 g/24 h nao e digitacao */
                inteiro = inteiro * 10u + (uint32_t)(*p - '0');
            }
            else {
                if(++digDec > 1) return false;     /* uma casa, como a tela mostra */
                decimal = (uint32_t)(*p - '0');
            }
        }
        else return false;
    }
    if(digInt == 0 && digDec == 0) return false;
    const uint32_t v = inteiro * 10u + decimal;
    if(v < SUBST_N_MIN_DG || v > SUBST_N_MAX_DG) return false;
    *dg = (uint16_t)v;
    return true;
}

void nitroFormat(uint16_t dg, char * out, size_t n)
{
    snprintf(out, n, "%u,%u", (unsigned)(dg / 10u), (unsigned)(dg % 10u));
}

static void mensagem(const char * txt, bool falha)
{
    if(!lb_msg) return;
    lv_label_set_text(lb_msg, txt);
    lv_obj_set_style_text_color(lb_msg, falha ? COL_ALARM : COL_TEXT_SEC, 0);
}

static void grava(uint16_t dg)
{
    if(!saveCb) return;
    if(saveCb(dg)) nitroPanelClose();
    else mensagem(TXT(STR_UREN_FAIL), true);
}

static void saveEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(!ta) return;
    uint16_t dg = 0;
    /* Fora da faixa nao fecha nem apaga o que foi digitado: a faixa aparece
     * em vermelho, e o operador corrige o numero. */
    if(!nitroParse(lv_textarea_get_text(ta), &dg)) {
        mensagem(TXT(STR_UREN_RANGE), true);
        return;
    }
    grava(dg);
}

static void removeEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    grava(0u);
}

static void cancelEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    nitroPanelClose();
}

static lv_obj_t * botao(const char * txt, lv_coord_t x, bool primario, lv_event_cb_t cb)
{
    lv_obj_t * b = lv_button_create(box);
    lv_obj_set_size(b, 136, TOUCH_MIN);
    lv_obj_set_pos(b, x, 144);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_bg_color(b, primario ? COL_OK : COL_BG_SURFACE, 0);
    if(!primario) {
        lv_obj_set_style_border_color(b, COL_BORDER, 0);
        lv_obj_set_style_border_width(b, 1, 0);
    }
    lv_obj_t * l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, primario ? COL_ON_OK : COL_TEXT, 0);
    lv_obj_center(l);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    return b;
}

void nitroPanelOpen(lv_obj_t * page, lv_coord_t pageH, uint16_t atual_dg,
                    bool podeGravar, nitroSaveCb_t onSave)
{
    if(!page) return;
    nitroPanelClose();
    saveCb = onSave;

    /* Veu clicavel por cima da pagina inteira: engole o toque que iria para os
     * graficos e botoes de tras, como o da nota do marcador. */
    scrim = lv_obj_create(page);
    lv_obj_set_size(scrim, 800, pageH);
    lv_obj_set_pos(scrim, 0, 0);
    lv_obj_remove_flag(scrim, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(scrim, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(scrim, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_style_bg_color(scrim, COL_BG_APP, 0);
    lv_obj_set_style_bg_opa(scrim, LV_OPA_70, 0);
    lv_obj_set_style_border_width(scrim, 0, 0);
    lv_obj_set_style_radius(scrim, 0, 0);

    box = lv_obj_create(page);
    lv_obj_set_size(box, BOX_W, BOX_H);
    lv_obj_align(box, LV_ALIGN_TOP_MID, 0, BOX_Y);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(box, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_style_bg_color(box, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(box, COL_BORDER, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 12, 0);
    lv_obj_set_style_pad_all(box, 0, 0);

    lv_obj_t * l = lv_label_create(box);
    lv_label_set_text(l, TXT(STR_UREN_TITLE));
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, COL_TEXT, 0);
    lv_obj_set_pos(l, 24, 14);

    l = lv_label_create(box);
    lv_label_set_text(l, TXT(STR_UREN_HINT));
    lv_obj_set_width(l, BOX_W - 48);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(l, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(l, COL_TEXT_SEC, 0);
    lv_obj_set_pos(l, 24, 44);

    ta = lv_textarea_create(box);
    lv_obj_set_size(ta, 160, TOUCH_MIN);
    lv_obj_set_pos(ta, 24, 70);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_accepted_chars(ta, "0123456789,.");
    lv_textarea_set_max_length(ta, 5);
    lv_obj_set_style_text_font(ta, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(ta, COL_BG_PANEL, 0);
    lv_obj_set_style_text_color(ta, COL_TEXT, 0);
    lv_obj_set_style_border_width(ta, 0, 0);
    lv_obj_set_style_radius(ta, 8, 0);
    lv_obj_set_style_pad_left(ta, 16, 0);
    if(atual_dg) {
        char buf[12];
        nitroFormat(atual_dg, buf, sizeof(buf));
        lv_textarea_set_text(ta, buf);
    }

    l = lv_label_create(box);
    lv_label_set_text(l, TXT(STR_UREN_UNIT));
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, COL_TEXT_SEC, 0);
    lv_obj_set_pos(l, 196, 80);

    lb_msg = lv_label_create(box);
    lv_obj_set_width(lb_msg, BOX_W - 48);
    lv_label_set_long_mode(lb_msg, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_msg, &lv_font_tt_14, 0);
    lv_obj_set_pos(lb_msg, 24, 120);
    mensagem(podeGravar ? TXT(STR_UREN_RANGE) : TXT(STR_UREN_OLD), !podeGravar);

    bt_cancel = botao(TXT(STR_CANCEL),      24,  false, cancelEvent);
    bt_remove = botao(TXT(STR_UREN_REMOVE), 172, false, removeEvent);
    bt_save   = botao(TXT(STR_UREN_SAVE),   320, true,  saveEvent);
    /* Exame de formato antigo: o painel abre para dizer por que nao grava, e
     * nao para fingir que gravou. */
    if(!podeGravar) {
        lv_obj_add_state(bt_save, LV_STATE_DISABLED);
        lv_obj_add_state(bt_remove, LV_STATE_DISABLED);
        lv_obj_add_state(ta, LV_STATE_DISABLED);
    }
    /* Sem valor gravado, nao ha o que remover. */
    if(atual_dg == 0u) lv_obj_add_state(bt_remove, LV_STATE_DISABLED);

    kb = lv_keyboard_create(page);
    lv_obj_set_size(kb, 800, KB_H);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_style_bg_color(kb, COL_BG_SURFACE, 0);
    lv_obj_set_style_text_font(kb, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(kb, COL_BG_PANEL, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, COL_TEXT, LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_border_width(kb, 1, LV_PART_ITEMS);
    /* USER_2, e nao o USER_1 do teclado da data: o mapa fica numa tabela global
     * por modo, e nao por teclado (AUD-CORE-APP-041). */
    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_2, nitroKbMap, nitroKbCtrl);
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_2);
    /* O ✓ salva, como na nota do marcador: o teclado manda LV_EVENT_READY a
     * si mesmo, e sem ninguem escutando o ✓ nao faria nada. */
    lv_obj_add_event_cb(kb, saveEvent, LV_EVENT_READY, NULL);
    if(podeGravar) {
        lv_keyboard_set_textarea(kb, ta);
        lv_obj_add_state(ta, LV_STATE_FOCUSED);
    }
    else {
        lv_keyboard_set_textarea(kb, NULL);
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    }
}

void nitroPanelClose(void)
{
    /* Async: quem fecha e, quase sempre, o evento de um botao DENTRO da caixa,
     * e apagar o objeto cujo evento ainda esta rodando e uso depois de liberar. */
    if(kb)    lv_obj_delete_async(kb);
    if(box)   lv_obj_delete_async(box);
    if(scrim) lv_obj_delete_async(scrim);
    scrim = box = ta = kb = lb_msg = NULL;
    bt_save = bt_remove = bt_cancel = NULL;
    saveCb = NULL;
}

bool nitroPanelIsOpen(void)          { return box != NULL; }
lv_obj_t * nitroPanelTextarea(void)  { return ta; }
lv_obj_t * nitroPanelSaveButton(void)   { return bt_save; }
lv_obj_t * nitroPanelRemoveButton(void) { return bt_remove; }
lv_obj_t * nitroPanelCancelButton(void) { return bt_cancel; }
lv_obj_t * nitroPanelKeyboard(void)  { return kb; }
const char * nitroPanelMessage(void) { return lb_msg ? lv_label_get_text(lb_msg) : ""; }
lv_obj_t * nitroPanelMessageLabel(void) { return lb_msg; }
