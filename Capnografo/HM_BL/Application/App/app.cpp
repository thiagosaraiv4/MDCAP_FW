/**
 * @file app.c
 * @brief Implementation file for the main application module.
 *
 * This file provides the implementation for initializing and managing
 * the main application functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "app.h"
#include "i18n.h"
#include "civilTime.h"
#include "gui/splash.h"
#include "gui/mdiTheme.h"
#include "settingsStore.h"
#include "alarms.h"
#include "sensors.h"
#include "examFlow.h"
#include <stdio.h>
#include <main.h>
#include <Drivers.hpp>
#include "gui/guiNav.h"
#include "gui/calCharts.h"
#include "gui/calResults.h"
#include <string.h>

/* POR ULTIMO: daqui para baixo, regravar o mesmo texto ou a mesma cor nao pede
 * desenho. Ver guiSame.h (bancada 2, 11/11/2026). */
#include "gui/guiSame.h"

system_t hmbl;
lv_obj_t * StatusBar;
lv_obj_t * lb_patient_data;
lv_obj_t * ic_dateTime;
lv_obj_t * ic_silent;
lv_obj_t * ic_battery;
lv_style_t mainPageStyle;
lv_style_t StatusStyle;
lv_style_t statePageStyle;
lv_style_t TitleStyle;
lv_style_t buttonStyle;
lv_timer_t *appTimer;

/* Os drivers de SpO2 e EtCO2 herdados do capnografo (SensorSpo2 na huart4,
 * SensorEtCO2 na huart7) sairam do build em 14/10/2026 (P-21). Eram inertes,
 * porque nenhuma das duas UARTs e inicializada e a HAL recusava o start(), mas
 * o de SpO2 apontava para a mesma UART4 do MAG e leria fora do vetor se alguem
 * o ligasse. O MAG fala por Core/Src/mag_uart.c. */
Rtc rtc(&hrtc);

static void appTask(lv_timer_t * timer);

static lv_obj_t * lb_alarm;
static lv_obj_t * lb_alarmMore;   /* "+N" das outras condicoes ativas (D-16) */
/* O que a faixa mostrava no ultimo leiaute do "+N" (D-16): refaz so quando
 * muda a mensagem ou a contagem. */
static const char * alarmUltimaMsg;
static uint32_t     alarmUltimasOutras = UINT32_MAX;
static lv_obj_t * lb_battPct;

lv_obj_t * appStatusPatientLabel(void) { return lb_patient_data; }
lv_obj_t * appStatusAlarmLabel(void)   { return lb_alarm; }
lv_obj_t * appStatusAlarmMoreLabel(void) { return lb_alarmMore; }
lv_obj_t * appStatusBellIcon(void)     { return ic_silent; }

static void silenceEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    alarmsSilence();
}

/**
 * Desenha o estado do alarme. Cor por prioridade e intermitencia conduzida
 * pelo motor, para que o visual e o som contem a mesma historia.
 */
static void alarmPasso(uint32_t dtMs);

/* O timer do LVGL pede 100 ms, mas so dispara quando o laco chega a ele: com o
 * laco preso (busca dos melhores minutos, CSV, abertura de exame), a volta
 * demora mais. Passar os 100 ms fixos esticava a pausa de 120 s (PEN-088).
 * O tempo real sai do tique do LVGL, que no alvo e o HAL_GetTick. */
static void alarmTask(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    static bool     temUltimo = false;
    static uint32_t ultimo;
    const uint32_t agora = lv_tick_get();
    const uint32_t dt = temUltimo ? lv_tick_diff(agora, ultimo) : ALARM_TICK_MS;
    ultimo    = agora;
    temUltimo = true;
    alarmPasso(dt);
}

static void alarmPasso(uint32_t dtMs)
{
    alarmsTick(dtMs);

    alarmPriority_t p = alarmsHighest();

    if(p == ALARM_PRIO_NONE) {
        lv_obj_add_flag(lb_alarm, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(lb_alarmMore, LV_OBJ_FLAG_HIDDEN);
        alarmUltimaMsg     = NULL;            /* o proximo alarme refaz o leiaute */
        alarmUltimasOutras = UINT32_MAX;
        lv_obj_remove_flag(ic_dateTime, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(ic_silent, ICON_BELL);
        lv_obj_set_style_text_color(ic_silent, COL_TEXT_SEC, 0);
        return;
    }

    /* O relogio sai de cena: a faixa precisa da largura e, durante um alarme,
     * a hora e a informacao menos util da barra. */
    lv_obj_add_flag(ic_dateTime, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(lb_alarm, LV_OBJ_FLAG_HIDDEN);
    /* Nunca NULL para o rotulo: lv_label_set_text(NULL) cai em LV_ASSERT, que
     * no MCU e while(1). Aqui p != NONE garante que ha mensagem, mas a garantia
     * mora noutro arquivo — e travar sem log por causa disso ja aconteceu. */
    const char * am = alarmsTopMessage();
    lv_label_set_text(lb_alarm, am ? am : "");

    /* "+N" ao lado da mensagem do mais grave (R16-19, decisao D-16 do Thiago,
     * 16/10/2026). A faixa mostra uma condicao so, a mais grave (no empate, a
     * primeira da tabela), e nada dizia que havia outras ativas. A contagem e
     * a do motor, que inclui a mostrada.
     *
     * Rotulo proprio, e nao o fim do texto da faixa: a mensagem mais longa
     * chega perto do sino, e as reticencias cortariam justamente a contagem.
     * Com "+N", a mensagem fica na largura do texto ate o limite que deixa a
     * contagem antes do sino: so a mensagem perde letras, nunca a contagem.
     * Sem "+N", a faixa e a de sempre. */
    {
        const uint32_t ativos = alarmsActiveCount();
        const uint32_t outras = (ativos > 1u) ? ativos - 1u : 0u;
        if(am != alarmUltimaMsg || outras != alarmUltimasOutras) {
            alarmUltimaMsg     = am;
            alarmUltimasOutras = outras;
            if(outras == 0u) {
                /* Sem outras: a faixa como sempre foi, na largura do texto. */
                lv_label_set_long_mode(lb_alarm, LV_LABEL_LONG_WRAP);
                lv_obj_set_size(lb_alarm, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                lv_obj_add_flag(lb_alarmMore, LV_OBJ_FLAG_HIDDEN);
            }
            else {
                /* 44 px para o "+N": o espaco e um "+12". */
                int32_t limite = lv_obj_get_x(ic_silent) - 12 - lv_obj_get_x(lb_alarm) - 44;
                if(limite < 120) limite = 120;      /* barra ainda sem leiaute */
                lv_point_t tam;
                lv_text_get_size(&tam, am ? am : "", &lv_font_tt_20, 0, 0, LV_COORD_MAX,
                                 LV_TEXT_FLAG_NONE);
                /* Altura de UMA linha: com a altura livre o LVGL 9 quebra a
                 * linha em vez de por reticencias, e a faixa saia em duas
                 * linhas, por cima da borda da barra (16/10/2026, medido). */
                lv_label_set_long_mode(lb_alarm, LV_LABEL_LONG_DOT);
                lv_obj_set_size(lb_alarm, (tam.x < limite) ? tam.x : limite,
                                lv_font_get_line_height(&lv_font_tt_20));
                lv_label_set_text_fmt(lb_alarmMore, "+%u", (unsigned)outras);
                lv_obj_align_to(lb_alarmMore, lb_alarm, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
                lv_obj_remove_flag(lb_alarmMore, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }

    lv_color_t c = (p == ALARM_PRIO_HIGH)   ? COL_ALARM
                 : (p == ALARM_PRIO_MEDIUM) ? COL_WARN
                                            : COL_ACCENT_2;
    /* Baixa fica acesa; media e alta piscam em taxas distintas, para que o
     * nivel seja reconhecivel sem ler o texto. Apaga para COL_TEXT_TER e nao
     * para o fundo: texto que some por completo e ilegivel em movimento. */
    lv_obj_set_style_text_color(lb_alarm, alarmsFlashOn() ? c : COL_TEXT_TER, 0);
    lv_obj_set_style_text_color(lb_alarmMore, alarmsFlashOn() ? c : COL_TEXT_TER, 0);

    /* Sino cortado enquanto o audio esta pausado, como nos monitores: diz que
     * o som esta em pausa sem esconder que o alarme continua. */
    lv_label_set_text(ic_silent, alarmsAudioPaused() ? ICON_BLOCK : ICON_BELL);
    lv_obj_set_style_text_color(ic_silent, c, 0);
}


/* Um disparo do timer do alarme, como o LVGL o faria: para a bateria conferir o
 * que a barra pede para desenhar a cada 100 ms (bancada 2, 11/11/2026). */
void appAlarmTaskForTest(void) { alarmPasso(ALARM_TICK_MS); }
void appAlarmTaskRealForTest(void) { alarmTask(NULL); }

/* A identificacao do paciente na barra de status. Sai de appTask para ter um
 * gancho de teste: a bateria nao roda o timer de 1 s. */
static void statusPatientRefresh(void)
{
    /* Quem esta sendo medido, e em que pe esta.
     *
     * Repete o que o cabecalho da monitoracao ja diz, e de proposito: aquele
     * cabecalho some quando se abre ajustes ou a lista de exames, e e
     * exatamente ai que o operador precisa lembrar que ha exame correndo. */
    const char * who = hmbl.patient.name[0] ? hmbl.patient.name
                                             : TXT(STR_NO_PATIENT);
    const bool gravando  = (examFlowState() == EXAM_RECORDING);

    /* CEDE ESPACO AO ALARME, em vez de disputar o mesmo pixel.
     *
     * A faixa de alarme comeca em x=200 e cresce para a direita; este
     * rotulo comeca em x=12 e crescia sem limite. Com "Demo Ventilador -
     * gravando" e a calibracao vencida ao mesmo tempo, os dois textos
     * ficaram um por cima do outro e nenhum dos dois se lia -- reportado por
     * uso em 21/08/2026, com foto.
     *
     * Durante alarme, sobra so o essencial: que HA exame correndo. O nome
     * some porque o alarme e informacao de seguranca e o nome nao e, e
     * porque a IEC 60601-1-8 pede o sinalizador visivel independentemente do
     * que o operador esteja olhando. Sem alarme o rotulo volta inteiro.
     *
     * A largura fixa vale para os DOIS casos: nome longo de paciente
     * atravessaria o relogio do centro mesmo sem alarme nenhum. */
    const bool comAlarme = (alarmsHighest() != ALARM_PRIO_NONE);
    const int32_t largura = comAlarme ? 170 : 288;

    lv_obj_set_width(lb_patient_data, largura);

    /* O NOME UMA VEZ SO POR TELA (Thiago, 08/12/2026, no kit: "aparece 3
     * vezes o nome nessa tela, acho que e muito").
     *
     * A monitoracao ja tira este rotulo da barra (guiRegisterChrome). O
     * grafico ampliado e o resultado dizem de quem e o exame no rodape e no
     * cabecalho, entao aqui:
     *  - gravando, com o grafico do exame que esta gravando na frente: so
     *    "gravando";
     *  - gravando, com OUTRO exame na frente (resultado ou grafico de um
     *    exame salvo): o nome fica, encurtado -- e ele que diz que o exame
     *    aberto nao e o que esta correndo;
     *  - sem gravar, no resultado e no grafico: nada, a tela ja identifica.
     * Nas outras telas (ajustes, lista de exames) o nome fica, que e onde o
     * comentario de cima diz que ele faz falta. */
    lv_obj_t * const pagina = guiCurrentPage();
    const bool naTelaDoExame = (pagina != NULL)
        && (pagina == wd_calResultsPage || pagina == wd_calChartsPage);
    const bool graficoAoVivo = (pagina != NULL) && (pagina == wd_calChartsPage)
        && calChartsViewIsLive();
    const bool semNome = comAlarme || (gravando ? graficoAoVivo : naTelaDoExame);

    /* Encurta o NOME e preserva o "  -  gravando": com LONG_DOT o corte
     * caia no fim, que e justamente o estado (nome de 49 letras, 08/12). */
    /* Roda a cada segundo, e encurtar mede o texto uma vez por letra tirada:
     * so refaz quando alguma entrada muda. O ponteiro do STR_RECORDING muda com
     * o idioma, entao a troca de idioma tambem refaz. */
    static char          cacheWho[sizeof(hmbl.patient.name)];
    static const char *  cacheRec;
    static int32_t       cacheLargura = -1;
    static bool          cacheGravando, cacheSemNome;
    if(cacheLargura == largura && cacheGravando == gravando && cacheSemNome == semNome
       && cacheRec == TXT(STR_RECORDING) && strcmp(cacheWho, who) == 0) return;
    lv_snprintf(cacheWho, sizeof(cacheWho), "%s", who);
    cacheRec = TXT(STR_RECORDING);
    cacheLargura = largura;
    cacheGravando = gravando;
    cacheSemNome = semNome;

    char txt[sizeof(hmbl.patient.name) + 40];
    if(gravando) {
        if(semNome) {
            lv_snprintf(txt, sizeof(txt), "%s", TXT(STR_RECORDING));
        }
        else {
            char sufixo[40];
            lv_snprintf(sufixo, sizeof(sufixo), "  -  %s", TXT(STR_RECORDING));
            guiFitTail(txt, sizeof(txt), who, sufixo, &lv_font_tt_20, largura);
        }
        lv_obj_set_style_text_color(lb_patient_data, COL_ACCENT, 0);
    }
    else {
        if(semNome) txt[0] = '\0';
        else        guiFitTail(txt, sizeof(txt), who, "", &lv_font_tt_20, largura);
        lv_obj_set_style_text_color(lb_patient_data, COL_TEXT_TER, 0);
    }
    lv_label_set_text(lb_patient_data, txt);   /* guiLabelSetText: so redesenha se mudou */
}

void appStatusPatientRefreshForTest(void) { statusPatientRefresh(); }

void appTask(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    static struct tm localTime;

    char timeStr[48] = {0};
    /* So a DATA aqui: a hora passou a sair do appFormatClock(), que conhece o
     * ajuste de 12/24 h. Deixar %H:%M:%S nestes formatos era o que fazia a
     * escolha do operador nao chegar ao relogio. */
    const char * dateFormat[] =
        {
            "  %d-%m-%Y  ",
            "  %Y-%m-%d  ",
            "  %Y-%d-%m  ",
        };
    /* O indice vem de um AJUSTE PERSISTIDO. O settingsStore recusa bloco com
     * dateFormat >= __NUM_DATA_F__, entao o valor esta na faixa do ENUM — mas
     * nada garantia que o enum e esta tabela tivessem o mesmo tamanho. Bastava
     * alguem acrescentar um quarto formato ao enum para o ajuste 3 ser aceito e
     * lido daqui como ponteiro fora do vetor, que o strftime seguiria. Agora
     * isso e erro de compilacao. */
    static_assert(sizeof(dateFormat) / sizeof(dateFormat[0]) == __NUM_DATA_F__,
                  "a tabela de formatos e o enum dateFormat_t divergiram");


    localTime = rtc.get_time();

    /* O 2 que estava aqui era o comprimento do icone EM BYTES, escrito a mao.
     *
     * ICON_CLOCK e "\u0105", que em UTF-8 ocupa dois bytes — o numero batia por
     * coincidencia. Trocar o icone por um de outra faixa Unicode (tres bytes,
     * ou um ASCII de um) faria o strftime comecar no meio da sequencia e
     * escrever por cima dela: sai um glifo quebrado na barra superior, sem erro
     * de compilacao e sem travar.
     *
     * snprintf devolve quanto ESCREVERIA; limitado ao que coube, ele vira o
     * deslocamento certo seja qual for o icone. */
    int plen = snprintf(timeStr, sizeof(timeStr), "%s ", ICON_CLOCK);
    if(plen < 0 || (size_t)plen >= sizeof(timeStr)) plen = 0;

    size_t dlen = strftime(&timeStr[plen], sizeof(timeStr) - (size_t)plen,
                           dateFormat[hmbl.settings.general.dateFormat], &localTime);
    appFormatClock(&localTime, &timeStr[(size_t)plen + dlen],
                   sizeof(timeStr) - (size_t)plen - dlen, true);
    lv_label_set_text(ic_dateTime, timeStr);

    statusPatientRefresh();

    BatteryStats();

    /* SEM MEDIDOR, NAO SE INVENTA NUMERO.
     *
     * No kit de avaliacao nao ha BQ27441. Ate 29/08/2026 a barra mostrava o
     * icone de CARREGANDO com "--%" ao lado -- porque `current` vinha de
     * memoria nao inicializada e calhava de ser positivo, e a porcentagem so
     * era escrita no ramo de baixo. Depois de corrigir a leitura, tudo viraria
     * zero e a barra passaria a anunciar "0%" com icone de bateria critica:
     * emergencia inventada num aparelho que nem bateria tem.
     *
     * Entao: sem medidor, "--%" e o icone escondido. Nao ha icone de "sem
     * bateria" na fonte, e esconder diz a verdade melhor do que qualquer um
     * dos cinco que existem. */
    if(!hmbl.batt.valido)
    {
        lv_label_set_text(lb_battPct, "--%");
        lv_obj_add_flag(ic_battery, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_clear_flag(ic_battery, LV_OBJ_FLAG_HIDDEN);

        /* Porcentagem ao lado do icone: quatro niveis de bateria nao dizem se
         * ha quinze minutos ou duas horas de exame pela frente, e exame de
         * calorimetria dura de trinta minutos a uma hora.
         *
         * Fora do if de carregamento de proposito: antes ela so era atualizada
         * quando NAO estava carregando, entao durante a carga o numero
         * congelava no ultimo valor -- ou no "--%" do arranque, que foi o que
         * apareceu na primeira gravacao. */
        lv_label_set_text_fmt(lb_battPct, "%u%%", (unsigned)hmbl.batt.soc);

        if(hmbl.batt.current > 0)
            lv_label_set_text(ic_battery, ICON_BAT_CHARGE);
        else if(hmbl.batt.soc >= 80)
            lv_label_set_text(ic_battery, ICON_BAT4);
        else if(hmbl.batt.soc < 20)
            lv_label_set_text(ic_battery, ICON_BAT1);
        else if(hmbl.batt.soc < 50)
            lv_label_set_text(ic_battery, ICON_BAT2);
        else
            lv_label_set_text(ic_battery, ICON_BAT3);
    }
}


/**
 * @brief Initializes the main application.
 *
 * This function initializes LVGL, sets up the display driver,
 * creates the status bar and main page, and initializes the Splash Screen.
 */
void appInit()
{
    // Set styles for main page and status bar
    /* FUNDO OPACO, e nao transparente.
     *
     * Com LV_OPA_0 a pagina nao pintava nada e o que aparecia era o fundo da
     * TELA, que vem do tema embutido da LVGL. Resultado medido em 10/09/2026:
     * "08-gerais" e "16-abertura" tinham fundo #101418 nos TRES temas -- no
     * claro, com rotulos escuros por cima, o rotulo "Idioma" ficava em 1,75:1.
     *
     * Ninguem sobrepunha isto porque as telas sobrepoem a COR (bg_color) e nao
     * a OPACIDADE: cor sem opacidade nao pinta. Era o achado BAIXO 7 da
     * auditoria de 09/09, inerte no escuro e bloqueador no claro.
     *
     * Efeito colateral CONHECIDO e desejado: no ardosia essas duas telas
     * deixam de ser #101418 e passam a ser #080c10, igual a todas as outras.
     * A diferenca existia e ninguem tinha notado. */
    lv_style_init(&mainPageStyle);
    lv_style_set_bg_opa(&mainPageStyle, LV_OPA_COVER);
    lv_style_set_bg_color(&mainPageStyle, COL_BG_APP);
    lv_style_set_border_opa(&mainPageStyle, LV_OPA_0);

    lv_style_init(&StatusStyle);
    lv_style_set_border_opa(&StatusStyle, LV_OPA_0);
    /* Era 0x202020, um cinza do capnografo fora da paleta que destoava de
     * todas as telas novas. COL_BG_SURFACE fica um degrau acima do fundo da
     * aplicacao, que separa a barra do conteudo sem precisar de borda. */
    lv_style_set_bg_color(&StatusStyle, COL_BG_SURFACE);
    lv_style_set_radius(&StatusStyle, 0);

    /* AS TRES CORES CRUAS ABAIXO NAO SAO PROBLEMA DE TEMA, ao contrario do que
     * parece — e eu afirmei o contrario antes de conferir.
     *
     * Elas sao herdadas do capnografo e estao FORA da paleta, mas nenhuma
     * chega a pintar pixel: estilo local vence add_style, e as telas que ainda
     * carregam estes estilos sobrepoem tudo.
     *
     *   TitleStyle  e buttonStyle  -> so a tela geral usa, e o applyMdiTheme()
     *                                 dela sobrepoe (general.c:96 explica).
     *   mainPageStyle              -> tambem no splash, que sobrepoe o fundo
     *                                 com COL_BG_APP (splash.c:200).
     *   statePageStyle             -> NUNCA e aplicado a coisa nenhuma.
     *
     * Entao converte-las para token seria trocar valor que ninguem le. Ficam
     * como estao, e somem quando a tela geral for refeita no padrao das demais.
     *
     * O StatusStyle acima e o oposto: usa COL_BG_SURFACE e PINTA de verdade, a
     * barra de status. Por isso ele acompanha o tema e estas tres nao. */
    lv_style_init(&TitleStyle);
    lv_style_set_text_color(&TitleStyle, lv_color_hex(0x03A7DE));

    lv_style_init(&buttonStyle);
    lv_style_set_bg_color(&buttonStyle, lv_color_hex(0x393939));
    lv_style_set_radius(&buttonStyle, 4);

    lv_style_init(&statePageStyle);
    lv_style_set_bg_color(&statePageStyle, lv_color_hex(0x16272C));
    lv_style_set_border_opa(&statePageStyle, LV_OPA_0);
    lv_style_set_radius(&statePageStyle, 4);

    // Create and configure status bar
    StatusBar = lv_obj_create(lv_screen_active());
    lv_obj_set_size(StatusBar, 800, 40);
    lv_obj_align(StatusBar, LV_ALIGN_TOP_MID, 0, 00);
    lv_obj_remove_flag(StatusBar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_style(StatusBar, &StatusStyle, 0);

    /* A esquerda diz de QUEM e a medida e se ela esta sendo gravada.
     *
     * O campo existia vazio desde o capnografo. Vale preencher justamente
     * porque a barra e o unico elemento visivel em todas as telas: consultando
     * uma configuracao no meio de um exame, e aqui que se ve que a gravacao
     * continua correndo. */
    lb_patient_data = lv_label_create(StatusBar);
    lv_obj_set_style_text_font(lb_patient_data, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_patient_data, COL_TEXT_TER, 0);
    lv_obj_align(lb_patient_data, LV_ALIGN_LEFT_MID, 12, 0);
    /* Largura fixa com reticencias: sem isto o rotulo cresce com o nome do
     * paciente e vai por cima do relogio, e por cima da faixa de alarme. A
     * largura efetiva e reajustada a cada quadro em appTask(). */
    lv_obj_set_width(lb_patient_data, 288);
    /* Uma linha: com altura automatica o LONG_DOT QUEBRA em vez de cortar, e a
     * segunda linha saia cortada pela barra (nome de 49 letras, kit, 08/12).
     * O texto ja vem encurtado por guiFitTail; isto e a rede de baixo. */
    lv_obj_set_height(lb_patient_data, lv_font_get_line_height(&lv_font_tt_20));
    lv_label_set_long_mode(lb_patient_data, LV_LABEL_LONG_DOT);
    lv_label_set_text(lb_patient_data, TXT(STR_NO_PATIENT));

    ic_dateTime = lv_label_create(StatusBar);
    lv_obj_align(ic_dateTime, LV_ALIGN_CENTER, 10, 0);
    //lv_label_set_size(ic_dateTime, 20);
    lv_label_set_text(ic_dateTime, ICON_CLOCK "" );

    ic_silent = lv_label_create(StatusBar);
    lv_obj_set_style_text_color(ic_silent, COL_TEXT_SEC, 0);
    lv_obj_align(ic_silent, LV_ALIGN_RIGHT_MID, -96, 0);
    //lv_label_set_size(ic_silent, 24);
    lv_label_set_text(ic_silent, ICON_BELL);

    /* Faixa de alarme na StatusBar, e nao em cada tela: a IEC 60601-1-8 exige
     * que o sinalizador esteja visivel independentemente do que o operador
     * esteja olhando, e a StatusBar e o unico elemento que o guiShowPage nunca
     * esconde. Fica sobre o relogio, que e o que menos importa durante um
     * alarme. */
    lb_alarm = lv_label_create(StatusBar);
    lv_obj_align(lb_alarm, LV_ALIGN_LEFT_MID, 200, 0);
    lv_obj_set_style_text_font(lb_alarm, &lv_font_tt_20, 0);
    lv_label_set_text(lb_alarm, "");
    lv_obj_add_flag(lb_alarm, LV_OBJ_FLAG_HIDDEN);

    /* O "+N" da faixa (D-16): ver alarmTask. */
    lb_alarmMore = lv_label_create(StatusBar);
    lv_obj_set_style_text_font(lb_alarmMore, &lv_font_tt_20, 0);
    lv_label_set_text(lb_alarmMore, "");
    lv_obj_add_flag(lb_alarmMore, LV_OBJ_FLAG_HIDDEN);

    lb_battPct = lv_label_create(StatusBar);
    lv_obj_set_style_text_font(lb_battPct, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_battPct, COL_TEXT_TER, 0);
    lv_obj_align(lb_battPct, LV_ALIGN_RIGHT_MID, -40, 0);
    lv_label_set_text(lb_battPct, "--%");

    ic_battery = lv_label_create(StatusBar);
    lv_obj_set_style_text_color(ic_battery, COL_TEXT_SEC, 0);
    lv_obj_align(ic_battery, LV_ALIGN_RIGHT_MID, -12, 0);
    lv_label_set_text(ic_battery, ICON_BAT2);


    /* O sino silencia. Ja estava desenhado na barra sem fazer nada — agora e o
     * comando de pausa de audio que a norma pede, com retorno automatico. */
    lv_obj_add_flag(ic_silent, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(ic_silent, 12);
    lv_obj_add_event_cb(ic_silent, silenceEvent, LV_EVENT_CLICKED, NULL);

    alarmsInit();
    /* No alvo o sensorsInit vem antes daqui, e o alarmsInit acaba de apagar a
     * condicao que ele levantou. Antes do primeiro quadro nao ha nada que
     * sustente dizer que o sensor responde (AUD-CORE-APP-043). */
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, !sensorsLinkUp());
    /* O pisca da prioridade alta tem meio periodo de 250 ms e o pulso sonoro dura
     * 150 ms, e o appTimer de 1 s nao serve para conduzir nenhum dos dois. Com
     * este tique cada fase oscila um tique em torno do valor do projeto, e a
     * media e a dele (AUD-CORE-APP-019). */
    lv_timer_create(alarmTask, ALARM_TICK_MS, NULL);

    // Initialize Splash Screen
    SplashInit();
    PowerInit();
    appTimer = lv_timer_create(appTask, 1000, NULL);
}


/* silent() saiu em 04/09/2026. Era a versao antiga do sino, sem chamador desde
 * que o toque passou a ir para silenceEvent() -> alarmsSilence(). Ficava
 * exportada em app.h e alternava um mudo SEM PRAZO: quem a religasse a um botao
 * reintroduzia o silencio perpetuo que a IEC 60601-1-8 nao permite.
 *
 * O sino continua onde estava. Quem manda nele e a maquina canonica, e o icone
 * ja le alarmsAudioPaused(). */


void PowerDown()
{
	//lv_timer_pause(appTimer);
    // TODO
}

bool updateDateTime(const struct tm * t)
{
    if(!t) return false;

    /* Copia porque set_time recebe referencia const mas o stub do simulador
     * chama mktime, que normaliza a struct — passar o original deixaria a tela
     * e o relogio discordando sobre o que foi gravado. */
    struct tm copy = *t;
    return rtc.set_time(copy);
}

void appGetDateTime(struct tm * out)
{
    if(out) *out = rtc.get_time();
}

/* ---------------------------------------------------------------------------
 * Fonte de tempo da aplicacao
 *
 * O RTC guarda hora LOCAL — e o que o operador digita na tela de ajustes. O
 * epoch gravado no exame e UTC. Sem guardar o deslocamento entre os dois nao ha
 * informacao suficiente para reconstruir um do outro, entao ele mora aqui.
 *
 * CONFIGURACAO TEMPORARIA. -180 (UTC-3) esta fixo porque ainda nao existe tela
 * de fuso; e um valor de partida, nao regra do produto. Quando a tela existir,
 * appSetUtcOffsetMin() passa a ser chamada por ela e o formato do exame NAO
 * muda — foi para isso que o offset ficou separado do arquivo.
 * ------------------------------------------------------------------------- */

#define APP_UTC_OFFSET_MIN_DEFAULT  (-180)   /* UTC-3 */

/** Convencao de sinal: hora local = UTC + offset. UTC-3 => -180. */
static int16_t utcOffsetMin = APP_UTC_OFFSET_MIN_DEFAULT;

int16_t appUtcOffsetMin(void)
{
    return utcOffsetMin;
}

bool appSetUtcOffsetMin(int16_t minutes)
{
    /* Faixa dos fusos que existem: UTC-12 a UTC+14. */
    if(minutes < -720 || minutes > 840) return false;
    utcOffsetMin = minutes;
    return true;
}

bool appLocalTimeFromEpoch(uint32_t epoch, struct tm * out)
{
    if(!out) return false;

    memset(out, 0, sizeof(*out));
    if(epoch == 0u) return false;   /* "sem hora valida", nao meia-noite de 1970 */

    /* Em 64 bits pelo mesmo motivo do appNowEpoch(): a checagem de faixa tem de
     * acontecer antes de qualquer truncamento. Offset positivo perto do teto e
     * offset negativo perto do zero sao os dois lados que estouram. */
    int64_t local = (int64_t)epoch + (int64_t)utcOffsetMin * 60;
    if(local < 0 || local > (int64_t)UINT32_MAX) return false;

    civilFromEpoch((uint32_t)local, out);
    return true;
}

void appFormatClock(const struct tm * t, char * out, uint32_t n, bool withSeconds)
{
    if(!out || n == 0) return;
    if(!t) { out[0] = '\0'; return; }

    int h = t->tm_hour;

    if(hmbl.settings.general.hourFormat == HH_24) {
        if(withSeconds) snprintf(out, n, "%02d:%02d:%02d", h, t->tm_min, t->tm_sec);
        else            snprintf(out, n, "%02d:%02d", h, t->tm_min);
        return;
    }

    /* 12 h. Meia-noite e "12 AM" e meio-dia e "12 PM" — o resto do zero a onze
     * mapeia direto. Sem zero a esquerda na hora, que e a convencao do formato. */
    const char * suffix = (h < 12) ? "AM" : "PM";
    int h12 = h % 12;
    if(h12 == 0) h12 = 12;

    if(withSeconds) snprintf(out, n, "%d:%02d:%02d %s", h12, t->tm_min, t->tm_sec, suffix);
    else            snprintf(out, n, "%d:%02d %s", h12, t->tm_min, suffix);
}

uint32_t appNowEpoch(void)
{
    struct tm t = rtc.get_time();

    uint32_t local;
    /* O LSE em falha deixa a struct zerada (ano 1900) e civilToEpoch
     * recusa. Devolver 0 e dizer "sem hora valida"; devolver um numero aqui
     * seria o mesmo 0xFFFFFFFF de antes, por outra porta. */
    if(!civilToEpoch(&t, &local)) return 0;

    /* Ano antes de 2026 tambem e "sem hora" (R16-11, decisao D-15). O RTC que
     * perde o dominio de backup recomeca do valor de reset, 01/01/2000; a
     * struct zerada acima so sai com o LSE em falha. Esse dia existe no
     * calendario, civilToEpoch() o aceita, e ate 16/10/2026 o exame saia
     * datado de 2000. */
    if(t.tm_year + 1900 < APP_CLOCK_YEAR_MIN) return 0;

    /* Em 64 bits para que a checagem de faixa aconteça ANTES de qualquer
     * truncamento — em uint32_t o estouro ja teria acontecido quando fosse
     * testado. */
    int64_t utc = (int64_t)local - (int64_t)utcOffsetMin * 60;
    if(utc < 0 || utc > (int64_t)UINT32_MAX) return 0;

    return (uint32_t)utc;
}

extern "C"
{
/**
 * @brief  The application entry point.
 * @retval int
 */
void main_app(void)
{
	hmbl.powerOn = true;

#ifndef QT_SIM
	// Energiza a linha de alimentação do display e periféricos (PRH_EN e LTDC_EN)
	HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(LTDC_EN_GPIO_Port, LTDC_EN_Pin, GPIO_PIN_SET);
#endif

    /* O TEMA EMBUTIDO DA LVGL TAMBEM TEM DE SEGUIR O NOSSO.
     *
     * A lv_display_create() aplica o lv_theme_default sozinha, com
     * LV_THEME_DEFAULT_DARK do lv_conf.h -- um valor de COMPILACAO, que nao
     * sabe nada da nossa tabela. Todo widget que define fonte mas NAO define
     * cor herda a tinta desse tema. No escuro isso acerta por acidente; no
     * tema claro fica branco sobre branco.
     *
     * Medido em 10/09/2026, nas 35 telas capturadas com HM_BL_THEME=claro:
     * 33 delas tinham texto herdado ilegivel -- o relogio da barra em 1,12:1 e
     * os cinco botoes da tela de ajustes em 1,07:1. O proprio comentario do
     * LV_THEME_DEFAULT_DARK ja registrava o sintoma desde a migracao ("no modo
     * claro a interface fica branco sobre branco"), e a solucao de entao foi
     * fixar o modo escuro. Com tres temas isso deixou de servir.
     *
     * ANTES do appInit(): e ele que cria a StatusBar e as telas, e o tema so
     * vale para o que for construido depois.
     *
     * As cores primaria e secundaria vem dos tokens, e nao mais do azul e do
     * vermelho de fabrica da LVGL. */
    /* O TEMA GRAVADO TEM DE SER RESOLVIDO AQUI, e nao no SplashInit().
     *
     * themeInstallLvgl() e o appInit() -- tema da LVGL, estilo dos botoes,
     * StatusStyle, mainPageStyle -- leem o tema ATIVO no momento em que rodam.
     * O settingsStoreLoad() completo so roda depois, dentro do SplashInit(), e
     * ate a auditoria de 10/09/2026 era ele quem chamava themeSet(): tudo isso
     * ficava resolvido no ardosia e so as telas montadas depois pegavam o tema
     * salvo. Com "claro" gravado, a tela de configuracoes saia com os cinco
     * botoes em contraste 1,00:1. As capturas nao pegaram porque o HM_BL_THEME
     * chama themeSet() antes do main_app() -- caminho que a producao nunca toma.
     *
     * Tem de ser ANTES do themeInstallLvgl(), e nao mover este para depois: o
     * lv_display_set_theme() so re-tematiza a tela ativa enquanto ela nao tem
     * filhos. */
    {
        uint8_t salvo;
        if(settingsStorePeekTheme(&salvo)) themeSet((themeId_t)salvo);
    }
    themeInstallLvgl(lv_display_get_default());

    appInit();

    /* Tolerancia de escorregao do dedo. Ver TOUCH_SCROLL_LIMIT em mdiTheme.h.
     *
     * Aqui, e nao no arranque de cada plataforma: o indev ja existe quando
     * main_app() roda (main.c:305 no firmware, lvglsimulator.cpp:5105 no
     * simulador) e este e o unico ponto que as DUAS plataformas atravessam.
     * Varrer a lista dispensa saber quantos indev existem. */
    for(lv_indev_t * d = lv_indev_get_next(NULL); d; d = lv_indev_get_next(d)) {
        if(lv_indev_get_type(d) == LV_INDEV_TYPE_POINTER) {
            lv_indev_set_scroll_limit(d, TOUCH_SCROLL_LIMIT);
        }
    }

#ifndef QT_SIM
    HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
    __HAL_TIM_MOE_ENABLE(&htim15);
    TIM15->CCR1 = 800;
    TIM3->CCR2 = 200;

/* Esta chamada ficou desligada durante a depuracao da migracao para o LVGL 9,
 * para descartar travamento por periferico. Ficou provado que nao era a causa
 * (o travamento era o motor de fontes TrueType nao inicializado), entao voltou
 * ao normal. Ate 14/10/2026 vinha junto o start() dos dois drivers antigos de
 * UART, que sairam do build (ver o topo deste arquivo).
 *
 * Se algum dia o boot voltar a travar sem HardFault, desligar isto de novo
 * separa "problema de periferico" de "problema de interface" numa gravacao so:
 * e a unica chamada de I2C do arranque. */
#define ENABLE_PERIPHERALS_ON_BOOT 1

#if ENABLE_PERIPHERALS_ON_BOOT
    initPowerManager();
#endif
#endif
}
}


static uint8_t s_backlight;

#if !defined(QT_SIM) && defined(HM_BL_BOARD_DK2)
/* Do BSP do kit (stm32u5g9j_discovery_lcd.h), declarado aqui para o app.cpp nao
 * depender do include path do BSP. */
extern "C" int32_t BSP_LCD_SetBrightness(uint32_t Instance, uint32_t Brightness);
#endif

void backlightApply(uint8_t pct)
{
    if(pct < BACKLIGHT_MIN) pct = BACKLIGHT_MIN;
    if(pct > 100u)          pct = 100u;
    s_backlight = pct;
#if defined(QT_SIM)
    /* nao ha painel: o valor fica para a bateria */
#elif defined(HM_BL_BOARD_DK2)
    (void)BSP_LCD_SetBrightness(0, pct);
#else
    TIM15->CCR1 = (uint32_t)pct * 10u;   /* periodo de 1000 (board_shim.c) */
#endif
}

uint8_t backlightApplied(void) { return s_backlight; }

void beep(bool en)
{
#if defined(QT_SIM)
    (void)en;   /* nao ha periferico no simulador */

#elif defined(HM_BL_BOARD_DK2)
    /* NO KIT DE DESENVOLVIMENTO, O TIM3 E O RETROILUMINADOR DO LCD.
     *
     * ⚠ CORRECAO DE 27/08/2026, e a honestidade importa aqui: eu escrevi que
     * isto APAGAVA A TELA. NAO APAGAVA. Uma revisao independente derrubou o
     * diagnostico, e ela estava certa.
     *
     * O que eu tinha afirmado: "HAL_TIM_PWM_Stop chama __HAL_TIM_DISABLE
     * INCONDICIONALMENTE, entao parar o canal 2 para o contador inteiro e leva
     * o canal 4 junto". A CHAMADA e incondicional; A MACRO NAO E. Ela testa o
     * CCER e so limpa o CEN se TODOS os canais estiverem desligados -- e o
     * canal 4, que o BSP inicia para o retroiluminador, fica ligado. Eu li a
     * chamada e nao li a macro.
     *
     * O defeito real da tela apagada era outro, e estava no main.c: a semeadura
     * dos exames rodava antes de o splash montar as telas e travava num
     * LV_ASSERT_NULL.
     *
     * ENTAO POR QUE ESTE GUARDA FICA? Porque compartilhar o TIM3 entre o buzzer
     * e a luz do painel continua sendo uma ma ideia, ainda que hoje nao quebre:
     * qualquer mudanca de periodo ou de prescaler para gerar um tom mexeria no
     * PWM do retroiluminador. E o kit nao tem buzzer, entao nao ha nada a
     * perder. E precaucao consciente, e nao mais a correcao de um defeito.
     *
     * No kit STM32U5G9J-DK2 o BSP da ST usa o TIM3 canal 4 (pino PE6) para o
     * PWM do retroiluminador -- LCD_TIMx em stm32u5g9j_discovery_lcd.h. O
     * buzzer do produto usa o MESMO TIM3, no canal 2.
     *
     * E o HAL_TIM_PWM_Stop da HAL do U5 chama __HAL_TIM_DISABLE(htim)
     * INCONDICIONALMENTE -- ele nao verifica se ainda ha outro canal ativo.
     * Parar o canal 2 para o CONTADOR INTEIRO, e com ele o canal 4.
     *
     * O splash chama beep(true) no primeiro tique e beep(false) no seguinte.
     * Resultado no aparelho: o retroiluminador acendia e morria em
     * milissegundos, antes de qualquer um ver a tela. O sintoma era "gravou e a
     * tela nao acende", e o firmware estava vivo o tempo todo, desenhando no
     * escuro.
     *
     * O kit nao tem buzzer, entao nao ha o que emitir aqui. Nao mexer no TIM3 e
     * a resposta certa, e nao um remendo.
     *
     * ⚠ ESTE GUARDA E POR PLACA, NAO POR MICROCONTROLADOR. A placa do produto
     * tambem sera STM32U5, e la o TIM3 seria o buzzer. Quem criar o projeto da
     * placa definitiva NAO deve definir HM_BL_BOARD_DK2.
     *
     * ⚠ ISTO NAO E O ALARME (AUD-CORE-APP-024). So o splash chama beep(). O motor
     * de alarmes usa audioPulseOn/Off, e audioSetBackend nao tem chamador: um
     * bipe de arranque na placa nao prova que o alarme toca. */
    (void)en;

#else
    if(en)
    {
        HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    }
    else {
        HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
    }
#endif
}
