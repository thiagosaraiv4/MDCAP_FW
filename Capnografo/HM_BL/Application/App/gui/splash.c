/**
 * @file splash.c
 * @brief Implementation file for Splash Screen module.
 *
 * This file provides the implementation for initializing and managing
 * the Splash Screen functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "splash.h"
#include "app.h"
#include "settingsStore.h"
#include "calStore.h"
#include "alarmStore.h"
#include "alarms.h"
#include "i18n.h"
#include "calorimeter.h"
#include "testFlow.h"
#include "examFlow.h"
#include "examList.h"
#include "calSettings.h"
#include "calHome.h"
#include "calCharts.h"
#include "calService.h"
#include "calAlarms.h"
#include "calCalib.h"
#include "calLicenses.h"
#include "calResults.h"
#include "calPatients.h"
#include "../calibration.h"
#include "splash.h"
#include "general.h"
#include <main.h>
#include "mdiTheme.h"

LV_IMAGE_DECLARE(Logo);

uint32_t timeout = 0;

enum
{
    SCREEN_GENERAL_INIT,
    CALORIMETER_INIT,
    PATIENT_SETUP_INIT,
    CALIBRATION_INIT,
    EXAM_FLOW_INIT,
    EXAM_LIST_INIT,
    CAL_SETTINGS_INIT,
    CAL_HOME_INIT,
    CAL_CHARTS_INIT,
    CAL_SERVICE_INIT,
    CAL_CALIB_INIT,
    CAL_LICENSES_INIT,
    CAL_RESULTS_INIT,
    CAL_PATIENTS_INIT,
    CAL_ALARMS_INIT
};

/**
 * @brief LVGL object representing the progress bar of the Splash Screen.
 */
static lv_obj_t * SplashBar;
static uint8_t initScreen = SCREEN_GENERAL_INIT;

/**
 * @brief LVGL object representing the main application page.
 */
lv_obj_t * wd_splashPage;

/**
 * @brief LVGL object representing the logo displayed on the Splash Screen.
 */
static lv_obj_t * mdcapLogo;

/* ---------------------------------------------------------------------------
 * Brilho de abertura
 *
 * O efeito das demos da ST varre um reflexo sobre a marca. A receita comum —
 * retangulo com gradiente, girado por transform_rotation e misturado em modo
 * aditivo — nao serve aqui, por tres razoes concretas:
 *
 *  1. transform_rotation obriga o objeto a renderizar numa camada
 *     intermediaria. E a mesma armadilha que lv_draw_sw_vector ja pregou neste
 *     projeto: alocacao grande e silenciosa, que trava sem log quando o pool
 *     nao comporta.
 *  2. O retangulo nao se limita aos glifos. Recortado pelo pai ou por
 *     clip_corner, o brilho aparece tambem no vazio entre as letras — que e
 *     exatamente o que o efeito nao pode fazer.
 *  3. Mistura aditiva de branco sobre fundo escuro acende o FUNDO, entao o
 *     retangulo do brilho fica visivel como retangulo.
 *
 * O que mascara texto perfeitamente e o proprio texto. O brilho e a mesma
 * string desenhada de novo em branco, recortada em faixas verticais estreitas,
 * com a opacidade de cada faixa seguindo uma envoltoria que atravessa a marca.
 * Onde nao ha glifo nao ha o que acender.
 *
 * Roda em software, entao o simulador mostra o efeito de verdade; quando o
 * NemaGFX entrar, ele acelera isto sem alteracao nenhuma.
 *
 * Sem inclinacao de 45 graus, de proposito: numa marca de uma linha o corte
 * inclinado difere do vertical por poucos pixels e nao se percebe. Nao vale o
 * recorte em paralelogramo que ele exigiria.
 * ------------------------------------------------------------------------- */

#define LOGO_TEXT       "Metabolix M1"
#define LOGO_W          480
#define LOGO_H          64
#define SHINE_SLICES    24
#define SHINE_W         (LOGO_W / SHINE_SLICES)

/** Duracao da varredura, e portanto do arranque percebido: a inicializacao das
 *  telas termina em ~220 ms e o resto e animacao.
 *
 *  Isto NAO adia a capacidade de alarmar: alarmsInit() e o temporizador de
 *  alarme sao criados em main_app() antes de SplashInit(), entao o sistema de
 *  alarmes ja esta no ar enquanto a marca brilha. */
#define SHINE_MS        1400
#define SHINE_HOLD_MS   300   /**< Marca parada antes de comecar a varrer. */

/** Largura da envoltoria, em faixas. Estreita demais vira um risco; larga
 *  demais acende a marca inteira de uma vez e deixa de parecer reflexo. */
#define SHINE_SPREAD    4.5f

static lv_obj_t * shineClip[SHINE_SLICES];
static bool       shineDone;
static bool       initDone;

/** Envoltoria triangular centrada em `centre`, ambos em unidades de faixa. */
static lv_opa_t sliceOpa(float centre, int i)
{
    float d = (float)i - centre;
    if(d < 0) d = -d;
    if(d >= SHINE_SPREAD) return LV_OPA_TRANSP;

    float k = 1.0f - (d / SHINE_SPREAD);
    /* Ao quadrado para a borda cair mais rapido que o centro: linear deixa a
     * faixa com cara de bloco em vez de reflexo. */
    return (lv_opa_t)(LV_OPA_COVER * k * k);
}

static void shineExec(void * var, int32_t v)
{
    LV_UNUSED(var);

    /* Comeca e termina fora da marca, para o reflexo entrar e sair em vez de
     * nascer e morrer sobre as letras. */
    float centre = ((float)v / 1000.0f) * (SHINE_SLICES + 2 * SHINE_SPREAD)
                   - SHINE_SPREAD;

    for(int i = 0; i < SHINE_SLICES; i++) {
        lv_opa_t o = sliceOpa(centre, i);
        /* Escondido de fato quando invisivel: LVGL nao desenha objeto oculto, e
         * sao 24 copias do mesmo texto. Com a envoltoria estreita, apenas ~7
         * ficam visiveis por quadro. */
        if(o == LV_OPA_TRANSP) lv_obj_add_flag(shineClip[i], LV_OBJ_FLAG_HIDDEN);
        else                   lv_obj_remove_flag(shineClip[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_opa(shineClip[i], o, 0);
    }
}

static void shineDoneCb(lv_anim_t * a)
{
    LV_UNUSED(a);
    shineDone = true;
}

/**
 * @brief Task function for the Splash Screen.
 *
 * This function is intended to be called periodically by an LVGL timer.
 * It handles the logic and updates for the Splash Screen, including
 * the progress bar and logo display.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
static void SplashTask(lv_timer_t * timer);

/**
 * @brief Initializes the Splash Screen module.
 *
 * This function initializes the Splash Screen by creating and setting up
 * the progress bar and logo display. It also starts an LVGL timer to periodically
 * update the Splash Screen.
 *
 * @note This function should be called once before showing the Splash Screen.
 */
/** So o visual. Separado de SplashInit porque a captura precisa desenhar a
 *  abertura sem disparar de novo a inicializacao das telas — chamar SplashInit
 *  duas vezes criaria cada tela em duplicata. */
static void buildSplashVisual(void)
{
    // Create and configure main page
    wd_splashPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_splashPage, 800, 440);
    lv_obj_align(wd_splashPage, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_style(wd_splashPage, &mainPageStyle, 0);

    lv_obj_set_style_bg_color(wd_splashPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_splashPage, 0, 0);
    lv_obj_set_style_radius(wd_splashPage, 0, 0);
    lv_obj_remove_flag(wd_splashPage, LV_OBJ_FLAG_SCROLLABLE);

    /* ----- a marca, em texto por enquanto ----- */
    mdcapLogo = lv_label_create(wd_splashPage);
    lv_label_set_text(mdcapLogo, LOGO_TEXT);
    lv_obj_set_style_text_font(mdcapLogo, &lv_font_tt_44, 0);
    /* Base no cinza mais apagado da paleta, e nao em branco: o brilho precisa
     * de amplitude para subir. Com COL_TEXT_SEC a diferenca ate o branco era
     * pequena demais e a varredura mal se via. */
    lv_obj_set_style_text_color(mdcapLogo, COL_TEXT_TER, 0);
    lv_obj_set_size(mdcapLogo, LOGO_W, LOGO_H);
    lv_obj_set_style_text_align(mdcapLogo, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(mdcapLogo, LV_ALIGN_CENTER, 0, -30);

    lv_obj_t * sub = lv_label_create(wd_splashPage);
    lv_label_set_text(sub, TXT(STR_SUBTITLE));
    lv_obj_set_style_text_font(sub, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(sub, COL_TEXT_TER, 0);
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 20);

    /* ----- faixas do brilho -----
     *
     * Cada faixa recorta uma coluna estreita e contem a marca INTEIRA,
     * deslocada para a esquerda pelo tanto que a faixa esta a direita. As
     * letras coincidem com as da base e cada faixa mostra so o pedaco que lhe
     * cabe. */
    for(int i = 0; i < SHINE_SLICES; i++) {
        shineClip[i] = lv_obj_create(wd_splashPage);
        lv_obj_set_size(shineClip[i], SHINE_W, LOGO_H);
        lv_obj_remove_flag(shineClip[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_opa(shineClip[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(shineClip[i], 0, 0);
        lv_obj_set_style_pad_all(shineClip[i], 0, 0);
        lv_obj_align(shineClip[i], LV_ALIGN_CENTER,
                     -LOGO_W / 2 + i * SHINE_W + SHINE_W / 2, -30);

        lv_obj_t * t = lv_label_create(shineClip[i]);
        lv_label_set_text(t, LOGO_TEXT);
        lv_obj_set_style_text_font(t, &lv_font_tt_44, 0);
        lv_obj_set_style_text_color(t, lv_color_white(), 0);
        lv_obj_set_size(t, LOGO_W, LOGO_H);
        lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
        /* A faixa i comeca em (-LOGO_W/2 + i*SHINE_W) a partir do centro, e a
         * base comeca em -LOGO_W/2. Para as letras coincidirem, a copia recua
         * exatamente o quanto a faixa avancou. Qualquer outra conta joga a
         * janela nas margens vazias do rotulo e nao se ve brilho nenhum. */
        lv_obj_set_pos(t, -i * SHINE_W, 0);

        lv_obj_add_flag(shineClip[i], LV_OBJ_FLAG_HIDDEN);
    }

    /* Barra fina no rodape. Continua sendo diagnostico e nao enfeite: parando
     * antes do fim, diz qual init travou. */
    SplashBar = lv_bar_create(wd_splashPage);
    lv_obj_set_size(SplashBar, 240, 6);
    lv_obj_align(SplashBar, LV_ALIGN_BOTTOM_MID, 0, -48);
    lv_obj_set_style_bg_color(SplashBar, COL_BG_PANEL, LV_PART_MAIN);
    lv_obj_set_style_bg_color(SplashBar, COL_ACCENT, LV_PART_INDICATOR);

}

/**
 * O que ficou gravado volta ao modelo: ajustes e limites de alarme.
 *
 * Era um trecho do SplashInit(). Saiu para uma funcao propria em 13/10/2026,
 * sem mudar uma linha do que faz, porque a bateria nao tinha como chama-lo: a
 * regra "limite gravado e recusado levanta alarme tecnico" (RS-ALM-11) estava
 * implementada e sem verificacao nenhuma. Chamar SEMPRE depois do
 * resetSettings().
 */
void SplashRestoreSaved(void)
{
    /* O idioma precisa ja estar posto quando as telas se montarem — cada uma
     * nasce com o texto do idioma corrente. Sem backend instalado (o caso do
     * MCU hoje) isto nao faz nada. */
    settingsStoreLoad();
    /* O brilho gravado vai ao painel ja no arranque (antes de 13/11/2026 o
     * slider guardava o numero e ninguem o aplicava). */
    backlightApply(hmbl.settings.general.backLigth);

    /* Limites de alarme. Vem depois do resetSettings() pela mesma razao, e
     * antes das telas porque a de limites desenha os valores na criacao.
     *
     * Seguro chamar alarmsSetCondition() aqui: alarmsInit() roda em main_app()
     * ANTES de SplashInit(), entao levantar a condicao agora nao e apagado
     * pela inicializacao do modulo. Se a ordem mudar, este aviso some sem
     * ninguem notar — o alarme simplesmente nao aparece. */
    if(alarmStoreLoad() == ALARM_STORE_REJECTED) {
        /* So no bloco RECUSADO, nunca no ausente. Aparelho novo com limites de
         * fabrica e o estado normal de fabrica, e alarme que nasce ligado
         * ensina a ignorar alarme. */
        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);
    }

    /* Exame que ficou aberto: o aparelho reiniciou no meio da gravacao (R16-07,
     * decisao D-14 de 16/10/2026). A tela inicial avisa; a gravacao nao
     * recomeca sozinha. Pede o armazenamento de exames JA instalado: no
     * firmware de demonstracao ele e RAM e nasce vazio (P-18), e isto so passa
     * a achar algo com memoria nao volatil. */
    examFlowCheckInterrupted();
}

void SplashInit()
{
    buildSplashVisual();

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, wd_splashPage);
    lv_anim_set_values(&a, 0, 1000);
    lv_anim_set_duration(&a, SHINE_MS);
    lv_anim_set_delay(&a, SHINE_HOLD_MS);
    lv_anim_set_exec_cb(&a, shineExec);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_completed_cb(&a, shineDoneCb);
    lv_anim_start(&a);

    lv_timer_create(SplashTask, 20, NULL);

    resetSettings();

    /* Logo apos os padroes, e antes de qualquer tela existir: o que estiver
     * gravado sobrescreve a fabrica (ver SplashRestoreSaved, acima). */
    SplashRestoreSaved();
}

void SplashPreviewForTest(int32_t pos)
{
    buildSplashVisual();
    /* Congelada: sem animacao nem temporizador, a captura tem tempo de salvar
     * o quadro com o brilho onde ele foi posto. */
    shineExec(NULL, pos);
    lv_obj_move_foreground(wd_splashPage);
}

/**
 * @brief Task function for the Splash Screen.
 *
 * This function is called periodically by an LVGL timer.
 * It updates the progress bar and checks if the progress bar value
 * has reached 100%. If so, it stops the timer, deletes the Splash Screen objects,
 * and sends a close event to indicate that the Splash Screen is done.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
void SplashTask(lv_timer_t * timer)
{
    // Increment the progress bar value

    if(timeout == 0)
    {
        timeout = lv_tick_get();
        if(timeout == 0) timeout = 1; /* garante que timeout != 0 na próxima iteração */
        beep(true);
    }
    else if(timeout > 0)
    {
        beep(false);
    }

    /* DIAGNOSTICO: atualiza a barra ANTES de chamar a init. Parando em N/11,
     * sabe-se qual delas travou. Divisao pelo total e nao por 10 fixo: eram 10
     * telas quando isto foi escrito e hoje sao 11, e a barra nunca chegava ao
     * fim sozinha. */
    if(!initDone)
        lv_bar_set_value(SplashBar,
                         (int32_t)((initScreen + 1) * 100 / (CAL_ALARMS_INIT + 1)),
                         LV_ANIM_OFF);

    switch (initScreen)
    {
    case SCREEN_GENERAL_INIT:   screenGeneralInit();break;
    case CALORIMETER_INIT:      calorimeterInit();  break;
    case PATIENT_SETUP_INIT:    patientSetupInit(); break;
    case CALIBRATION_INIT:      calibrationInit();  break;
    case EXAM_FLOW_INIT:        examFlowInit();     break;
    case EXAM_LIST_INIT:        examListInit();     break;
    case CAL_SETTINGS_INIT:     calSettingsInit();  break;
    case CAL_HOME_INIT:         calHomeInit();      break;
    case CAL_CHARTS_INIT:       calChartsInit();    break;
    case CAL_SERVICE_INIT:      calServiceInit();   break;
    /* Os fatores antes da tela: calCalibInit() ja desenha os valores, e
     * desenhar antes de calFactorsInit() mostraria zeros. */
    /* calStoreLoad() DEPOIS de calFactorsInit(), que poe os padroes, e antes
     * de calCalibInit(), que desenha: entre os dois e o unico ponto em que
     * carregar do disco nao precisa redesenhar nada. */
    case CAL_CALIB_INIT:        calFactorsInit();
                                calStoreLoad();
                                calCalibInit();     break;
    case CAL_LICENSES_INIT:     calLicensesInit();  break;
    case CAL_RESULTS_INIT:      calResultsInit();   break;
    case CAL_PATIENTS_INIT:     calPatientsInit();  break;
    case CAL_ALARMS_INIT:       calAlarmsInit();    break;
    default: break;
    }

    if(!initDone) {
        initScreen++;
        if(initScreen > CAL_ALARMS_INIT) {
            initDone = true;
            lv_bar_set_value(SplashBar, 100, LV_ANIM_OFF);
        }
    }

    /* Espera as DUAS coisas: as telas construidas e o brilho terminado.
     *
     * A inicializacao acaba em ~220 ms e a animacao dura 1,7 s, entao na
     * pratica quem manda e o brilho. A condicao dupla existe para o caso
     * inverso: numa placa mais lenta, ou com uma tela nova custando mais, o
     * splash espera a inicializacao em vez de entregar tela pela metade. */
    if(initDone && shineDone)
    {
        lv_timer_pause(timer);
        lv_timer_del(timer);
        beep(false);
        if(wd_splashPage) {
            lv_obj_del(wd_splashPage);
            wd_splashPage = NULL;
        }
        loadCalHomeScreen();
    }
}
