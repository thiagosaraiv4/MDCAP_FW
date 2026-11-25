/**
 * @file calService.c
 * @brief Tela de servico (SW06).
 *
 * Publico e o tecnico, nao o operador. A diferenca muda o desenho: aqui os
 * numeros crus valem mais que a interpretacao, porque quem le esta procurando
 * defeito e nao conduzindo paciente.
 *
 * So aparecem campos com valor REAL. Numero de serie e versao de hardware
 * ficariam bonitos na tela e seriam mentira enquanto a placa nao existe — e
 * campo de identificacao errado numa tela de servico e pior que campo ausente,
 * porque alguem anota num laudo.
 *
 * O que ela responde, em ordem de utilidade para quem foi chamado no leito:
 *  1. O enlace com os sensores esta bom? Quantos quadros se perderam?
 *  2. O alto-falante funciona? (alarme inaudivel e falha silenciosa)
 *  3. Quando foi a ultima calibracao e ela passou?
 *  4. Que versao esta rodando?
 */

#include "app.h"
#include "settingsStore.h"
#include "calService.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calSettings.h"
#include "sensors.h"
#include "audio.h"
#include "testFlow.h"
#include "calStore.h"
#include "alarmStore.h"
#include "i18n.h"
#include "calLicenses.h"

#include <time.h>

lv_obj_t * wd_calServicePage;

/* Enlace */
static lv_obj_t * lb_linkState;
static lv_obj_t * lb_frames;
static lv_obj_t * lb_lost;
static lv_obj_t * lb_silence;

/* Identificacao */
static lv_obj_t * lb_uptime;
static lv_obj_t * lb_calib;

/* Teste de alarme */
static lv_obj_t * lb_testState;
static lv_timer_t * testTimer;
static uint8_t      testPulse;

static lv_timer_t * refreshTimer;
static uint32_t     bootEpoch;

/* Confirmacao do reset */
static lv_obj_t * wd_confirm;
static lv_obj_t * lb_title;
static lv_obj_t * lb_pLink;
static lv_obj_t * lb_pId;
static lv_obj_t * lb_pMaint;
static lv_obj_t * lb_rState;
static lv_obj_t * lb_rFrames;
static lv_obj_t * lb_rLost;
static lv_obj_t * lb_rSince;
static lv_obj_t * lb_rFw;
static lv_obj_t * lb_rUp;
static lv_obj_t * lb_rCal;
static lv_obj_t * lb_btTest;
static lv_obj_t * lb_btZero;
static lv_obj_t * lb_btBack;
static lv_obj_t * lb_btLic;
static lv_obj_t * lb_btReset;
static lv_obj_t * lb_cText;
static lv_obj_t * lb_btCancel;
static lv_obj_t * lb_btRestore;

#define COL_L   24
#define COL_R   412
#define PANEL_W 364

/* ---------------------------------------------------------------------------
 * Construcao
 * ------------------------------------------------------------------------- */

static lv_obj_t * panel(lv_coord_t x, lv_coord_t y, lv_coord_t h,
                        lv_obj_t ** outTitle)
{
    lv_obj_t * p = lv_obj_create(wd_calServicePage);
    lv_obj_set_size(p, PANEL_W, h);
    lv_obj_set_pos(p, x, y);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(p, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(p, COL_BORDER, 0);
    lv_obj_set_style_border_width(p, 1, 0);
    lv_obj_set_style_radius(p, 8, 0);
    lv_obj_set_style_pad_all(p, 12, 0);

    lv_obj_t * t = lv_label_create(p);
    lv_obj_set_style_text_font(t, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(t, COL_TEXT_SEC, 0);
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 0, 0);
    if(outTitle) *outTitle = t;
    return p;
}

/** Linha "rotulo .... valor". O valor volta para ser atualizado. */
static lv_obj_t * row(lv_obj_t * parent, lv_coord_t y, lv_obj_t ** outLabel)
{
    lv_obj_t * l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(l, COL_TEXT_TER, 0);
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, 0, y);

    lv_obj_t * v = lv_label_create(parent);
    lv_label_set_text(v, "--");
    lv_obj_set_style_text_font(v, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(v, COL_TEXT, 0);
    lv_obj_align(v, LV_ALIGN_TOP_RIGHT, 0, y - 2);
    if(outLabel) *outLabel = l;
    return v;
}

/* Cor do texto explicita, e nao derivada da borda: em LVGL 9 lv_color_t nao
 * tem .full e comparar cores por igualdade deixou de ser barato. */
static lv_obj_t * button(lv_obj_t * parent, const char * txt, lv_coord_t x,
                         lv_coord_t y, lv_coord_t w, lv_color_t border,
                         lv_color_t fg, lv_event_cb_t cb)
{
    lv_obj_t * b = lv_button_create(parent);
    lv_obj_set_size(b, w, TOUCH_MIN);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_bg_color(b, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(b, border, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_t * l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, fg, 0);
    lv_obj_center(l);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    return b;
}

/* ---------------------------------------------------------------------------
 * Acoes
 * ------------------------------------------------------------------------- */

/**
 * Teste do alto-falante.
 *
 * Alarme inaudivel e falha silenciosa: o equipamento parece bem, a tela pisca,
 * e ninguem no corredor escuta. E o unico modo de falha do sistema de alarmes
 * que nenhuma verificacao automatica pega — precisa de um humano confirmando
 * que ouviu.
 *
 * Emite tres pulsos na frequencia e no volume reais do alarme, para o tecnico
 * julgar tambem se o volume esta suficiente para o ambiente.
 */
static void testTick(lv_timer_t * t)
{
    LV_UNUSED(t);
    static bool on;

    on = !on;
    if(on) {
        audioPulseOn(880, hmbl.settings.general.volume < 10
                          ? 10 : hmbl.settings.general.volume);
    }
    else {
        audioPulseOff();
        if(++testPulse >= 3) {
            lv_timer_pause(testTimer);
            lv_label_set_text(lb_testState, TXT(STR_HEARD_THREE));
            lv_obj_set_style_text_color(lb_testState, COL_TEXT_SEC, 0);
        }
    }
}

static void testEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    testPulse = 0;
    lv_label_set_text(lb_testState, TXT(STR_PLAYING));
    lv_obj_set_style_text_color(lb_testState, COL_ACCENT, 0);
    lv_timer_reset(testTimer);
    lv_timer_resume(testTimer);
}

static void resetStatsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    sensorsResetStats();
}

static void confirmCloseEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
}

static void confirmResetEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    const systemLang_t idiomaAntes = hmbl.settings.general.idiom;
    resetSettings();
    /* resetSettings() volta o idioma ao de fabrica, e sem isto as telas ja
     * montadas seguiam no idioma anterior ate reiniciar: metade em espanhol,
     * metade em portugues (achado na bancada 9, 24/11/2026). A mesma chamada
     * da troca de idioma nos ajustes gerais. */
    if(hmbl.settings.general.idiom != idiomaAntes) i18nRetranslateAll();
    /* O brilho de fabrica vai ao painel na hora, e nao so no proximo arranque. */
    backlightApply(hmbl.settings.general.backLigth);
    /* Persiste os padroes na hora: sem isto, restaurar fabrica e reiniciar
     * traria de volta o que o operador acabou de mandar apagar. */
    settingsStoreSaveIfChanged();

    /* Os limites de alarme SAO apagados — resetSettings() ja os devolveu a
     * fabrica, e sem gravar isso o reinicio traria de volta os que o operador
     * acabou de mandar apagar. Ao contrario da calibracao, aqui o aviso da
     * tela fala exatamente nisto. */
    alarmStoreSaveIfChanged();

    /* NAO apaga a calibracao, e isto e deliberado. O aviso desta tela fala em
     * ajustes e limiares de alarme; quem confirma aqui nao esta pedindo para
     * descalibrar o aparelho, e apagar a calibracao junto seria destruir, sem
     * dizer, a unica coisa que so um tecnico com cilindro de gas refaz. Quem
     * quiser descalibrar tem o botao proprio, na tela de fatores. */
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
}

static void askResetEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* Confirmacao explicita e obrigatoria: um toque acidental aqui apaga
     * limiares de alarme configurados para o paciente. E a unica acao
     * destrutiva da tela. */
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wd_confirm);
}

static void licensesEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    loadCalLicensesScreen();
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_timer_pause(refreshTimer);
    if(guiCanGoBack()) guiBack();
    else               loadCalSettingsScreen();
}

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

static void refresh(lv_timer_t * t)
{
    LV_UNUSED(t);

    bool up = sensorsLinkUp();
    lv_label_set_text(lb_linkState, TXT(up ? STR_LINK_UP : STR_LINK_DOWN));
    lv_obj_set_style_text_color(lb_linkState, up ? COL_OK : COL_ALARM, 0);

    lv_label_set_text_fmt(lb_frames, "%u", (unsigned)sensorsFrameCount());

    uint32_t lost = sensorsLostCount();
    lv_label_set_text_fmt(lb_lost, "%u", (unsigned)lost);
    /* Qualquer perda ja e digna de nota: em serial curta e blindada dentro do
     * mesmo gabinete, quadro perdido aponta cabo ou conector, nao ruido. */
    lv_obj_set_style_text_color(lb_lost, lost ? COL_WARN : COL_TEXT, 0);

    lv_label_set_text_fmt(lb_silence, "%u ms", (unsigned)sensorsMsSinceFrame());

    /* Diferenca entre dois epochs, nao carimbo de calendario — nao carrega
     * convencao nenhuma. A guarda existe porque appNowEpoch() devolve 0 quando
     * o RTC nao tem hora valida, e 0 menos um bootEpoch qualquer, em unsigned,
     * viraria um numero de quatro bilhoes exibido como "1193046h". */
    uint32_t now_s = appNowEpoch();
    uint32_t up_s  = (now_s && bootEpoch && now_s >= bootEpoch)
                         ? (now_s - bootEpoch) : 0u;
    lv_label_set_text_fmt(lb_uptime, "%uh %02um",
                          (unsigned)(up_s / 3600), (unsigned)((up_s / 60) % 60));

    uint32_t cal = calibrationLastEpoch();
    if(cal == 0 && calStoreLastResult() == CAL_STORE_REJECTED) {
        /* Sem data porque o bloco gravado foi recusado, e nao porque o
         * aparelho e novo. Os dois casos sao indistinguiveis pelo estado — os
         * dois estao de fabrica — e sao conversas opostas: um pede a primeira
         * calibracao, o outro avisa que uma calibracao existente se perdeu. */
        lv_label_set_text(lb_calib, TXT(STR_CAL_RECORD_LOST));
        lv_obj_set_style_text_color(lb_calib, COL_WARN, 0);
    }
    else if(cal == 0) {
        lv_label_set_text(lb_calib, TXT(STR_NO_RECORD));
        lv_obj_set_style_text_color(lb_calib, COL_TEXT_TER, 0);
    }
    else {
        struct tm tmv;
        appLocalTimeFromEpoch(cal, &tmv);
        char hora[16];
        appFormatClock(&tmv, hora, sizeof(hora), false);
        lv_label_set_text_fmt(lb_calib, "%02d/%02d %s  %s",
                              tmv.tm_mday, tmv.tm_mon + 1, hora,
                              calibrationLastPassed() ? TXT(STR_CAL_OK) : TXT(STR_CAL_FAIL));
        lv_obj_set_style_text_color(lb_calib,
                                    calibrationLastPassed() ? COL_OK : COL_ALARM, 0);
    }
}

/* ---------------------------------------------------------------------------
 * Init
 * ------------------------------------------------------------------------- */

void calServiceInit(void)
{
    bootEpoch = appNowEpoch();

    wd_calServicePage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calServicePage, 800, SCR_H);
    lv_obj_set_pos(wd_calServicePage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calServicePage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calServicePage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calServicePage, 0, 0);
    lv_obj_set_style_radius(wd_calServicePage, 0, 0);
    lv_obj_set_style_pad_all(wd_calServicePage, 0, 0);
    lv_obj_add_flag(wd_calServicePage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_calServicePage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 12);

    /* ----- enlace de sensores: primeiro, e o que se vem investigar ----- */
    lv_obj_t * pLink = panel(COL_L, 52, 168, &lb_pLink);
    lb_linkState = row(pLink, 34, &lb_rState);
    lb_frames    = row(pLink, 66, &lb_rFrames);
    lb_lost      = row(pLink, 98, &lb_rLost);
    lb_silence   = row(pLink, 130, &lb_rSince);

    /* ----- identificacao ----- */
    lv_obj_t * pId = panel(COL_R, 52, 168, &lb_pId);
    lv_obj_t * v;
    v = row(pId, 34, &lb_rFw);
    lv_label_set_text(v, HM_BL_VERSION);
    /* Rotulo local e nao estatico como os vizinhos: "LVGL" e nome de produto,
     * nao traduz, entao nao precisa sobreviver a troca de idioma — mesma
     * convencao dos fatores tecnicos ("O2 Gain") em calibration.c. */
    lv_obj_t * lbLvgl;
    v = row(pId, 66, &lbLvgl);
    lv_label_set_text(lbLvgl, "LVGL");
    lv_label_set_text_fmt(v, "%d.%d.%d", LVGL_VERSION_MAJOR,
                          LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);
    lb_uptime = row(pId, 98, &lb_rUp);
    lb_calib  = row(pId, 130, &lb_rCal);

    /* ----- manutencao ----- */
    /* 126 e nao 108 (bancada 9, 24/11/2026): com 108 o conteudo tinha 82 px
     * (108 - 2 x 12 de padding - 2 de borda) e os botoes, em y 56 com
     * TOUCH_MIN de altura, terminavam em 100. O LVGL recorta na borda do
     * painel: sumiam ~5 px de baixo, e o alvo tocavel ficava com ~39 px. A
     * bateria nao via porque media a area de clique sem o recorte. Termina
     * em 358, antes do rodape em 372. */
    lv_obj_t * pMaint = panel(COL_L, 232, 126, &lb_pMaint);
    lb_testState = lv_label_create(pMaint);
    lv_obj_set_style_text_font(lb_testState, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_testState, COL_TEXT_TER, 0);
    lv_obj_align(lb_testState, LV_ALIGN_TOP_LEFT, 0, 34);

    /* 140/192 e nao 180/152: o painel tem 340 uteis (PANEL_W menos o padding),
     * e os dois botoes ja o preenchiam por inteiro — nao havia como alargar sem
     * tirar do vizinho. "Probar alarma" cabe folgado em 140, e o rotulo mais
     * longo dos dois passou a ser o da direita em qualquer idioma. */
    lb_btTest = lv_obj_get_child(button(pMaint, "", 0, 56, 140, COL_BORDER, COL_TEXT, testEvent), 0);
    lb_btZero = lv_obj_get_child(button(pMaint, "", 148, 56, 192, COL_BORDER, COL_TEXT, resetStatsEvent), 0);

    /* ----- rodape ----- */
    lb_btBack = lv_obj_get_child(button(wd_calServicePage, "", 24, SCR_H - 68, 160, COL_BORDER, COL_TEXT, backEvent), 0);
    /* Entre o "Voltar" (24..184) e a restauracao de fabrica (412..776).
     * Fica na tela de servico e nao nos ajustes porque quem procura aviso de
     * licenca e quem monta o dossie do produto, nao quem mede paciente. */
    lb_btLic = lv_obj_get_child(button(wd_calServicePage, "", 200,
           SCR_H - 68, 196, COL_BORDER, COL_TEXT, licensesEvent), 0);

    lb_btReset = lv_obj_get_child(button(wd_calServicePage, "", COL_R,
           SCR_H - 68, 364, COL_ALARM, COL_ALARM, askResetEvent), 0);

    /* ----- dialogo de confirmacao ----- */
    wd_confirm = lv_obj_create(wd_calServicePage);
    /* 200 e botoes em y 104: o texto diz tudo o que volta a fabrica e ocupa
     * ate tres linhas depois do titulo (bancada 9, 24/11/2026). */
    lv_obj_set_size(wd_confirm, 460, 200);
    lv_obj_center(wd_confirm);
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_confirm, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_confirm, COL_ALARM, 0);
    lv_obj_set_style_border_width(wd_confirm, 2, 0);
    lv_obj_set_style_radius(wd_confirm, 8, 0);
    lv_obj_set_style_pad_all(wd_confirm, 16, 0);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);

    lb_cText = lv_label_create(wd_confirm);
    /* Diz o que se perde, e nao "tem certeza?". A pergunta generica nao ajuda
     * quem nao sabe o que o botao faz. */
    lv_obj_set_style_text_font(lb_cText, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_cText, COL_TEXT, 0);
    lv_obj_align(lb_cText, LV_ALIGN_TOP_LEFT, 0, 0);

    lb_btCancel = lv_obj_get_child(button(wd_confirm, "", 0, 104, 180, COL_BORDER, COL_TEXT, confirmCloseEvent), 0);
    lb_btRestore = lv_obj_get_child(button(wd_confirm, "", 240, 104, 180, COL_ALARM, COL_ALARM, confirmResetEvent), 0);

    testTimer = lv_timer_create(testTick, 180, NULL);
    lv_timer_pause(testTimer);

    refreshTimer = lv_timer_create(refresh, 500, NULL);
    lv_timer_pause(refreshTimer);

    calServiceTranslateWidgets();
}

void calServiceTranslateWidgets(void)
{
    lv_label_set_text(lb_title,  TXT(STR_SERVICE_TITLE));
    lv_label_set_text(lb_pLink,  TXT(STR_LINK));
    lv_label_set_text(lb_pId,    TXT(STR_IDENT));
    lv_label_set_text(lb_pMaint, TXT(STR_MAINT));
    lv_label_set_text(lb_rState,  TXT(STR_LINK_STATE));
    lv_label_set_text(lb_rFrames, TXT(STR_FRAMES_RX));
    lv_label_set_text(lb_rLost,   TXT(STR_FRAMES_LOST));
    lv_label_set_text(lb_rSince,  TXT(STR_SINCE_LAST));
    lv_label_set_text(lb_rFw,     TXT(STR_FIRMWARE));
    lv_label_set_text(lb_rUp,     TXT(STR_UPTIME));
    lv_label_set_text(lb_rCal,    TXT(STR_LAST_CALIB));
    lv_label_set_text(lb_btTest,    TXT(STR_TEST_ALARM));
    lv_label_set_text(lb_btZero,    TXT(STR_RESET_COUNTERS));
    lv_label_set_text(lb_btBack,    TXT(STR_BACK));
    lv_label_set_text(lb_btLic,     TXT(STR_LIC_BTN));
    lv_label_set_text(lb_btReset,   TXT(STR_FACTORY_RESET));
    lv_label_set_text(lb_btCancel,  TXT(STR_CANCEL));
    lv_label_set_text(lb_btRestore, TXT(STR_RESTORE));
    lv_label_set_text(lb_cText,     TXT(STR_FACTORY_CONFIRM));
    lv_label_set_text(lb_testState, TXT(STR_ALARM_AUDIBLE_Q));
}

lv_obj_t * calServiceLicensesLabel(void) { return lb_btLic; }

void loadCalServiceScreen(void)
{
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lb_testState, TXT(STR_ALARM_AUDIBLE_Q));
    lv_obj_set_style_text_color(lb_testState, COL_TEXT_TER, 0);

    refresh(NULL);
    lv_timer_resume(refreshTimer);

    guiEnter(loadCalServiceScreen);
    guiShowPage(wd_calServicePage);
}

lv_obj_t * calServiceRestoreButton(void) { return lb_btRestore ? lv_obj_get_parent(lb_btRestore) : NULL; }
lv_obj_t * calServiceAskResetButton(void) { return lb_btReset ? lv_obj_get_parent(lb_btReset) : NULL; }
lv_obj_t * calServiceCancelResetButton(void) { return lb_btCancel ? lv_obj_get_parent(lb_btCancel) : NULL; }
