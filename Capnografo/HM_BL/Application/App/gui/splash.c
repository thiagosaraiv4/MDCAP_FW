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
 * ATE 18/11/2026. Com a GPU no kit esse metodo custava 14 a 19 ms por quadro
 * e o brilho engasgava; hoje a marca e uma imagem composta pela CPU, e o que
 * vale e o bloco "A MARCA E UMA IMAGEM", abaixo. Este fica como a historia
 * das tres tentativas que nao serviram (revisao de 18/11/2026, D-5).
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

/** Duracao da varredura. Ela comeca DEPOIS de montadas as telas (ver
 *  SplashTask): no kit a montagem leva ~1,3 s e trava o laco a cada tela, e o
 *  brilho correndo junto andava 7 vezes em 1,4 s, com 760 ms parado (medido em
 *  18/11/2026; no simulador a montagem leva ~220 ms e nao se via). Durante a
 *  montagem a marca fica parada e a barra anda.
 *
 *  Isto NAO adia a capacidade de alarmar: alarmsInit() e o temporizador de
 *  alarme sao criados em main_app() antes de SplashInit(), entao o sistema de
 *  alarmes ja esta no ar enquanto a marca brilha. */
#define SHINE_MS        1400

/** Largura da envoltoria, em faixas. Estreita demais vira um risco; larga
 *  demais acende a marca inteira de uma vez e deixa de parecer reflexo. */
#define SHINE_SPREAD    4.5f

/* A MARCA E UMA IMAGEM COMPOSTA PELA CPU (18/11/2026).
 *
 * O brilho era o rotulo base mais 24 faixas, cada uma com a marca INTEIRA em
 * branco, recortada numa coluna e com a opacidade da envoltoria. Funcionava,
 * mas no kit cada faixa acesa redesenhava as 12 letras pela GPU (com espera
 * por letra): no meio do brilho, 14 a 19 ms por quadro, acima dos 16 ms de uma
 * varredura do painel, e o brilho caia para 31 quadros/s.
 *
 * Agora a marca e desenhada UMA vez, em branco sobre preto, so para tirar a
 * mascara das letras (logoMask). A cada passo a CPU recompoe so as faixas cuja
 * luz mudou: fundo, cinza e branco misturados pela mascara e pela envoltoria.
 * A tela recebe uma imagem RGB565 opaca, e so a parte que mudou e redesenhada.
 * O efeito e o mesmo de antes: o brilho so aparece onde ha letra, porque a
 * mascara e a propria letra.
 *
 * Fora do pool do LVGL (92 KB em .bss): o pool do simulador tem pouca folga e
 * isto vive a abertura inteira. */
/* O vetor e uint16_t ALINHADO, e nao o LV_DRAW_BUF_DEFINE_STATIC: neste
 * lv_conf.h o LV_ATTRIBUTE_MEM_ALIGN e vazio, o vetor de bytes da macro caiu
 * num endereco impar (0x20205A6B) e a GPU, que le alinhado, pegou cada pixel
 * com os bytes trocados: fundo marrom e letras coloridas no kit (18/11/2026).
 * A CPU escrevia certo, porque aceita acesso desalinhado. */
static uint16_t logoPx[LOGO_H * LOGO_W] __attribute__((aligned(16)));
static lv_draw_buf_t logoBuf;
static uint8_t  logoMask[LOGO_H][LOGO_W];
static lv_opa_t sliceAtual[SHINE_SLICES];
static bool     logoBufIniciado;
static bool     shineDone;
static bool     initDone;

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

/** Recompoe a faixa i da imagem com o brilho `o`: a letra vai do cinza da
 *  marca (o = 0) ao branco (o = 255), e a mascara a mistura com o fundo.
 *  A mascara tem 64 niveis: as 64 cores da faixa saem numa tabela, e cada
 *  pixel e uma consulta (a mistura por pixel custava ate 6,8 ms por passo). */
static void composeSlice(int i, lv_opa_t o)
{
    const lv_color_t bg = COL_BG_APP;
    const lv_color_t fg = lv_color_mix(lv_color_white(), COL_TEXT_TER, o);
    uint16_t cor[64];
    for(uint32_t k = 0; k < 64u; k++) {
        cor[k] = lv_color_to_u16(lv_color_mix(fg, bg, (uint8_t)((k * 255u + 31u) / 63u)));
    }

    uint16_t * px = (uint16_t *)logoBuf.data;
    const uint32_t passo = logoBuf.header.stride / 2u;
    const int x0 = i * SHINE_W;

    for(int y = 0; y < LOGO_H; y++) {
        uint16_t * linha = &px[(uint32_t)y * passo];
        const uint8_t * m = logoMask[y];
        for(int x = x0; x < x0 + SHINE_W; x++) {
            linha[x] = cor[m[x]];
        }
    }
}

/** Desenha a marca em branco sobre preto, com a fonte e o alinhamento do
 *  rotulo de antes, tira dela a mascara e compoe a imagem sem brilho. */
static void renderLogo(void)
{
    if(!logoBufIniciado) {
        lv_draw_buf_init(&logoBuf, LOGO_W, LOGO_H, LV_COLOR_FORMAT_RGB565,
                         LOGO_W * 2u, logoPx, sizeof(logoPx));
        lv_draw_buf_set_flag(&logoBuf, LV_IMAGE_FLAGS_MODIFIABLE);
        logoBufIniciado = true;
    }

    lv_obj_t * canvas = lv_canvas_create(lv_layer_top());
    lv_canvas_set_draw_buf(canvas, &logoBuf);
    lv_canvas_fill_bg(canvas, lv_color_black(), LV_OPA_COVER);

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.font  = &lv_font_tt_44;
    dsc.color = lv_color_white();
    dsc.align = LV_TEXT_ALIGN_CENTER;
    dsc.text  = LOGO_TEXT;
    lv_area_t area = { 0, 0, LOGO_W - 1, LOGO_H - 1 };
    lv_draw_label(&layer, &dsc, &area);
    lv_canvas_finish_layer(canvas, &layer);
    lv_obj_delete(canvas);

    /* Branco sobre preto: o verde (6 bits, o mais fino do RGB565) e a
     * cobertura da letra, de 0 a 63. */
    const uint16_t * px = (const uint16_t *)logoBuf.data;
    const uint32_t passo = logoBuf.header.stride / 2u;
    for(int y = 0; y < LOGO_H; y++) {
        for(int x = 0; x < LOGO_W; x++) {
            logoMask[y][x] = (uint8_t)((px[(uint32_t)y * passo + (uint32_t)x] >> 5) & 0x3Fu);
        }
    }

    for(int i = 0; i < SHINE_SLICES; i++) {
        sliceAtual[i] = LV_OPA_TRANSP;
        composeSlice(i, LV_OPA_TRANSP);
    }
}

static void shineExec(void * var, int32_t v)
{
    LV_UNUSED(var);

    /* Comeca e termina fora da marca, para o reflexo entrar e sair em vez de
     * nascer e morrer sobre as letras. */
    float centre = ((float)v / 1000.0f) * (SHINE_SLICES + 2 * SHINE_SPREAD)
                   - SHINE_SPREAD;

    /* So as faixas cuja luz mudou: com a envoltoria estreita sao ~9 de 24. */
    int primeira = SHINE_SLICES, ultima = -1;
    for(int i = 0; i < SHINE_SLICES; i++) {
        lv_opa_t o = sliceOpa(centre, i);
        if(o == sliceAtual[i]) continue;
        sliceAtual[i] = o;
        composeSlice(i, o);
        if(i < primeira) primeira = i;
        ultima = i;
    }
    if(ultima < 0 || mdcapLogo == NULL) return;

    lv_area_t a;
    lv_obj_get_coords(mdcapLogo, &a);
    a.x2 = a.x1 + (ultima + 1) * SHINE_W - 1;
    a.x1 = a.x1 + primeira * SHINE_W;
    lv_obj_invalidate_area(mdcapLogo, &a);
}

/* Chamado pelo deleted_cb, e nao pelo completed_cb (PEN-129). O LVGL chama o
 * deleted_cb nos dois fins: quando a varredura chega ao fim (logo depois do
 * completed_cb) e quando a animacao e apagada antes, o que acontece se a
 * pagina, que e a var dela, for apagada no meio. So com o completed_cb, apagar
 * a pagina deixava o temporizador das animacoes a 8 ms para sempre e o
 * shineDone falso, e o SplashTask nunca levava a tela inicial. */
static void shineDoneCb(lv_anim_t * a)
{
    LV_UNUSED(a);
    /* De volta ao periodo de sempre (ver startShine). */
    lv_timer_set_period(lv_anim_get_timer(), LV_DEF_REFR_PERIOD);
    shineDone = true;
}

/* A pagina da abertura sendo apagada, por quem for (PEN-129): a marca e a barra
 * morrem com ela, e os ponteiros nao podem ficar apontando para objeto
 * liberado. Compara com o pai porque a captura monta uma segunda abertura
 * (SplashPreviewForTest) por cima da primeira. */
static void splashPageDeleted(lv_event_t * e)
{
    lv_obj_t * pg = lv_event_get_target(e);
    if(mdcapLogo && lv_obj_get_parent(mdcapLogo) == pg) mdcapLogo = NULL;
    if(SplashBar && lv_obj_get_parent(SplashBar) == pg) SplashBar = NULL;
    if(wd_splashPage == pg) wd_splashPage = NULL;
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
    lv_obj_add_event_cb(wd_splashPage, splashPageDeleted, LV_EVENT_DELETE, NULL);

    /* ----- a marca: uma imagem composta (ver "A MARCA E UMA IMAGEM") ----- */
    renderLogo();
    mdcapLogo = lv_image_create(wd_splashPage);
    lv_image_set_src(mdcapLogo, &logoBuf);
    lv_obj_set_size(mdcapLogo, LOGO_W, LOGO_H);
    lv_obj_align(mdcapLogo, LV_ALIGN_CENTER, 0, -30);

    lv_obj_t * sub = lv_label_create(wd_splashPage);
    lv_label_set_text(sub, TXT(STR_SUBTITLE));
    lv_obj_set_style_text_font(sub, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(sub, COL_TEXT_TER, 0);
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 20);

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

/** O brilho. Chamado por SplashTask quando a ultima tela fica montada, para
 *  correr com o laco livre. */
static void startShine(void)
{
    /* Pagina ja apagada (PEN-129): sem var nao ha a quem prender a animacao, e
     * o brilho e dado por terminado para o SplashTask seguir. */
    if(wd_splashPage == NULL) { shineDone = true; return; }

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, wd_splashPage);
    lv_anim_set_values(&a, 0, 1000);
    lv_anim_set_duration(&a, SHINE_MS);
    /* Logo depois da montagem as telas novas rodam as suas tarefas pela
     * primeira vez e o laco fica ~55 ms ocupado (medido no kit em 18/11/2026).
     * O brilho espera isso passar com a marca parada, em vez de nascer com um
     * tranco. */
    lv_anim_set_delay(&a, 150);
    lv_anim_set_exec_cb(&a, shineExec);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_deleted_cb(&a, shineDoneCb);     /* PEN-129: ver shineDoneCb */
    lv_anim_start(&a);

    /* Durante o brilho, o temporizador das animacoes a 8 ms. Ele conta o
     * periodo a partir de quando de fato rodou: a 16 ms, com o laco chegando
     * 1 a 3 ms atrasado, os passos saiam a cada 17-19 ms, mais devagar que a
     * varredura do painel (15,98 ms), e de vez em quando uma varredura ficava
     * sem passo novo (o tranco). A posicao sai do tempo decorrido, entao rodar
     * mais vezes so garante um passo por varredura. Volta a 16 ms no fim. */
    lv_timer_set_period(lv_anim_get_timer(), 8);
}

void SplashInit(void)
{
    buildSplashVisual();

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

/* PEN-129: o brilho pelo caminho real (startShine, com os mesmos callbacks do
 * arranque), sem reinicializar as telas. Para a bateria. */
void SplashShineForTest(void)
{
    buildSplashVisual();
    shineDone = false;
    startShine();
}

bool SplashShineDoneForTest(void)   { return shineDone; }
lv_obj_t * SplashLogoForTest(void)  { return mdcapLogo; }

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
    /* SplashBar e NULL se a pagina ja foi apagada (PEN-129). */
    if(!initDone && SplashBar)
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
            if(SplashBar) lv_bar_set_value(SplashBar, 100, LV_ANIM_OFF);
            /* O leiaute das telas recem-montadas antes do brilho: o LVGL o
             * calcula no quadro seguinte, e esse quadro seria o primeiro do
             * brilho (85 ms parado no kit, 18/11/2026). */
            lv_obj_update_layout(lv_screen_active());
            startShine();
        }
    }

    /* Espera as DUAS coisas: as telas construidas e o brilho terminado. O
     * brilho so comeca quando a montagem acaba, entao quem fecha e ele; a
     * condicao dupla fica para o brilho nunca ser dado por terminado antes. */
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
