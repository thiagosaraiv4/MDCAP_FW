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
#include "calService.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calSettings.h"
#include "sensors.h"
#include "audio.h"
#include "testFlow.h"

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

#define COL_L   24
#define COL_R   412
#define PANEL_W 364

/* ---------------------------------------------------------------------------
 * Construcao
 * ------------------------------------------------------------------------- */

static lv_obj_t * panel(lv_coord_t x, lv_coord_t y, lv_coord_t h, const char * title)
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
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(t, COL_TEXT_SEC, 0);
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 0, 0);
    return p;
}

/** Linha "rotulo .... valor". O valor volta para ser atualizado. */
static lv_obj_t * row(lv_obj_t * parent, const char * label, lv_coord_t y)
{
    lv_obj_t * l = lv_label_create(parent);
    lv_label_set_text(l, label);
    lv_obj_set_style_text_font(l, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(l, COL_TEXT_TER, 0);
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, 0, y);

    lv_obj_t * v = lv_label_create(parent);
    lv_label_set_text(v, "--");
    lv_obj_set_style_text_font(v, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(v, COL_TEXT, 0);
    lv_obj_align(v, LV_ALIGN_TOP_RIGHT, 0, y - 2);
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
        audioPulseOn(880, mdcap.settings.general.volume < 10
                          ? 10 : mdcap.settings.general.volume);
    }
    else {
        audioPulseOff();
        if(++testPulse >= 3) {
            lv_timer_pause(testTimer);
            lv_label_set_text(lb_testState, "Ouviu os tres bipes?");
            lv_obj_set_style_text_color(lb_testState, COL_TEXT_SEC, 0);
        }
    }
}

static void testEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    testPulse = 0;
    lv_label_set_text(lb_testState, "Tocando...");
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
    resetSettings();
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
    lv_label_set_text(lb_linkState, up ? "Conectado" : "Sem comunicacao");
    lv_obj_set_style_text_color(lb_linkState, up ? COL_OK : COL_ALARM, 0);

    lv_label_set_text_fmt(lb_frames, "%u", (unsigned)sensorsFrameCount());

    uint32_t lost = sensorsLostCount();
    lv_label_set_text_fmt(lb_lost, "%u", (unsigned)lost);
    /* Qualquer perda ja e digna de nota: em serial curta e blindada dentro do
     * mesmo gabinete, quadro perdido aponta cabo ou conector, nao ruido. */
    lv_obj_set_style_text_color(lb_lost, lost ? COL_WARN : COL_TEXT, 0);

    lv_label_set_text_fmt(lb_silence, "%u ms", (unsigned)sensorsMsSinceFrame());

    uint32_t up_s = (uint32_t)(time(NULL) - (time_t)bootEpoch);
    lv_label_set_text_fmt(lb_uptime, "%uh %02um",
                          (unsigned)(up_s / 3600), (unsigned)((up_s / 60) % 60));

    uint32_t cal = calibrationLastEpoch();
    if(cal == 0) {
        lv_label_set_text(lb_calib, "sem registro");
        lv_obj_set_style_text_color(lb_calib, COL_TEXT_TER, 0);
    }
    else {
        time_t ct = (time_t)cal;
        struct tm tmv;
#ifdef _WIN32
        localtime_s(&tmv, &ct);
#else
        localtime_r(&ct, &tmv);
#endif
        lv_label_set_text_fmt(lb_calib, "%02d/%02d %02d:%02d  %s",
                              tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_hour, tmv.tm_min,
                              calibrationLastPassed() ? "OK" : "falhou");
        lv_obj_set_style_text_color(lb_calib,
                                    calibrationLastPassed() ? COL_OK : COL_ALARM, 0);
    }
}

/* ---------------------------------------------------------------------------
 * Init
 * ------------------------------------------------------------------------- */

void calServiceInit(void)
{
    bootEpoch = (uint32_t)time(NULL);

    wd_calServicePage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calServicePage, 800, SCR_H);
    lv_obj_set_pos(wd_calServicePage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calServicePage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calServicePage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calServicePage, 0, 0);
    lv_obj_set_style_radius(wd_calServicePage, 0, 0);
    lv_obj_set_style_pad_all(wd_calServicePage, 0, 0);
    lv_obj_add_flag(wd_calServicePage, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * title = lv_label_create(wd_calServicePage);
    lv_label_set_text(title, "Servico");
    lv_obj_set_style_text_font(title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(title, COL_TEXT, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 24, 12);

    /* ----- enlace de sensores: primeiro, e o que se vem investigar ----- */
    lv_obj_t * pLink = panel(COL_L, 52, 168, "Enlace com os sensores");
    lb_linkState = row(pLink, "Estado",             34);
    lb_frames    = row(pLink, "Quadros recebidos",  66);
    lb_lost      = row(pLink, "Quadros perdidos",   98);
    lb_silence   = row(pLink, "Desde o ultimo",    130);

    /* ----- identificacao ----- */
    lv_obj_t * pId = panel(COL_R, 52, 168, "Identificacao");
    lv_obj_t * v;
    v = row(pId, "Firmware", 34);
    lv_label_set_text(v, MDCAP_FW_VERSION);
    v = row(pId, "LVGL", 66);
    lv_label_set_text_fmt(v, "%d.%d.%d", LVGL_VERSION_MAJOR,
                          LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);
    lb_uptime = row(pId, "Tempo ligado", 98);
    lb_calib  = row(pId, "Ultima calibracao", 130);

    /* ----- manutencao ----- */
    lv_obj_t * pMaint = panel(COL_L, 232, 108, "Manutencao");
    lb_testState = lv_label_create(pMaint);
    lv_label_set_text(lb_testState, "Confirme que o alarme e audivel.");
    lv_obj_set_style_text_font(lb_testState, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_testState, COL_TEXT_TER, 0);
    lv_obj_align(lb_testState, LV_ALIGN_TOP_LEFT, 0, 34);

    button(pMaint, "Testar alarme", 0, 56, 180, COL_BORDER, COL_TEXT, testEvent);
    button(pMaint, "Zerar contadores", 188, 56, 152, COL_BORDER, COL_TEXT, resetStatsEvent);

    /* ----- rodape ----- */
    button(wd_calServicePage, "Voltar", 24, SCR_H - 68, 160, COL_BORDER, COL_TEXT, backEvent);
    button(wd_calServicePage, "Restaurar padrao de fabrica", COL_R,
           SCR_H - 68, 364, COL_ALARM, COL_ALARM, askResetEvent);

    /* ----- dialogo de confirmacao ----- */
    wd_confirm = lv_obj_create(wd_calServicePage);
    lv_obj_set_size(wd_confirm, 460, 180);
    lv_obj_center(wd_confirm);
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_confirm, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(wd_confirm, COL_ALARM, 0);
    lv_obj_set_style_border_width(wd_confirm, 2, 0);
    lv_obj_set_style_radius(wd_confirm, 8, 0);
    lv_obj_set_style_pad_all(wd_confirm, 16, 0);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * ct = lv_label_create(wd_confirm);
    /* Diz o que se perde, e nao "tem certeza?". A pergunta generica nao ajuda
     * quem nao sabe o que o botao faz. */
    lv_label_set_text(ct, "Restaurar padrao de fabrica?\n\n"
                          "Os limiares de alarme ajustados para este paciente\n"
                          "voltam ao padrao. Os exames gravados nao sao apagados.");
    lv_obj_set_style_text_font(ct, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(ct, COL_TEXT, 0);
    lv_obj_align(ct, LV_ALIGN_TOP_LEFT, 0, 0);

    button(wd_confirm, "Cancelar", 0, 84, 180, COL_BORDER, COL_TEXT, confirmCloseEvent);
    button(wd_confirm, "Restaurar", 240, 84, 180, COL_ALARM, COL_ALARM, confirmResetEvent);

    testTimer = lv_timer_create(testTick, 180, NULL);
    lv_timer_pause(testTimer);

    refreshTimer = lv_timer_create(refresh, 500, NULL);
    lv_timer_pause(refreshTimer);
}

void loadCalServiceScreen(void)
{
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lb_testState, "Confirme que o alarme e audivel.");
    lv_obj_set_style_text_color(lb_testState, COL_TEXT_TER, 0);

    refresh(NULL);
    lv_timer_resume(refreshTimer);

    guiEnter(loadCalServiceScreen);
    guiShowPage(wd_calServicePage);
}
