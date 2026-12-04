/**
 * @file main.c
 * @brief Ponto de entrada no STM32U5G9J-DK2.
 *
 * A ordem daqui espelha a do projeto H743 (Core/Src/main.c), que ja estava
 * certa e custou a acertar. O que muda e a plataforma por baixo:
 *
 *   H743                              U5G9J-DK2
 *   framebuffers em SDRAM externa     SRAM INTERNA (cabem: 3008 KB contiguos)
 *   LTDC configurado a mao            BSP_LCD_Init, da propria ST
 *   toque FT5xx6                      toque GT911, pelo BSP
 *   caches desligadas por precaucao   ICACHE ligada, como no exemplo da ST
 *
 * Ver PORTE_U5.md antes de mexer.
 */
#include "main.h"
#include "stm32u5g9j_discovery.h"
#include "stm32u5g9j_discovery_lcd.h"
#include "stm32u5g9j_discovery_ts.h"
#if HM_BL_USB_ANDAIME   /* placa.h (PEN-112) */
#include "usbd_cdc_if.h"
#endif
#if HM_BL_MAG_UART4
#include "mag_uart.h"
#endif
#include <app.h>
#include <mag.h>
#include <examFlow.h>
#if HM_BL_DEMO
/* wd_splashPage: e por ele que main() sabe que o splash acabou de montar
 * as telas -- ver o comentario da semeadura, abaixo. */
#include <gui/splash.h>
#endif
#include <perf_measure.h>
#if LV_USE_NEMA_GFX
void BoardShim_Gpu2dInit(void);
#endif

/* --- framebuffers ---------------------------------------------------------
 *
 * 800 x 480 x 2 bytes = 768.000 cada, 1.500 KB os dois. No H743 moravam em
 * SDRAM externa, em enderecos cravados (0xC0000000 e 0xC00BB800); aqui sao
 * vetores comuns e o linker os coloca na SRAM interna, que tem 3008 KB
 * CONTIGUOS a partir de 0x20000000 (SRAM1+2+3+5+6).
 *
 * Alinhados em 32 bytes por causa do LTDC, que le em rajada.
 */
#define FB_PIXELS  (MY_DISP_HOR_RES * MY_DISP_VER_RES)

/* O marcador de arranque. Ver bootStep_t em main.h. */
volatile uint32_t g_bootStep;

/* O marcador de QUEDA. Ver falta_t em main.h. Zero enquanto o firmware vive. */
volatile uint32_t g_falta;

/* Erros da GPU2D. Ver HAL_GPU2D_ErrorCallback em board_shim.c.
 *
 * ⚠ SO EXISTE NO BINARIO COM NeoChrom. Declarado aqui sem #if, mas quem o
 * escreve e a callback de erro, que e compilada sob #if LV_USE_NEMA_GFX --
 * entao com LV_NEMA=0 ninguem o referencia e o --gc-sections o descarta.
 * Conferido com `nm` nos quatro ELF: presente so no binario 3. Nao procure o
 * simbolo nos outros. */
volatile uint32_t g_gpu2dErro;

/* O toque respondeu na inicializacao?
 *
 * Existe porque o BSP_TS_GetState do BSP faz `Ts_Drv->GetState(...)` SEM GUARDA
 * DE NULO, e o Ts_Drv so e atribuido se o GT911 responder no I2C. Toleramos a
 * falha do toque -- ver tela ja e o primeiro marco --, mas sem esta bandeira a
 * tolerancia era mentira: o primeiro lv_timer_handler() chamaria o callback do
 * toque, desreferenciaria nulo e cairia em HardFault.
 *
 * O sintoma seria tela PRETA com o retroiluminador aceso: exatamente o mesmo de
 * outro defeito corrigido horas antes, e por isso especialmente cruel de
 * diagnosticar. Achado por revisao independente em 28/08/2026. */
static bool s_toqueOk;

static uint16_t FB1[FB_PIXELS] __attribute__((aligned(32)));
static uint16_t FB2[FB_PIXELS] __attribute__((aligned(32)));

static lv_display_t * lv_display_driver;

void SystemClock_Config(void);
#if HM_BL_DIAG_LCD
/**
 * LCD PURO -- o teste que separa a cadeia fisica da cadeia de software.
 *
 * "A tela nao acendeu" cobre duas cadeias inteiras que dao EXATAMENTE o mesmo
 * quadro preto:
 *
 *   fisica:   HSE -> PLL3 -> LTDC -> PE4 (DISP_EN) -> PE6 (retroiluminador)
 *   software: lv_init -> fontes -> GPU -> aplicacao -> primeiro flush_cb
 *
 * Nenhum binario normal separa as duas, porque todos sobem o LVGL antes de
 * escrever o primeiro pixel. Este escreve no framebuffer NA MAO, sem LVGL,
 * sem toque, sem GPU e sem aplicacao.
 *
 * TRES perguntas de uma vez, e por isso as barras se INVERTEM:
 *
 *   1. o LTDC varre a memoria?      -- as barras aparecem
 *   2. o recarregamento funciona?   -- elas se invertem a cada segundo, pelo
 *                                      MESMO caminho de tres passos do
 *                                      flush_cb: Reload(NONE) ->
 *                                      SetLayerAddress -> Reload(VBR)
 *   3. o formato de pixel esta certo? -- a ordem vermelho/verde/azul/branco
 *                                      confere. Cor trocada aponta mapeamento
 *                                      de canal (e o PD0/PD1 sao LCD_B4/B5)
 *
 * Barras PARADAS sao um diagnostico proprio, e util: o LTDC varre, mas o
 * recarregamento nao acontece -- e o recarregamento e exatamente o que o
 * flush_cb faz a cada quadro.
 *
 * Os LEDs piscam OS DOIS JUNTOS, que e um quarto padrao: sozinho e vermelho =
 * Error_Handler; alternando = queda; verde fixo = toque. Juntos = diagnostico
 * vivo. Assim, painel morto e processador morto se distinguem sem ferramenta.
 *
 * Proposto por revisao externa em 28/08/2026.
 */
volatile uint32_t g_diagTrocas;   /**< conta as trocas; leia por SWD */

static void diagPintaBarras(uint16_t * fb, int invertido)
{
    /* RGB565 */
    static const uint16_t cor[4] = { 0xF800u, 0x07E0u, 0x001Fu, 0xFFFFu };

    for(int y = 0; y < MY_DISP_VER_RES; y++) {
        int faixa = (y * 4) / MY_DISP_VER_RES;
        if(invertido) faixa = 3 - faixa;

        uint16_t   c     = cor[faixa];
        uint16_t * linha = fb + (uint32_t)y * MY_DISP_HOR_RES;
        for(int x = 0; x < MY_DISP_HOR_RES; x++) linha[x] = c;
    }
}

static void diagLcdPuro(void)
{
    /* O FB1 ja e o que o LTDC esta varrendo (SetLayerAddress la em cima), e
     * ele esta zerado -- preto. Pintar aqui ja deve fazer as barras
     * aparecerem, ANTES de qualquer recarregamento: isso sozinho ja prova que
     * o LTDC le a SRAM. */
    diagPintaBarras(FB1, 0);
    diagPintaBarras(FB2, 1);

    uint16_t * proximo = FB2;

    for(;;) {
        BSP_LED_On(LED_RED);
        BSP_LED_On(LED_GREEN);
        HAL_Delay(500);

        BSP_LCD_Reload(0, BSP_LCD_RELOAD_NONE);
        BSP_LCD_SetLayerAddress(0, 0, (uint32_t)proximo);
        BSP_LCD_Reload(0, BSP_LCD_RELOAD_VERTICAL_BLANKING);
        proximo = (proximo == FB1) ? FB2 : FB1;
        g_diagTrocas++;

        BSP_LED_Off(LED_RED);
        BSP_LED_Off(LED_GREEN);
        HAL_Delay(500);
    }
}
#endif /* HM_BL_DIAG_LCD */

#include "src/draw/lv_draw_private.h"   /* lv_draw_unit_t, wait_for_finish_cb */
#include "src/core/lv_global.h"          /* a lista das unidades de desenho */
static void flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map);
static void flushWaitCb(lv_display_t * disp);
static void touchpad_read_cb(lv_indev_t * indev, lv_indev_data_t * data);
static void keypad_read(lv_indev_t * indev, lv_indev_data_t * data);
static void perf_disp_event_cb(lv_event_t * e);

void BoardShim_GpioInit(void);
void BoardShim_TimersInit(void);
void BoardShim_RtcInit(void);

int main(void)
{
    HAL_Init();

    /* OS LEDs ANTES DO CLOCK, e o marcador de progresso.
     *
     * A versao anterior inicializava os LEDs depois do SystemClock_Config --
     * entao uma falha NO CLOCK caia no Error_Handler com o LED ainda morto, e
     * "o LED nao pisca" ficava ambiguo entre "nao chegou no Error_Handler" e
     * "chegou, mas antes do LED existir". Justamente o passo que hoje mais
     * suspeitamos.
     *
     * Da para fazer isto aqui: o GPIO funciona no MSI de arranque (4 MHz) e o
     * BSP_LED_Init liga o clock do proprio GPIO. */
    BSP_LED_Init(LED_GREEN);
    BSP_LED_Init(LED_RED);

    g_bootStep = BOOT_CLOCK;
    SystemClock_Config();

    /* Cache de instrucao. No H743 as caches ficaram DESLIGADAS por causa de
     * falhas pretas na tela -- disputa de banda com a SDRAM. Aqui nao ha SDRAM:
     * o framebuffer e interno, e o exemplo da propria ST para este kit liga a
     * ICACHE. Se aparecer artefato na tela, este e o primeiro suspeito. */
    g_bootStep = BOOT_CACHE;
    HAL_ICACHE_Enable();

    /* A SRAM interna fica FORA da DCACHE2, e isto e explicito de proposito.
     *
     * O U5 nao tem cache L1 de dados no nucleo: tem tres controladores
     * separados -- ICACHE (codigo), DCACHE1 (memorias externas) e DCACHE2, que
     * pode cachear a SRAM INTERNA. Os nossos dois framebuffers sao SRAM
     * interna, e quem os LE e o LTDC, um mestre de barramento que NAO passa
     * pela DCACHE2.
     *
     * ⚠ QUEM ESCREVE E A GPU, NAO O PROCESSADOR. Este comentario dizia, ate
     * 28/08/2026, que "as escritas ficariam no cache" pensando no CPU -- e
     * isso esta ERRADO: o Cortex-M33 deste chip nao tem cache de dados nenhum
     * para a SRAM interna, entao escrita de CPU no framebuffer nunca esteve em
     * risco. Quem a DCACHE2 serve e o GPU2D; a propria HAL diz que ela "opera
     * em conjunto com o GPU2D". O risco real e: com o NeoChrom desenhando,
     * SRAMCACHED=1 mais DCACHE2 ligada deixaria as escritas DA GPU no cache
     * enquanto o LTDC le a SRAM velha.
     *
     * A conclusao nao muda -- SRAM fora do cache. O MOTIVO muda, e o motivo e
     * o que a proxima pessoa vai usar para decidir. Corrigido apos revisao
     * independente.
     *
     * E nao da para cachear so o resto: SYSCFG_CFGR1_SRAMCACHED e UM BIT SO,
     * global para a SRAM inteira. Ou tudo, ou nada -- e com o framebuffer
     * dentro, e nada.
     *
     * Chamamos em vez de confiar no valor de reset: assim, no dia em que
     * alguem ligar a DCACHE2 para a Octo-SPI (que e o uso legitimo dela), o
     * framebuffer continua coerente sem depender de ninguem lembrar disto. E o
     * projeto oficial da LVGL para este mesmo kit faz igual.
     *
     * Custo: duas instrucoes no arranque. */
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    HAL_SYSCFG_DisableSRAMCached();

    g_bootStep = BOOT_SHIM;
    BoardShim_GpioInit();
    BoardShim_TimersInit();
    BoardShim_RtcInit();

    /* OS DOIS LEDs, e ANTES de qualquer coisa que possa falhar.
     *
     * O LED_RED e o unico sinal de vida que o Error_Handler tem, e ele estava
     * sendo aceso SEM NUNCA TER SIDO INICIALIZADO -- o pino ficava no modo de
     * reset e o LED nao acendia. Toda falha antes do LCD (clock, LSE, painel)
     * dava exatamente a mesma cara: placa escura e muda, indistinguivel de
     * placa defeituosa.
     *
     * Inicializar cedo custa nada e transforma "nao funcionou" em "parou antes
     * do LCD". Achado por revisao independente em 26/08/2026. */
    /* Painel em RGB565: e o formato que o lv_conf.h declara
     * (LV_COLOR_DEPTH 16) e o que os framebuffers acima reservam. */
    g_bootStep = BOOT_LCD;
    if(BSP_LCD_InitEx(0, LCD_ORIENTATION_LANDSCAPE, LCD_PIXEL_FORMAT_RGB565,
                      MY_DISP_HOR_RES, MY_DISP_VER_RES) != BSP_ERROR_NONE) {
        Error_Handler();
    }
    BSP_LCD_SetLayerAddress(0, 0, (uint32_t)FB1);
    BSP_LCD_DisplayOn(0);
    BSP_LCD_SetBrightness(0, 100);

#if HM_BL_DIAG_LCD
    /* PARA AQUI, DE PROPOSITO. Ver diagLcdPuro() acima: nada mais e
     * inicializado, e o que a tela mostrar isola a cadeia fisica da de
     * software. Nao retorna. */
    g_bootStep = BOOT_DIAG;
    diagLcdPuro();
#endif

    {
        g_bootStep = BOOT_TOUCH;
        TS_Init_t ts = {0};
        ts.Width       = MY_DISP_HOR_RES;
        ts.Height      = MY_DISP_VER_RES;
        ts.Orientation = TS_SWAP_NONE;
        ts.Accuracy    = 0;
        s_toqueOk = (BSP_TS_Init(0, &ts) == BSP_ERROR_NONE);
        if(!s_toqueOk) {
            /* Sem toque a tela ainda aparece, e ver a tela ja e o primeiro
             * marco. Nao aborta o arranque por causa disto. */
            BSP_LED_On(LED_GREEN);
        }
    }

    /* O NeoChrom antes do lv_init(): o LVGL monta a unidade de desenho
     * acelerada durante a inicializacao, e ela ja procura o hgpu2d pronto. */
#if LV_USE_NEMA_GFX
    BoardShim_Gpu2dInit();
#endif

    g_bootStep = BOOT_LVGL;
    perf_init();
    lv_init();
    lv_tick_set_cb(HAL_GetTick);

    /* Motor TrueType. Tem de vir depois do lv_init() e ANTES de criar
     * qualquer tela: o LVGL mede o texto ja na criacao do label, nao so ao
     * desenhar. */
    initTTfont();

    lv_display_driver = lv_display_create(MY_DISP_HOR_RES, MY_DISP_VER_RES);
    /* Tamanho em BYTES, e a conta sai de LV_COLOR_DEPTH: sizeof(lv_color_t)
     * vale 3 no LVGL 9 e ja produziu buffer declarado maior que o real. */
    lv_display_set_buffers(lv_display_driver, FB1, FB2,
                           FB_PIXELS * (LV_COLOR_DEPTH / 8),
                           LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(lv_display_driver, flush_cb);
    lv_display_set_flush_wait_cb(lv_display_driver, flushWaitCb);
    /* O RITMO E O DO PAINEL, E NAO O DO TEMPORIZADOR (bancada 4, 13/11/2026).
     *
     * Desde a espera da troca (flushWaitCb), um quadro so aparece numa varredura
     * do painel, a cada 15,98 ms. O temporizador de atualizacao do LVGL vinha
     * com LV_DEF_REFR_PERIOD, 16 ms, e o laco ainda dorme com HAL_Delay, que soma
     * um tique: com quadro leve, o pedido saia a 16 ou 17 ms e perdia uma
     * varredura de tempos em tempos. Com 8 ms, o LVGL ja esta pronto quando a
     * varredura chega, e quem marca o ritmo e a espera da troca.
     *
     * Medido no kit, deslizando entre os graficos ampliados: 81 para 85 % dos
     * quadros a 62,6 q/s. O Thiago escolheu esta combinacao com as escalas como
     * imagem (calCharts.c), a mais fluida que viu.
     *
     * So o temporizador do display: o da leitura do toque continua no periodo
     * de fabrica (mudar LV_DEF_REFR_PERIOD mexeria nos dois). Com a tela parada
     * nao custa nada: sem area invalida, o temporizador volta sem desenhar. */
    lv_timer_set_period(lv_display_get_refr_timer(lv_display_driver), 8);
    /* Tempos de quadro para a bancada (g_perf.draw_us, refr_us). Um registro
     * por evento, e nao LV_EVENT_ALL: este chegaria tambem a cada
     * invalidacao, que acontece dezenas de vezes por quadro. */
    lv_display_add_event_cb(lv_display_driver, perf_disp_event_cb, LV_EVENT_REFR_START, NULL);
    lv_display_add_event_cb(lv_display_driver, perf_disp_event_cb, LV_EVENT_RENDER_START, NULL);
    lv_display_add_event_cb(lv_display_driver, perf_disp_event_cb, LV_EVENT_RENDER_READY, NULL);
    lv_display_add_event_cb(lv_display_driver, perf_disp_event_cb, LV_EVENT_REFR_READY, NULL);
    /* Os da bancada 2 (areas invalidadas, leiaute, copia): os mesmos do simulador. */
    perfDisplayAttach(lv_display_driver);

    {
        lv_indev_t * indev_touch = lv_indev_create();
        lv_indev_set_type(indev_touch, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(indev_touch, touchpad_read_cb);

        indev_keypad = lv_indev_create();
        lv_indev_set_type(indev_keypad, LV_INDEV_TYPE_ENCODER);
        lv_indev_set_read_cb(indev_keypad, keypad_read);
    }

    /* Antes do main_app(): o appInit() ja le os ajustes e a calibracao
     * gravados, e sem backend instalado ele leria "nada" e cairia no padrao de
     * fabrica -- depois disso, instalar nao adianta mais.
     *
     * NOS DOIS BUILDS desde 26/11/2026: o DEMO=0 nao instalava nada, e por isso
     * nao gravava exame nem lia o MAG (demo_backends.c). */
#if HM_BL_DEMO
    demoInstallBackends();
#else
    produtoInstallBackends();
#endif

#if HM_BL_USB_ANDAIME   /* placa.h (PEN-112) */
    /* A porta serial virtual da CN2 -- ANDAIME DO KIT.
     *
     * Vem depois do PAINEL (BSP_LCD_DisplayOn e brilho ja rodaram), mas ANTES
     * do main_app(), que e quem monta as telas. A diferenca importa: se
     * travasse aqui, a tela ficaria ACESA E PRETA, que e exatamente o sintoma
     * que custou a semana. O comentario anterior dizia "depois de tudo que
     * desenha", o que nao e verdade e daria falsa tranquilidade.
     *
     * E o marcador ficaria em 6 (BOOT_LVGL), nao em 7: o g_bootStep = BOOT_APP
     * so e escrito na linha seguinte. Conferido no opcode. O comentario
     * anterior dizia 7, e quem lesse 6 na placa procuraria no lv_init.
     *
     * Falha em silencio de proposito (ver usbCdcInit): se o USB nao subir, o
     * aparelho continua medindo e desenhando. Apagar a tela por causa de uma
     * porta de bancada seria repetir o erro que o RTC cometia ate 28/08.
     *
     * Os dois erros acima foram achados por revisao independente. */
    usbCdcInit();
#endif

#if HM_BL_MAG_UART4
    /* DEPOIS do USB, de proposito: os dois chamam magSetTransport(), e o
     * ULTIMO vence. O fio que vai ao analisador tem de vencer a porta de
     * bancada -- e o transporte serial ainda ESPELHA na CN2 o que manda, entao
     * nao se perde a observabilidade que a porta virtual dava. */
    magUartInit();
#endif

    g_bootStep = BOOT_APP;
    main_app();

#if HM_BL_DEMO
    /* A SEMEADURA SO DEPOIS QUE O SPLASH TERMINAR DE MONTAR AS TELAS.
     *
     * Aqui estava a chamada direta a demoSeedExams(), e ela TRAVAVA O APARELHO
     * antes do primeiro quadro. O motivo:
     *
     *   main_app() NAO monta as telas. Ele cria o splash e um timer do LVGL, e
     *   as quinze telas sao construidas UMA POR TIQUE desse timer -- ou seja,
     *   so acontecem dentro de lv_timer_handler(), que ainda nao rodou.
     *
     *   A semeadura chama examFlowEnterMonitoring(), que NAVEGA para a tela do
     *   calorimetro, que faz lv_timer_resume(calTimer). E o calTimer so nasce
     *   em calorimeterInit(), chamada pelo splash. Nulo, portanto.
     *
     *   lv_timer_resume(NULL) cai em LV_ASSERT_NULL, e o LV_ASSERT_HANDLER
     *   deste projeto ERA `while(1);` (ate 17/11/2026). Travava sem falta, sem
     *   log e SEM PISCAR O LED -- a tela ficava PRETA com o retroiluminador
     *   ACESO, indistinguivel de "nao arrancou". Desde 17/11 o assert carimba
     *   g_falta = 7, pinta a tela de vermelho e pisca os LEDs (FaltaFatal).
     *
     * Achado por revisao independente em 27/08/2026, conferido ate o opcode:
     * `cbnz r0` seguido de `b.n` para si mesmo, dentro de lv_timer_resume.
     *
     * A correcao e rodar o laco do LVGL ate o splash sumir -- e ele so some
     * quando as telas estao todas construidas -- e semear so entao.
     *
     * O teto existe porque um splash que nunca termine nao pode virar
     * travamento aqui: estourando, segue sem semear, e o aparelho fica usavel
     * com a lista de exames vazia. Melhor entregar menos do que nao entregar. */
    {
        uint32_t limite = HAL_GetTick() + 15000u;
        while(wd_splashPage != NULL && HAL_GetTick() < limite) {
            lv_timer_handler();
            HAL_Delay(5);
        }
        if(wd_splashPage == NULL) demoSeedExams();
    }
#endif

    g_bootStep = BOOT_RODANDO;

    uint32_t magAnterior = HAL_GetTick();

    while(1) {
        sensoresBomba();   /* nos dois builds: ver demo_backends.c */
        /* O RELOGIO DO MAG ANDA AQUI, e nao dentro do sensorsTick.
         *
         * Ele estava pendurado no sensorsTick ate 29/08/2026 -- e o sensorsTick
         * era chamado so pelo demoPumpSensors, que vivia sob #if HM_BL_DEMO. No
         * build DEMO=0, que e o que vai para o PRODUTO, o magTick simplesmente
         * nao existia: conferido com nm, ausente do binario 2 enquanto o
         * magAutoCal estava la. A calibracao comecaria e os 40 s nunca
         * terminariam, e nenhum exame poderia comecar.
         *
         * Pendurar relogio de produto dentro de andaime de demonstracao foi o
         * erro. Aqui e o unico laco que roda nos dois casos.
         *
         * Diferenca de tiques e nao valor fixo: o laco gira em ritmo variavel,
         * conforme o LVGL tenha ou nao o que desenhar. Subtracao sem sinal
         * atravessa o estouro de 49 dias corretamente. */
        {
            uint32_t agora = HAL_GetTick();
            magTick(agora - magAnterior);
            /* O RELOGIO DO EXAME TAMBEM ANDA AQUI (R-4, decisao D-4 de
             * 25/09/2026). Ate 06/10/2026 ele so andava quando o timer da tela
             * de monitoracao disparava, 500 ms por vez, e o atraso do timer se
             * perdia. Mesmo delta do MAG: e o unico relogio de tempo real que
             * roda com qualquer tela aberta. */
            examTimerTick(agora - magAnterior);
            magAnterior = agora;
        }

#if HM_BL_MAG_UART4
        /* Le o que a MAG mandou: a ISR captura na fila, e aqui se tira, se
         * entrega ao magProto e se copia na CN2. Fora da interrupcao porque o
         * USB e o parser nao tem nada a fazer la dentro. */
        magUartDrena();
#endif

#if HM_BL_DEMO
        /* ESTRESSE DE BANCADA: com g_perf.stress em 1 (escrito por SWD), a tela
         * inteira e invalidada a cada volta, e os quadros por segundo passam a
         * medir a CAPACIDADE da tela aberta, e nao quanto ela muda. Medir numa
         * tela parada nao mede nada: o LVGL so redesenha o que mudou. So no
         * build de demonstracao; o do produto nao tem isto. */
        if(g_perf.stress) lv_obj_invalidate(lv_screen_active());
#endif

        uint32_t t = perf_start();
        uint32_t idle_ms = lv_timer_handler();
        g_perf.render_us = perf_stop_us(t);
        if(g_perf.render_us > g_perf.max_render_us) {
            g_perf.max_render_us = g_perf.render_us;
        }
        g_perf.frame_count++;
        /* O relogio vai junto dos contadores: uma leitura so do g_perf por SWD
         * ja traz o instante dela, e a conta de quadros por segundo nao depende
         * do tempo de conexao do gravador. */
        g_perf.tick_ms = HAL_GetTick();

        if(idle_ms > 0) {
            if(idle_ms > 5) idle_ms = 5;
            HAL_Delay(idle_ms);
        }
    }
}

/**
 * Entrega o quadro ao LTDC.
 *
 * Em LV_DISPLAY_RENDER_MODE_DIRECT o LVGL desenha no framebuffer inteiro e
 * chama isto uma vez por atualizacao, com `px_map` apontando para o buffer que
 * acabou de ser desenhado. Trocamos o endereco da camada e mandamos recarregar
 * no proximo apagamento vertical -- IMMEDIATE rasgaria a imagem no meio.
 *
 * NAO chama lv_display_flush_ready(). Quem libera o LVGL e o flushWaitCb,
 * logo abaixo, e so depois de o LTDC trocar de buffer.
 */
static void flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    LV_UNUSED(area);

    if(lv_display_flush_is_last(disp)) {
        /* OS TRES PASSOS, e a ordem e o ponto.
         *
         * O BSP guarda um estado `ReloadEnable`, e e ELE que decide o que o
         * SetLayerAddress faz por baixo:
         *
         *   ReloadEnable == 1  ->  HAL_LTDC_SetAddress          (IMEDIATO)
         *   ReloadEnable == 0  ->  HAL_LTDC_SetAddress_NoReload (espera)
         *
         * A versao anterior daqui chamava SetLayerAddress com o estado em 1 --
         * o padrao desde o InitEx -- e SO DEPOIS pedia o recarregamento no
         * apagamento vertical. Ou seja: fazia exatamente o recarregamento
         * imediato que o comentario dizia evitar, trocando o framebuffer no
         * meio da varredura, e o Reload seguinte ja nao tinha o que recarregar.
         * Sintoma: rasgo ocasional na imagem -- e a pagina de gravacao mandava
         * procurar em CACHE, que e o lugar errado.
         *
         * O Reload(NONE) tem de vir A CADA QUADRO: o Reload(VBR) do fim
         * re-arma o ReloadEnable em 1, entao desarmar uma vez so nao resolve.
         *
         * Achado por revisao independente em 26/08/2026, lendo o BSP em vez de
         * supor o que a API faz. */
        /* A GPU TERMINA ANTES DA ENTREGA (bancada 3, 12/11/2026).
         *
         * Preenchimento, borda, linha e imagem vao para a GPU sem espera, e o
         * LVGL so espera a GPU acabar em lv_draw_wait_for_finish(), que so age
         * com sistema operacional (lv_draw.c); este firmware nao tem. Sem isto,
         * o quadro podia ser entregue, e a copia de sincronia ler este buffer,
         * com a GPU ainda escrevendo nele. Medido no kit: raro (a maior espera
         * foi 1,9 ms, numa entrega so); com a GPU livre custa 1 us. */
        for(lv_draw_unit_t * u = LV_GLOBAL_DEFAULT()->draw_info.unit_head; u != NULL; u = u->next) {
            if(u->wait_for_finish_cb) u->wait_for_finish_cb(u);
        }

        BSP_LCD_Reload(0, BSP_LCD_RELOAD_NONE);
        BSP_LCD_SetLayerAddress(0, 0, (uint32_t)px_map);
        BSP_LCD_Reload(0, BSP_LCD_RELOAD_VERTICAL_BLANKING);
        g_perf.frames++;
    }
}

/**
 * O LVGL chama isto antes de copiar ou desenhar no outro buffer.
 *
 * POR QUE EXISTE (bancada 3, 12/11/2026). Ate aqui o flush_cb chamava
 * lv_display_flush_ready() logo depois de PEDIR a troca, e a troca so acontece
 * no apagamento vertical seguinte, ate 16 ms depois. Em modo DIRECT com dois
 * buffers o LVGL usa exatamente esse aviso para saber que o outro buffer esta
 * livre (lv_refr.c, wait_for_flushing), e entao copiava e desenhava no buffer
 * que o LTDC ainda estava varrendo. Medido no kit: com quadros seguidos, 95 %
 * deles comecavam no buffer da tela; trocando de tela, 55 %. O Thiago via
 * rasgo (tearing) nas trocas, e o rasgo sumiu com esta espera. O driver de
 * referencia do proprio LVGL para o LTDC (lv_st_ltdc.c) tambem espera.
 *
 * COMO SABE que trocou: o bit VBR do LTDC_SRCR e posto pelo software e so o
 * hardware o limpa, depois da recarga (RM0456, LTDC_SRCR). Sem interrupcao: o
 * firmware nao tem sistema operacional, e a espera e de no maximo um quadro.
 *
 * CUSTO: so quando ha quadros seguidos; com a tela inteira redesenhada, 38
 * para 31 quadros por segundo no kit (6 ms de espera media). Com a tela
 * parada nao ha o que esperar.
 *
 * O LIMITE de 40 ms (dois quadros e meio) so existe para o laco nao travar se
 * o LTDC parar; nunca estourou nas medidas.
 */
/* Quantas vezes a espera do VBR estourou os 40 ms. Zero e o esperado; diferente
 * de zero quer dizer que o LTDC nao recarregou e o quadro seguinte foi
 * desenhado no buffer da tela. Satura, nao da a volta (auditoria de 16/11/2026). */
volatile uint32_t g_vbrEstouros;

static void flushWaitCb(lv_display_t * disp)
{
    LV_UNUSED(disp);
    const uint32_t ini = HAL_GetTick();
    while((LTDC->SRCR & LTDC_SRCR_VBR) != 0u) {
        if((HAL_GetTick() - ini) > 40u) {
            if(g_vbrEstouros != UINT32_MAX) g_vbrEstouros++;
            break;
        }
    }
}

/**
 * Tempos de quadro para a bancada: o desenho (RENDER_START a RENDER_READY) e a
 * atualizacao inteira (REFR_START a REFR_READY), com a copia entre os dois
 * framebuffers e a entrega. O LVGL manda REFR_START a cada 16 ms mesmo sem
 * nada a desenhar; por isso o refr_us so conta as atualizacoes que desenharam,
 * senao a media seria de tempos vazios.
 */
static void perf_disp_event_cb(lv_event_t * e)
{
    static uint32_t tRefr, tRender;
    static bool desenhou;

    switch(lv_event_get_code(e)) {
        case LV_EVENT_REFR_START:
            tRefr = perf_start();
            desenhou = false;
            break;
        case LV_EVENT_RENDER_START:
            tRender = perf_start();
            desenhou = true;
            break;
        case LV_EVENT_RENDER_READY:
            g_perf.draw_us = perf_stop_us(tRender);
            if(g_perf.draw_us > g_perf.draw_max_us) g_perf.draw_max_us = g_perf.draw_us;
            break;
        case LV_EVENT_REFR_READY:
            if(desenhou) {
                g_perf.refr_us = perf_stop_us(tRefr);
                if(g_perf.refr_us > g_perf.refr_max_us) g_perf.refr_max_us = g_perf.refr_us;
            }
            break;
        default:
            break;
    }
}

/** Toque, pelo GT911 do kit. */
static void touchpad_read_cb(lv_indev_t * indev, lv_indev_data_t * data)
{
    LV_UNUSED(indev);
    static int32_t ultimoX = 0, ultimoY = 0;

    /* Sem toque inicializado, NAO chame o BSP: ele desreferencia um ponteiro
     * que so existe se o GT911 tiver respondido. Ver s_toqueOk, la em cima. */
    if(!s_toqueOk) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }

    TS_State_t st = {0};
    /* A leitura do GT911 e I2C dentro do mesmo laco que desenha: se demorar,
     * o quadro espera. Medida para a bancada (g_perf.touch_us). */
    uint32_t t = perf_start();
    int32_t lido = BSP_TS_GetState(0, &st);
    g_perf.touch_us = perf_stop_us(t);
    if(g_perf.touch_us > g_perf.touch_max_us) g_perf.touch_max_us = g_perf.touch_us;
    if(lido == BSP_ERROR_NONE && st.TouchDetected) {
        ultimoX = (int32_t)st.TouchX;
        ultimoY = (int32_t)st.TouchY;
        data->state = LV_INDEV_STATE_PRESSED;
    }
    else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
    /* Mantem a ultima posicao no RELEASED: o LVGL usa a coordenada do soltar
     * para decidir em que widget o clique terminou. */
    data->point.x = ultimoX;
    data->point.y = ultimoY;
}

/**
 * Encoder/teclado.
 *
 * O kit nao tem: fica mudo. Existe porque a aplicacao registra o dispositivo e
 * algumas telas o usam como alternativa ao toque.
 *
 * NAO GRAVE ESTADO AQUI SEM `volatile` SE VIER A SER ALIMENTADO POR
 * INTERRUPCAO -- foi um dos achados da revisao do H743 (ver 6-bis do
 * ESTADO_DO_PROJETO.md): o compilador guarda o valor num registrador e a tecla
 * se perde.
 */
static void keypad_read(lv_indev_t * indev, lv_indev_data_t * data)
{
    LV_UNUSED(indev);
    data->state = LV_INDEV_STATE_RELEASED;
    data->key   = 0;
}

/**
 * Clock: 160 MHz a partir do cristal HSE de 16 MHz (PLL1: /4, x80, /2).
 *
 * ATE 03/12/2026 o PLL1 saia do MSI de 4 MHz (x80 /2), que e um oscilador RC:
 * o kit adiantava +0,954 % (bancada 5) e +0,91 % (bancada 12), uns 13 min por
 * dia no relogio do exame, e a UART4 do MAG ficava sem margem garantida de
 * baud (R16-17, PEN-072). Os numeros de agora sao os do CubeMX para este kit
 * (Docs/port-ricardo/Core/Src/main.c:244-255), e nao calculados aqui de
 * cabeca: valor de PLL errado nao da erro de compilacao, da placa que nao
 * arranca ou periferico com temporizacao errada. Entrada do PLL 16/4 = 4 MHz
 * (faixa 0, 4 a 8 MHz), VCO 320 MHz, como antes: as saidas P, Q e R do PLL1
 * nao mudam de frequencia.
 */
void SystemClock_Config(void)
{
    RCC_ClkInitTypeDef clk = {0};
    RCC_OscInitTypeDef osc = {0};

    /* Faixa de tensao 1 e obrigatoria acima de 100 MHz. */
    __HAL_RCC_PWR_CLK_ENABLE();
    /* O RETORNO E CONFERIDO (PEN-130, 03/12/2026). Os dois eram chamados sem
     * ler o resultado: sem a faixa 1, o PLL a 160 MHz seguiria fora da
     * especificacao do nucleo, e o defeito apareceria longe daqui, como
     * travamento sem causa. Parar com g_bootStep em BOOT_CLOCK diz onde foi. */
    if(HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK) Error_Handler();
    if(HAL_PWREx_ConfigSupply(PWR_SMPS_SUPPLY) != HAL_OK) Error_Handler();
    __HAL_RCC_PWR_CLK_DISABLE();

    /* O HSE TEM DE SER LIGADO. Desde 03/12/2026 ele e a fonte do SYSCLK
     * (PLL1); o texto abaixo e de quando o SYSCLK saia do MSI e o HSE so
     * servia ao LCD, e continua valendo para o LCD. O MSI fica ligado como
     * antes: e o clock de arranque e nada mais o pede ao PLL.
     *
     * Nao e redundancia: quem consome o HSE e o LCD. O BSP do kit configura o
     * PLL3, que gera o clock de pixel do LTDC, com
     * `PLL3Source = RCC_PLLSOURCE_HSE` -- em MX_LTDC_ClockConfig, que e __weak
     * e que NAO sobrepomos (conferido no ELF: o simbolo linkado e o `W` do
     * BSP). Com o HSE desligado, RCCEx_PLL3_Config espera PLL3RDY por 2 ms,
     * estoura, BSP_LCD_InitEx devolve BSP_ERROR_PERIPH_FAILURE e o arranque
     * morre no Error_Handler -- TELA APAGADA, sem nenhum sinal.
     *
     * Como isto entrou: o SystemClock_Config foi copiado do exemplo da ST, que
     * usa HSE como fonte de TUDO. Ao trocar a fonte do SYSCLK para o MSI, saiu
     * junto a unica linha que ligava o HSE -- e o SystemInit zera HSEON no
     * arranque. O SYSCLK a 160 MHz continuava certo, e foi essa metade certa
     * que escondeu a outra. Achado por revisao independente em 26/08/2026;
     * nenhuma compilacao pegaria isto. */
    osc.OscillatorType = RCC_OSCILLATORTYPE_MSI | RCC_OSCILLATORTYPE_HSE;
    osc.HSEState            = RCC_HSE_ON;   /* 16 MHz no kit; ver HSE_VALUE */
    osc.MSIState            = RCC_MSI_ON;
    osc.MSIClockRange       = RCC_MSIRANGE_4;
    osc.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
    osc.PLL.PLLState    = RCC_PLL_ON;
    osc.PLL.PLLSource   = RCC_PLLSOURCE_HSE;   /* era MSI ate 03/12/2026 */
    osc.PLL.PLLMBOOST   = RCC_PLLMBOOST_DIV1;
    osc.PLL.PLLM        = 4;                   /* era 1 (MSI de 4 MHz) */
    osc.PLL.PLLN        = 80;
    osc.PLL.PLLR        = 2;
    osc.PLL.PLLP        = 2;
    osc.PLL.PLLQ        = 2;
    osc.PLL.PLLFRACN    = 0;
    osc.PLL.PLLRGE      = RCC_PLLVCIRANGE_0;
    if(HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2 |
                    RCC_CLOCKTYPE_PCLK3;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    clk.APB3CLKDivider = RCC_HCLK_DIV1;
    if(HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) Error_Handler();

    /* Vigia do cristal (CSS, R16-34, PEN-073), ligado em 03/12/2026. Se o HSE
     * parar, o hardware tira o SYSCLK do PLL e gera NMI; o NMI_Handler leva a
     * FaltaFatal(FALTA_NMI): g_falta 6 e LED. A tela vermelha pode nao sair,
     * porque o clock de pixel (PLL3) tambem vem do HSE. Antes disto o painel
     * congelava com a ultima imagem, sem sinal nenhum. */
    HAL_RCC_EnableCSS();
}

/**
 * Parada dura.
 *
 * Ate 17/11/2026 copiava o vicio do H743 de proposito: desabilitava a
 * interrupcao e travava, e a tela congelava com dado velho e nada avisava.
 * Desde entao tira o quadro da tela (HmblPainelDeFalta: tela vermelha) antes
 * de travar, e o LED aceso diz que foi por aqui. Continua sem reinicio: o
 * watchdog (R-1) so com a placa no depurador.
 */
void HmblPainelDeFalta(void);   /* stm32u5xx_it.c */

void Error_Handler(void)
{
    __disable_irq();

    /* O ultimo quadro sai da tela: parado aqui, o LTDC seguiria mostrando
     * numero velho como se fosse medida. Ver HmblPainelDeFalta. */
    HmblPainelDeFalta();

    /* PISCA, nao acende fixo.
     *
     * LED aceso fixo se confunde com pino preso ou com estado de reset. Pisca
     * so o processador vivo consegue fazer, entao quem olhar sabe que o
     * firmware ARRANCOU e parou aqui -- e nao que a placa nunca ligou.
     *
     * Laco de espera contado e nao HAL_Delay: as interrupcoes estao
     * desabilitadas acima, e o HAL_Delay espera o SysTick, que nao vai chegar.
     * Seria um travamento dentro do tratador de travamento.
     *
     * ⚠ A CONTAGEM SAI DO CLOCK, e ate 28/08/2026 era a constante 4.000.000.
     *
     * O corpo compila em ~11 ciclos, entao 4 milhoes davam ~275 ms a 160 MHz --
     * certo. Mas as DUAS primeiras chamadas a este handler no arranque
     * (HAL_RCC_OscConfig e HAL_RCC_ClockConfig, logo abaixo) acontecem com o
     * SYSCLK ainda no MSI de 4 MHz: 4 milhoes viravam ~11 SEGUNDOS aceso e
     * ~11 apagado.
     *
     * Quem olhasse a placa por tres segundos via LED VERMELHO ACESO FIXO --
     * que a pagina de gravacao nao tinha na tabela e que se confunde com pino
     * preso ou com o verde fixo do toque. E logo no passo do clock, que e o
     * mais provavel de falhar ali.
     *
     * SystemCoreClock serve porque o HAL_RCC_ClockConfig so o atualiza DEPOIS
     * de ter sucesso (stm32u5xx_hal_rcc.c:1598): falhando, ele ainda guarda a
     * frequencia real, que e a que interessa aqui. Comeca em 4000000
     * (system_stm32u5xx.c:167).
     *
     * Achado por revisao independente em 28/08/2026. */
    uint32_t voltas = SystemCoreClock / 44u;   /* ~250 ms em qualquer clock */
    if(voltas < 1000u) voltas = 1000u;

    for(;;) {
        BSP_LED_Toggle(LED_RED);
        for(volatile uint32_t i = 0; i < voltas; i++) { __NOP(); }
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t * file, uint32_t line)
{
    LV_UNUSED(file);
    LV_UNUSED(line);
    Error_Handler();
}
#endif
