#include "lvglsimulator.h"
#include "exames_usb.h"
#include <mainwindow.h>
#include <QApplication>
#include <QTemporaryDir>
#include <QTouchEvent>
#include <QPointingDevice>
#include <QLayout>

#include <app.h>
#include "mag.h"
#include "magRx.h"
#include "magProto.h"
#include "magSensor.h"
#include <civilTime.h>
#include <Rtc/Rtc.hpp>
#include <perf_measure.h>
#include <calStore.h>
#include <crc32.h>

#include <cmath>

/* ---------------------------------------------------------------------------
 * Captura de telas (opt-in)
 *
 * Com HM_BL_SHOTS apontando para um diretorio, o simulador percorre as telas,
 * salva o framebuffer de cada uma em PNG 800x480 e encerra:
 *
 *     HM_BL_SHOTS=C:/dev/shots ./QtLvgl.exe
 *
 * Sao os pixels exatos que o LVGL desenhou, sem moldura de janela nem
 * reescala. Sem a variavel definida, nada disto roda.
 * ------------------------------------------------------------------------- */
#include <gui/calHome.h>
#include <gui/general.h>
#include <gui/calorimeter.h>
#include <gui/guiNav.h>
#include <gui/testFlow.h>
#include <gui/examList.h>
#include <gui/calSettings.h>
#include <gui/calCharts.h>
#include <gui/calService.h>
#include <gui/calAlarms.h>
#include <gui/calCalib.h>
#include <gui/calLicenses.h>
#include <gui/calResults.h>
#include <gui/nitroPanel.h>
#include <examResults.h>
#include <gui/calPatients.h>
#include <patientArchive.h>
#include <gui/general.h>
#include <calibration.h>
#include <predicted.h>
#include <gui/splash.h>
#include <alarms.h>
#include <i18n.h>
#include <settingsStore.h>
#include <alarmStore.h>
#include <examFlow.h>
#include <examDaily.h>
/* O rasterizador de fontes, para os casos do R-9. O cabecalho e de C e define
 * _COMPARE, que a biblioteca do compilador tambem define: guarda-se a macro de
 * fora e devolve-se depois, para o resto deste arquivo nao mudar de sentido. */
#pragma push_macro("_COMPARE")
#undef _COMPARE
#include <gl_true_type.h>
#pragma pop_macro("_COMPARE")
/* A matriz de botoes guarda a area calculada de cada tecla. O caso do alvo das
 * teclas (RS-IHM-06, 14/10/2026) le dali, em vez de refazer a conta do layout. */
#include "widgets/buttonmatrix/lv_buttonmatrix_private.h"
/* LV_INV_BUF_SIZE: quantas areas cabem num quadro (casos da bancada 2). */
#include "display/lv_display_private.h"
#include "misc/lv_timer_private.h"
#include <vector>
#include <algorithm>
/* TOUCH_MIN: a varredura de alvo minimo cobra a mesma medida que as telas usam,
 * e nao um numero repetido aqui. */
#include <gui/mdiTheme.h>
#include <examStore.h>
#include <substrates.h>
#include <gui/calCharts.h>
#include <alarms.h>
#include <audio.h>
#include <sensors.h>
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QThread>
#include <QStringList>
#include <QCoreApplication>

extern void simulateSensorsStart();
extern void simulateExamRecording(const char * csvPath);
extern QString examStoreSimPath(uint32_t id);
extern "C" uint32_t crc32(const void * data, uint32_t len);
extern void examStoreInstallSimBackend();
extern void settingsStoreInstallSimBackend();
extern void calStoreInstallSimBackend();
extern void alarmStoreInstallSimBackend();
extern void alarmStoreSimFailSwap(bool on);
extern QString alarmStoreSimPath(void);
extern void examStoreSimFailWrites(bool on);
extern void examStoreSimFailRemove(bool on);
extern void examStoreSimFailExportAt(int n);
extern void examStoreSimFailReadsFrom(uint32_t id, uint32_t offset);
extern void examStoreSimFailReadsBetween(uint32_t id, uint32_t de, uint32_t ate);
extern void examStoreSimFailWritesKeepCreate(bool on);
extern int  examStoreSimWriteAttempts(void);
extern int  examStoreSimFileCount(void);

extern void simSensorsSetMute(bool on);
extern void simSensorsUseLoop(void);

/**
 * Avanca o exame real pelo caminho de verdade, sem esperar o relogio.
 *
 * Cada volta e um quadro do sensor (500 ms) e uma rodada da tarefa da tela,
 * que e quem empurra um ponto no grafico a cada 10 s e acumula a janela de
 * variabilidade. Dez minutos = 1200 voltas = o grafico cheio (60 pontos).
 *
 * Ate 17/09/2026 as capturas usavam calorimeterSeedTrend(): uma rampa suave
 * calculada a partir do valor do instante. Com o gerador senoidal dava no
 * mesmo; com um exame real nao, porque a rampa escondia justamente o que o
 * exame tem -- VO2 indo de 170 a 486 em minutos, e CV acima de 10%.
 */
static void avancaExameReal(uint32_t minutos)
{
    simSensorsSetMute(false);
    simSensorsUseLoop();
    for(uint32_t i = 0; i < minutos * 120u; i++) {
        sensorsTick(500);
        calorimeterTaskForTest();
    }
}

/**
 * Uma leitura do PACIENTE no modelo, para o roteiro que grava em laco fechado.
 *
 * Desde o R-2 (25/09/2026) o simulador so entrega o paciente com o exame ao
 * vivo; fora dele o sensor le o ar. Os roteiros abaixo entram em gravacao e
 * avancam o exame sem rodar o sensor, entao gravam a leitura que a tela
 * ANTERIOR do roteiro deixou no modelo. Vindo da tela inicial, essa leitura
 * passou a ser ar: VO2 e VCO2 em zero, e a captura 26 saiu com as duas curvas
 * chapadas no piso do eixo (visto em 06/10/2026, onze dias depois do R-2).
 * Nenhum caso da bateria olhava o que o roteiro grava; agora olha
 * (runRoteiroTests).
 *
 * A volta da tarefa vem junto, e nao e enfeite: entrar na monitoracao redesenha
 * a tela, e o redesenho julga a leitura que houver. Com o ar, o julgamento e
 * "implausivel" -- e quem grava em laco fechado, sem o modelo rodar, carimba
 * esse julgamento velho em todas as amostras: a tela 22 chegou a mostrar
 * "0 amostras, 720 suspeitas" com o paciente ja no sensor.
 *
 * Chamar DEPOIS de entrar na monitoracao (antes, a leitura ainda e a do ar) e
 * ANTES de comecar a gravar (a volta da tarefa anda 500 ms de relogio).
 */
static void leituraDoPaciente(void)
{
    simSensorsSetMute(false);
    sensorsTick(500);
    calorimeterTaskForTest();
}

/**
 * Os graficos ampliados da monitoracao AO VIVO, com dez minutos de exame real.
 *
 * As telas 09, 10 e 18 chamavam a funcao do produto direto e mostravam o que
 * houvesse na tendencia. Enquanto o historico atravessava exames havia sempre
 * alguma curva; desde que a gravacao o zera (R-3), a tela anterior do roteiro
 * deixa a tendencia vazia e as tres capturas sairam com a grade e um ponto no
 * piso. Cada uma monta agora o estado que quer mostrar.
 */
static void monitoracaoParaOGrafico(void)
{
    examFlowAbort();
    examFlowEnterMonitoring();
    avancaExameReal(10);
    calChartsSetSource(0);
}

static void loadChartsGasesDemo(void) { monitoracaoParaOGrafico(); loadCalChartsGases(); }
static void loadChartsMetabDemo(void) { monitoracaoParaOGrafico(); loadCalChartsMetab(); }
static void loadChartsFiO2Demo(void)  { monitoracaoParaOGrafico(); loadCalChartsFiO2(); }

static void loadCalVentilator(void)
{
    calorimeterSetMode(MODE_VENTILATOR);
    examFlowEnterMonitoring();
    avancaExameReal(10);
}

static void loadCalSpontaneous(void)
{
    calorimeterSetMode(MODE_SPONTANEOUS);
    examFlowEnterMonitoring();
    avancaExameReal(10);
}

/* A ordem aqui E o mapa das teclas: indice 0 = F1, indice 1 = F2, e assim por
 * diante. O prefixo do nome do arquivo tem de acompanhar, senao o PNG "10-..."
 * abre com F1 e quem aperta F10 cai noutra tela. */
/* Mostra a calibracao com um sensor de cada estado, para a captura exercitar os
 * tres casos de uma vez em vez de so o inicial. */
static void loadCalibrationDemo(void)
{
    examFlowEnterCalibration();
}

/* general.c e anterior ao guiShowPage e so remove o proprio flag HIDDEN;
 * sem esconder as demais antes, ela apareceria por cima da anterior. */
static void loadGeneralDemo(void)
{
    guiShowPage(NULL);
    loadGeneralScreen();
}

/* Forca uma condicao tecnica de alta prioridade e abre a monitoracao, para a
 * captura registrar a faixa de alarme desenhada. */
/* Abre a monitoracao com o painel de informacoes na frente. Como o alarme, e
 * um ESTADO que nenhuma captura mostrava. */
/* Cadastro com pendencia e o aviso ja disparado. Como o alarme e o painel de
 * info, e um estado que nenhuma captura mostrava. */
/* Reabre a abertura para a captura registrar o brilho no meio da varredura.
 * O splash normal se apaga sozinho ao terminar, entao sem isto ele nunca
 * aparece numa captura — e a abertura seria a unica tela do aparelho sem
 * revisao visual. */
static void loadSplashDemo(void)
{
    guiShowPage(NULL);
    /* Meio da varredura: com a marca parada a captura mostraria so o texto
     * cinza, e o efeito e justamente o que se quer revisar. */
    SplashPreviewForTest(500);
}

static void loadPatientIncompleteDemo(void)
{
    /* A tela 14 fica GRAVANDO, e examFlowEnterSetup() troca o estado sem fechar
     * a gravacao: ela ficava aberta no armazenamento, e dali em diante toda
     * gravacao do roteiro era recusada. As telas 19 e 22 sairam com "Falha ao
     * gravar" na faixa pelo menos desde 22/09/2026 (esta nas capturas do pacote
     * 1.0.12), a 19 com a energia vazia e a 22 mostrando o exame da tela 06.
     * No aparelho o cadastro nao e alcancavel gravando; quem impede e a
     * navegacao, e nao o examFlow (DOC-SW-10). */
    examFlowAbort();
    examFlowEnterSetup();
    patientSetFieldsForTest("teste", "11111", 0, 0, UNKNOW);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
}

/* O resumo diario AO VIVO, que e o estado que o desenho do William mostra:
 * exame gravando, o dia de hoje com a variacao dos ultimos minutos e a linha
 * de estado. Sem gravar, o painel mostraria o dia do exame que a tela anterior
 * do tour deixou — passado, e sem a linha ambar que se quer revisar. */
static void loadInfoDemo(void)
{
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();
    calorimeterTranslateWidgets();
    for(int i = 0; i < 12; i++) examFlowTick(10000);
    lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
}

/* Confirmacao de apagar: estado que so existe depois de escolher exame e tocar
 * "Apagar". Entra no tour pela regra que a tela de ajustes gerais ensinou —
 * estado que nenhuma captura mostra e estado que ninguem revisa. */
static void loadDeleteConfirmDemo(void)
{
    loadExamListScreen();
    if(examListRowCount() > 0) {
        lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
    }
}

/* Energia acumulada so existe durante gravacao. Sem exame correndo a captura
 * fotografaria um grafico vazio, que e justamente o que nao se quer revisar. */
/* A tela de resultado precisa de um exame gravado com amostras. Sem isto a
 * captura fotografaria um grafico vazio. */
/* As licencas com o texto rolado ate o fim.
 *
 * A tela 21 mostra o comeco, que e o LVGL. A licenca tem de poder ser lida
 * pelo usuario (a UFL pede isso com todas as letras), entao a prova de que o
 * texto E legivel ate o fim tem de ser uma captura do FIM, e nao a string
 * contendo o texto. Ver a secao de 21/08/2026 no ESTADO. Desde 14/10/2026 o
 * ultimo bloco e o da BQ27441 (antes, o da NemaGFX; a fonte Ubuntu nunca foi a
 * ultima, embora este comentario dissesse que sim). */
static void loadCalLicensesEndDemo(void)
{
    loadCalLicensesScreen();
    lv_obj_t * caixa = calLicensesBox();
    lv_obj_update_layout(caixa);
    lv_obj_scroll_to_y(caixa, lv_obj_get_scroll_bottom(caixa), LV_ANIM_OFF);
}

static void loadCalResultsDemo(void)
{
    examFlowAbort();
    examFlowEnterMonitoring();
    leituraDoPaciente();
    if(examFlowStartRecording()) {
        for(int i = 0; i < 40; i++) examFlowTick(10000);
        examFlowFinish();
    }
    loadCalResultsScreenFor(examFlowLastExamId());
}

/* Definida bem abaixo, junto dos casos de teste; declarada aqui porque o
 * roteiro de captura vem antes no arquivo. */
static void setPatientModel(const char * dob, uint16_t w, uint16_t h,
                            patientGender_t g);

/* A lista de exames com UM CONTINUO dentro.
 *
 * Antes o roteiro abria a lista com o que houvesse gravado, e o que havia era
 * so exame pontual -- entao a captura mostrava a coluna de tipo repetindo
 * "Pontual" em todas as linhas. Justamente a distincao que o item 10 existe
 * para dar ficava invisivel na unica evidencia que alguem revisa depois.
 *
 * O que ninguem fotografa, ninguem revisa: e o mesmo motivo pelo qual a tela de
 * ajustes gerais ficou para tras com o estilo do capnografo. */
static void loadExamListDemo(void)
{
    examFlowAbort();
    hmbl.monitor.examType = EXAM_CONTINUOUS;
    /* O paciente INTEIRO, e nao so o nome: o arquivo de pacientes agrupa por
     * nome MAIS nascimento, entao gravar um exame com nascimento vazio cria um
     * segundo paciente de mesmo nome. Foi o que aconteceu na primeira versao
     * disto -- a captura 23-buscar-paciente saiu com "Leito 3 - continuo"
     * repetido, um com data e outro com "--". */
    setPatientModel("07/02/1990", 80, 180, MALE);
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s",
                "Leito 3 - continuo");
    examFlowEnterMonitoring();
    leituraDoPaciente();
    if(examFlowStartRecording()) {
        /* 720 amostras a 10 s = 2 h, que ja sai da escala de minutos e mostra
         * o formato novo de duracao na propria captura. */
        for(int i = 0; i < 720; i++) examFlowTick(10000);
        examFlowFinish();
    }
    hmbl.monitor.examType = EXAM_SPOT;
    loadExamListScreen();
}

static void loadCalChartsEnergyDemo(void)
{
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();
    calorimeterResetEnergy();
    for(int i = 0; i < 240; i++) calorimeterTaskForTest();
    loadCalChartsEnergy();
}

extern void simSensorsSetMute(bool on);
extern void simSensorsUseLoop(void);
extern uint32_t simLoopRowCount(void);
extern void simLoopPacienteSempre(bool on);

/**
 * Cala o enlace e envelhece a camada de sensores de uma vez.
 *
 * A captura esperava 1500 ms e o SENSOR_TIMEOUT_MS e 3000: com o backend
 * mudo, o alarme so nasceria depois da foto. Um sensorsTick() do tamanho do
 * timeout cobre o silencio inteiro numa chamada — mesmo caminho que o
 * aparelho percorre em 3 s de silencio, sem esperar 3 s.
 *
 * ISTO CONSERTA UMA FOTO QUE ESTAVA VAZIA. A tela "11-alarme-ativo" nao
 * mostrava alarme nenhum: o alarmsSetCondition() de fora era desfeito pelo
 * sensors.c no primeiro quadro que chegava, dentro da espera da captura. Foto
 * que existe e nao mostra o estado e pior que foto ausente — parece cobertura.
 */
static void muteSensorsForShot(void)
{
    simSensorsSetMute(true);
    sensorsTick(SENSOR_TIMEOUT_MS);
}

static void loadAlarmDemo(void)
{
    muteSensorsForShot();
    examFlowEnterMonitoring();
}

/* Os dois estados novos da faixa da tela inicial.
 *
 * Entram no tour pela mesma razao da tela 11: eles so existem com condicao
 * tecnica ativa, e texto que nenhuma captura mostra e texto que ninguem revisa.
 * Foi assim que o botao cortado em espanhol da tela de servico passou meses sem
 * ser visto.
 *
 * Limpam a condicao ao sair para nao contaminar a captura seguinte. */
static void loadHomeWarnDemo(void)
{
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
    calFactorsMarkDone(appNowEpoch() - (CAL_VALIDITY_H + 1u) * 3600u);   /* calibracao de 25 h atras: vencida */   /* BAIXA */
    alarmsTick(100);
    examFlowAbort();
    loadCalHomeScreen();
}

static void loadHomeNotReadyDemo(void)
{
    calFactorsMarkDone(appNowEpoch());   /* calibrada agora: vale */
    muteSensorsForShot();                                 /* ALTA, pelo caminho real */
    examFlowAbort();
    loadCalHomeScreen();
}

/* Grafico afastado SEM exame em disco: monitorando, sem gravar.
 *
 * Estado que nenhuma captura cobria, e foi o segundo defeito de 21/08/2026 a
 * morar exatamente num estado sem foto. Os dez minutos de medida ocupam um
 * sexto da janela de uma hora, encostados a direita -- e a janela continua
 * prometendo uma hora, que e o que ela mostra. */
static void loadSpanNoFileDemo(void)
{
    calFactorsMarkDone(appNowEpoch());
    alarmsTick(100);
    examFlowAbort();
    examFlowEnterMonitoring();
    /* Os dez minutos de medida, feitos AQUI. Ate 13/10/2026 esta tela media 30 s
     * e contava com as curvas que a tela 34 deixava; desde que abortar a
     * gravacao limpa a historia (P-25), a captura saiu com um risco na borda
     * direita onde o comentario acima promete um sexto da janela. */
    avancaExameReal(10);

    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
}

/* Alarme DURANTE a gravacao, com nome de paciente longo.
 *
 * Estado que nenhuma captura cobria, e onde moravam os dois defeitos vistos por
 * uso em 21/08/2026: a faixa de alarme escrevendo por cima do nome do paciente,
 * e os graficos afastados sem curva porque a calibracao vencida marca todas as
 * amostras como invalidas.
 *
 * O nome longo e de proposito: com um nome curto o defeito nao aparecia, e foi
 * por isso que 33 telas de captura passaram por cima dele. */
static void loadRecordingAlarmDemo(void)
{
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
    calFactorsMarkDone(appNowEpoch() - (CAL_VALIDITY_H + 1u) * 3600u);
    alarmsTick(100);

    /* So o nome: setPatientModel() so e declarada mais abaixo no arquivo, e
     * o que esta em jogo aqui e a largura do rotulo, nao o predito. */
    strcpy(hmbl.patient.name, "Demo Ventilador");

    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    /* Dez minutos pelo caminho de verdade, sensor e relogio do exame juntos.
     * Ate 06/10/2026 isto era examFlowTick() direto, que avanca o exame e nao
     * a tendencia: desde que a gravacao zera as curvas (R-3), a captura saia
     * com o cronometro em 10:00 e os dois graficos vazios -- um estado que o
     * aparelho nao tem. */
    avancaExameReal(10);
    loadCalorimeterScreen();
}

/* Marcador de evento: a barra na curva e o painel da nota.
 *
 * As duas so existem durante uma gravacao, entao a captura precisa gravar de
 * verdade — abrir a tela por atalho mostraria o grafico vazio e o painel
 * fechado, que e exatamente o tipo de foto que "parece cobertura" e nao
 * cobre nada. */
static void loadMarkerBarDemo(void)
{
    calFactorsMarkDone(appNowEpoch());   /* calibrada agora: vale */
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();

    /* Duas barras, separadas, para a captura mostrar que sao marcas pontuais
     * e nao uma grade.
     *
     * O laco anda por calorimeterTaskForTest() e nao por examFlowTick: ela
     * chama examTimerTick(), que avanca a tendencia e o exame juntos (R-4).
     * Avancar so o exame fazia o exame correr 20 vezes mais rapido que o
     * grafico — os dois marcadores caiam no mesmo par de pontos, encostados
     * na borda direita, e a foto parecia um defeito de desenho. */
    for(int ponto = 0; ponto < 60; ponto++) {
        if(ponto == 20 || ponto == 42) examFlowMarker();
        for(int k = 0; k < 20; k++) calorimeterTaskForTest();
    }
    loadCalChartsScreen(CAL_CHART_GASES);
}

/* O MESMO exame, aberto no tile da ENERGIA.
 *
 * Existe porque a energia tem eixo proprio — acumula do inicio e decima ao
 * encher — e ate 18/08/2026 as barras dela vinham do vetor da tendencia: no
 * aparelho apareceram la na direita com a curva parando no primeiro terco. Uma
 * captura do tile de gases nao pega isso; so a deste tile pega. */
static void loadMarkerEnergyDemo(void)
{
    loadMarkerBarDemo();
    loadCalChartsScreen(CAL_CHART_ENERGY);
}

static void loadMarkerNoteDemo(void)
{
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    /* O atalho grava sem passar pelo botao, entao ninguem redesenha a tela: a
     * captura mostrava "Iniciar gravacao" com o exame gravando. */
    calorimeterTranslateWidgets();
    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    /* O mesmo texto do desenho do William, com acento: e o que se compara. */
    lv_textarea_set_text(calorimeterNoteTextarea(), "Extubação às 14h20");
}

/* A nota com o teclado aberto. Desde 21/09/2026 o painel abre SEM teclado e
 * sobe quando se toca no campo — este e o estado de risco (painel no alto,
 * teclado embaixo), e sem captura dele ninguem o revisa. */
/* Paciente trazido da busca, e o primeiro Continuar pedindo para conferir o
 * peso e a altura que vieram do exame anterior (21/09/2026). E um estado que
 * so existe depois de uma busca e um toque — sem captura, ninguem o revisa. */
static void loadAnthroFromExamDemo(void)
{
    examFlowAbort();
    examStoreInstallSimBackend();

    /* Um exame com peso e altura, e depois o "reinicio": sem isto a busca
     * poderia trazer um paciente de demonstracao sem antropometria, e a
     * captura mostraria o aviso de cadastro incompleto em vez deste. */
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "Maria Conferencia");
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "%s", "12/03/1958");
    hmbl.patient.gender   = FEMALE;
    hmbl.patient.weightKg = 72;
    hmbl.patient.heightCm = 161;
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();
    for(int i = 0; i < 2; i++) examFlowTick(10000);
    examFlowFinish();
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));

    loadCalPatientsScreen();
    lv_textarea_set_text(calPatientsFilter(), "Maria Conferencia");
    lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(calPatientsRow(0), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
}

/* A vista larga do desenho 01, com o mesmo exame em loop da tela 02. */
static void loadWideDemo(void)
{
    loadCalVentilator();
    calorimeterSetWide(true);
}

static void loadMarkerNoteKbDemo(void)
{
    loadMarkerNoteDemo();
    lv_obj_send_event(calorimeterNoteTextarea(), LV_EVENT_FOCUSED, NULL);
}

/* `modal` marca a tela que a captura abre COM um painel e o teclado por cima.
 *
 * A varredura geometrica sonda um ponto so, no centro, para descobrir qual
 * camada esta na frente e varrer apenas ela. Isso funciona enquanto o modal
 * cobre o centro; o painel da nota termina em y=228 e o teclado comeca em 248,
 * e a sonda cai na folga entre os dois — a varredura conclui que nao ha modal,
 * varre a pagina inteira e acusa como inalcancavel exatamente o que o modal
 * cobre DE PROPOSITO. Marcar a tela e mais honesto que mover a sonda: mover
 * faria a varredura mirar um sub-container nas outras telas e perder cobertura
 * sem dizer nada. O que importa nesta tela — os controles do proprio painel
 * serem alcancaveis — tem caso proprio, logo abaixo da varredura. */
/* Cadastro com o teclado aberto: a tela subiu para o campo escapar dele.
 *
 * A data ja vem com as barras que a mascara pos sozinha. Sem esta captura, o
 * unico jeito de ver se a tela sobe o bastante seria abrindo o simulador a
 * mao — e foi exatamente assim que o problema chegou aqui, por foto do uso. */
static void loadSetupKeyboardDemo(void)
{
    examFlowAbort();
    examFlowEnterSetup();

    lv_obj_t * nasc = patientDobField();
    lv_textarea_set_text(nasc, "");
    const char * d = "07022000";
    for(int i = 0; d[i]; i++) lv_textarea_add_char(nasc, (uint32_t)d[i]);

    lv_obj_send_event(patientWeightField(), LV_EVENT_FOCUSED, NULL);
}

/* O grafico ARRASTADO para tras, mostrando um marcador que ja saiu da janela
 * ao vivo.
 *
 * Existe porque nenhuma outra captura consegue mostrar isto: nas demais a
 * janela esta sempre no agora, e o passado — que e o motivo do arrasto existir
 * — nunca aparece. Sem esta foto, o recurso so seria conferido por quem
 * lembrasse de arrastar com o dedo. */
static void loadPanPastDemo(void)
{
    calFactorsMarkDone(appNowEpoch());   /* calibrada agora: vale */
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();

    for(int i = 0; i < 140; i++) {
        if(i == 10 || i == 34) examFlowMarker();
        examFlowTick(10000);
        calorimeterTaskForTest();
    }

    calChartsSetSource(examStoreRecordingId());
    loadCalChartsScreen(CAL_CHART_GASES);
    /* Volta cerca de uma janela e meia: o suficiente para os marcadores do
     * comeco entrarem no quadro. */
    calChartsPanForTest(lv_obj_get_content_width(calChartsGasesChart()) * 3 / 2);
}

/* Uma DESCONEXAO no meio do exame, como acontece numa aspiracao.
 *
 * A faixa cinza e a unica coisa na tela que distingue "o metabolismo caiu" de
 * "o ar parou de passar" — e as duas desenham o mesmo vale na curva. Sem esta
 * captura, o recurso so seria conferido por quem tivesse a paciencia de
 * desconectar o circuito na hora certa. */
static void loadInvalidBandDemo(void)
{
    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
    calFactorsMarkDone(appNowEpoch());
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();

    float veSalvo = hmbl.sensorData.VE;
    for(int p = 0; p < 60; p++) {
        /* Do ponto 22 ao 33: circuito aberto. */
        hmbl.sensorData.VE = (p >= 22 && p <= 33) ? 0.2f : veSalvo;
        for(int k = 0; k < 20; k++) calorimeterTaskForTest();
    }
    hmbl.sensorData.VE = veSalvo;

    calChartsSetSource(examStoreRecordingId());
    loadCalChartsScreen(CAL_CHART_GASES);
}

/* O exame INTEIRO numa tela so, com um trecho desconectado no meio.
 *
 * As outras capturas mostram sempre a janela de dez minutos. Esta mostra o que
 * o afastamento serve para responder — "o que aconteceu nestas horas" —, com
 * cada ponto valendo um grupo de amostras e a faixa cinza sobrevivendo a
 * agregacao. Se a media do grupo engolisse a desconexao, seria aqui que
 * apareceria. */
static void loadSpanAllDemo(void)
{
    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
    calFactorsMarkDone(appNowEpoch());
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    leituraDoPaciente();
    examFlowStartRecording();

    float veSalvo = hmbl.sensorData.VE;
    /* 600 amostras a 10 s = 1 h 40 min, com 40 delas desconectadas. */
    for(int i = 0; i < 600; i++) {
        hmbl.sensorData.VE = (i >= 260 && i < 300) ? 0.2f : veSalvo;
        if(i == 90 || i == 430) examFlowMarker();
        examFlowTick(10000);
    }
    hmbl.sensorData.VE = veSalvo;
    uint32_t id = examFlowFinish();

    calChartsSetSource(id);          /* encerrado: abre no exame inteiro */
    loadCalChartsScreen(CAL_CHART_GASES);
}

/* A pergunta de abortar (R-8), sobre um exame gravando ha dez minutos.
 *
 * E um ESTADO, e nao uma tela: so existe depois de um toque no botao vermelho
 * da barra, com o exame gravando. Entra no roteiro pela mesma regra da
 * confirmacao de apagar (tela 17): o que nenhuma captura mostra, ninguem revisa
 * -- e este e o painel que fica entre um esbarrao e quarenta minutos de exame. */
static void loadAbortConfirmDemo(void)
{
    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
    calFactorsMarkDone(appNowEpoch());
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    avancaExameReal(10);
    loadCalorimeterScreen();
    lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
}

/* A pergunta do "Repetir exame" com um nome que nao cabe numa linha (revisao
 * de 18/11/2026, E-M2): a bateria mede que nao invade a faixa; a captura e
 * para OLHAR as reticencias. */
static void passaTempoDaTela(int ms);   /* depois do relogio virtual */

static void loadRepeatLongNameDemo(void)
{
    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
    calFactorsMarkDone(appNowEpoch());
    examFlowAbort();
    examStoreInstallSimBackend();
    snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s",
             "Maria Aparecida dos Santos Oliveira Albuquerque");
    examFlowEnterMonitoring();
    examFlowStartRecording();
    avancaExameReal(10);
    examFlowFinish();
    loadCalorimeterScreen();
    /* O botao acabou de virar "Repetir exame" e ignora o toque por 1 s (D-17):
     * deixa o tempo da tela andar, no relogio que estiver valendo. */
    passaTempoDaTela(1200);
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
}

/* O exame que o teto de 24 h encerrou (P-23), na monitoracao e na tela inicial.
 *
 * Dois ESTADOS que so existem depois de um dia inteiro de gravacao: sem captura,
 * o texto do aviso nunca seria visto por quem revisa, em idioma nenhum. */
static void loadAutoFinishedDemo(void)
{
    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
    calFactorsMarkDone(appNowEpoch());
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    avancaExameReal(10);
    examTimerTick(EXAM_MAX_DURATION_MS);      /* o resto do dia, de uma vez */
    /* Na vista de PAINEL, e nao na larga que a tela 37 deixa ligada: e nela que
     * a faixa do estado e estreita, e e ali que o texto do aviso pode nao caber. */
    calorimeterSetWide(false);
    loadCalorimeterScreen();
}

static void loadHomeAutoFinishedDemo(void)
{
    loadAutoFinishedDemo();
    loadCalHomeScreen();
}

/* O teclado do nitrogenio urinario aberto pelo toque no arco PROT (25/11/2026).
 * Entrou para o manual do usuario mostrar como se digita a proteina: e um
 * estado que so existe depois de um toque, e sem captura ninguem o ve. A
 * loadCalorimeterScreen() fecha o painel, entao ele nao vaza para a tela
 * seguinte. */
static void loadNitroPanelDemo(void)
{
    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
    calFactorsMarkDone(appNowEpoch());
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    avancaExameReal(10);
    calorimeterSetWide(false);
    loadCalorimeterScreen();
    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    if(nitroPanelTextarea()) lv_textarea_set_text(nitroPanelTextarea(), "12,5");
}

static const struct {
    const char * name;
    void (*load)(void);
    bool modal;
} s_tour[] = {
    {"01-inicial",    loadCalHomeScreen, false},
    {"02-calorimetro-ventilador",  loadCalVentilator, false},
    {"03-calorimetro-espontaneo",  loadCalSpontaneous, false},
    /* Pelas funcoes do fluxo, nao pelas de tela: entrar por atalho tem de por
     * a maquina de estados no estado da tela, senao os botoes dela retornam em
     * silencio por causa das guardas. */
    {"04-paciente-e-modo",         examFlowEnterSetup, false},
    {"05-calibracao",              loadCalibrationDemo, false},
    {"06-exames",                  loadExamListDemo, false},
    {"07-configuracoes",           loadCalSettingsScreen, false},
    /* Estava fora do tour e por isso escapou da revisao visual: continuou com
     * o estilo do capnografo depois que todas as outras mudaram. */
    {"08-gerais",                  loadGeneralDemo, false},
    {"09-grafico-gases",           loadChartsGasesDemo, false},
    {"10-grafico-metabolico",      loadChartsMetabDemo, false},
    /* Nao e uma tela nova, e um ESTADO que nenhuma captura mostrava. A faixa
     * de alarme so aparece com condicao ativa, e o que ninguem fotografa
     * ninguem revisa — foi assim que a tela de ajustes gerais ficou para tras
     * com o estilo do capnografo. */
    {"11-alarme-ativo",            loadAlarmDemo, false},
    {"12-servico",                 loadCalServiceScreen, false},
    {"13-limites-alarme",          loadCalAlarmsScreen, false},
    {"14-info",                    loadInfoDemo, false},
    {"15-cadastro-incompleto",     loadPatientIncompleteDemo, false},
    {"16-abertura",                loadSplashDemo, false},
    {"17-apagar-confirmacao",      loadDeleteConfirmDemo, false},
    {"18-grafico-fio2",            loadChartsFiO2Demo, false},
    {"19-grafico-energia",         loadCalChartsEnergyDemo, false},
    {"20-calibracao-fatores",      loadCalCalibScreen, false},
    {"21-licencas",                loadCalLicensesScreen, false},
    {"22-resultado",               loadCalResultsDemo, false},
    {"23-buscar-paciente",         loadCalPatientsScreen, false},
    {"24-inicial-com-aviso",       loadHomeWarnDemo, false},
    {"25-inicial-nao-pronto",      loadHomeNotReadyDemo, false},
    {"26-marcador-no-grafico",     loadMarkerBarDemo, false},
    {"27-nota-do-marcador",        loadMarkerNoteDemo, true},
    {"28-cadastro-com-teclado",    loadSetupKeyboardDemo, true},
    {"29-marcador-na-energia",     loadMarkerEnergyDemo, false},
    {"30-grafico-no-passado",      loadPanPastDemo, false},
    {"31-trecho-invalido",         loadInvalidBandDemo, false},
    {"32-exame-inteiro",           loadSpanAllDemo, false},
    {"33-licencas-fim",            loadCalLicensesEndDemo, false},
    {"34-alarme-gravando",         loadRecordingAlarmDemo, false},
    {"35-afastado-sem-arquivo",    loadSpanNoFileDemo, false},
    {"36-nota-com-teclado",        loadMarkerNoteKbDemo, true},
    {"37-monitoracao-larga",       loadWideDemo, false},
    {"38-cadastro-trazido-do-exame", loadAnthroFromExamDemo, false},
    {"39-abortar-confirmacao",     loadAbortConfirmDemo, false},
    {"40-encerrado-24h",           loadAutoFinishedDemo, false},
    {"41-inicial-encerrado-24h",   loadHomeAutoFinishedDemo, false},
    {"42-repetir-nome-longo",      loadRepeatLongNameDemo, false},
    {"43-nitrogenio-teclado",      loadNitroPanelDemo, true},
};
static const int S_TOUR_N = (int)(sizeof(s_tour) / sizeof(s_tour[0]));

/* ---------------------------------------------------------------------------
 * Teste de navegacao (HM_BL_NAVTEST=1)
 *
 * Existe porque a captura de telas nao exercita o caminho de entrada: ela abre
 * cada tela por atalho e fotografa. Todo defeito de navegacao desta sessao —
 * "Voltar" caindo na tela errada, botao sem callback registrado — passou limpo
 * por compilacao, captura e verificacao ARM, e foi achado pelo operador.
 *
 * Isto nao injeta toque; chama os mesmos loaders que os botoes chamam e
 * confere qual pagina ficou visivel. Nao cobre o widget estar clicavel nem
 * estar no lugar certo, mas cobre a decisao de para onde ir, que e onde os
 * erros estao acontecendo.
 * ------------------------------------------------------------------------- */
static int navFails = 0;
static QStringList navLog;

/** A pagina visivel, como objeto. Mesma lista do visiblePage(), montada uma vez
 *  so para as duas nao poderem divergir. */
static lv_obj_t * visiblePageObj();

static const char * visiblePage()
{
    struct { const char * name; lv_obj_t * page; } pages[] = {
        {"inicial",     wd_calHomePage},
        {"calorimetro", wd_calorimeterPage},
        {"exames",      wd_examListPage},
        {"ajustes",     wd_calSettingsPage},
        {"graficos",    wd_calChartsPage},
        {"paciente",    wd_patientSetupPage},
        {"calibracao-fatores", wd_calCalibPage},
        {"licencas",     wd_calLicensesPage},
        {"resultado",    wd_calResultsPage},
        {"pacientes",    wd_calPatientsPage},
        {"calibracao",  wd_calibrationPage},
        {"servico",     wd_calServicePage},
        {"limites",     wd_calAlarmsPage},
        {"gerais",      wd_general},
    };
    for(size_t i = 0; i < sizeof(pages)/sizeof(pages[0]); i++)
        if(pages[i].page && !lv_obj_has_flag(pages[i].page, LV_OBJ_FLAG_HIDDEN))
            return pages[i].name;
    return "(nenhuma)";
}

static lv_obj_t * visiblePageObj()
{
    lv_obj_t * const pages[] = {
        wd_calHomePage, wd_calorimeterPage, wd_examListPage, wd_calSettingsPage,
        wd_calChartsPage, wd_patientSetupPage, wd_calCalibPage, wd_calLicensesPage,
        wd_calResultsPage, wd_calPatientsPage, wd_calibrationPage, wd_calServicePage,
        wd_calAlarmsPage, wd_general,
    };
    for(size_t i = 0; i < sizeof(pages)/sizeof(pages[0]); i++)
        if(pages[i] && !lv_obj_has_flag(pages[i], LV_OBJ_FLAG_HIDDEN)) return pages[i];
    return NULL;
}

/**
 * Espera as animacoes assentarem antes de medir.
 *
 * Desde 18/08/2026 o teclado desliza e a rolagem do cadastro viaja junto, entao
 * ler a posicao no mesmo instante do toque mede o COMECO do movimento e nao o
 * fim. Sem isto os casos de rolagem passariam a falhar por medirem cedo — o que
 * seria pior que falhar: quase falhar, de forma dependente da maquina.
 *
 * Espera de verdade, com sleep: o tick do simulador vem de QElapsedTimer, entao
 * rajada de lv_timer_handler() nao faz o tempo andar. O laco sai assim que nada
 * mais anima, entao o teto nao custa tempo quando esta tudo bem.
 */
/* RELOGIO VIRTUAL DA CAPTURA (14/10/2026).
 *
 * Na captura (HM_BL_SHOTS) o tique do LVGL nao vem do QElapsedTimer: anda
 * CAPTURA_MS_POR_TIQUE a cada LvglSimulator::tick(), e a captura espera um
 * numero fixo de tiques por tela. Os temporizadores do aparelho continuam
 * todos rodando -- alarme, calibracao, barra de status, monitoracao --, mas
 * disparam sempre o mesmo numero de vezes, entao a mesma arvore da as mesmas
 * fotos. Fica de fora so o relogio de parede (data e hora do RTC do PC). Na
 * bateria e no uso normal nada muda. */
static bool   s_tickVirtual   = false;
static qint64 s_tickVirtualMs = 0;
static const int CAPTURA_MS_POR_TIQUE    = 16;
static const int CAPTURA_TIQUES_POR_TELA = 94;    /* 1,5 s */

static void settleAnims(int limiteMs = 2000)
{
    QElapsedTimer w;
    w.start();
    while(lv_anim_count_running() > 0 && w.elapsed() < limiteMs) {
        /* No relogio virtual a espera de verdade nao faz o tempo andar: anda
         * ele, o mesmo tanto, para a animacao chegar ao fim. */
        if(s_tickVirtual) s_tickVirtualMs += 10;
        lv_timer_handler();
        QThread::msleep(10);
    }
    lv_timer_handler();
}

/* Faz o tempo da tela andar `ms`: no relogio virtual (a captura) anda ele; no
 * real, espera de verdade. Para o que tem trava por tempo, como o D-17. */
static void passaTempoDaTela(int ms)
{
    for(int t = 0; t < ms; t += 10) {
        if(s_tickVirtual) s_tickVirtualMs += 10;
        else QThread::msleep(10);
        lv_timer_handler();
    }
}

static void navCheck(const char * what, bool ok)
{
    if(!ok) navFails++;
    navLog << QString("%1 %2").arg(ok ? "  ok " : "FALHA", what);
}

/* ---- REV-30: backend de calStore em RAM, para a bateria ------------------
 *
 * POR QUE EXISTE. Ate 05/09/2026 a bateria rodava com o calStore SEM backend
 * -- calStoreLastSaveResult() era sempre CAL_SAVE_NO_BACKEND. Consequencia
 * medida por auditoria independente: sabotar calStoreLoad(), isPlausible() e
 * recordCrc() para devolver lixo NAO deixava nenhuma asserção vermelha. Todo o
 * caminho de LEITURA -- magic, version, size, CRC, plausibilidade, aplicacao no
 * modelo -- era codigo morto para o teste.
 *
 * Em RAM, e nao em arquivo, de proposito: o backend de arquivo grava em
 * QStandardPaths::AppLocalDataLocation, FORA do diretorio de build, entao o
 * resultado dependeria de estado deixado por execucao anterior -- e uma bateria
 * cujo verde depende de quem rodou antes nao e bateria.
 *
 * O buffer e publico para o teste poder CORROMPER bytes e exigir a recusa.
 */
static uint8_t  calRamBuf[256];
static uint32_t calRamLen;          /* 0 = nunca gravado, e o aparelho novo */

static bool calRamLoad(void * buf, uint32_t size)
{
    if(calRamLen != size) return false;
    const uint8_t * s = calRamBuf;
    uint8_t * d = (uint8_t *)buf;
    for(uint32_t i = 0; i < size; i++) d[i] = s[i];
    return true;
}

static bool calRamFalha;            /* o meio recusa a gravacao (R16-13, 16/10/2026) */

static bool calRamSave(const void * buf, uint32_t size)
{
    if(calRamFalha || size > sizeof(calRamBuf)) return false;
    const uint8_t * s = (const uint8_t *)buf;
    for(uint32_t i = 0; i < size; i++) calRamBuf[i] = s[i];
    calRamLen = size;
    return true;
}

static const calBackend_t calRamBackend = { calRamLoad, calRamSave };

/**
 * Quem receberia um toque no CENTRO deste widget.
 *
 * Existe porque lv_obj_send_event() entrega o evento direto ao widget e
 * ignora quem esta por cima: um botao completamente coberto por outro
 * continua "funcionando" para o teste enquanto o dedo nunca o alcanca. Foi
 * exatamente o que aconteceu quando o botao de calibracao foi posto na
 * posicao do de data e hora.
 *
 * Percorre os irmaos do fim para o comeco porque o LVGL desenha na ordem de
 * criacao: o ultimo criado fica por cima e e quem recebe.
 */
static lv_obj_t * whoGetsTouchAt(lv_obj_t * widget)
{
    lv_area_t a;
    lv_obj_get_coords(widget, &a);
    lv_point_t p = { (int32_t)((a.x1 + a.x2) / 2), (int32_t)((a.y1 + a.y2) / 2) };

    lv_obj_t * parent = lv_obj_get_parent(widget);
    if(!parent) return widget;

    uint32_t n = lv_obj_get_child_count(parent);
    for(uint32_t i = n; i > 0; i--) {
        lv_obj_t * c = lv_obj_get_child(parent, (int32_t)(i - 1));
        if(!lv_obj_has_flag(c, LV_OBJ_FLAG_CLICKABLE)) continue;
        if(lv_obj_has_flag(c, LV_OBJ_FLAG_HIDDEN))     continue;
        if(lv_obj_hit_test(c, &p)) return c;
    }
    return NULL;
}

/**
 * Quem recebe um toque neste PONTO, olhando a tela inteira.
 *
 * O whoGetsTouchAt() acima so compara irmaos, e isso bastava para os tres
 * botoes da tela de ajustes. Para varrer todas as telas nao basta: o widget
 * pode ser coberto por algo de OUTRO pai — um painel de confirmacao, o teclado,
 * uma pagina que ficou visivel por engano.
 *
 * Desce do fim para o comeco em cada nivel, porque o LVGL desenha na ordem de
 * criacao e o ultimo fica por cima. O primeiro clicavel visivel que contem o
 * ponto e quem o dedo acerta.
 */
static lv_obj_t * hitScan(lv_obj_t * node, const lv_point_t * p)
{
    if(!node || lv_obj_has_flag(node, LV_OBJ_FLAG_HIDDEN)) return NULL;

    uint32_t n = lv_obj_get_child_count(node);
    for(uint32_t i = n; i > 0; i--) {
        lv_obj_t * r = hitScan(lv_obj_get_child(node, (int32_t)(i - 1)), p);
        if(r) return r;
    }

    if(lv_obj_has_flag(node, LV_OBJ_FLAG_CLICKABLE) && lv_obj_hit_test(node, p))
        return node;

    return NULL;
}

/**
 * Varre uma tela inteira e cobra que todo clicavel receba o proprio toque.
 *
 * Generaliza o que existia para tres botoes de uma tela. A classe de defeito ja
 * ocorreu DUAS vezes aqui: um botao posto sobre o de data e hora deixou aquela
 * tela inalcancavel, e depois um botao cobriu um texto de instrucao. Nenhuma das
 * duas aparece em compilacao, captura ou lv_obj_send_event() — o evento chega ao
 * widget coberto sem passar pelo dedo.
 *
 * FORA da varredura, e cada exclusao tem motivo:
 *
 *  - widget de area vazia ou fora da tela: item de lista rolado para fora nao e
 *    alcancavel por definicao, e cobra-lo daria falha onde nao ha defeito;
 *  - o proprio container da pagina;
 *  - widget que perde o toque para um DESCENDENTE seu. Container clicavel com
 *    botao dentro e o caso normal: tocar o centro de uma lista acerta o item
 *    que esta ali, e isso nao e defeito. So conta como inalcancavel perder para
 *    alguem de FORA da propria subarvore.
 *
 * @return quantos clicaveis estao inalcancaveis.
 */
static int sweepTouch(lv_obj_t * node, lv_obj_t * page, const char * screen)
{
    if(!node || lv_obj_has_flag(node, LV_OBJ_FLAG_HIDDEN)) return 0;

    int bad = 0;
    uint32_t n = lv_obj_get_child_count(node);
    for(uint32_t i = 0; i < n; i++)
        bad += sweepTouch(lv_obj_get_child(node, (int32_t)i), page, screen);

    if(node == page) return bad;
    if(!lv_obj_has_flag(node, LV_OBJ_FLAG_CLICKABLE)) return bad;

    lv_area_t a;
    lv_obj_get_coords(node, &a);
    if(a.x2 <= a.x1 || a.y2 <= a.y1) return bad;
    if(a.x2 < 0 || a.y2 < 0 || a.x1 > 800 || a.y1 > 480) return bad;

    lv_point_t p = { (int32_t)((a.x1 + a.x2) / 2), (int32_t)((a.y1 + a.y2) / 2) };

    /* RECORTADO POR ANCESTRAL nao e inalcancavel: item de lista rolado para
     * fora tem coordenada logica onde ele nao esta desenhado, e cobra-lo daria
     * falha exatamente onde o operador rola a lista e o alcanca. Se o centro
     * cai fora da caixa de algum ancestral, o widget nao esta ali. */
    for(lv_obj_t * anc = lv_obj_get_parent(node); anc; anc = lv_obj_get_parent(anc)) {
        lv_area_t c;
        lv_obj_get_coords(anc, &c);
        if(p.x < c.x1 || p.x > c.x2 || p.y < c.y1 || p.y > c.y2) return bad;
        if(anc == page) break;
    }
    lv_obj_t * quem = hitScan(lv_screen_active(), &p);

    /* Perder para um DESCENDENTE e o caso normal de container clicavel. */
    for(lv_obj_t * q = quem; q; q = lv_obj_get_parent(q))
        if(q == node) return bad;

    bad++;
    /* Classe do vencedor e o ponto, e nao ponteiro: quem for consertar precisa
     * saber o que cobre o que, e endereco nao diz nada. */
    lv_area_t w = {0, 0, 0, 0};
    if(quem) lv_obj_get_coords(quem, &w);
    navLog << QString("      inalcancavel em %1: clicavel %2x%3 em (%4,%5) perde "
                      "para o que ocupa (%6,%7)-(%8,%9)")
                  .arg(screen).arg(a.x2 - a.x1).arg(a.y2 - a.y1).arg(p.x).arg(p.y)
                  .arg(w.x1).arg(w.y1).arg(w.x2).arg(w.y2);
    return bad;
}

/**
 * Varre uma tela e cobra que todo comando tenha alvo de TOUCH_MIN.
 *
 * TOUCH_MIN sao 44 px, que na tela de 7" dao 8,4 mm — a medida esta no
 * mdiTheme.h com a razao: abaixo disso nao se acerta com luva. Hoje ela e
 * aplicada a mao em 35 lugares, o que a torna convencao e nao regra; nada
 * impede o 36o sair com 32 px, e isso nao aparece em compilacao, captura nem
 * no teste de navegacao. O evento chega — o dedo com luva e que erra.
 *
 * Mede a AREA DE CLIQUE e nao as coordenadas: lv_obj_get_click_area() ja soma
 * o ext_click_area, usado no sino da barra de status e nos interruptores dos
 * limites de alarme. Medir so o retangulo do widget acusaria os dois sem haver
 * defeito.
 *
 * O criterio e "E COMANDO?", e nao "e clicavel?". No LVGL 9 todo objeto criado
 * com lv_obj_create() nasce clicavel, entao escala de eixo, linha de lista e
 * painel de fundo entram na conta sem serem comandos — a primeira rodada
 * acusou doze, e nove eram exatamente isso. Comando e quem tem CALLBACK
 * registrado: se nada acontece ao tocar, o tamanho do alvo nao importa.
 *
 * FORA da cobranca, pelo mesmo motivo da varredura de cobertura: widget
 * recortado por ancestral nao esta desenhado ali.
 *
 * @return quantos comandos tem alvo menor que o minimo.
 */
static int sweepTouchSize(lv_obj_t * node, lv_obj_t * page, const char * screen)
{
    if(!node || lv_obj_has_flag(node, LV_OBJ_FLAG_HIDDEN)) return 0;

    int bad = 0;
    uint32_t n = lv_obj_get_child_count(node);
    for(uint32_t i = 0; i < n; i++)
        bad += sweepTouchSize(lv_obj_get_child(node, (int32_t)i), page, screen);

    if(node == page) return bad;
    if(!lv_obj_has_flag(node, LV_OBJ_FLAG_CLICKABLE)) return bad;
    if(lv_obj_get_event_count(node) == 0) return bad;   /* nao e comando */

    lv_area_t r;
    lv_obj_get_coords(node, &r);
    if(r.x2 <= r.x1 || r.y2 <= r.y1) return bad;
    if(r.x2 < 0 || r.y2 < 0 || r.x1 > 800 || r.y1 > 480) return bad;

    lv_point_t centro = { (int32_t)((r.x1 + r.x2) / 2), (int32_t)((r.y1 + r.y2) / 2) };
    for(lv_obj_t * anc = lv_obj_get_parent(node); anc; anc = lv_obj_get_parent(anc)) {
        lv_area_t c;
        lv_obj_get_coords(anc, &c);
        if(centro.x < c.x1 || centro.x > c.x2 || centro.y < c.y1 || centro.y > c.y2)
            return bad;
        if(anc == page) break;
    }

    lv_area_t click;
    lv_obj_get_click_area(node, &click);
    /* SO A PARTE QUE O DEDO ALCANCA (bancada 9, 24/11/2026). O LVGL recorta o
     * filho na borda do pai e so procura o toque dentro do pai: um botao de
     * 44 px que passava 5 px da borda do painel Manutencao, no Servico,
     * contava 44 aqui e tinha 39 no kit. Pai ROLAVEL fica de fora: item de
     * lista meio rolado e um estado de passagem, e o operador rola. */
    for(lv_obj_t * anc = lv_obj_get_parent(node); anc && anc != page; anc = lv_obj_get_parent(anc)) {
        if(lv_obj_has_flag(anc, LV_OBJ_FLAG_SCROLLABLE)) continue;
        if(lv_obj_has_flag(anc, LV_OBJ_FLAG_OVERFLOW_VISIBLE)) continue;
        lv_area_t c;
        lv_obj_get_coords(anc, &c);
        click.x1 = LV_MAX(click.x1, c.x1); click.y1 = LV_MAX(click.y1, c.y1);
        click.x2 = LV_MIN(click.x2, c.x2); click.y2 = LV_MIN(click.y2, c.y2);
        if(click.x2 < click.x1 || click.y2 < click.y1) { click.x2 = click.x1; click.y2 = click.y1; break; }
    }
    int32_t w = click.x2 - click.x1 + 1;
    int32_t h = click.y2 - click.y1 + 1;

    if(w < TOUCH_MIN || h < TOUCH_MIN) {
        bad++;
        navLog << QString("      alvo pequeno em %1: %2x%3 px em (%4,%5), minimo %6")
                      .arg(screen).arg(w).arg(h).arg(centro.x).arg(centro.y)
                      .arg(TOUCH_MIN);
    }
    return bad;
}

/**
 * Os retangulos de dois widgets se cruzam?
 *
 * whoGetsTouchAt() nao serve para isto e vale entender por que: ele responde
 * "quem recebe o toque", e rotulo nao e clicavel — um botao POR CIMA de um
 * texto continua recebendo o proprio toque, entao aquele teste passa. O que
 * quebra ali nao e o toque, e a leitura: o texto some debaixo do botao.
 *
 * Sobreposicao NEM SEMPRE e defeito — teclado e painel de confirmacao cobrem o
 * que esta atras de proposito. Por isso isto e uma ferramenta para afirmar
 * pares especificos que nao podem se cruzar, e nao uma varredura automatica.
 */
static bool overlaps(lv_obj_t * a, lv_obj_t * b)
{
    if(!a || !b) return false;
    lv_area_t ra, rb;
    lv_obj_get_coords(a, &ra);
    lv_obj_get_coords(b, &rb);
    return !(ra.x2 < rb.x1 || rb.x2 < ra.x1 || ra.y2 < rb.y1 || rb.y2 < ra.y1);
}

static bool visiblePageIs(const char * name)
{
    return strcmp(visiblePage(), name) == 0;
}

static void navExpect(const char * what, const char * want)
{
    const char * got = visiblePage();
    bool ok = (strcmp(got, want) == 0);
    if(!ok) navFails++;
    navLog << QString("%1 %2 -> esperado %3, obtido %4")
                  .arg(ok ? "  ok " : "FALHA", what, want, got);
}

/**
 * Escreve direto em hmbl.patient.
 *
 * patientSetFieldsForTest() escreve nos WIDGETS, e o modelo so e atualizado
 * quando o "Continuar" chama commitPatientForm(). A primeira versao dos casos
 * de predito usou aquele helper e ficou lendo o paciente da rodada anterior —
 * tres verificacoes passaram sem testar nada, e as tres que falharam foi que
 * denunciaram o resto. O que predicted.c le e o modelo, entao e no modelo que
 * o teste tem de escrever.
 */
static void setPatientModel(const char * dob, uint16_t w, uint16_t h,
                            patientGender_t g)
{
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth),
                "%s", dob);
    hmbl.patient.weightKg = w;
    hmbl.patient.heightCm = h;
    hmbl.patient.gender   = g;
}

/* ---------------------------------------------------------------------------
 * civilTime.c: a aritmetica que substitui time()/mktime()
 *
 * Estes casos existem para nao trocar o defeito do time(NULL) por um erro nosso
 * no days-from-civil. Cada bloco foi visto FALHAR com a mutacao correspondente
 * antes de entrar (as mutacoes estao listadas no ESTADO_DO_PROJETO.md).
 * ------------------------------------------------------------------------- */

static struct tm mkTm(int y, int mo, int d, int h, int mi, int s)
{
    struct tm t = {};
    t.tm_year = y - 1900;
    t.tm_mon  = mo - 1;
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min  = mi;
    t.tm_sec  = s;
    t.tm_isdst = 0;
    return t;
}

/** Epoch UTC pela libc do HOST — oraculo independente da nossa implementacao. */
static int64_t hostUtcEpoch(struct tm t)
{
#ifdef _WIN32
    return (int64_t)_mkgmtime(&t);
#else
    return (int64_t)timegm(&t);
#endif
}

static void civilExpect(const char * what, int y, int mo, int d,
                        int h, int mi, int s, uint32_t want)
{
    struct tm t = mkTm(y, mo, d, h, mi, s);
    uint32_t got = 0;
    bool ok = civilToEpoch(&t, &got) && got == want;
    if(!ok) navFails++;
    navLog << QString("%1 %2 -> esperado %3, obtido %4")
                  .arg(ok ? "  ok " : "FALHA", what)
                  .arg(want).arg(got);
}

static void civilReject(const char * what, int y, int mo, int d,
                        int h, int mi, int s)
{
    struct tm t = mkTm(y, mo, d, h, mi, s);
    uint32_t got = 0xDEADBEEF;
    bool ok = !civilToEpoch(&t, &got) && got == 0xDEADBEEF;
    if(!ok) navFails++;
    /* Alem de recusar, nao pode escrever em out: quem ignorar o retorno tem de
     * ficar com o valor que ja tinha, e nao com lixo pela metade. */
    navLog << QString("%1 recusa %2").arg(ok ? "  ok " : "FALHA", what);
}

/* ------------------------------------------------------------------------
 * Protocolo do MAG I
 *
 * O que estes casos guardam nao e "o modulo compila": e a SEQUENCIA DE BYTES,
 * que e a unica coisa que o analisador do outro lado do fio enxerga. Um byte
 * trocado aqui so apareceria com o MAG na bancada, e ai custaria uma viagem.
 *
 * O transporte de teste guarda tudo o que sairia pela serial, e os casos
 * conferem byte a byte -- inclusive o CR, que o documento exige no fim de
 * cada mensagem e que e o tipo de coisa que se esquece.
 * ---------------------------------------------------------------------- */
/* Adiantamento do relogio, so para teste. Definido AQUI, antes do primeiro
 * uso, e nao junto do tick_get_cb la embaixo -- em C++ a ordem importa.
 *
 * O tempo do LVGL no simulador sai de um QElapsedTimer, isto e, do relogio de
 * verdade; por isso lv_tick_inc() nao move nada aqui. Enquanto a tela de
 * calibracao levava 5,4 s dava para esperar de verdade. Agora ela leva 40 s,
 * porque acompanha o MAG, e esperar isso numa suite de 600 casos e inviavel.
 *
 * Adiantar NAO e pular para o fim: um temporizador do LVGL dispara UMA vez por
 * chamada de lv_timer_handler(), nao uma por periodo vencido. Saltar 40 s de
 * uma vez faria a calibracao andar um passo so. Por isso salta-se de periodo
 * em periodo. */
static qint64 s_tickSalto = 0;

static QByteArray magSaida;

/* Transporte que sempre recusa: reproduz o CDC com o cabo fora. */
static bool magTransporteQueFalha(const uint8_t *, uint16_t) { return false; }

static bool magTransporteDeTeste(const uint8_t * dados, uint16_t n)
{
    magSaida.append(reinterpret_cast<const char *>(dados), n);
    return true;
}

static void runMagTests(void)
{
    magSetTransport(magTransporteDeTeste);
    magReset();
    magSaida.clear();

    navCheck("o MAG comeca ocioso", magEstado() == MAG_OCIOSO);

    /* --- autocalibracao --- */
    navCheck("autocal e aceita quando ocioso", magAutoCal());
    navCheck("autocal manda dois bytes", magSaida.size() == 2);
    /* ⚠ O LITERAL E DE PROPOSITO, e nao repeticao da constante.
     *
     * Comparar magSaida.at(0) com MAG_CMD_AUTOCAL confere a CONSTANTE CONTRA
     * ELA MESMA: mexe no #define e o caso continua verde, provando so que o
     * byte chegou ao transporte -- nunca QUAL byte. Ate 31/08 isso era o certo
     * a fazer, porque o valor estava em disputa entre o documento e a mensagem.
     * Deixou de estar: quem conhece o modulo fechou em 0xC1/0xCB/0xCF. Com o
     * valor decidido, o teste passa a guardar o valor. */
    navCheck("autocal manda 0xC1, o byte acordado em 31/08",
             (uint8_t)magSaida.at(0) == 0xC1u);
    navCheck("e a constante nao foi trocada por baixo",
             MAG_CMD_AUTOCAL == 0xC1u);
    navCheck("e termina em CR, como o protocolo exige",
             (uint8_t)magSaida.at(1) == 0x0Du);
    /* ⚠ A REGRA, e nao a formula: a tela nao pode dizer "aprovada" antes de o
     * MAG estar pronto. Ate 31/08 a tela levava 5,4 s contra 40 s do MAG, e
     * quem apertasse "Iniciar teste" naquela janela comecava um exame do nosso
     * lado com o 0xCB nunca saindo -- a recusa de magIniciaExame() e
     * descartada de proposito. Compara DURACAO com DURACAO; nao repete a
     * divisao, senao conferiria a conta contra ela mesma. */
    navCheck("a tela de calibracao DO APARELHO nao termina antes do MAG",
             testFlowCalDuracaoAparelhoMs() >= MAG_AUTOCAL_MS);
    /* No simulador, 1 s por sensor (22/09/2026): la nao ha MAG aquecendo. O
     * caso de cima continua cobrando o aparelho, que nao mudou. */
    navCheck("no simulador a calibracao leva 1 s por sensor (3 s)",
             testFlowCalDuracaoMs() == 3000u);

    navCheck("durante a autocal o estado e CALIBRANDO",
             magEstado() == MAG_CALIBRANDO);

    /* --- a espera de 40 s e uma REGRA, nao uma recomendacao --- */
    navCheck("exame e RECUSADO antes de a calibracao terminar",
             !magIniciaExame());
    magSaida.clear();
    magTick(39000);
    navCheck("faltando 1 s ainda recusa", !magIniciaExame());
    navCheck("e nada foi enviado nas recusas", magSaida.isEmpty());
    navCheck("ainda calibrando a 1 s do fim", magEstado() == MAG_CALIBRANDO);
    navCheck("e o tempo que falta bate", magFaltaCalibracaoMs() == 1000u);

    magTick(1000);
    navCheck("terminados os 40 s, fica PRONTO", magEstado() == MAG_PRONTO);
    navCheck("e nao falta mais tempo", magFaltaCalibracaoMs() == 0u);

    /* Um tique grande demais nao pode dar a volta no unsigned. */
    magReset();
    magAutoCal();
    magTick(999999u);
    navCheck("tique maior que a espera nao estoura", magEstado() == MAG_PRONTO);

    /* --- exame --- */
    magSaida.clear();
    navCheck("com a calibracao pronta, o exame comeca", magIniciaExame());
    navCheck("iniciar exame manda 0xCB, o byte acordado",
             magSaida.size() == 2 && (uint8_t)magSaida.at(0) == 0xCBu);
    navCheck("e a constante de inicio nao foi trocada",
             MAG_CMD_EXAM_START == 0xCBu);
    navCheck("iniciar exame tambem termina em CR",
             (uint8_t)magSaida.at(1) == MAG_EOM);
    navCheck("em exame, o estado diz isso", magEstado() == MAG_EM_EXAME);

    /* "Pedir amostra" (0xEB) saiu em 26/11/2026: no protocolo B01.40 o MAG
     * publica um quadro por respiracao sem que se peca, e 0xEB seria comando
     * desconhecido. Os casos dele sairam junto. */

    navCheck("recalibrar no meio do exame e recusado", !magAutoCal());

    magSaida.clear();
    navCheck("encerrar exame e aceito", magEncerraExame());
    navCheck("encerrar manda 0xCF, o byte acordado",
             magSaida.size() == 2 && (uint8_t)magSaida.at(0) == 0xCFu);
    navCheck("e a constante de encerrar nao foi trocada",
             MAG_CMD_EXAM_END == 0xCFu);

    /* Volta para PRONTO e nao para OCIOSO: dois exames seguidos nao devem
     * custar 40 s de espera cada. */
    navCheck("depois de encerrar continua calibrado", magEstado() == MAG_PRONTO);
    navCheck("segundo exame comeca sem recalibrar", magIniciaExame());
    magEncerraExame();

    navCheck("encerrar duas vezes nao vale", !magEncerraExame());

    /* --- sem transporte o fluxo continua andando ---
     *
     * E o caso do kit de avaliacao enquanto nao houver o conversor no CN1:
     * ninguem escuta, e ainda assim o aparelho tem de poder calibrar e
     * examinar. */
    magSetTransport(nullptr);
    magReset();
    navCheck("sem transporte, autocal ainda e aceita", magAutoCal());
    magTick(MAG_AUTOCAL_MS);
    navCheck("sem transporte, o exame ainda comeca", magIniciaExame());

    /* --- TRANSPORTE QUE FALHA NAO PODE CONGELAR A MAQUINA ---
     *
     * Este e o caso normal da bancada: o CDC registrado e o cabo FORA. Ate
     * 29/08/2026 o enviaCmd devolvia o resultado do transporte e quem chamava
     * desistia da transicao -- entao o aparelho parava de calibrar e de
     * examinar sem dizer nada, e so quando o USB entrou.
     *
     * Os casos acima nao pegavam: o transporte de teste sempre devolve true, e
     * o caso "sem transporte" usa nullptr, que e outro caminho. Faltava
     * justamente o do meio.
     *
     * Apontado por revisao independente. */
    magSetTransport(magTransporteQueFalha);
    magReset();
    navCheck("com transporte falhando, autocal ainda e aceita", magAutoCal());
    navCheck("e o estado ANDA mesmo sem ninguem ouvir",
             magEstado() == MAG_CALIBRANDO);
    magTick(MAG_AUTOCAL_MS);
    navCheck("os 40 s terminam do mesmo jeito", magEstado() == MAG_PRONTO);
    navCheck("e o exame comeca", magIniciaExame());
    navCheck("estado de exame alcancado", magEstado() == MAG_EM_EXAME);

    /* O que a falha NAO pode fazer e passar despercebida. */
    navCheck("as falhas de envio foram contadas", magFalhasEnvio() == 2u);
    navCheck("encerrar tambem anda", magEncerraExame());
    navCheck("e conta a terceira falha", magFalhasEnvio() == 3u);

    magSetTransport(nullptr);
    magReset();
    navCheck("magReset zera o contador de falhas", magFalhasEnvio() == 0u);
}

/* ---- MAG B01.40: o protocolo de verdade (26/11/2026) ----------------------
 *
 * O documento "Protocolo de Comunicacao Serial MAG - EVOG1", firmware B01.40,
 * chegou em 26/11/2026. Estes casos passam BYTES pela fila (magRx.c) e pelo
 * leitor (magProto.c), e o quadro pelo backend (magSensor.c), que e o caminho
 * do firmware DEMO=0 menos a interrupcao. O quadro de referencia e o EXEMPLO
 * DO PROPRIO DOCUMENTO, secao 7.1, e os valores esperados estao escritos como
 * literais: comparar com a conta do proprio leitor conferiria a conta contra
 * ela mesma.
 *
 * O que NAO esta aqui: a interrupcao da UART4 (mag_uart.c nao compila no
 * simulador) e o MAG de verdade, que so a bancada mostra. */
static void magAlimenta(const QByteArray & b)
{
    QVector<uint16_t> v;
    for(char c : b) v.push_back((uint8_t)c);
    magProtoRecebe(v.data(), (uint16_t)v.size());
}

static void runMagB0140Tests()
{
    /* "\x03" separado do resto: "\x030042" seria lido como um escape so. */
    const QByteArray ex = QByteArray("\x03") + "0042;072;0.68;0.31;0.26;10.20;16.84;4.82;015\r\n";
    magQuadroExame_t q{};
    magResposta_t    r{};
    int32_t          m = 0;

    /* --- o exemplo do documento --- */
    magProtoReset();
    magAlimenta(ex);
    bool ok = magProtoQuadro(&q);
    navCheck("MAG B01.40: o exemplo do documento e lido", ok);
    navCheck("MAG B01.40: tempo 42 s e FC 72", ok && q.t_s == 42u && q.fc_bpm == 72u);
    navCheck("MAG B01.40: volume do ciclo 0.68 L vira 680 mL", ok && q.veCiclo_mL == 680);
    navCheck("MAG B01.40: VO2 0.31 L/min vira 310 mL/min e VCO2 0.26 vira 260",
             ok && q.vo2_mLmin == 310 && q.vco2_mLmin == 260);
    navCheck("MAG B01.40: VE 10.20 L/min, O2 16.84 %, CO2 4.82 %, FR 15",
             ok && q.ve_mLmin == 10200 && q.o2_mpct == 16840 && q.co2_mpct == 4820 && q.fr_rpm == 15u);
    navCheck("MAG B01.40: o mesmo quadro nao e entregue duas vezes", !magProtoQuadro(&q));

    /* --- chegando aos pedacos --- */
    magProtoReset();
    for(char c : ex) magAlimenta(QByteArray(1, c));
    q = magQuadroExame_t{};
    ok = magProtoQuadro(&q);
    navCheck("MAG B01.40: um byte por vez da o mesmo quadro",
             ok && q.vo2_mLmin == 310 && q.o2_mpct == 16840 && q.fr_rpm == 15u);

    /* --- corte (byte estragado ou perdido) no meio --- */
    magProtoReset();
    {
        QVector<uint16_t> v;
        for(int i = 0; i < 20; i++) v.push_back((uint8_t)ex[i]);
        v.push_back(MAG_RX_CORTE);
        for(int i = 20; i < ex.size(); i++) v.push_back((uint8_t)ex[i]);
        magProtoRecebe(v.data(), (uint16_t)v.size());
    }
    navCheck("MAG B01.40: corte no meio joga o quadro fora",
             !magProtoQuadro(&q) && magProtoContagem()->cortados == 1u);
    magAlimenta(ex);
    navCheck("MAG B01.40: e o quadro seguinte, inteiro, entra",
             magProtoQuadro(&q) && q.vo2_mLmin == 310);

    /* --- inicio novo no meio de um quadro --- */
    magProtoReset();
    magAlimenta(ex.left(25) + ex);
    ok = magProtoQuadro(&q);
    navCheck("MAG B01.40: inicio novo no meio descarta o pedaco e le o novo",
             ok && q.vo2_mLmin == 310 && magProtoContagem()->cortados == 1u &&
             magProtoContagem()->quadrosExame == 1u);

    /* --- o texto de diagnostico da calibracao (secao 8) --- */
    magProtoReset();
    magAlimenta("Rep: 3\r\nCounts: 12345.678\r\nGain: 1.0\r\n");
    navCheck("MAG B01.40: texto da calibracao nao vira quadro nem resposta",
             !magProtoQuadro(&q) && magProtoContagem()->respostas == 0u &&
             magProtoContagem()->descartados >= 30u);

    /* --- formato estrito: sem checksum, e a unica defesa --- */
    struct { const char * nome; const char * corpo; } ruins[] = {
        { "oito campos",       "0042;072;0.68;0.31;0.26;10.20;16.84;4.82" },
        { "dez campos",        "0042;072;0.68;0.31;0.26;10.20;16.84;4.82;015;1" },
        { "letra no numero",   "0042;072;0.68;0.3l;0.26;10.20;16.84;4.82;015" },
        { "campo vazio",       "0042;072;;0.31;0.26;10.20;16.84;4.82;015" },
        { "quatro casas",      "0042;072;0.68;0.3100;0.26;10.20;16.84;4.82;015" },
        { "ponto em campo inteiro", "0042;07.2;0.68;0.31;0.26;10.20;16.84;4.82;015" },
        { "virgula decimal",   "0042;072;0,68;0.31;0.26;10.20;16.84;4.82;015" },
    };
    for(const auto & ru : ruins) {
        magProtoReset();
        magAlimenta(QByteArray("\x03") + ru.corpo + "\r\n");
        QByteArray nome = QByteArray("MAG B01.40: recusa quadro com ") + ru.nome;
        navCheck(nome.constData(), !magProtoQuadro(&q) && magProtoContagem()->recusados == 1u);
    }

    magProtoReset();
    magAlimenta(QByteArray("\x03") + QByteArray(90, '1') + "\r\n");
    navCheck("MAG B01.40: quadro maior que 80 e recusado",
             !magProtoQuadro(&q) && magProtoContagem()->recusados == 1u);
    magAlimenta(ex);
    navCheck("MAG B01.40: e o seguinte entra", magProtoQuadro(&q));

    /* --- respostas e eventos (secoes 3 e 8) --- */
    magProtoReset();
    magAlimenta(QByteArray("\xD1") + "0\r" + QByteArray("\xE0") + "\r" + QByteArray("\xF1") + "0\r");
    bool r1 = magProtoResposta(&r) && r.codigo == 0xD1u && r.n == 1u && r.texto[0] == '0';
    bool r2 = magProtoResposta(&r) && r.codigo == 0xE0u && r.n == 0u;
    bool r3 = magProtoResposta(&r) && r.codigo == 0xF1u && r.n == 1u && r.texto[0] == '0';
    navCheck("MAG B01.40: respostas em ordem: 0xD1 \"0\", 0xE0, 0xF1 \"0\"", r1 && r2 && r3);
    navCheck("MAG B01.40: e a fila de respostas esvazia", !magProtoResposta(&r));

    magProtoReset();
    magAlimenta(QByteArray("\x02") + "1.25 30.00 d\r");
    navCheck("MAG B01.40: quadro de VVM e contado e nao vira quadro de exame",
             !magProtoQuadro(&q) && magProtoContagem()->quadrosVvm == 1u);

    /* --- numeros, sem strtod --- */
    navCheck("MAG B01.40: \"-87.01\" vale -87010 milesimos",
             magProtoLeMilesimos("-87.01", 6, &m) && m == -87010);
    navCheck("MAG B01.40: \"0.5\" vale 500, sem erro de arredondamento",
             magProtoLeMilesimos("0.5", 3, &m) && m == 500);
    navCheck("MAG B01.40: \"12.\" e \".5\" sao recusados",
             !magProtoLeMilesimos("12.", 3, &m) && !magProtoLeMilesimos(".5", 2, &m));

    /* --- a fila --- */
    uint16_t buf[MAG_RX_TAM];
    uint16_t n;
    magRxReset();
    {
        bool emOrdem = true;
        uint32_t posto = 0, lido = 0;
        for(int rodada = 0; rodada < 5; rodada++) {
            for(int i = 0; i < 300; i++) magRxPoe((uint8_t)(posto++ & 0xFFu));
            n = magRxTira(buf, MAG_RX_TAM);
            for(uint16_t i = 0; i < n; i++) { if(buf[i] != (lido & 0xFFu)) emOrdem = false; lido++; }
        }
        navCheck("MAG B01.40: a fila devolve 1500 bytes em ordem, dando a volta",
                 emOrdem && lido == 1500u && magRxPerdidos() == 0u);
    }
    magRxReset();
    for(int i = 0; i < 1100; i++) magRxPoe(0x41u);
    navCheck("MAG B01.40: fila cheia guarda 1023 e conta 77 perdidos", magRxPerdidos() == 77u);
    n = magRxTira(buf, MAG_RX_TAM);
    navCheck("MAG B01.40: e devolve os 1023", n == 1023u);
    magRxPoe(0x42u);
    n = magRxTira(buf, MAG_RX_TAM);
    navCheck("MAG B01.40: o primeiro byte depois do buraco vem precedido de corte",
             n == 2u && buf[0] == MAG_RX_CORTE && buf[1] == 0x42u);
    magRxReset();
    magRxPoe(1u); magRxCorta(); magRxPoe(2u);
    n = magRxTira(buf, MAG_RX_TAM);
    navCheck("MAG B01.40: o corte entra na posicao em que aconteceu",
             n == 3u && buf[0] == 1u && buf[1] == MAG_RX_CORTE && buf[2] == 2u);

    /* --- fila e leitor juntos, como no laco do firmware --- */
    magRxReset();
    magProtoReset();
    for(char c : ex) magRxPoe((uint8_t)c);
    n = magRxTira(buf, MAG_RX_TAM);
    magProtoRecebe(buf, n);
    navCheck("MAG B01.40: da fila ao leitor, o quadro chega", magProtoQuadro(&q) && q.vco2_mLmin == 260);

    /* --- o backend: unidades da tela --- */
    sensorReading_t sr{};
    magProtoReset();
    magAlimenta(ex);
    magProtoQuadro(&q);
    magSensorConverte(&q, &sr);
    navCheck("MAG B01.40: no backend, VO2 310 e VCO2 260 mL/min", sr.VO2 == 310.0f && sr.VCO2 == 260.0f);
    navCheck("MAG B01.40: VT 680 mL, VE 10,2 L/min e FR 15",
             sr.VT == 680u && qAbs(sr.VE - 10.2f) < 1e-4f && sr.FR == 15u);
    navCheck("MAG B01.40: FeO2 16,84 % e FeCO2 4,82 %",
             qAbs(sr.FeO2 - 16.84f) < 1e-4f && qAbs(sr.FeCO2 - 4.82f) < 1e-4f);
    navCheck("MAG B01.40: FiO2 e a suposta, ar ambiente (decisao do RT em aberto)",
             sr.FiO2 == MAG_FIO2_SUPOSTA_PCT && MAG_FIO2_SUPOSTA_PCT == 20.93f);
    navCheck("MAG B01.40: quadro bom nao tem fault", !sr.fault);

    magProtoReset();
    magAlimenta(QByteArray("\x03") + "0050;000;0.70;0.30;0.25;10.00;16.90;0.00;014\r\n");
    magProtoQuadro(&q);
    magSensorConverte(&q, &sr);
    navCheck("MAG B01.40: CO2 0.00 e indisponivel: o quadro sai com fault", sr.fault);
    magProtoReset();
    magAlimenta(QByteArray("\x03") + "0050;000;0.00;0.00;0.00;0.00;16.90;4.10;000\r\n");
    magProtoQuadro(&q);
    magSensorConverte(&q, &sr);
    navCheck("MAG B01.40: ciclo nao fechado (VO2, VE e FR zerados) sai com fault", sr.fault);

    const sensorBackend_t * be = magSensorBackend();
    be->init();
    navCheck("MAG B01.40: sem quadro, o backend nao entrega nada", !be->poll(&sr));
    magAlimenta(ex);
    bool p1 = be->poll(&sr);
    uint32_t s1 = sr.seq;
    magAlimenta(ex);
    bool p2 = be->poll(&sr);
    navCheck("MAG B01.40: cada quadro entregue uma vez, sequencial sem buraco",
             p1 && p2 && s1 == 1u && sr.seq == 2u && !be->poll(&sr));

    /* --- o mag.c acompanha as respostas --- */
    magSetTransport(nullptr);
    magReset();
    magProtoReset();
    magAlimenta(QByteArray("\xD1") + "1\r" + QByteArray("\xD2") + "1\r" + QByteArray("\xF1") + "0\r" +
                QByteArray("\xE0") + "\r" + QByteArray("\xB0") + "5\r");
    magTick(0);
    navCheck("MAG B01.40: Autocal recusado (0xD1 \"1\") conta uma recusa, e 0xD2 \"1\" nao",
             magRecusas() == 1u);
    navCheck("MAG B01.40: 0xF1 \"0\" conta como voltei a IDLE", magLivres() == 1u);
    navCheck("MAG B01.40: 0xE0 conta como comando desconhecido", magDesconhecidos() == 1u);
    navCheck("MAG B01.40: 0xB0 \"5\" diz que o MAG esta em exame", magEstadoRemoto() == 5);
    magReset();
    navCheck("MAG B01.40: magReset esquece recusas e estado remoto",
             magEstadoRemoto() == -1 && magRecusas() == 0u && magLivres() == 0u);

    /* --- nada do que mandamos e letra de fabrica (secao 9) --- */
    {
        const uint8_t nossos[] = { MAG_CMD_AUTOCAL, MAG_CMD_EXAM_START, MAG_CMD_EXAM_END,
                                   MAG_CMD_ESTADO, MAG_CMD_VERSAO, MAG_CMD_AQUECE,
                                   MAG_CMD_VE_ALTA, MAG_CMD_VE_BAIXA, MAG_EOM };
        bool limpo = true;
        for(uint8_t c : nossos) {
            if((c >= 'a' && c <= 'f') || c == 's' || c == 'X') limpo = false;
        }
        navCheck("MAG B01.40: nenhum byte que mandamos e letra de fabrica (a-f, s, X)", limpo);
    }

    magProtoReset();
    magRxReset();
    magReset();
}

/* ---- RESUMO DIARIO: examDaily.c e o painel do botao Info ------------------
 *
 * DATA E FUSO FORCADOS. Caso que dependesse de hoje passaria sozinho amanha —
 * e o defeito do "teste verde conforme o calendario". 1790042400 e 22/09/2026
 * 02:00 UTC, ou seja 21/09/2026 23:00 no fuso -03:00: duas horas de exame a
 * partir dai cruzam a meia-noite LOCAL, e nao a de UTC, que caiu tres horas
 * antes. Se a conta usasse UTC, os dois dias sairiam 22/09 e nada mais. */
static void runDailyTests()
{
    const int16_t fusoAntes = appUtcOffsetMin();
    appSetUtcOffsetMin(-180);

    const uint32_t T0 = 1790042400u;
    examSample_t s;

    examDailyReset(T0, 10000u);
    for(uint32_t i = 0; i < 720; i++) {           /* 23:00 ate 00:59:50 */
        memset(&s, 0, sizeof(s));
        s.t_s = i * 10u;
        const bool dia1 = (i < 360);
        s.REE = dia1 ? 2000.0f : 1800.0f;
        if(dia1 && i < 180) s.flags |= EXAM_FLAG_STEADY;
        if(i == 100 || i == 500) s.flags |= EXAM_FLAG_MARKER;
        /* 60 invalidas no segundo dia, com REE absurdo: se a media as contasse,
         * o 1800 viraria ~2.400. */
        if(!dia1 && i >= 400 && i < 460) {
            s.invalidWhy = 1u;
            s.REE = 9999.0f;
            s.flags |= EXAM_FLAG_SUSPECT;
        }
        examDailyAdd(&s);
    }

    const examDay_t * d1 = examDailyDay(0);
    const examDay_t * d2 = examDailyDay(1);
    navCheck("diario: duas horas cruzando a meia-noite viram dois dias",
             examDailyCount() == 2 && d1 && d2);
    if(d1 && d2) {
        navCheck("diario: o primeiro dia e 21/09/2026 (hora LOCAL, nao UTC)",
                 d1->year == 2026 && d1->month == 9 && d1->mday == 21);
        navCheck("diario: o segundo e 22/09/2026",
                 d2->year == 2026 && d2->month == 9 && d2->mday == 22);
        navCheck("diario: 360 amostras em cada um",
                 d1->samples == 360 && d2->samples == 360);
        float m1 = 0, m2 = 0;
        navCheck("diario: media do primeiro dia 2000",
                 examDailyMeanREE(d1, &m1) && fabsf(m1 - 2000.0f) < 0.5f);
        navCheck("diario: a media do segundo ignora as 60 invalidas (1800, nao ~2.400)",
                 examDailyMeanREE(d2, &m2) && fabsf(m2 - 1800.0f) < 0.5f && d2->valid == 300);
        navCheck("diario: um marcador em cada dia", d1->markers == 1 && d2->markers == 1);
        navCheck("diario: estavel conta so entre as validas (180 de 360)",
                 d1->steady == 180 && d1->valid == 360);
        navCheck("diario: uma hora coberta no primeiro dia", examDailyCoveredSec(d1) == 3600u);
    }

    /* O PAINEL, pelo botao Info. Sem gravacao: os dois dias sao passado. */
    examFlowAbort();
    examFlowEnterMonitoring();
    lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_t * dd = calorimeterDailyDropdown();
    char op[32] = {0};
    lv_dropdown_get_selected_str(dd, op, sizeof(op));
    navCheck("diario: o seletor tem os dois dias", lv_dropdown_get_option_count(dd) == 2);
    navCheck("diario: e abre no mais recente, 22/09/2026", strcmp(op, "22/09/2026") == 0);
    navCheck("diario: o painel mostra a media DESSE dia (1.800)",
             strstr(lv_label_get_text(calorimeterDailyEnergy()), "1.800") != NULL);
    lv_dropdown_set_selected(dd, 1);
    lv_obj_send_event(dd, LV_EVENT_VALUE_CHANGED, NULL);
    navCheck("diario: escolher o outro dia troca o numero (2.000)",
             strstr(lv_label_get_text(calorimeterDailyEnergy()), "2.000") != NULL);
    navCheck("diario: dia passado mostra amostras validas, e nao a variacao de agora",
             strstr(lv_label_get_text(calorimeterDailyQuality()), TXT(STR_DAILY_VALID)) != NULL &&
             strstr(lv_label_get_text(calorimeterDailyQuality()), TXT(STR_INFO_VARIATION)) == NULL);
    loadCalorimeterScreen();              /* fecha o painel */

    /* SEM RELOGIO: nada de data inventada, dias por blocos de 24 h. */
    examDailyReset(0u, 10000u);
    for(uint32_t t = 0; t <= 90000u; t += 10000u) {
        memset(&s, 0, sizeof(s));
        s.t_s = t;
        s.REE = 1500.0f;
        examDailyAdd(&s);
    }
    navCheck("diario: sem relogio, 'Dia 1' e 'Dia 2' por blocos de 24 h e sem data",
             examDailyCount() == 2 && examDailyDay(0)->year == 0 &&
             examDailyDay(0)->dayNumber == 1 && examDailyDay(1)->dayNumber == 2);

    /* MAIS DE UM MES: soma no ultimo e avisa, em vez de perder amostra calado. */
    examDailyReset(T0, 10000u);
    for(uint32_t dia = 0; dia < 40; dia++) {
        memset(&s, 0, sizeof(s));
        s.t_s = dia * 86400u;
        s.REE = 1500.0f;
        examDailyAdd(&s);
    }
    navCheck("diario: passando de 31 dias, fica em 31, avisa e nao perde amostra",
             examDailyCount() == EXAM_DAILY_MAX && examDailyOverflow() &&
             examDailyDay(EXAM_DAILY_MAX - 1)->samples == 10);

    /* PELO CAMINHO DE VERDADE: examFlowTick grava e o diario acompanha.
     *
     * Soma de todos os dias, e nao "um dia com 3": o relogio aqui e o de
     * agora, e tres amostras a partir de 23:59:50 caem em dois dias. O caso
     * nao pode depender da hora em que a bateria roda. */
    examFlowAbort();
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    for(int i = 0; i < 3; i++) examFlowTick(10000);
    uint32_t total = 0;
    for(uint16_t i = 0; i < examDailyCount(); i++) total += examDailyDay(i)->samples;
    navCheck("diario: gravando, cada amostra gravada entra no resumo", total == 3);
    examFlowAbort();

    /* O RESUMO DO EXAME ANTERIOR NAO VAZA PARA O SEGUINTE (24/09/2026, R3-04).
     *
     * O resumo so era zerado ao comecar a gravar. Ate la o painel Info do exame
     * seguinte mostrava o "Medido" e o "% estavel" do anterior com o nome do
     * paciente novo, inclusive de um exame que o abortar tinha acabado de
     * apagar. Os dois caminhos que abrem um exame novo: abortar gravando, e
     * comecar um cadastro. */
    {
        examFlowEnterMonitoring();
        examFlowStartRecording();
        hmbl.sensorData.REE = 2464.0f;
        examFlowMarker();
        for(int i = 0; i < 3; i++) examFlowTick(10000);
        navCheck("R3-04: gravando, o resumo e o marcador do exame existem",
                 examDailyCount() > 0 && examFlowMarkerCount() == 1);
        examFlowAbort();
        navCheck("R3-04: abortar gravando esquece o resumo do exame apagado",
                 examDailyCount() == 0);
        navCheck("R3-04: e a contagem de marcadores dele", examFlowMarkerCount() == 0);

        /* O PAINEL, no exame seguinte, antes de gravar: tem de ser o de agora. */
        examFlowEnterMonitoring();
        hmbl.sensorData.REE = 1500.0f;
        lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
        navCheck("R3-04: o Info do exame seguinte e o de agora, e nao o do apagado",
                 strstr(lv_label_get_text(calorimeterDailyQuality()), TXT(STR_INFO_VARIATION)) != NULL &&
                 strstr(lv_label_get_text(calorimeterDailyEnergy()), "2.464") == NULL);
        loadCalorimeterScreen();              /* fecha o painel */

        /* CADASTRO NOVO com o resumo de um exame finalizado ainda na memoria. */
        examDailyReset(T0, 10000u);
        memset(&s, 0, sizeof(s));
        s.REE = 2464.0f;
        examDailyAdd(&s);
        examFlowStartSetup();
        navCheck("R3-04: comecar um cadastro novo esquece o resumo do exame anterior",
                 examDailyCount() == 0 && examFlowMarkerCount() == 0);
        examFlowAbort();
    }

    appSetUtcOffsetMin(fusoAntes);
    navCheck("diario: fuso restaurado ao final", appUtcOffsetMin() == fusoAntes);
}

/* ---- PESO E ALTURA PERSISTEM (relato de 21/09/2026) ----------------------
 *
 * "A altura e o peso cadastrados nao ficam gravados ou se perdem apos o fluxo
 * de salvamento/reinicializacao." O caminho inteiro, pela tela, na ordem em que
 * o operador faz:
 *
 *   1. cadastra pelo formulario e toca Continuar;
 *   2. grava um exame;
 *   3. o aparelho reinicia — o paciente corrente vive so em RAM (o
 *      settingsStore grava ajustes, nao paciente), entao ele some;
 *   4. "Buscar paciente", escolhe o nome, volta ao cadastro.
 *
 * E o segundo caminho, dentro da mesma sessao: digita peso e altura e SO
 * DEPOIS toca "Buscar paciente" para achar o nome. */
static void runPatientPersistTests()
{
    examFlowAbort();
    examStoreInstallSimBackend();

    /* NOME UNICO POR RODADA, e o exame apagado no fim. A primeira versao usava
     * "Persiste Silva" fixo, e a sabotagem de nao salvar o peso passou em quase
     * tudo: a busca achava exames de RODADAS ANTERIORES, gravados direito, na
     * pasta de dados que sobrevive entre execucoes. O caso tem de depender so
     * do que ele mesmo grava. */
    char nome[40];
    lv_snprintf(nome, sizeof(nome), "Persiste %u",
                (unsigned)(QDateTime::currentMSecsSinceEpoch() % 100000000));

    /* 1. cadastro pelo formulario */
    examFlowEnterSetup();
    patientSetFieldsForTest(nome, "01/02/1960", 73, 168, MALE);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    if(examFlowState() == EXAM_SETUP)          /* primeiro toque so avisava */
        lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("persistencia: o Continuar leva 73 kg e 168 cm ao modelo",
             hmbl.patient.weightKg == 73 && hmbl.patient.heightCm == 168);

    /* 2. grava um exame */
    examFlowEnterMonitoring();
    examFlowStartRecording();
    for(int i = 0; i < 3; i++) examFlowTick(10000);
    const uint32_t id = examFlowFinish();
    examHeader_t h;
    navCheck("persistencia: o cabecalho do exame grava 73 kg e 168 cm",
             id != 0 && examStoreReadHeader(id, &h) && h.weightKg == 73 && h.heightCm == 168);

    /* 3. reinicio */
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));

    /* 4. buscar pela tela e escolher */
    loadCalPatientsScreen();
    lv_textarea_set_text(calPatientsFilter(), nome);
    lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(calPatientsRow(0), LV_EVENT_CLICKED, NULL);
    navCheck("persistencia: depois de reiniciar, escolher o paciente traz o nome",
             QString(hmbl.patient.name) == QString(nome));
    navCheck("persistencia: e traz o peso gravado (73 kg)", hmbl.patient.weightKg == 73);
    navCheck("persistencia: e a altura gravada (168 cm)", hmbl.patient.heightCm == 168);
    navCheck("persistencia: e o cadastro MOSTRA os dois nos campos",
             QString(lv_textarea_get_text(patientWeightField())) == "73" &&
             QString(lv_textarea_get_text(patientHeightField())) == "168");

    /* Trazer do exame anterior pede conferencia: o primeiro Continuar avisa de
     * onde vieram, com a data, e so o segundo segue. */
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("persistencia: o primeiro Continuar pede para conferir o que veio do exame",
             examFlowState() == EXAM_SETUP &&
             QString(lv_label_get_text(patientMissingLabel())).contains("/"));
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("persistencia: e o segundo segue, com os valores intactos",
             examFlowState() != EXAM_SETUP &&
             hmbl.patient.weightKg == 73 && hmbl.patient.heightCm == 168);

    /* O OUTRO CAMINHO: digitado antes de Buscar. O modelo guarda o paciente
     * ANTERIOR (90 kg, 180 cm), que e o que o cadastro mostra ao abrir. */
    examFlowAbort();
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "Outro Paciente");
    hmbl.patient.weightKg = 90;
    hmbl.patient.heightCm = 180;
    examFlowEnterSetup();
    lv_textarea_set_text(patientWeightField(), "64");
    lv_textarea_set_text(patientHeightField(), "159");
    lv_obj_send_event(patientSearchButton(), LV_EVENT_CLICKED, NULL);
    lv_textarea_set_text(calPatientsFilter(), nome);
    lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(calPatientsRow(0), LV_EVENT_CLICKED, NULL);
    navCheck("persistencia: peso digitado ANTES de Buscar sobrevive a escolha (64 kg)",
             QString(lv_textarea_get_text(patientWeightField())) == "64");
    navCheck("persistencia: e a altura digitada tambem (159 cm)",
             QString(lv_textarea_get_text(patientHeightField())) == "159");

    /* E o que NAO foi mexido nao pode ficar do paciente anterior. */
    examFlowAbort();
    hmbl.patient.weightKg = 90;
    hmbl.patient.heightCm = 180;
    examFlowEnterSetup();
    lv_obj_send_event(patientSearchButton(), LV_EVENT_CLICKED, NULL);
    lv_textarea_set_text(calPatientsFilter(), nome);
    lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(calPatientsRow(0), LV_EVENT_CLICKED, NULL);
    navCheck("persistencia: sem digitar, o peso do paciente ANTERIOR nao fica (vem 73, nao 90)",
             QString(lv_textarea_get_text(patientWeightField())) == "73");

    examFlowAbort();
    patientArchiveForgetRestored();
    if(id) examStoreDelete(id);
}

static void runCivilTimeTests()
{
    /* --- 1. tabela explicita, conferida contra timegm() --- */
    civilExpect("epoch 1970-01-01 00:00:00", 1970,1,1,0,0,0,            0u);
    civilExpect("epoch 2000-01-01 (bissexto de seculo)", 2000,1,1,0,0,0, 946684800u);
    civilExpect("epoch 2024-02-29 12:00:00", 2024,2,29,12,0,0,          1709208000u);
    civilExpect("epoch 2024-12-31 23:59:59", 2024,12,31,23,59,59,       1735689599u);
    civilExpect("epoch 2025-01-01 00:00:00", 2025,1,1,0,0,0,            1735689600u);
    civilExpect("epoch 2038-01-19 03:14:07", 2038,1,19,3,14,7,          2147483647u);
    civilExpect("epoch 2038-01-19 03:14:08 (alem do time_t de 32 bits)",
                2038,1,19,3,14,8,                                       2147483648u);
    civilExpect("epoch 2099-12-31 23:59:59 (teto do RTC)", 2099,12,31,23,59,59,
                                                            4102444799u);

    /* --- 2. datas que nao existem, e faixa --- */
    civilReject("ano 1900 (RTC sem dominio de backup)", 1900,1,1,0,0,0);
    civilReject("29/02 em ano nao bissexto",            2023,2,29,0,0,0);
    civilReject("31 de abril",                          2026,4,31,0,0,0);
    civilReject("dia 0",                                2026,8,0,0,0,0);
    civilReject("dia negativo",                         2026,8,-1,0,0,0);
    civilReject("mes 0",                                2026,0,1,0,0,0);
    civilReject("mes 13",                               2026,13,1,0,0,0);
    civilReject("hora 24",                              2026,8,11,24,0,0);
    civilReject("minuto 60",                            2026,8,11,23,60,0);
    civilReject("segundo 60",                           2026,8,11,23,59,60);
    civilReject("ano 2100 (acima do teto do RTC)",      2100,1,1,0,0,0);

    /* A forma exata que o driver devolve quando HAL_RTC_GetTime/GetDate falham:
     * struct zerada. E o caso que faz appNowEpoch() devolver 0 em vez de um
     * carimbo plausivel. Ver a limitacao registrada no ESTADO_DO_PROJETO.md:
     * o RTC do simulador nao tem como falhar, entao o que se verifica aqui e a
     * recusa da conversao, nao o caminho inteiro. */
    {
        struct tm zerada = {};
        uint32_t e = 0xDEADBEEF;
        navCheck("struct zerada do driver e recusada",
                 !civilToEpoch(&zerada, &e) && e == 0xDEADBEEF);
    }

    /* --- 3. varredura exaustiva: 1970-01-01 a 2099-12-31 ---
     *
     * Vale mais que a tabela: compara TODOS os 47482 dias com a libc do host,
     * que e uma implementacao independente, e fecha o ciclo epoch->campos->epoch.
     * Uma tabela de oito datas passa com varios erros de bissexto; esta nao. */
    uint32_t dias = 0, erroIda = 0, erroVolta = 0;
    QString primeiroErro;
    for(int y = 1970; y <= 2099; y++) {
        for(int mo = 1; mo <= 12; mo++) {
            int dim = 31;
            if(mo == 4 || mo == 6 || mo == 9 || mo == 11) dim = 30;
            else if(mo == 2) dim = civilIsLeapYear(y) ? 29 : 28;

            for(int d = 1; d <= dim; d++) {
                struct tm t = mkTm(y, mo, d, 13, 45, 30);
                uint32_t got = 0;
                if(!civilToEpoch(&t, &got)) {
                    erroIda++;
                    continue;
                }
                if((int64_t)got != hostUtcEpoch(t)) {
                    if(primeiroErro.isEmpty())
                        primeiroErro = QString("%1-%2-%3 obtido %4, host %5")
                            .arg(y).arg(mo).arg(d).arg(got).arg(hostUtcEpoch(t));
                    erroIda++;
                }

                struct tm back = {};
                civilFromEpoch(got, &back);
                if(back.tm_year + 1900 != y || back.tm_mon + 1 != mo ||
                   back.tm_mday != d || back.tm_hour != 13 ||
                   back.tm_min != 45 || back.tm_sec != 30)
                    erroVolta++;

                dias++;
            }
        }
    }
    navCheck(qPrintable(QString("varredura cobriu 47482 dias (cobriu %1)").arg(dias)),
             dias == 47482);
    navCheck(qPrintable(QString("varredura bate com a libc do host (%1 erros%2)")
                        .arg(erroIda)
                        .arg(primeiroErro.isEmpty() ? "" : ", 1o: " + primeiroErro)),
             erroIda == 0);
    navCheck(qPrintable(QString("ida e volta preserva os campos (%1 erros)").arg(erroVolta)),
             erroVolta == 0);

    /* --- 4. o deslocamento de fuso --- */
    int16_t salvo = appUtcOffsetMin();

    navCheck("fuso nasce em -180 (UTC-3)", salvo == -180);
    navCheck("aceita UTC-12", appSetUtcOffsetMin(-720));
    navCheck("aceita UTC+14", appSetUtcOffsetMin(840));
    navCheck("recusa abaixo de UTC-12", !appSetUtcOffsetMin(-721));
    navCheck("recusa acima de UTC+14", !appSetUtcOffsetMin(841));
    navCheck("recusar nao altera o valor anterior", appUtcOffsetMin() == 840);

    /* --- 5. appNowEpoch(): RTC local -> epoch UTC ---
     *
     * A checagem que importa: o valor tem de ser o MESMO epoch UTC que a libc do
     * host produz, porque e essa a semantica dos exames ja gravados. Provar isso
     * e provar que a troca de time(NULL) por appNowEpoch() nao muda o dado.
     *
     * O fuso do host e medido em tempo de execucao em vez de assumir UTC-3: um
     * teste que so passa na maquina do Thiago nao verifica nada em outra. */
    time_t ref = 1786470924;   /* instante fixo, so para medir o deslocamento */
    struct tm asUtc = {}, asLocal = {};
#ifdef _WIN32
    gmtime_s(&asUtc, &ref);  localtime_s(&asLocal, &ref);
#else
    gmtime_r(&ref, &asUtc);  localtime_r(&ref, &asLocal);
#endif
    int hostOffMin = (int)((hostUtcEpoch(asLocal) - hostUtcEpoch(asUtc)) / 60);

    navCheck("fuso do host aceito pela faixa", appSetUtcOffsetMin((int16_t)hostOffMin));

    uint32_t nosso = appNowEpoch();
    int64_t  deles = (int64_t)time(NULL);
    int64_t  dif   = (int64_t)nosso - deles;
    if(dif < 0) dif = -dif;
    /* 2 s de tolerancia: appNowEpoch() e time() leem o relogio em instantes
     * diferentes, e o segundo pode virar entre um e outro. */
    navCheck(qPrintable(QString("appNowEpoch da o mesmo UTC que a libc (dif %1 s)").arg(dif)),
             dif <= 2);

    /* --- formato de hora: 12 h e 24 h ---
     *
     * Ate 15/08/2026 o dropdown "Formato de hora" gravava e ninguem lia: os
     * quatro lugares que mostram hora de relogio escreviam %H fixo. E a tela
     * de ajustes gerais abria dizendo "12 horas" com o modelo em HH_24, porque
     * a selecao vinha do widget e nao do modelo.
     *
     * Meia-noite e meio-dia sao os dois casos que a conversao erra quando
     * alguem escreve h % 12 sem tratar o zero. */
    {
        struct tm t = {};
        char buf[24];

        t.tm_hour = 13; t.tm_min = 5; t.tm_sec = 9;

        hmbl.settings.general.hourFormat = HH_24;
        appFormatClock(&t, buf, sizeof(buf), false);
        navCheck("24 h escreve 13:05", QString(buf) == "13:05");
        appFormatClock(&t, buf, sizeof(buf), true);
        navCheck("24 h com segundos escreve 13:05:09", QString(buf) == "13:05:09");

        hmbl.settings.general.hourFormat = HH_12;
        appFormatClock(&t, buf, sizeof(buf), false);
        navCheck("12 h escreve 1:05 PM", QString(buf) == "1:05 PM");

        t.tm_hour = 0;
        appFormatClock(&t, buf, sizeof(buf), false);
        navCheck("meia-noite e 12:05 AM, nao 0:05", QString(buf) == "12:05 AM");

        t.tm_hour = 12;
        appFormatClock(&t, buf, sizeof(buf), false);
        navCheck("meio-dia e 12:05 PM, nao 0:05 PM", QString(buf) == "12:05 PM");

        t.tm_hour = 23;
        appFormatClock(&t, buf, sizeof(buf), false);
        navCheck("23 h vira 11:05 PM", QString(buf) == "11:05 PM");

        t.tm_hour = 11;
        appFormatClock(&t, buf, sizeof(buf), false);
        navCheck("11 h continua 11:05 AM", QString(buf) == "11:05 AM");

        /* A tela de ajustes gerais tem de refletir o MODELO, e nao abrir no
         * indice zero. Foi assim que ela dizia "12 horas" com o aparelho em
         * 24 h desde o arranque. */
        hmbl.settings.general.hourFormat = HH_24;
        loadGeneralScreen();
        navCheck("o dropdown de hora reflete o modelo (24 h)",
                 lv_dropdown_get_selected(generalHourFormatDropdown()) == HH_24);

        hmbl.settings.general.hourFormat = HH_12;
        loadGeneralScreen();
        navCheck("e acompanha quando o modelo muda (12 h)",
                 lv_dropdown_get_selected(generalHourFormatDropdown()) == HH_12);

        resetSettings();
    }

    /* --- appLocalTimeFromEpoch: o par de volta ---
     *
     * O caso que decide a compatibilidade dos exames JA GRAVADOS. Eles foram
     * escritos com time(NULL), ou seja, epoch UTC verdadeiro, e a tela os
     * exibia com localtime_r. Se a conversao nova nao der exatamente o mesmo
     * resultado, os 55 arquivos em disco passam a exibir hora errada — e a
     * decisao de 14/08 de NAO os apagar deixa de se sustentar.
     *
     * Comparado contra localtime_r do host, que e oraculo independente. */
    struct tm nosso_tm = {};
    navCheck("appLocalTimeFromEpoch aceita epoch valido",
             appLocalTimeFromEpoch((uint32_t)ref, &nosso_tm));
    navCheck("exame ja gravado exibe a MESMA hora de antes",
             nosso_tm.tm_year == asLocal.tm_year &&
             nosso_tm.tm_mon  == asLocal.tm_mon  &&
             nosso_tm.tm_mday == asLocal.tm_mday &&
             nosso_tm.tm_hour == asLocal.tm_hour &&
             nosso_tm.tm_min  == asLocal.tm_min  &&
             nosso_tm.tm_sec  == asLocal.tm_sec);

    /* Ida e volta: o que appNowEpoch desconta, appLocalTimeFromEpoch soma. */
    struct tm rtcAgora = {}, voltou = {};
    appGetDateTime(&rtcAgora);
    uint32_t agoraEpoch = appNowEpoch();
    navCheck("ida e volta devolve a hora do RTC",
             appLocalTimeFromEpoch(agoraEpoch, &voltou) &&
             voltou.tm_hour == rtcAgora.tm_hour &&
             voltou.tm_min  == rtcAgora.tm_min);

    /* Zero e "sem hora valida", nao meia-noite de 1970. A tela precisa poder
     * distinguir, como a de servico ja faz com "nunca calibrado". */
    struct tm zerado = { .tm_sec = 42 };
    navCheck("epoch 0 e recusado, nao vira 1970",
             !appLocalTimeFromEpoch(0, &zerado));
    navCheck("saida recusada fica zerada, sem lixo do chamador",
             zerado.tm_sec == 0 && zerado.tm_year == 0);

    /* RTC em falha: os dois casos de appNowEpoch ja existem mais abaixo. O que
     * falta cobrir e a exibicao — com o RTC mudo, a conversao tem de recusar em
     * vez de desenhar 1970 na tela. */
    Rtc::failing() = true;
    navCheck("RTC em falha -> conversao de exibicao recusa",
             !appLocalTimeFromEpoch(appNowEpoch(), &voltou));
    Rtc::failing() = false;

    /* Coerencia interna: appNowEpoch tem de ser exatamente appGetDateTime
     * convertido e deslocado — nao uma segunda fonte de tempo. */
    struct tm agora = {};
    appGetDateTime(&agora);
    uint32_t local = 0;
    bool conv = civilToEpoch(&agora, &local);
    int64_t esperado = (int64_t)local - (int64_t)appUtcOffsetMin() * 60;
    int64_t dif2 = (int64_t)appNowEpoch() - esperado;
    if(dif2 < 0) dif2 = -dif2;
    navCheck("appGetDateTime converte para appNowEpoch", conv && dif2 <= 2);

    /* Fuso positivo desloca para o outro lado: com UTC+14 o epoch UTC e MENOR
     * que o local, e com UTC-12 e maior. Sem isto, um erro de sinal passaria
     * despercebido enquanto o offset fosse negativo. */
    appSetUtcOffsetMin(840);
    uint32_t comMais14 = appNowEpoch();
    appSetUtcOffsetMin(-720);
    uint32_t comMenos12 = appNowEpoch();
    navCheck("sinal do fuso: UTC+14 da epoch menor que UTC-12",
             comMais14 < comMenos12);
    navCheck("diferenca entre os dois extremos e de 26 h",
             (comMenos12 - comMais14) >= 93598u && (comMenos12 - comMais14) <= 93602u);

    appSetUtcOffsetMin(salvo);
    navCheck("fuso restaurado ao final", appUtcOffsetMin() == salvo);

    /* --- 6. RTC sem hora valida ---
     *
     * A verificacao mais importante do conjunto: e o unico caminho que poderia
     * trazer de volta o 0xFFFFFFFF/07-02-2106. Precisou de uma chave de falha no
     * stub do RTC do simulador, porque o relogio do PC nunca falha e a mutacao
     * "return 0xFFFFFFFF" passava por todos os outros casos. */
    Rtc::failing() = true;
    navCheck("RTC sem hora valida -> appNowEpoch devolve 0", appNowEpoch() == 0u);
    Rtc::failing() = false;
    navCheck("RTC de volta -> appNowEpoch volta a datar",
             appNowEpoch() > 946684800u);
}

/* ---- REV-39: a tabela de temas -------------------------------------------
 *
 * POR QUE ESTES CASOS EXISTEM. Os doze tokens de cor deixaram de ser macros
 * constantes e passaram a resolver numa tabela indexada por papel. O modo de
 * falhar dessa mudanca e SILENCIOSO: se a ordem do enum themeColorId_t e a da
 * tabela em mdiTheme.c sairem de sincronia, as cores trocam de lugar e nao ha
 * erro de compilacao possivel — sao todos lv_color_t. A tela sai errada e o
 * build sai verde.
 *
 * Por isso os doze valores sao conferidos UM A UM contra os literais que
 * estavam nos macros antes da mudanca. E o unico jeito de um deslocamento de
 * uma casa aparecer.
 */
/**
 * Razao de contraste WCAG 2.x entre duas cores.
 *
 * A conta e a mesma da norma: luminancia relativa com a rampa sRGB, e
 * (Lclara + 0,05) / (Lescura + 0,05). Vale de 1,0 (identicas) a 21,0
 * (preto sobre branco).
 *
 * Feita aqui, e nao lida de tabela: se o piso viesse pre-calculado, mudar uma
 * cor da paleta e esquecer de recalcular passaria verde. */
/**
 * A cor como o PAINEL a mostra, e nao como a paleta a declara.
 *
 * O painel tem 5 bits de R, 6 de G e 5 de B. A volta para 8 bits replica os
 * bits altos nos baixos -- e o que a LVGL faz, e e o que o simulador desenha.
 * O vermelho de alarme #d02c28 chega a tela como #d62c29, e a tinta #f8fcf8
 * como #ffffff.
 *
 * NAO e detalhe de arredondamento. Medido nos PIXELS de uma captura em
 * 15/09/2026: o botao "Apagar exame" no ardosia da 3,81 pela paleta e 3,97
 * pelo painel -- e 3,97 e exatamente o numero que a auditoria A-04 registrou.
 * Ela media a tela; eu media a tabela, e foi so por isso que os dois numeros
 * "nao batiam". Medir a tabela subestima o contraste em ate 0,31.
 */
static lv_color_t comoOPainelMostra(lv_color_t c)
{
    lv_color_t o = c;
    o.red   = (uint8_t)((c.red   & 0xF8) | ((c.red   & 0xF8) >> 5));
    o.green = (uint8_t)((c.green & 0xFC) | ((c.green & 0xFC) >> 6));
    o.blue  = (uint8_t)((c.blue  & 0xF8) | ((c.blue  & 0xF8) >> 5));
    return o;
}

static double contrasteWcag(lv_color_t a, lv_color_t b)
{
    double la = 0.0, lb = 0.0;
    const uint8_t ca[3] = { a.red, a.green, a.blue };
    const uint8_t cb[3] = { b.red, b.green, b.blue };
    const double peso[3] = { 0.2126, 0.7152, 0.0722 };
    for(int i = 0; i < 3; i++) {
        double va = ca[i] / 255.0, vb = cb[i] / 255.0;
        va = (va <= 0.03928) ? va / 12.92 : pow((va + 0.055) / 1.055, 2.4);
        vb = (vb <= 0.03928) ? vb / 12.92 : pow((vb + 0.055) / 1.055, 2.4);
        la += peso[i] * va;
        lb += peso[i] * vb;
    }
    if(la < lb) { double t = la; la = lb; lb = t; }
    return (la + 0.05) / (lb + 0.05);
}

/** Contraste do que se VE. E este que os casos usam; o contrasteWcag cru so
 *  existe por baixo dele. */
static double contrastePainel(lv_color_t a, lv_color_t b)
{
    return contrasteWcag(comoOPainelMostra(a), comoOPainelMostra(b));
}

/** Tinta sobre preenchimento, lida dos OBJETOS: o pior contraste entre o
 *  texto de cada rotulo dentro de `caixa` (a qualquer profundidade) e o
 *  preenchimento da propria `caixa`. Em `clara` volta se TODA tinta e mais
 *  clara que o preenchimento — o pedido do William de 22/09/2026, branco sobre
 *  o cartao de REE e sobre a faixa ambar.
 *
 *  Existe porque os pares da paleta so provam que COL_ON_DEEP sobre
 *  COL_WARN_DEEP passa. Nao provam que a tela usa esse par: o botao que pinta
 *  COL_WARN e escreve COL_ON_DEEP passa em todo caso de paleta e da 2,47. */
static double piorTintaNaCaixa(lv_obj_t * caixa, bool * clara)
{
    const lv_color_t fundo = lv_obj_get_style_bg_color(caixa, LV_PART_MAIN);
    const double lFundo = contrastePainel(fundo, lv_color_black());
    double pior = 1e9;
    *clara = true;
    int rotulos = 0;
    /* Busca em largura, sem recursao: uma pilha pequena basta para um cartao. */
    lv_obj_t * fila[64];
    int ini = 0, fim = 0;
    fila[fim++] = caixa;
    while(ini < fim) {
        lv_obj_t * o = fila[ini++];
        if(o != caixa && lv_obj_check_type(o, &lv_label_class)) {
            const lv_color_t t = lv_obj_get_style_text_color(o, LV_PART_MAIN);
            const double c = contrastePainel(t, fundo);
            if(c < pior) pior = c;
            if(contrastePainel(t, lv_color_black()) <= lFundo) *clara = false;
            rotulos++;
        }
        const uint32_t n = lv_obj_get_child_count(o);
        for(uint32_t i = 0; i < n && fim < 64; i++) fila[fim++] = lv_obj_get_child(o, i);
    }
    if(rotulos == 0) { *clara = false; return 0.0; }
    return pior;
}

/* ---- separacao de cor em visao normal e com daltonismo -------------------
 *
 * Para a curva de RQ (21/09/2026): o criterio do Thiago e que ela se distinga
 * da curva de EE tambem em protanopia e deuteranopia. "Distinguir" aqui e
 * Delta-E 2000 entre as duas cores SIMULADAS (Machado, Oliveira e Fernandes,
 * 2009, severidade 1,0, em RGB linear) — a mesma conta de
 * tools/cor-de-curva.py, que e onde a cor foi escolhida. As duas implementacoes
 * sao independentes de proposito: a ferramenta escolhe, a bateria trava. */
static void linearDoPainel(lv_color_t c, double out[3])
{
    const lv_color_t p = comoOPainelMostra(c);
    const uint8_t v[3] = { p.red, p.green, p.blue };
    for(int i = 0; i < 3; i++) {
        double x = v[i] / 255.0;
        out[i] = (x <= 0.04045) ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4);
    }
}

enum { VIS_NORMAL, VIS_PROTAN, VIS_DEUTAN, VIS_TRITAN, VIS_N };

static void simulaVisao(const double in[3], int vis, double out[3])
{
    static const double M[3][3][3] = {
        { { 0.152286, 1.052583, -0.204868 }, { 0.114503, 0.786281, 0.099216 },
          { -0.003882, -0.048116, 1.051998 } },                           /* protan */
        { { 0.367322, 0.860646, -0.227968 }, { 0.280085, 0.672501, 0.047413 },
          { -0.011820, 0.042940, 0.968881 } },                            /* deutan */
        { { 1.255528, -0.076749, -0.178779 }, { -0.078411, 0.930809, 0.147602 },
          { 0.004733, 0.691367, 0.303900 } },                             /* tritan */
    };
    if(vis == VIS_NORMAL) { for(int i = 0; i < 3; i++) out[i] = in[i]; return; }
    const double (*m)[3] = M[vis - 1];
    for(int i = 0; i < 3; i++) {
        double s = m[i][0] * in[0] + m[i][1] * in[1] + m[i][2] * in[2];
        out[i] = s < 0.0 ? 0.0 : (s > 1.0 ? 1.0 : s);
    }
}

static void labDeLinear(const double rl[3], double lab[3])
{
    const double x = (0.4124 * rl[0] + 0.3576 * rl[1] + 0.1805 * rl[2]) / 0.95047;
    const double y =  0.2126 * rl[0] + 0.7152 * rl[1] + 0.0722 * rl[2];
    const double z = (0.0193 * rl[0] + 0.1192 * rl[1] + 0.9505 * rl[2]) / 1.08883;
    auto f = [](double t) {
        return t > 216.0 / 24389.0 ? cbrt(t) : (24389.0 / 27.0 * t + 16.0) / 116.0;
    };
    const double fx = f(x), fy = f(y), fz = f(z);
    lab[0] = 116.0 * fy - 16.0;
    lab[1] = 500.0 * (fx - fy);
    lab[2] = 200.0 * (fy - fz);
}

/* Delta-E 2000 (Sharma, Wu e Dalal, 2005). */
static double deltaE2000(const double l1[3], const double l2[3])
{
    const double PI = 3.14159265358979323846;
    auto rad = [PI](double g) { return g * PI / 180.0; };
    auto grau = [PI](double r) { return r * 180.0 / PI; };
    const double C1 = hypot(l1[1], l1[2]), C2 = hypot(l2[1], l2[2]);
    const double Cm = (C1 + C2) / 2.0;
    const double G = 0.5 * (1.0 - sqrt(pow(Cm, 7) / (pow(Cm, 7) + pow(25.0, 7))));
    const double a1p = (1.0 + G) * l1[1], a2p = (1.0 + G) * l2[1];
    const double C1p = hypot(a1p, l1[2]), C2p = hypot(a2p, l2[2]);
    double h1p = fmod(grau(atan2(l1[2], a1p)) + 360.0, 360.0);
    double h2p = fmod(grau(atan2(l2[2], a2p)) + 360.0, 360.0);
    const double dLp = l2[0] - l1[0];
    const double dCp = C2p - C1p;
    double dhp;
    if(C1p * C2p == 0.0)               dhp = 0.0;
    else if(fabs(h2p - h1p) <= 180.0)  dhp = h2p - h1p;
    else if(h2p - h1p > 180.0)         dhp = h2p - h1p - 360.0;
    else                               dhp = h2p - h1p + 360.0;
    const double dHp = 2.0 * sqrt(C1p * C2p) * sin(rad(dhp / 2.0));
    const double Lm = (l1[0] + l2[0]) / 2.0;
    const double Cmp = (C1p + C2p) / 2.0;
    double hm;
    if(C1p * C2p == 0.0)               hm = h1p + h2p;
    else if(fabs(h1p - h2p) <= 180.0)  hm = (h1p + h2p) / 2.0;
    else if(h1p + h2p < 360.0)         hm = (h1p + h2p + 360.0) / 2.0;
    else                               hm = (h1p + h2p - 360.0) / 2.0;
    const double T = 1.0 - 0.17 * cos(rad(hm - 30.0)) + 0.24 * cos(rad(2.0 * hm))
                   + 0.32 * cos(rad(3.0 * hm + 6.0)) - 0.20 * cos(rad(4.0 * hm - 63.0));
    const double dtheta = 30.0 * exp(-pow((hm - 275.0) / 25.0, 2));
    const double Rc = 2.0 * sqrt(pow(Cmp, 7) / (pow(Cmp, 7) + pow(25.0, 7)));
    const double Sl = 1.0 + (0.015 * pow(Lm - 50.0, 2)) / sqrt(20.0 + pow(Lm - 50.0, 2));
    const double Sc = 1.0 + 0.045 * Cmp;
    const double Sh = 1.0 + 0.015 * Cmp * T;
    const double Rt = -sin(rad(2.0 * dtheta)) * Rc;
    return sqrt(pow(dLp / Sl, 2) + pow(dCp / Sc, 2) + pow(dHp / Sh, 2)
                + Rt * (dCp / Sc) * (dHp / Sh));
}

/* Delta-E 2000 entre duas cores do painel, na visao pedida. */
static double deltaEVisao(lv_color_t a, lv_color_t b, int vis)
{
    double la[3], lb[3], sa[3], sb[3], La[3], Lb[3];
    linearDoPainel(a, la);
    linearDoPainel(b, lb);
    simulaVisao(la, vis, sa);
    simulaVisao(lb, vis, sb);
    labDeLinear(sa, La);
    labDeLinear(sb, Lb);
    return deltaE2000(La, Lb);
}

/* Matiz HSV, em graus, da cor como o painel mostra. */
static double matizPainel(lv_color_t c)
{
    const lv_color_t p = comoOPainelMostra(c);
    const double r = p.red / 255.0, g = p.green / 255.0, b = p.blue / 255.0;
    const double mx = fmax(r, fmax(g, b)), mn = fmin(r, fmin(g, b)), d = mx - mn;
    if(d <= 0.0) return -1.0;
    double h;
    if(mx == r)      h = fmod((g - b) / d, 6.0);
    else if(mx == g) h = (b - r) / d + 2.0;
    else             h = (r - g) / d + 4.0;
    h *= 60.0;
    return h < 0.0 ? h + 360.0 : h;
}

static bool corEh(lv_color_t c, uint32_t hex)
{
    return c.red   == (uint8_t)((hex >> 16) & 0xFF)
        && c.green == (uint8_t)((hex >>  8) & 0xFF)
        && c.blue  == (uint8_t)( hex        & 0xFF);
}

static void runThemeTests()
{
    /* OS LITERAIS, um por papel de cada tema — 17 x 3 = 51 desde 21/09/2026
     * (eram 36 quando este comentario foi escrito; cresceu com os ON_* e a
     * CURVE_RQ).
     *
     * Escritos A MAO aqui, e nao lidos da tabela: um teste que le a mesma fonte
     * que verifica nao verifica nada. Sao a trava contra alguem "ajustar" uma
     * cor sem querer -- e contra o dedo escorregando num digito hexadecimal,
     * que ninguem enxerga em revisao de codigo.
     *
     * Os do ARDOSIA vem dos macros como estavam antes de a tabela existir. Os
     * do CLARO e do CONTRASTE vem do estudo do Claude Design, com as tres
     * excecoes marcadas em mdiTheme.c -- o desenho nao trazia alarme nem ambar,
     * e a rampa de tinta do claro nao fechava o piso de contraste. */
    static const struct { themeId_t tema; themeColorId_t id;
                          const char * nome; uint32_t hex; } lock[] = {
        { THEME_ARDOSIA,   T_BG_APP,     "ardosia/BG_APP",       0x080c10 },
        { THEME_ARDOSIA,   T_BG_SURFACE, "ardosia/BG_SURFACE",   0x101418 },
        { THEME_ARDOSIA,   T_BG_PANEL,   "ardosia/BG_PANEL",     0x182028 },
        { THEME_ARDOSIA,   T_BORDER,     "ardosia/BORDER",       0x283438 },
        { THEME_ARDOSIA,   T_TEXT,       "ardosia/TEXT",         0xf0f4f8 },
        { THEME_ARDOSIA,   T_TEXT_SEC,   "ardosia/TEXT_SEC",     0xa0b4b8 },
        { THEME_ARDOSIA,   T_TEXT_TER,   "ardosia/TEXT_TER",     0x789098 },
        { THEME_ARDOSIA,   T_ACCENT,     "ardosia/ACCENT",       0x18a898 },
        { THEME_ARDOSIA,   T_ACCENT_2,   "ardosia/ACCENT_2",     0x387ca8 },
        { THEME_ARDOSIA,   T_ALARM,      "ardosia/ALARM",        0xd02c28 },
        { THEME_ARDOSIA,   T_WARN,       "ardosia/WARN",         0xd09810 },
        { THEME_ARDOSIA,   T_OK,         "ardosia/OK",           0x289c58 },
        { THEME_ARDOSIA,   T_ON_ACCENT,  "ardosia/ON_ACCENT",    0x000000 },
        { THEME_ARDOSIA,   T_ON_OK,      "ardosia/ON_OK",        0x000000 },
        { THEME_ARDOSIA,   T_ON_ALARM,   "ardosia/ON_ALARM",     0xf8fcf8 },
        { THEME_ARDOSIA,   T_ACCENT_DEEP, "ardosia/ACCENT_DEEP", 0x108070 },
        { THEME_ARDOSIA,   T_WARN_DEEP,  "ardosia/WARN_DEEP",   0x906c10 },
        { THEME_ARDOSIA,   T_ON_DEEP,    "ardosia/ON_DEEP",     0xf8fcf8 },
        { THEME_ARDOSIA,   T_CURVE_EE,   "ardosia/CURVE_EE",    0xd85c58 },
        { THEME_ARDOSIA,   T_CURVE_RQ,   "ardosia/CURVE_RQ",     0xd8b4f8 },

        { THEME_CLARO,     T_BG_APP,     "claro/BG_APP",         0xd8dce0 },
        { THEME_CLARO,     T_BG_SURFACE, "claro/BG_SURFACE",     0xe8ecf0 },
        { THEME_CLARO,     T_BG_PANEL,   "claro/BG_PANEL",       0xf0f4f8 },
        { THEME_CLARO,     T_BORDER,     "claro/BORDER",         0xa8b8c0 },
        { THEME_CLARO,     T_TEXT,       "claro/TEXT",           0x182028 },
        { THEME_CLARO,     T_TEXT_SEC,   "claro/TEXT_SEC",       0x304048 },
        { THEME_CLARO,     T_TEXT_TER,   "claro/TEXT_TER",       0x486068 },
        { THEME_CLARO,     T_ACCENT,     "claro/ACCENT",         0x107868 },
        { THEME_CLARO,     T_ACCENT_2,   "claro/ACCENT_2",       0x285870 },
        { THEME_CLARO,     T_ALARM,      "claro/ALARM",          0xd02c28 },
        { THEME_CLARO,     T_WARN,       "claro/WARN",           0x985810 },
        { THEME_CLARO,     T_OK,         "claro/OK",             0x187840 },
        { THEME_CLARO,     T_ON_ACCENT,  "claro/ON_ACCENT",      0xf8fcf8 },
        { THEME_CLARO,     T_ON_OK,      "claro/ON_OK",          0xf8fcf8 },
        { THEME_CLARO,     T_ON_ALARM,   "claro/ON_ALARM",       0xf8fcf8 },
        { THEME_CLARO,     T_ACCENT_DEEP, "claro/ACCENT_DEEP",   0x107868 },
        { THEME_CLARO,     T_WARN_DEEP,  "claro/WARN_DEEP",     0x985810 },
        { THEME_CLARO,     T_ON_DEEP,    "claro/ON_DEEP",       0xf8fcf8 },
        { THEME_CLARO,     T_CURVE_EE,   "claro/CURVE_EE",      0xa83038 },
        { THEME_CLARO,     T_CURVE_RQ,   "claro/CURVE_RQ",       0x7810f8 },

        { THEME_CONTRASTE, T_BG_APP,     "contraste/BG_APP",     0x000000 },
        { THEME_CONTRASTE, T_BG_SURFACE, "contraste/BG_SURFACE", 0x101418 },
        { THEME_CONTRASTE, T_BG_PANEL,   "contraste/BG_PANEL",   0x101418 },
        { THEME_CONTRASTE, T_BORDER,     "contraste/BORDER",     0x486068 },
        { THEME_CONTRASTE, T_TEXT,       "contraste/TEXT",       0xf8f8f8 },
        { THEME_CONTRASTE, T_TEXT_SEC,   "contraste/TEXT_SEC",   0xa0b4b8 },
        { THEME_CONTRASTE, T_TEXT_TER,   "contraste/TEXT_TER",   0xa0b4b8 },
        { THEME_CONTRASTE, T_ACCENT,     "contraste/ACCENT",     0x20c0a8 },
        { THEME_CONTRASTE, T_ACCENT_2,   "contraste/ACCENT_2",   0x58a8d8 },
        { THEME_CONTRASTE, T_ALARM,      "contraste/ALARM",      0xe85048 },
        { THEME_CONTRASTE, T_WARN,       "contraste/WARN",       0xd09810 },
        { THEME_CONTRASTE, T_OK,         "contraste/OK",         0x289c58 },
        { THEME_CONTRASTE, T_ON_ACCENT,  "contraste/ON_ACCENT",  0x000000 },
        { THEME_CONTRASTE, T_ON_OK,      "contraste/ON_OK",      0x000000 },
        { THEME_CONTRASTE, T_ON_ALARM,   "contraste/ON_ALARM",   0x000000 },
        { THEME_CONTRASTE, T_ACCENT_DEEP, "contraste/ACCENT_DEEP", 0x20c0a8 },
        { THEME_CONTRASTE, T_WARN_DEEP,  "contraste/WARN_DEEP", 0xd09810 },
        { THEME_CONTRASTE, T_ON_DEEP,    "contraste/ON_DEEP",   0x000000 },
        { THEME_CONTRASTE, T_CURVE_EE,   "contraste/CURVE_EE",  0xf07878 },
        { THEME_CONTRASTE, T_CURVE_RQ,   "contraste/CURVE_RQ",   0xe8d8f8 },
    };

    navCheck("o tema de arranque e o ardosia", themeActive() == THEME_ARDOSIA);

    for(unsigned i = 0; i < sizeof(lock)/sizeof(lock[0]); i++) {
        themeSet(lock[i].tema);
        QByteArray what = QString("%1 nao mudou de valor").arg(lock[i].nome).toLatin1();
        navCheck(what.constData(), corEh(themeCol(lock[i].id), lock[i].hex));
    }
    themeSet(THEME_ARDOSIA);

    /* ---- CONTRASTE, medido, para TODO tema ------------------------------
     *
     * Piso: 4,5:1 para os tres niveis de tinta (texto corrido de 16 px, que
     * nao se qualifica como "texto grande" em lugar nenhum) e 3,0:1 para os
     * papeis semanticos.
     *
     * O BORDER fica FORA de proposito: e um fio de 1 px separando painel de
     * fundo, nao carrega informacao, e no tema que o aparelho usa hoje ele da
     * 1,53. Exigir 3,0 dele seria reprovar a paleta em producao por causa de
     * uma linha decorativa.
     *
     * 💸 DIVIDA CONHECIDA, e o numero esta aqui para nao se perder: ALARM,
     * WARN e OK sao usados como TEXTO (8, 6 e 6 chamadas de
     * lv_obj_set_style_text_color), entao o piso correto para eles seria 4,5 e
     * nao 3,0. O ALARM do ardosia da 3,19 sobre o painel -- ou seja, o tema em
     * producao ja nao cumpre 4,5 para texto de alarme. Subir isso muda a
     * paleta que esta na placa e e decisao de projeto, nao de teste. */
    {
        static const themeColorId_t TINTA[]  = { T_TEXT, T_TEXT_SEC, T_TEXT_TER };
        /* ACCENT_DEEP e WARN_DEEP entram aqui (22/09/2026): sao preenchimento
         * de cartao e de faixa, e o que os separa do fundo e so a cor. */
        static const themeColorId_t SEMANT[] = { T_ACCENT, T_ACCENT_2,
                                                 T_ALARM, T_WARN, T_OK,
                                                 T_ACCENT_DEEP, T_WARN_DEEP };
        static const themeColorId_t FUNDO[]  = { T_BG_APP, T_BG_SURFACE, T_BG_PANEL };

        for(int t = 0; t < THEME_COUNT; t++) {
            themeSet((themeId_t)t);
            double piorTinta = 1e9, piorSem = 1e9;
            for(int f = 0; f < 3; f++) {
                lv_color_t bg = themeCol(FUNDO[f]);
                for(unsigned k = 0; k < sizeof(TINTA)/sizeof(TINTA[0]); k++) {
                    double c = contrastePainel(themeCol(TINTA[k]), bg);
                    if(c < piorTinta) piorTinta = c;
                }
                for(unsigned k = 0; k < sizeof(SEMANT)/sizeof(SEMANT[0]); k++) {
                    double c = contrastePainel(themeCol(SEMANT[k]), bg);
                    if(c < piorSem) piorSem = c;
                }
            }
            QByteArray a = QString("%1: tinta >= 4,5:1 em todo fundo (pior %2)")
                               .arg(themeName((themeId_t)t))
                               .arg(piorTinta, 0, 'f', 2).toLatin1();
            navCheck(a.constData(), piorTinta >= 4.5);

            QByteArray b = QString("%1: acento/alarme >= 3,0:1 (pior %2)")
                               .arg(themeName((themeId_t)t))
                               .arg(piorSem, 0, 'f', 2).toLatin1();
            navCheck(b.constData(), piorSem >= 3.0);
        }
        themeSet(THEME_ARDOSIA);
    }

    /* TINTA SOBRE PREENCHIMENTO, medida, para TODO tema — o buraco do A-04.
     *
     * A varredura logo acima confere tinta sobre FUNDO. Preenchimento nao e
     * fundo, e era exatamente por isso que os 3,72 do "Apagar exame" passavam
     * verde: nenhum caso olhava o par tinta/cor-solida.
     *
     * O defeito reapareceu em 15/09/2026, comigo: pintei o cartao de "Novo
     * exame" com o acento e usei COL_BG_APP de tinta, escrevendo no comentario
     * que o fundo do app e sempre o oposto de luminancia do acento. E falso no
     * tema claro (3,98). Captura de tela nao mostra isso — texto com contraste
     * ruim continua legivel para quem ja sabe o que esta escrito.
     *
     * Piso de 4,5 e nao 3,0: o que se le sobre essas cores sao rotulos de
     * botao de 16 a 20 px, que nao se qualificam como "texto grande". */
    {
        static const struct { themeColorId_t tinta, fundo; const char * nome; }
        PARES[] = {
            { T_ON_ACCENT, T_ACCENT, "acento" },
            { T_ON_OK,     T_OK,     "ok"     },
            { T_ON_ALARM,  T_ALARM,  "alarme" },
            { T_ON_DEEP,   T_ACCENT_DEEP, "acento escuro (REE)"  },
            { T_ON_DEEP,   T_WARN_DEEP,   "ambar escuro (faixa)" },
        };

        for(unsigned k = 0; k < sizeof(PARES)/sizeof(PARES[0]); k++) {
            double pior = 1e9;
            for(int t = 0; t < THEME_COUNT; t++) {
                themeSet((themeId_t)t);
                double c = contrastePainel(themeCol(PARES[k].tinta),
                                           themeCol(PARES[k].fundo));
                if(c < pior) pior = c;
            }
            QByteArray a = QString("tinta sobre %1 >= 4,5:1 em todo tema (pior %2)")
                               .arg(PARES[k].nome).arg(pior, 0, 'f', 2).toLatin1();
            navCheck(a.constData(), pior >= 4.5);
        }
        themeSet(THEME_ARDOSIA);
    }


    /* A CURVA DE RQ, para TODO tema (21/09/2026). Os tres criterios do
     * pedido, cada um com o seu caso, e os pisos que valem hoje:
     *
     * - semantica: violeta (matiz 250-285). Abaixo e o azul do EE, acima e
     *   magenta, que e familia do alarme;
     * - contraste: >= 3 (grafico) e >= 4,5 (a legenda e texto nesta cor) sobre
     *   fundo, superficie e painel;
     * - separacao da curva de EE, vizinha no mesmo grafico: Delta-E 2000 >= 20
     *   em visao normal e >= 15 simulada em protan, deutan e tritan. O 15 nao e
     *   de livro: e o que o ALTO CONTRASTE alcanca mantendo a legenda legivel,
     *   porque la o EE e um azul claro (15,6 no pior caso). Fica como trava
     *   contra piorar, e o motivo esta em mdiTheme.c;
     * - e >= 15 do VO2, do OK, do alarme e do aviso em qualquer visao — era o
     *   defeito de origem: Delta-E 0,0 do VO2. */
    {
        bool violeta = true, graf = true, texto = true, sepEE = true, sepOutras = true;
        double piorGraf = 99.0, piorEEn = 99.0, piorEEdalt = 99.0, piorOutras = 99.0;
        for(int t = 0; t < THEME_COUNT; t++) {
            themeSet((themeId_t)t);
            const lv_color_t rq = themeCol(T_CURVE_RQ);
            const double h = matizPainel(rq);
            if(h < 250.0 || h > 285.0) violeta = false;

            const themeColorId_t fundos[] = { T_BG_APP, T_BG_SURFACE, T_BG_PANEL };
            for(unsigned f = 0; f < 3; f++) {
                const double c = contrastePainel(rq, themeCol(fundos[f]));
                if(c < piorGraf) piorGraf = c;
            }

            /* O EE tem cor propria desde 22/09/2026 (CURVE_EE); era o ACCENT_2. */
            const double eeN = deltaEVisao(rq, themeCol(T_CURVE_EE), VIS_NORMAL);
            if(eeN < piorEEn) piorEEn = eeN;
            for(int v = VIS_PROTAN; v < VIS_N; v++) {
                const double e = deltaEVisao(rq, themeCol(T_CURVE_EE), v);
                if(e < piorEEdalt) piorEEdalt = e;
            }

            const themeColorId_t outras[] = { T_ACCENT, T_OK, T_ALARM, T_WARN };
            for(unsigned o = 0; o < 4; o++)
                for(int v = 0; v < VIS_N; v++) {
                    const double e = deltaEVisao(rq, themeCol(outras[o]), v);
                    if(e < piorOutras) piorOutras = e;
                }
        }
        themeSet(THEME_ARDOSIA);
        graf  = piorGraf >= 3.0;
        texto = piorGraf >= 4.5;
        sepEE = piorEEn >= 20.0 && piorEEdalt >= 15.0;
        sepOutras = piorOutras >= 15.0;

        navCheck("curva de RQ: violeta em todo tema (matiz 250-285)", violeta);
        QByteArray a = QString("curva de RQ: contraste >= 3:1 sobre fundo, superficie e painel (pior %1)")
                           .arg(piorGraf, 0, 'f', 2).toLatin1();
        navCheck(a.constData(), graf);
        navCheck("curva de RQ: e >= 4,5:1, porque a legenda e escrita nessa cor", texto);
        QByteArray b = QString("curva de RQ: separa do EE, normal >= 20 (%1) e com daltonismo >= 15 (%2)")
                           .arg(piorEEn, 0, 'f', 1).arg(piorEEdalt, 0, 'f', 1).toLatin1();
        navCheck(b.constData(), sepEE);
        QByteArray c = QString("curva de RQ: separa do VO2, do OK, do alarme e do aviso >= 15 (pior %1)")
                           .arg(piorOutras, 0, 'f', 1).toLatin1();
        navCheck(c.constData(), sepOutras);

        /* O controle da propria conta: vermelho de alarme x verde de OK e o par
         * de livro da deuteranopia. Se a simulacao estivesse desligada, este
         * Delta-E ficaria perto dos ~69 da visao normal. */
        const double livro = deltaEVisao(themeCol(T_ALARM), themeCol(T_OK), VIS_DEUTAN);
        QByteArray d = QString("curva de RQ: a simulacao enxerga o par alarme x OK em deuteranopia (%1 < 15)")
                           .arg(livro, 0, 'f', 1).toLatin1();
        navCheck(d.constData(), livro < 15.0);
    }

    /* A CURVA DE EE, para TODO tema (22/09/2026). Pedido: "mudar para nao ficar
     * parecido com os de cima, deixa que nem o do William" (vermelho-tijolo).
     * Como e vermelho, os pisos cobram o que impede de virar o alarme:
     *
     * - vermelho (matiz >= 350 ou <= 12), como no desenho;
     * - contraste >= 4,5 sobre fundo, superficie e painel (a legenda e texto);
     * - separa do RQ, que divide o grafico: >= 20 normal, >= 15 simulado;
     * - nao e o ALARM: >= 10 em visao normal;
     * - nao parece com VO2 e VCO2, o defeito de origem (o EE era o MESMO azul
     *   do VCO2): >= 12 em qualquer visao. */
    {
        bool vermelho = true;
        double piorTxt = 99.0, piorRQn = 99.0, piorRQd = 99.0, piorAl = 99.0, piorViz = 99.0;
        for(int t = 0; t < THEME_COUNT; t++) {
            themeSet((themeId_t)t);
            const lv_color_t ee = themeCol(T_CURVE_EE);
            const double h = matizPainel(ee);
            if(!(h >= 350.0 || h <= 12.0)) vermelho = false;
            const themeColorId_t fundos[] = { T_BG_APP, T_BG_SURFACE, T_BG_PANEL };
            for(unsigned f = 0; f < 3; f++) {
                const double c = contrastePainel(ee, themeCol(fundos[f]));
                if(c < piorTxt) piorTxt = c;
            }
            const double rn = deltaEVisao(ee, themeCol(T_CURVE_RQ), VIS_NORMAL);
            if(rn < piorRQn) piorRQn = rn;
            for(int v = VIS_PROTAN; v < VIS_N; v++) {
                const double e = deltaEVisao(ee, themeCol(T_CURVE_RQ), v);
                if(e < piorRQd) piorRQd = e;
            }
            const double al = deltaEVisao(ee, themeCol(T_ALARM), VIS_NORMAL);
            if(al < piorAl) piorAl = al;
            const themeColorId_t viz[] = { T_ACCENT, T_ACCENT_2 };
            for(unsigned o = 0; o < 2; o++)
                for(int v = 0; v < VIS_N; v++) {
                    const double e = deltaEVisao(ee, themeCol(viz[o]), v);
                    if(e < piorViz) piorViz = e;
                }
        }
        themeSet(THEME_ARDOSIA);
        navCheck("curva de EE: vermelho em todo tema, como no desenho do William", vermelho);
        QByteArray a = QString("curva de EE: >= 4,5:1 sobre fundo, superficie e painel (pior %1)")
                           .arg(piorTxt, 0, 'f', 2).toLatin1();
        navCheck(a.constData(), piorTxt >= 4.5);
        QByteArray b = QString("curva de EE: separa do RQ do mesmo grafico, normal >= 20 (%1) e com daltonismo >= 15 (%2)")
                           .arg(piorRQn, 0, 'f', 1).arg(piorRQd, 0, 'f', 1).toLatin1();
        navCheck(b.constData(), piorRQn >= 20.0 && piorRQd >= 15.0);
        QByteArray c = QString("curva de EE: nao e o vermelho de alarme, >= 10 em visao normal (pior %1)")
                           .arg(piorAl, 0, 'f', 1).toLatin1();
        navCheck(c.constData(), piorAl >= 10.0);
        QByteArray d = QString("curva de EE: nao parece com VO2 nem VCO2, >= 12 em qualquer visao (pior %1)")
                           .arg(piorViz, 0, 'f', 1).toLatin1();
        navCheck(d.constData(), piorViz >= 12.0);
    }

    /* A GRADE DO RGB565, para TODO tema — inclusive os que ainda nao existem.
     *
     * O painel tem 5 bits de R, 6 de G e 5 de B. Cor com bit baixo diferente de
     * zero e truncada, e o que aparece nao e o que foi escolhido. Este caso e
     * a rede que segura o proximo tema: quem somar doze valores fora da grade
     * descobre aqui, e nao na bancada. */
    bool naGrade = true;
    for(int t = 0; t < THEME_COUNT; t++) {
        themeSet((themeId_t)t);
        for(int i = 0; i < T_COUNT; i++) {
            lv_color_t c = themeCol((themeColorId_t)i);
            if((c.red & 0x07) || (c.green & 0x03) || (c.blue & 0x07)) naGrade = false;
        }
    }
    themeSet(THEME_ARDOSIA);
    navCheck("toda cor de todo tema cai na grade do RGB565", naGrade);

    /* Papel invalido devolve cor LEGIVEL, e nao preto: um token novo esquecido
     * na tabela viraria widget invisivel, que e o defeito mais caro de achar. */
    {   /* Vale para os TRES temas: o fallback e o TEXT do tema ativo, e nao
         * um literal -- comparar com 0xf0f4f8 so funcionaria no ardosia. */
        bool fallbackOk = true;
        for(int t = 0; t < THEME_COUNT; t++) {
            themeSet((themeId_t)t);
            lv_color_t f = themeCol((themeColorId_t)T_COUNT);
            lv_color_t x = themeCol(T_TEXT);
            if(f.red != x.red || f.green != x.green || f.blue != x.blue)
                fallbackOk = false;
        }
        themeSet(THEME_ARDOSIA);
        navCheck("papel de cor invalido devolve o texto principal do tema ativo",
                 fallbackOk);
    }

    /* Trocar para um tema que nao existe nao pode mexer no ativo. */
    navCheck("tema inexistente e recusado", !themeSet((themeId_t)THEME_COUNT));
    navCheck("e recusar NAO troca o tema ativo", themeActive() == THEME_ARDOSIA);
    navCheck("tema valido e aceito", themeSet(THEME_ARDOSIA));

    /* NOME DE TODO TEMA, e nao so do primeiro.
     *
     * A versao anterior deste caso chamava-se "todo tema tem nome" e testava
     * APENAS o THEME_ARDOSIA. O nome mentia sobre o que ele cobria, e uma
     * auditoria provou: somar um tema sem linha em s_nomes deixava
     * themeName() devolver NULL com a bateria verde -- e NULL no motor de
     * fontes do LVGL e HardFault no MCU. */
    bool nomesOk = true;
    for(int t = 0; t < THEME_COUNT; t++) {
        const char * n = themeName((themeId_t)t);
        if(n == NULL || n[0] == '\0') nomesOk = false;
    }
    navCheck("TODO tema tem nome, e nenhum e NULL ou vazio", nomesOk);
    navCheck("tema inexistente tambem devolve nome, nunca NULL",
             themeName((themeId_t)THEME_COUNT) != NULL &&
             themeName((themeId_t)THEME_COUNT)[0] != '\0');

    /* LINHA ZERADA DA TABELA.
     *
     * Papel esquecido na geracao vira {0,0,0} -- preto puro -- e o guarda de
     * faixa do themeCol() nao pega, porque o id existe. A rede da grade
     * RGB565 tambem nao pega: preto CAI na grade.
     *
     * NAO da para simplesmente proibir preto: o tema de contraste ampliado
     * usa #000000 como fundo de proposito. O que nao pode e um tema ter os
     * DOZE papeis iguais -- isso so acontece em linha inteira zerada. */
    bool linhaViva = true;
    for(int t = 0; t < THEME_COUNT; t++) {
        themeSet((themeId_t)t);
        lv_color_t primeira = themeCol((themeColorId_t)0);
        bool todasIguais = true;
        for(int k = 1; k < T_COUNT; k++) {
            lv_color_t c = themeCol((themeColorId_t)k);
            if(c.red != primeira.red || c.green != primeira.green ||
               c.blue != primeira.blue) { todasIguais = false; break; }
        }
        if(todasIguais) linhaViva = false;
    }
    themeSet(THEME_ARDOSIA);
    navCheck("nenhum tema tem os doze papeis iguais (linha zerada)", linhaViva);

    /* ---- O SELETOR, e a separacao entre ESCOLHIDO e ATIVO ----------------
     *
     * Esta e a parte que mais tem como dar errado em silencio. Se o seletor
     * chamasse themeSet() em vez de themeSetPending(), a tela ficaria com dois
     * temas ao mesmo tempo: os ~349 sitios de construcao mantendo o antigo e os
     * 87 que rodam depois pegando o novo, o primeiro deles em ate 100 ms. Nao
     * quebra, nao trava, e ninguem descobre por build. */
    {
        themeSet(THEME_ARDOSIA);          /* estado conhecido */
        navCheck("no arranque, escolhido e ativo coincidem",
                 themePending() == themeActive());

        navCheck("escolher um tema e aceito", themeSetPending(THEME_CLARO));
        navCheck("e o ESCOLHIDO passa a ser o novo", themePending() == THEME_CLARO);
        navCheck("mas o ATIVO nao muda -- e isso que evita a tela bicolor",
                 themeActive() == THEME_ARDOSIA);
        navCheck("e as cores entregues continuam as do tema ativo",
                 corEh(themeCol(T_BG_APP), 0x080c10));

        navCheck("escolher tema inexistente e recusado",
                 !themeSetPending((themeId_t)THEME_COUNT));
        navCheck("e recusar nao perde a escolha anterior",
                 themePending() == THEME_CLARO);

        /* O caminho de verdade: o widget da tela, e nao a API por baixo. */
        loadGeneralScreen();
        settleAnims();
        lv_obj_t * dd = generalThemeDropdown();
        navCheck("a tela de ajustes gerais tem o seletor de tema", dd != NULL);
        if(dd) {
            navCheck("o seletor oferece os tres temas",
                     lv_dropdown_get_option_count(dd) == (uint32_t)THEME_COUNT);
            navCheck("e abre mostrando o que foi escolhido, nao zero",
                     lv_dropdown_get_selected(dd) == (uint32_t)THEME_CLARO);

            /* Toque de verdade no widget: muda a selecao e dispara o evento. */
            lv_dropdown_set_selected(dd, (uint32_t)THEME_CONTRASTE);
            lv_obj_send_event(dd, LV_EVENT_VALUE_CHANGED, NULL);
            navCheck("mexer no seletor grava a escolha",
                     themePending() == THEME_CONTRASTE);
            navCheck("e AINDA assim nao troca o tema ativo",
                     themeActive() == THEME_ARDOSIA);
        }

        /* Volta ao estado de fabrica para nao contaminar os casos seguintes. */
        themeSet(THEME_ARDOSIA);
        if(dd) {
            lv_dropdown_set_selected(dd, (uint32_t)THEME_ARDOSIA);
            lv_obj_send_event(dd, LV_EVENT_VALUE_CHANGED, NULL);
        }
        navCheck("themeSet move os DOIS de volta",
                 themeActive() == THEME_ARDOSIA && themePending() == THEME_ARDOSIA);
        loadCalHomeScreen();
        settleAnims();
    }
}

/* ---- REV-38: o caminho do DEDO -------------------------------------------
 *
 * POR QUE EXISTE. As 654 asserções anteriores clicam com lv_obj_send_event(),
 * que entrega o evento DIRETO ao widget e pula o lv_indev inteiro — o proprio
 * comentario do whoGetsTouchAt() diz isso. Elas provam a navegacao e nao provam
 * nada sobre toque: o classificador de rolagem, o indev_proc_press e o
 * indev_proc_release eram codigo morto para a bateria.
 *
 * Estas movem o MESMO estado que o touchpad_read_cb() le, com tempo real
 * passando entre as leituras, entao percorrem o caminho de verdade.
 *
 * O que esta em jogo: passando de TOUCH_SCROLL_LIMIT px de escorregao, o LVGL
 * classifica o toque como rolagem e o clique NAO e entregue (lv_indev.c:1526).
 * Nao ha volta — o clique some ainda que o dedo retorne ao ponto de partida.
 */
extern LvglSimulator * _lvglSimulator;

static int  touchCliques = 0;
static void contaClique(lv_event_t * e) { (void)e; touchCliques++; }

/**
 * Roda o LVGL com o relogio ANDANDO.
 *
 * O indev e lido a cada 16 ms por um lv_timer, e o tick daqui vem de
 * QElapsedTimer: rajada de lv_timer_handler() nao faz o tempo passar, entao sem
 * o sleep o indev seria lido UMA vez e o toque inteiro caberia entre duas
 * leituras. O caso passaria ou falharia conforme a maquina.
 */
static void bombeiaIndev(int ms)
{
    QElapsedTimer w;
    w.start();
    while(w.elapsed() < ms) { lv_timer_handler(); QThread::msleep(4); }
    lv_timer_handler();
}

/**
 * Um toque no centro de `alvo`, escorregando `desvioY` px antes de soltar.
 * Devolve quantos LV_EVENT_CLICKED sairam.
 *
 * O desvio e sempre menor que a metade da altura do alvo: se o dedo saisse do
 * botao, o clique se perderia por OUTRO motivo (release fora do objeto) e o
 * caso mediria a coisa errada.
 */
static int toqueComEscorregao(lv_obj_t * alvo, int32_t desvioY)
{
    /* Estado do indev zerado antes de cada toque, senao o scroll_sum do toque
     * anterior contaminaria este. O pulso com o botao SOLTO consome o
     * reset_query, que so e processado numa leitura. */
    lv_indev_reset(NULL, NULL);
    _lvglSimulator->setLeft_button_down(false, 0, 0);
    bombeiaIndev(25);

    lv_obj_update_layout(alvo);
    lv_area_t a;
    lv_obj_get_coords(alvo, &a);
    const int32_t x = (a.x1 + a.x2) / 2;
    const int32_t y = (a.y1 + a.y2) / 2;

    touchCliques = 0;
    _lvglSimulator->setLeft_button_down(true, x, y);
    bombeiaIndev(40);
    if(desvioY != 0) {
        _lvglSimulator->setLeft_button_down(true, x, y + desvioY);
        bombeiaIndev(40);
    }
    _lvglSimulator->setLeft_button_down(false, x, y + desvioY);
    bombeiaIndev(40);
    return touchCliques;
}

/**
 * Um toque que aperta e solta ANTES da proxima leitura do indev.
 *
 * E o toque de 10 ms do Windows: entre apertar e soltar nao roda nenhum
 * lv_timer_handler(). Sem o trinco do touchpad_read_cb o LVGL nunca via o
 * PRESSED e o clique sumia -- 4 de 6 com toque injetado pelo proprio Windows.
 */
static int toqueRelampago(lv_obj_t * alvo)
{
    lv_indev_reset(NULL, NULL);
    _lvglSimulator->cancelTouch();
    bombeiaIndev(25);

    lv_obj_update_layout(alvo);
    lv_area_t a;
    lv_obj_get_coords(alvo, &a);
    const int32_t x = (a.x1 + a.x2) / 2;
    const int32_t y = (a.y1 + a.y2) / 2;

    touchCliques = 0;
    _lvglSimulator->setLeft_button_down(true, x, y);
    _lvglSimulator->setLeft_button_down(false, x, y);    /* sem leitura no meio */
    bombeiaIndev(60);
    return touchCliques;
}

static void runTouchTests()
{
    /* --- controle POSITIVO: um pai que rola de verdade --------------------
     *
     * Sem ele "o clique sobreviveu" nao provaria nada — poderia ser que o teste
     * nunca conseguisse fazer o LVGL classificar rolagem, e ai os tres casos
     * passariam verdes com o mecanismo desligado. Este pai consegue. */
    lv_obj_t * pai = lv_obj_create(lv_screen_active());
    lv_obj_set_pos(pai, 100, 60);
    lv_obj_set_size(pai, 300, 220);
    lv_obj_set_style_pad_all(pai, 0, 0);
    lv_obj_add_flag(pai, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(pai, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(pai, LV_SCROLLBAR_MODE_OFF);

    /* Conteudo alem do fundo: sem sobra o lv_indev_find_scroll_obj nao acha
     * candidato e NAO ha rolagem para disputar com o clique. */
    lv_obj_t * enche = lv_obj_create(pai);
    lv_obj_set_pos(enche, 0, 0);
    lv_obj_set_size(enche, 8, 600);
    lv_obj_remove_flag(enche, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(enche, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * alvo = lv_button_create(pai);
    lv_obj_set_pos(alvo, 40, 20);
    lv_obj_set_size(alvo, 200, 160);
    lv_obj_add_event_cb(alvo, contaClique, LV_EVENT_CLICKED, NULL);
    bombeiaIndev(30);

    navCheck("toque pelo indev chega ao botao",
             toqueComEscorregao(alvo, 0) == 1);
    navCheck("escorregar 15 px nao perde o clique (o padrao 10 perderia)",
             toqueComEscorregao(alvo, 15) == 1);
    navCheck("escorregar 40 px vira rolagem e o clique some",
             toqueComEscorregao(alvo, 40) == 0);
    navCheck("toque mais curto que uma leitura do indev ainda clica",
             toqueRelampago(alvo) == 1);

    lv_indev_reset(NULL, NULL);
    lv_obj_delete(pai);

    /* --- a tela de cadastro -----------------------------------------------
     *
     * A unica das 39 que fica sob um pai rolavel: o `folga` de KB_H existe para
     * o lv_obj_scroll_to_y ter curso quando o teclado sobe. Com LV_DIR_VER, o
     * dedo tambem podia rolar — e ai o escorregao engolia o clique de
     * "Continuar" e "Iniciar teste". Com LV_DIR_NONE o dedo nao rola mais e o
     * scroll_to_y segue funcionando, porque ele passa por
     * lv_obj_scroll_by_bounded, que nao consulta o scroll_dir.
     *
     * A prova de que o teclado ainda arrasta a tela NAO esta aqui: e a asserção
     * "campo coberto faz a tela subir", que ja existia e ficaria vermelha se
     * este LV_DIR_NONE tivesse quebrado o scroll_to_y. */
    examFlowEnterSetup();
    settleAnims();

    lv_obj_t * botao = lv_button_create(wd_patientSetupPage);
    lv_obj_set_pos(botao, 40, 40);
    lv_obj_set_size(botao, 200, 160);
    lv_obj_add_event_cb(botao, contaClique, LV_EVENT_CLICKED, NULL);
    bombeiaIndev(30);

    navCheck("no cadastro, escorregar 40 px ainda clica",
             toqueComEscorregao(botao, 40) == 1);

    lv_indev_reset(NULL, NULL);
    lv_obj_delete(botao);
    loadCalHomeScreen();
    settleAnims();

    /* --- o toque nao pode ficar GRUDADO ----------------------------------
     *
     * m_left_button_down so voltava a false no mouseReleaseEvent. Se o release
     * se perde — o teclado virtual do Windows subindo, uma notificacao roubando
     * a ativacao no meio do toque — o touchpad_read_cb passa a devolver PRESSED
     * para sempre e a tela se comporta como se houvesse um dedo encostado. So
     * sai reiniciando, o que numa apresentacao e o fim.
     *
     * Testa o MainWindow::event() de verdade, achando a janela pela lista de
     * topo: e o unico jeito de o caso morar aqui dentro do LvglSimulator. */
    {
        QWidget * janela = NULL;
        for(QWidget * w : QApplication::topLevelWidgets())
            if(qobject_cast<MainWindow *>(w)) janela = w;
        navCheck("a janela principal foi encontrada", janela != NULL);

        if(janela) {
            /* Controle: um evento QUALQUER nao pode soltar o toque, senao o
             * caso seguinte passaria verde com um handler que solta sempre. */
            _lvglSimulator->setLeft_button_down(true, 100, 100);
            QEvent ativa(QEvent::WindowActivate);
            QApplication::sendEvent(janela, &ativa);
            navCheck("ganhar o foco NAO solta o toque",
                     _lvglSimulator->m_left_button_down);

            QEvent desativa(QEvent::WindowDeactivate);
            QApplication::sendEvent(janela, &desativa);
            navCheck("perder o foco solta o toque preso",
                     !_lvglSimulator->m_left_button_down);
            navCheck("e nao deixa aperto guardado para virar clique fantasma",
                     !_lvglSimulator->m_press_latched);
        }
        _lvglSimulator->cancelTouch();
        lv_indev_reset(NULL, NULL);
    }

    /* --- o dedo do Windows entra como TOQUE, nao como mouse ---------------
     *
     * Antes de 10/09/2026 o toque virava mouse fabricado pelo Qt, e num toque
     * real do Windows o mousePressEvent chegava DEPOIS de o dedo sair: o toque
     * ficava preso e so o segundo clicava. A janela agora aceita o toque
     * (WA_AcceptTouchEvents) e trata TouchBegin/TouchEnd no event().
     *
     * O que isto prova: o aperto e a soltura no ponto certo do LVGL, e que o
     * evento foi ACEITO -- e aceitar e o que impede o Qt de fabricar o mouse. O
     * que isto NAO prova: a ordem em que o Windows entrega. Isso so o toque
     * injetado pelo Windows mostra (tools/toque-real-windows.py). */
    {
        QWidget * janela = NULL;
        for(QWidget * w : QApplication::topLevelWidgets())
            if(qobject_cast<MainWindow *>(w)) janela = w;

        if(janela) {
            navCheck("a janela aceita toque como toque",
                     janela->testAttribute(Qt::WA_AcceptTouchEvents));

            static QPointingDevice dedoTeste(QStringLiteral("toque-da-bateria"), 4242,
                                             QInputDevice::DeviceType::TouchScreen,
                                             QPointingDevice::PointerType::Finger,
                                             QInputDevice::Capability::Position, 1, 0);
            const int32_t lx = 570, ly = 352;       /* "Calibracao" das Configuracoes */
            const double  s  = _lvglSimulator->displayScale();
            const QPoint  gl = _lvglSimulator->mapToGlobal(
                                   QPoint((int)(lx * s + s / 2), (int)(ly * s + s / 2)));
            const QPointF na = janela->mapFromGlobal(QPointF(gl));

            _lvglSimulator->cancelTouch();
            QTouchEvent comeca(QEvent::TouchBegin, &dedoTeste, Qt::NoModifier,
                               { QEventPoint(0, QEventPoint::Pressed, na, QPointF(gl)) });
            comeca.setAccepted(false);
            QApplication::sendEvent(janela, &comeca);
            navCheck("TouchBegin aperta no ponto certo do LVGL",
                     _lvglSimulator->m_left_button_down &&
                     qAbs(_lvglSimulator->m_last_x - lx) <= 1 &&
                     qAbs(_lvglSimulator->m_last_y - ly) <= 1);

            QTouchEvent termina(QEvent::TouchEnd, &dedoTeste, Qt::NoModifier,
                                { QEventPoint(0, QEventPoint::Released, na, QPointF(gl)) });
            termina.setAccepted(false);
            QApplication::sendEvent(janela, &termina);
            navCheck("TouchEnd solta o dedo", !_lvglSimulator->m_left_button_down);
            navCheck("o toque e aceito, e o Qt nao fabrica mouse para ele",
                     comeca.isAccepted() && termina.isAccepted());

            /* O DEDO COM A INTERFACE ENCOLHIDA (escala < 1).
             *
             * Existe para o painel com escala do Windows diferente de 100%: ali
             * 800x480 nao cabe, a interface encolhe, e o toLvgl precisa DIVIDIR
             * pela escala. Ate 11/09/2026 ele so dividia acima de 1, entao o
             * dedo caia mais para a direita e mais para baixo -- e quanto mais
             * longe do canto, pior. O ponto de teste e longe do canto de
             * proposito: no canto, errar a divisao nao muda nada. */
            const double escalaAntes = _lvglSimulator->displayScale();
            _lvglSimulator->setDisplayScale(0.8);
            if(janela->layout()) janela->layout()->activate();
            {
                const double e8 = _lvglSimulator->displayScale();
                const QPoint gl8 = _lvglSimulator->mapToGlobal(
                                       QPoint((int)(lx * e8), (int)(ly * e8)));
                const QPointF na8 = janela->mapFromGlobal(QPointF(gl8));
                _lvglSimulator->cancelTouch();
                QTouchEvent enc(QEvent::TouchBegin, &dedoTeste, Qt::NoModifier,
                                { QEventPoint(0, QEventPoint::Pressed, na8, QPointF(gl8)) });
                enc.setAccepted(false);
                QApplication::sendEvent(janela, &enc);
                navCheck("encolhida a 0,8, o toque cai no mesmo ponto do LVGL",
                         _lvglSimulator->m_left_button_down &&
                         qAbs(_lvglSimulator->m_last_x - lx) <= 2 &&
                         qAbs(_lvglSimulator->m_last_y - ly) <= 2);
            }
            _lvglSimulator->setDisplayScale(escalaAntes);
            if(janela->layout()) janela->layout()->activate();
        }
        _lvglSimulator->cancelTouch();
        lv_indev_reset(NULL, NULL);
    }

    /* --- cursor e SAIDA SEM TECLADO -----------------------------------------
     *
     * Na Advantech nao ha teclado: Ctrl+F e Alt+F4 nao existem. Dedo parado 3 s
     * no canto da bateria, e SOLTO, alterna tela cheia <-> janela
     * (MainWindow::dedoParaLvgl).
     *
     * Roda SEM laco de eventos -- a bateria mora dentro do tick() e girar o laco
     * aqui reentraria nele. Por isso espera com msleep e chama direto o que os
     * timers chamariam (verificaGestoSaida, executaSaidaPendente); que os timers
     * o facam no app de verdade, quem prova e o toque real
     * (tools/toque-real-windows.py --saida). */
    {
        MainWindow * mw = NULL;
        for(QWidget * w : QApplication::topLevelWidgets())
            if(MainWindow * m = qobject_cast<MainWindow *>(w)) mw = m;
        navCheck("a janela principal foi encontrada para o gesto de saida", mw != NULL);

        if(mw) {
            static QPointingDevice dedoSaida(QStringLiteral("saida-da-bateria"), 4343,
                                             QInputDevice::DeviceType::TouchScreen,
                                             QPointingDevice::PointerType::Finger,
                                             QInputDevice::Capability::Position, 1, 0);
            auto dedo = [&](QEvent::Type t, QEventPoint::State st, int lx, int ly) {
                const double e = _lvglSimulator->displayScale();
                const QPoint gl = _lvglSimulator->mapToGlobal(
                                      QPoint((int)(lx * e + e / 2), (int)(ly * e + e / 2)));
                QTouchEvent ev(t, &dedoSaida, Qt::NoModifier,
                               { QEventPoint(0, st, mw->mapFromGlobal(QPointF(gl)), QPointF(gl)) });
                QApplication::sendEvent(mw, &ev);
            };
            const int zx = 770, zy = 20;          /* sobre a bateria */
            const bool cheia0 = mw->isFullScreen();
            if(!cheia0) mw->alternaTelaCheia();

            navCheck("em tela cheia o cursor e invisivel",
                     mw->isFullScreen() && mw->cursor().shape() == Qt::BlankCursor);

            /* controles: o que NAO pode armar */
            _lvglSimulator->cancelTouch();
            dedo(QEvent::TouchBegin, QEventPoint::Pressed, 400, 20);            /* relogio */
            navCheck("dedo no relogio nao arma a saida", !mw->saidaArmada());
            dedo(QEvent::TouchUpdate, QEventPoint::Updated, zx, zy);
            navCheck("arrastar de fora para dentro do canto nao arma", !mw->saidaArmada());
            dedo(QEvent::TouchEnd, QEventPoint::Released, zx, zy);

            dedo(QEvent::TouchBegin, QEventPoint::Pressed, zx, zy);
            navCheck("dedo no canto da bateria arma a saida", mw->saidaArmada());
            dedo(QEvent::TouchUpdate, QEventPoint::Updated, 600, 200);
            navCheck("sair do canto arrastando desarma", !mw->saidaArmada());
            dedo(QEvent::TouchEnd, QEventPoint::Released, 600, 200);

            dedo(QEvent::TouchBegin, QEventPoint::Pressed, zx, zy);
            QThread::msleep(1000);
            navCheck("1 s no canto nao fica pronto", !mw->verificaGestoSaida());
            dedo(QEvent::TouchEnd, QEventPoint::Released, zx, zy);
            navCheck("e soltar com 1 s nao agenda saida",
                     !mw->saidaPendente() && !mw->saidaArmada() && mw->isFullScreen());

            /* botao direito: o Windows o gera ao soltar um dedo segurado */
            _lvglSimulator->cancelTouch();
            {
                const double e = _lvglSimulator->displayScale();
                const QPoint gl = _lvglSimulator->mapToGlobal(QPoint((int)(300 * e), (int)(300 * e)));
                const QPointF lp = mw->mapFromGlobal(QPointF(gl));
                QMouseEvent dir(QEvent::MouseButtonPress, lp, QPointF(gl), Qt::RightButton,
                                Qt::RightButton, Qt::NoModifier);
                QApplication::sendEvent(mw, &dir);
                navCheck("botao direito nao aperta a tela",
                         !_lvglSimulator->m_left_button_down && !_lvglSimulator->m_press_latched);
                QMouseEvent dirSolta(QEvent::MouseButtonRelease, lp, QPointF(gl), Qt::RightButton,
                                     Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(mw, &dirSolta);
            }

            /* clique de mouse que o Windows fabrica a partir do toque */
            _lvglSimulator->cancelTouch();
            {
                const double e = _lvglSimulator->displayScale();
                const QPoint gl = _lvglSimulator->mapToGlobal(QPoint((int)(300 * e), (int)(300 * e)));
                const QPointF lp = mw->mapFromGlobal(QPointF(gl));
                QMouseEvent doToque(QEvent::MouseButtonPress, lp, QPointF(gl), Qt::LeftButton,
                                    Qt::LeftButton, Qt::NoModifier, &dedoSaida);
                QApplication::sendEvent(mw, &doToque);
                navCheck("clique de mouse vindo da tela de toque nao aperta a tela",
                         !_lvglSimulator->m_left_button_down && !_lvglSimulator->m_press_latched);
                QMouseEvent doToqueSolta(QEvent::MouseButtonRelease, lp, QPointF(gl), Qt::LeftButton,
                                         Qt::NoButton, Qt::NoModifier, &dedoSaida);
                QApplication::sendEvent(mw, &doToqueSolta);

                /* controle: o mesmo clique, vindo do MOUSE, aperta */
                QMouseEvent doMouse(QEvent::MouseButtonPress, lp, QPointF(gl), Qt::LeftButton,
                                    Qt::LeftButton, Qt::NoModifier);
                QApplication::sendEvent(mw, &doMouse);
                navCheck("e o mesmo clique vindo do mouse aperta (controle)",
                         _lvglSimulator->m_left_button_down);
                QMouseEvent doMouseSolta(QEvent::MouseButtonRelease, lp, QPointF(gl), Qt::LeftButton,
                                         Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(mw, &doMouseSolta);

                /* A SETA SEGUE A ENTRADA (14/09/2026): mouse de verdade a traz,
                 * toque a esconde, e o mouse que o Windows fabrica do toque nao a
                 * traz. Confere o modelo; a tela, quem confere e a ferramenta. */
                navCheck("em tela cheia, clique de mouse de verdade traz a seta",
                         mw->isFullScreen() && mw->cursor().shape() != Qt::BlankCursor);
                dedo(QEvent::TouchBegin, QEventPoint::Pressed, 300, 300);
                dedo(QEvent::TouchEnd, QEventPoint::Released, 300, 300);
                navCheck("um toque em tela cheia esconde a seta",
                         mw->cursor().shape() == Qt::BlankCursor);
                QMouseEvent moveDoToque(QEvent::MouseMove, lp, QPointF(gl), Qt::NoButton,
                                        Qt::NoButton, Qt::NoModifier, &dedoSaida);
                QApplication::sendEvent(mw, &moveDoToque);
                navCheck("movimento de mouse vindo do toque nao traz a seta",
                         mw->cursor().shape() == Qt::BlankCursor);
                QMouseEvent moveMouse(QEvent::MouseMove, lp, QPointF(gl), Qt::NoButton,
                                      Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(mw, &moveMouse);
                navCheck("mexer o mouse de verdade, sem apertar, traz a seta",
                         mw->cursor().shape() != Qt::BlankCursor);
            }
            _lvglSimulator->cancelTouch();

            /* pronto, mas arrastado para fora antes de soltar: nao sai */
            _lvglSimulator->cancelTouch();
            dedo(QEvent::TouchBegin, QEventPoint::Pressed, zx, zy);
            QThread::msleep(MainWindow::SAIDA_MS + 200);
            navCheck("3 s no canto deixa pronto", mw->verificaGestoSaida());
            dedo(QEvent::TouchUpdate, QEventPoint::Updated, 600, 200);
            dedo(QEvent::TouchEnd, QEventPoint::Released, 600, 200);
            navCheck("pronto, mas arrastado para fora antes de soltar, nao sai",
                     !mw->saidaPendente() && mw->isFullScreen());

            /* o gesto de verdade */
            _lvglSimulator->cancelTouch();
            dedo(QEvent::TouchBegin, QEventPoint::Pressed, zx, zy);
            QThread::msleep(MainWindow::SAIDA_MS + 200);
            const bool pronto = mw->verificaGestoSaida();
            navCheck("com o dedo ainda encostado, continua em tela cheia",
                     pronto && mw->isFullScreen() && !mw->saidaPendente());
            dedo(QEvent::TouchEnd, QEventPoint::Released, zx, zy);
            navCheck("ao soltar, a saida e agendada e a tela ainda nao trocou",
                     mw->saidaPendente() && mw->isFullScreen());

            /* encostar de novo ANTES da troca: com o dedo na tela ela nao vem */
            dedo(QEvent::TouchBegin, QEventPoint::Pressed, 300, 300);
            navCheck("encostar de novo antes da troca: com o dedo encostado ela nao acontece",
                     !mw->executaSaidaPendente() && mw->isFullScreen() && mw->saidaPendente());
            dedo(QEvent::TouchEnd, QEventPoint::Released, 300, 300);
            navCheck("e a troca acontece: sai da tela cheia",
                     mw->executaSaidaPendente() && !mw->isFullScreen());
            navCheck("fora da tela cheia o cursor volta", mw->cursor().shape() != Qt::BlankCursor);
            navCheck("a troca nao deixa aperto no LVGL",
                     !_lvglSimulator->m_left_button_down && !_lvglSimulator->m_press_latched);

            /* e um toque normal depois disso volta a funcionar */
            dedo(QEvent::TouchBegin, QEventPoint::Pressed, 300, 300);
            navCheck("depois de soltar, o toque seguinte volta a chegar",
                     _lvglSimulator->m_left_button_down);
            dedo(QEvent::TouchEnd, QEventPoint::Released, 300, 300);

            /* o mesmo gesto volta */
            dedo(QEvent::TouchBegin, QEventPoint::Pressed, zx, zy);
            QThread::msleep(MainWindow::SAIDA_MS + 200);
            mw->verificaGestoSaida();
            dedo(QEvent::TouchEnd, QEventPoint::Released, zx, zy);
            navCheck("o mesmo gesto volta para a tela cheia",
                     mw->executaSaidaPendente() && mw->isFullScreen());
            navCheck("e o cursor some de novo", mw->cursor().shape() == Qt::BlankCursor);

            if(!cheia0 && mw->isFullScreen()) mw->alternaTelaCheia();
            _lvglSimulator->cancelTouch();
            lv_indev_reset(NULL, NULL);
        }
    }
}

/* ---- FASE 1, OS ITENS SEM DECISAO (24/09/2026) ---------------------------
 *
 * R3-05, R4-02, R4-03 e R8-02 da segunda revisao. Rodam no FIM da bateria de
 * proposito: o historico da monitoracao nao zera entre exames (R3-01, em
 * aberto), e os 50 mil tiques do R4-03 no meio dela enchiam a janela de 5 min
 * antes do caso de estado estacionario, cujo "um passo antes da janela cheia"
 * e condicional e deixou de rodar calado: 931 casos em vez de 932. Visto
 * comparando a lista de nomes com a da bateria anterior, e nao pelo total.
 * ------------------------------------------------------------------------ */
static void runFase1Tests()
{
    /* --- O CABECALHO MOSTRA O TEMPO DO EXAME (24/09/2026, R3-05) ---
     *
     * O rotulo contava tiques da tela em qualquer estado e nunca zerava: a
     * segunda revisao viu 06:55 num exame de 10 s e 14:54 no seguinte. O caso
     * antigo escrevia o contador a mao e so cobrava o formato, por isso nunca
     * viu. Aqui o exame anda pelo tique de verdade e o rotulo tem de dizer o
     * mesmo que examFlowElapsedSec(). */
    {
        examFlowAbort();
        examFlowEnterMonitoring();
        lv_obj_t * rel = calorimeterHeaderMsg();
        /* DRENA a confirmacao de marcador antes de medir: e o mesmo rotulo, e
         * ela tem prioridade por 2,5 s (cinco tiques). */
        for(int k = 0; k < 6; k++) calorimeterTaskForTest();
        navCheck("R3-05: pronto para gravar, o cabecalho diz 00:00",
                 QString(lv_label_get_text(rel)) == "00:00");
        examFlowStartRecording();
        for(int k = 0; k < 20; k++) calorimeterTaskForTest();
        navCheck("R3-05: 20 tiques de exame sao 00:10 no cabecalho",
                 QString(lv_label_get_text(rel)) == "00:10" && examFlowElapsedSec() == 10u);
        examFlowAbort();
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        navCheck("R3-05: depois de abortar, o exame seguinte comeca em 00:00",
                 QString(lv_label_get_text(rel)) == "00:00");
    }

    /* --- ENTRAR NA TELA NAO E TEMPO DE EXAME (24/09/2026, R4-02) ---
     *
     * A entrada na monitoracao rodava a tarefa inteira: cada volta dos graficos
     * ampliados, cada "Retomar" e cada fim de calibracao somava 500 ms ao exame
     * e podia gravar uma amostra. Medido na segunda revisao: 40 idas e voltas,
     * 20 s e 2 amostras a mais sem tempo nenhum passar. */
    {
        examFlowAbort();
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        navCheck("R4-02: gravacao para o teste de entrada na tela", examFlowStartRecording());
        for(int k = 0; k < 4; k++) calorimeterTaskForTest();
        const uint32_t id = examStoreRecordingId();
        const uint32_t t0 = examFlowElapsedSec();
        const uint32_t n0 = examStoreSampleCount(id);
        const uint16_t v0 = calorimeterVarCount();
        const float    e0 = calorimeterEnergyKcal();
        for(int k = 0; k < 40; k++) loadCalorimeterScreen();
        navCheck("R4-02: 40 entradas na tela nao andam o exame",
                 examFlowElapsedSec() == t0 && examStoreSampleCount(id) == n0);
        navCheck("R4-02: nem a janela de variabilidade nem a energia",
                 calorimeterVarCount() == v0 && calorimeterEnergyKcal() == e0);
        /* Regressao do caminho normal: o tique do timer continua andando. */
        for(int k = 0; k < 2; k++) calorimeterTaskForTest();
        navCheck("R4-02: e dois tiques do timer continuam andando 1 s",
                 examFlowElapsedSec() == t0 + 1u);
        examFlowAbort();
    }

    /* --- ENERGIA ACUMULADA SEM DERIVA (24/09/2026, R4-03) ---
     *
     * Em float32, somar REE x 0,5 s a um total de centenas de kcal perdia a
     * parcela no arredondamento: medido em simulacao, +0,036 % em 50 mil tiques
     * (cerca de 7 h) e ate -1,3 % em 10 dias. O limite de 0,005 % reprova o
     * float com folga de sete vezes; em double o erro fica perto de 1e-10. O
     * 0,5 s e o periodo da tarefa (CAL_TASK_MS, privado do calorimeter.c). */
    {
        examFlowAbort();
        examFlowEnterMonitoring();
        calorimeterTaskForTest();          /* a gravacao nova precisa ser vista entrar */
        navCheck("R4-03: gravacao para o teste de energia", examFlowStartRecording());
        hmbl.sensorData.REE = 1200.0f;
        const int N = 50000;
        for(int k = 0; k < N; k++) calorimeterTaskForTest();
        const double esperado = 1200.0 * 0.5 * N / 86400.0;
        const double erro = fabs((double)calorimeterEnergyKcal() - esperado) / esperado;
        navCheck("R4-03: 50 mil tiques acumulam a energia com erro abaixo de 0,005 %",
                 erro < 5e-5);
        navLog << QString("      R4-03: %1 kcal, esperado %2, erro %3 %")
                      .arg(calorimeterEnergyKcal(), 0, 'f', 4)
                      .arg(esperado, 0, 'f', 4)
                      .arg(erro * 100.0, 0, 'g', 3);
        examFlowAbort();
    }

    /* --- AS TECLAS DO TOUR NAO MEXEM EM EXAME GRAVANDO (24/09/2026, R8-02) ---
     *
     * So no simulador. Varios loaders do tour comecam por examFlowAbort(): F6,
     * F14 e PageUp/PageDown apagavam a gravacao, F4 e F5 a deixavam com o
     * arquivo aberto fora de RECORDING, F2 e F3 injetavam dez minutos de
     * amostras. Pelo mesmo tourKey() que a janela chama. */
    {
        examFlowAbort();
        examFlowEnterMonitoring();
        navCheck("R8-02: gravacao para o teste das teclas", examFlowStartRecording());
        const uint32_t id = examStoreRecordingId();
        const uint32_t n  = examStoreCount();
        const int teclas[] = { Qt::Key_F6, Qt::Key_F14, Qt::Key_PageUp, Qt::Key_PageDown,
                               Qt::Key_F4, Qt::Key_F5, Qt::Key_F1, Qt::Key_F2, Qt::Key_F3 };
        bool consumidas = true;
        for(int k : teclas) consumidas = LvglSimulator::tourKey(k) && consumidas;
        navCheck("R8-02: gravando, as teclas do tour sao consumidas", consumidas);
        navCheck("R8-02: e o exame continua gravando, no mesmo arquivo",
                 examFlowState() == EXAM_RECORDING && examStoreIsRecording() &&
                 examStoreRecordingId() == id);
        navCheck("R8-02: nenhum exame apagado e nenhum tempo injetado",
                 examStoreCount() == n && examFlowElapsedSec() == 0u);
        navCheck("R8-02: tecla que nao e do tour passa adiante",
                 !LvglSimulator::tourKey(Qt::Key_A));
        examFlowAbort();
        examFlowEnterMonitoring();
    }
}

/* ---- OS CASOS QUE A AUDITORIA DA DOCUMENTACAO PEDIU (25/09/2026) ---------
 *
 * A auditoria independente da documentacao achou requisitos marcados como
 * verificados cujo caso citado nao verificava o que dizia (DOC-03 a DOC-05):
 * o estado estacionario so era testado com dado estavel, os melhores 5 min so
 * com sinal constante, as prioridades de alarme so por "a alta emite pulsos",
 * a trava dos limites por nenhum caso, os campos por modo por nenhum caso, e a
 * maquina de estados por duas transicoes de voltar. Cada caso abaixo foi visto
 * falhar com a regra desfeita. No fim da bateria pelo mesmo motivo do
 * runFase1Tests: mexem em muito estado compartilhado.
 * ------------------------------------------------------------------------ */

/* Enche a janela de 5 min com VO2 e VCO2 alternando em torno da media, com a
 * amplitude relativa pedida: o CV sai igual a amplitude. */
static bool auditoriaJanela(float dVO2, float dVCO2)
{
    calorimeterRestartHistory();
    for(int k = 0; k < 600; k++) {
        const float s = (k & 1) ? 1.0f : -1.0f;
        hmbl.sensorData.VO2  = 250.0f * (1.0f + s * dVO2);
        hmbl.sensorData.VCO2 = 200.0f * (1.0f + s * dVCO2);
        hmbl.sensorData.RQ   = 0.80f;
        hmbl.sensorData.FiO2 = 21.0f;
        hmbl.sensorData.REE  = 1700.0f;
        calorimeterTaskForTest();
    }
    return calorimeterIsSteady();
}

/* Mede o pisca e o som de uma condicao sozinha, com tiques de 10 ms. */
static void auditoriaAlarme(alarmTech_t cond, uint32_t msTotal,
                            uint32_t * trocas, uint32_t * meioMin, uint32_t * meioMax,
                            uint32_t * pulsos, bool * acesoNoFim)
{
    alarmsInit();
    hmbl.settings.general.volume = 60;
    audioResetStats();
    alarmsSetCondition(cond, true);
    bool antes = alarmsFlashOn();
    uint32_t ultima = 0;
    *trocas = 0; *meioMin = 0xFFFFFFFFu; *meioMax = 0;
    for(uint32_t t = 10; t <= msTotal; t += 10) {
        alarmsTick(10);
        const bool agora = alarmsFlashOn();
        if(agora != antes) {
            if(ultima != 0) {
                const uint32_t d = t - ultima;
                if(d < *meioMin) *meioMin = d;
                if(d > *meioMax) *meioMax = d;
            }
            ultima = t;
            (*trocas)++;
            antes = agora;
        }
    }
    *pulsos = audioPulseCount();
    *acesoNoFim = alarmsFlashOn();
}

static void runAuditoriaTests()
{
    /* --- RS-FLX-01: as transicoes do diagrama, uma a uma --- */
    {
        examFlowAbort();
        navCheck("RS-FLX-01: abortar leva a IDLE", examFlowState() == EXAM_IDLE);
        examFlowStartSetup();
        navCheck("RS-FLX-01: novo exame leva a SETUP", examFlowState() == EXAM_SETUP);
        examFlowAbort();
        navCheck("RS-FLX-01: voltar do cadastro leva a IDLE", examFlowState() == EXAM_IDLE);
        examFlowStartSetup();
        examFlowSetupDone();
        navCheck("RS-FLX-01: cadastro feito leva a CALIBRATING", examFlowState() == EXAM_CALIBRATING);
        examFlowCalibrationPassed();
        navCheck("RS-FLX-01: calibracao aprovada leva a READY", examFlowState() == EXAM_READY);
        navCheck("RS-FLX-01: de READY a gravacao comeca", examFlowStartRecording() &&
                 examFlowState() == EXAM_RECORDING);
        for(int i = 0; i < 3; i++) examFlowTick(10000);
        const uint32_t id = examFlowFinish();
        navCheck("RS-FLX-01: finalizar salva e leva a FINISHED", id != 0 &&
                 examFlowState() == EXAM_FINISHED);
        /* Retomar nao volta a READY desde a decisao D-12 (16/10/2026, R16-18): o
         * exame encerrado continua encerrado, e o exame novo sai dali direto. */
        examFlowEnterMonitoring();
        navCheck("RS-FLX-01: retomar mantem FINISHED (D-12)", examFlowState() == EXAM_FINISHED);
        examFlowFinish();   /* fora de RECORDING nao muda nada */
        navCheck("RS-FLX-01: finalizar fora da gravacao nao muda o estado",
                 examFlowState() == EXAM_FINISHED);
        navCheck("RS-FLX-01: de FINISHED, Novo exame grava de novo", examFlowStartRecording());
        examFlowAbort();
        navCheck("RS-FLX-01: abortar a gravacao leva a IDLE", examFlowState() == EXAM_IDLE);
        navCheck("RS-FLX-01: de IDLE nao se grava", !examFlowStartRecording() &&
                 examFlowState() == EXAM_IDLE);
    }

    /* --- RS-MED-04: o limiar do estado estacionario, e as DUAS grandezas --- */
    {
        examFlowAbort();
        alarmsInit();
        examFlowEnterMonitoring();
        navCheck("RS-MED-04: os dois CV em 5 %, com a janela cheia, e estavel",
                 auditoriaJanela(0.05f, 0.05f) && calorimeterVarCount() == 600);
        navCheck("RS-MED-04: VO2 com CV de 15 % nao e estavel", !auditoriaJanela(0.15f, 0.05f));
        navCheck("RS-MED-04: VCO2 com CV de 15 % tambem nao", !auditoriaJanela(0.05f, 0.15f));
        navCheck("RS-MED-04: 9,9 % ainda e estavel", auditoriaJanela(0.099f, 0.099f));
        navCheck("RS-MED-04: 10,2 % ja nao e", !auditoriaJanela(0.102f, 0.102f));
        calorimeterRestartHistory();
        examFlowAbort();
    }

    /* --- RS-MED-08: a busca dos melhores 5 min escolhe o trecho estavel ---
     *
     * 60 amostras a 10 s. De 20 a 49 o sinal e constante; antes e depois ele
     * oscila 20 %. Uma busca que pegasse o primeiro trecho (0 a 29) ou o ultimo
     * (30 a 59) erraria: so o criterio de menor CV acha 20 a 49. */
    {
        examFlowAbort();
        alarmsInit();
        examStoreSimFailWrites(false);
        const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
        hmbl.settings.general.sampleIntervalS = 10;
        hmbl.sensorData.VO2 = 250.0f; hmbl.sensorData.VCO2 = 200.0f;
        hmbl.sensorData.RQ = 0.80f; hmbl.sensorData.FiO2 = 21.0f;
        hmbl.sensorData.VE = 8.0f; hmbl.sensorData.REE = 1700.0f;
        examFlowEnterMonitoring();
        calorimeterTaskForTest();          /* sinal plausivel, antes de gravar */
        navCheck("RS-MED-08: gravacao para a busca dos melhores 5 min", examFlowStartRecording());
        for(int i = 0; i < 60; i++) {
            const float s = (i & 1) ? 1.0f : -1.0f;
            const float d = (i >= 20 && i < 50) ? 0.0f : 0.20f;
            hmbl.sensorData.VO2  = 250.0f * (1.0f + s * d);
            hmbl.sensorData.VCO2 = 200.0f * (1.0f - s * d);
            hmbl.sensorData.RQ   = hmbl.sensorData.VCO2 / hmbl.sensorData.VO2;
            hmbl.sensorData.REE  = (3.941f * hmbl.sensorData.VO2 + 1.106f * hmbl.sensorData.VCO2) * 1.44f;
            examFlowTick(10000);
        }
        const uint32_t id = examFlowFinish();
        navCheck("RS-MED-08: o exame tem 60 amostras",
                 id != 0 && examResultsLoad(id) && examResultsSampleCount() == 60);
        navCheck("RS-MED-08: a busca acha a janela", examResultsBestWindow(5));
        navCheck("RS-MED-08: e ela e o trecho estavel do meio, 20 a 49",
                 examResultsWindowStart() == 20 && examResultsWindowEnd() == 49);
        navLog << QString("      RS-MED-08: janela %1 a %2")
                      .arg(examResultsWindowStart()).arg(examResultsWindowEnd());
        hmbl.settings.general.sampleIntervalS = intervaloAntes;
        examFlowAbort();
    }

    /* --- RS-ALM-01: pisca e som distintos por prioridade --- */
    {
        examFlowAbort();   /* sem exame, nenhum fisiologico e julgado */
        uint32_t tr, mn, mx, pu; bool aceso;

        auditoriaAlarme(ALARM_TECH_SENSOR_LINK, 3000, &tr, &mn, &mx, &pu, &aceso);
        navCheck("RS-ALM-01: alta pisca com meio periodo de 250 ms", tr >= 10 && mn == 250 && mx == 250);
        navCheck("RS-ALM-01: alta da rajada de 10 pulsos", pu == 10);

        auditoriaAlarme(ALARM_TECH_SIGNAL_BAD, 3000, &tr, &mn, &mx, &pu, &aceso);
        navCheck("RS-ALM-01: media pisca com meio periodo de 800 ms", tr >= 3 && mn == 800 && mx == 800);
        navCheck("RS-ALM-01: media da rajada de 3 pulsos", pu == 3);

        auditoriaAlarme(ALARM_TECH_LIMITS_LOST, 20000, &tr, &mn, &mx, &pu, &aceso);
        navCheck("RS-ALM-01: baixa fica acesa, sem piscar", tr <= 1 && aceso);
        navCheck("RS-ALM-01: baixa da um pulso e nao repete em 20 s", pu == 1);
        navLog << QString("      RS-ALM-01: baixa com %1 troca(s) e %2 pulso(s)").arg(tr).arg(pu);

        alarmsInit();
        hmbl.settings.general.volume = 60;
    }

    /* --- RS-ALM-04: a trava do minimo contra o maximo, pelo botao --- */
    {
        loadCalAlarmsScreen();
        const uint32_t linha = 0;                    /* a primeira linha da tela */
        sensor_t var; int16_t lo, hi;
        navCheck("RS-ALM-04: a linha existe", calAlarmsEditableAt(linha, &var, &lo, &hi));
        const int16_t minAntes = hmbl.settings.Alarms[var].min;
        const int16_t maxAntes = hmbl.settings.Alarms[var].max;
        hmbl.settings.Alarms[var].min = lo;
        hmbl.settings.Alarms[var].max = (int16_t)(lo + (hi - lo) / 2);
        lv_obj_t * minMais  = calAlarmsStepButton(linha, false, true);
        lv_obj_t * maxMenos = calAlarmsStepButton(linha, true, false);
        navCheck("RS-ALM-04: os botoes de passo existem", minMais && maxMenos);
        for(int k = 0; k < 400 && minMais; k++) lv_obj_send_event(minMais, LV_EVENT_CLICKED, NULL);
        navCheck("RS-ALM-04: subir o minimo para no maximo",
                 hmbl.settings.Alarms[var].min == hmbl.settings.Alarms[var].max);
        hmbl.settings.Alarms[var].min = (int16_t)(lo + (hi - lo) / 2);
        hmbl.settings.Alarms[var].max = hi;
        for(int k = 0; k < 400 && maxMenos; k++) lv_obj_send_event(maxMenos, LV_EVENT_CLICKED, NULL);
        navCheck("RS-ALM-04: descer o maximo para no minimo",
                 hmbl.settings.Alarms[var].max == hmbl.settings.Alarms[var].min);
        hmbl.settings.Alarms[var].min = minAntes;
        hmbl.settings.Alarms[var].max = maxAntes;
    }

    /* --- RS-FLX-09: o que a fileira secundaria mostra em cada modo --- */
    {
        examFlowAbort();
        examFlowEnterMonitoring();
        const testMode_t modoAntes = hmbl.monitor.testMode;
        calorimeterSetMode(MODE_VENTILATOR);
        navCheck("RS-FLX-09: ventilador mostra FiO2, VT, VE e RF",
                 QString(calorimeterSecondaryLabel(0)) == "FiO2" &&
                 QString(calorimeterSecondaryLabel(1)) == "VT" &&
                 QString(calorimeterSecondaryLabel(2)) == "VE" &&
                 QString(calorimeterSecondaryLabel(3)) == "RF" &&
                 !lv_obj_has_flag(calorimeterSecondaryCell(3), LV_OBJ_FLAG_HIDDEN));
        calorimeterSetMode(MODE_SPONTANEOUS);
        navCheck("RS-FLX-09: espontaneo mostra FiO2, FeO2 e FeCO2",
                 QString(calorimeterSecondaryLabel(0)) == "FiO2" &&
                 QString(calorimeterSecondaryLabel(1)) == "FeO2" &&
                 QString(calorimeterSecondaryLabel(2)) == "FeCO2");
        navCheck("RS-FLX-09: e esconde a RF",
                 lv_obj_has_flag(calorimeterSecondaryCell(3), LV_OBJ_FLAG_HIDDEN));
        calorimeterSetMode(modoAntes);
        examFlowAbort();
    }
}

/* ---- FASE 1: R-2 E R-3, COM AS DECISOES D-1 A D-3 (25/09/2026) -----------
 *
 * R-2: um contexto de exame so (examFlowContext). D-1: sem alarme fisiologico
 * em FINISHED. D-2: FR nao julgada no modo Espontaneo. R-3/D-3: a historia da
 * monitoracao (janela de 5 min, curvas, marcas) zera ao comecar a gravar, e o
 * tempo em "Pronto" nao conta. Cada caso visto falhar com a regra desfeita.
 * ------------------------------------------------------------------------ */
static void fase1Encher(int tiques)
{
    for(int k = 0; k < tiques; k++) {
        const float s = (k & 1) ? 1.0f : -1.0f;
        hmbl.sensorData.VO2  = 250.0f * (1.0f + s * 0.02f);
        hmbl.sensorData.VCO2 = 200.0f * (1.0f + s * 0.02f);
        hmbl.sensorData.RQ   = 0.80f;
        hmbl.sensorData.FiO2 = 21.0f;
        hmbl.sensorData.VE   = 8.0f;
        hmbl.sensorData.REE  = 1700.0f;
        calorimeterTaskForTest();
    }
}

static void runFase1R2R3Tests()
{
    /* --- R-2: o contexto de cada estado --- */
    {
        examFlowAbort();
        navCheck("R-2: IDLE e sem exame", examFlowContext() == EXAM_CTX_NONE);
        examFlowStartSetup();
        navCheck("R-2: SETUP e preparacao", examFlowContext() == EXAM_CTX_PREP);
        examFlowSetupDone();
        navCheck("R-2: CALIBRATING e preparacao", examFlowContext() == EXAM_CTX_PREP);
        examFlowCalibrationPassed();
        navCheck("R-2: READY e ao vivo", examFlowContext() == EXAM_CTX_LIVE);
        examFlowStartRecording();
        navCheck("R-2: RECORDING e ao vivo", examFlowContext() == EXAM_CTX_LIVE);
        examFlowTick(10000);
        examFlowFinish();
        navCheck("R-2: FINISHED e encerrado", examFlowContext() == EXAM_CTX_DONE);
        examFlowAbort();
    }

    /* --- D-1: sem alarme fisiologico depois de finalizar --- */
    {
        const bool   enAntes  = hmbl.settings.Alarms[VO2].minEnable;
        const int16_t minAntes = hmbl.settings.Alarms[VO2].min;
        hmbl.settings.Alarms[VO2].minEnable = true;
        hmbl.settings.Alarms[VO2].min = 100;
        hmbl.sensorData.VO2 = 0.0f;               /* mascara fora: o ar */

        examFlowAbort();
        alarmsInit();
        examFlowEnterMonitoring();                /* READY */
        alarmsTick(100);
        navCheck("D-1: ao vivo, VO2 abaixo do minimo alarma",
                 alarmsHighest() == ALARM_PRIO_MEDIUM);

        navCheck("D-1: gravacao para finalizar", examFlowStartRecording());
        examFlowTick(10000);
        navCheck("D-1: exame finalizado", examFlowFinish() != 0);
        alarmsInit();
        alarmsTick(100);
        navCheck("D-1: finalizado, o mesmo VO2 nao alarma",
                 alarmsHighest() == ALARM_PRIO_NONE);

        hmbl.settings.Alarms[VO2].minEnable = enAntes;
        hmbl.settings.Alarms[VO2].min = minAntes;
        examFlowAbort();
        alarmsInit();
    }

    /* --- D-2: FR nao e julgada no modo Espontaneo --- */
    {
        const bool   enAntes  = hmbl.settings.Alarms[FR].minEnable;
        const int16_t minAntes = hmbl.settings.Alarms[FR].min;
        const testMode_t modoAntes = hmbl.monitor.testMode;
        hmbl.settings.Alarms[FR].minEnable = true;
        hmbl.settings.Alarms[FR].min = 8;
        hmbl.sensorData.FR = 0;
        hmbl.sensorData.VO2 = 250.0f; hmbl.sensorData.VCO2 = 200.0f;
        hmbl.sensorData.REE = 1700.0f; hmbl.sensorData.RQ = 0.80f; hmbl.sensorData.FiO2 = 21.0f;

        examFlowAbort();
        examFlowEnterMonitoring();
        calorimeterSetMode(MODE_SPONTANEOUS);
        alarmsInit();
        alarmsTick(100);
        navCheck("D-2: no Espontaneo, FR zero com minimo ligado nao alarma",
                 alarmsHighest() == ALARM_PRIO_NONE);
        calorimeterSetMode(MODE_VENTILATOR);
        alarmsInit();
        alarmsTick(100);
        navCheck("D-2: com ventilador, a mesma FR alarma",
                 alarmsHighest() == ALARM_PRIO_MEDIUM);

        calorimeterSetMode(modoAntes);
        hmbl.settings.Alarms[FR].minEnable = enAntes;
        hmbl.settings.Alarms[FR].min = minAntes;
        examFlowAbort();
        alarmsInit();
    }

    /* --- R-3 / D-3: a historia comeca ao gravar --- */
    {
        const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
        hmbl.settings.general.sampleIntervalS = 10;
        examFlowAbort();
        alarmsInit();
        examFlowEnterMonitoring();                /* READY: acomodacao */
        fase1Encher(620);                         /* 5 min e pouco de dado estavel */
        navCheck("R-3: em Pronto a janela enche e fica estavel",
                 calorimeterVarCount() == 600 && calorimeterIsSteady());
        /* A serie e um anel (ver calorimeterTrendStart): basta haver ponto. */
        bool curvaComPonto = false;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++)
            if(calorimeterTrendData(CAL_TREND_VO2)[i] != LV_CHART_POINT_NONE) curvaComPonto = true;
        navCheck("R-3: e a curva tem pontos", curvaComPonto);

        navCheck("R-3: gravacao comeca", examFlowStartRecording());
        navCheck("R-3: ao gravar, a janela de 5 min zera", calorimeterVarCount() == 0);
        bool curvaVazia = true;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++)
            if(calorimeterTrendData(CAL_TREND_VO2)[i] != LV_CHART_POINT_NONE) curvaVazia = false;
        navCheck("R-3: e a curva do Pronto some", curvaVazia);

        const uint32_t id = examStoreRecordingId();
        fase1Encher(1);                           /* grava a primeira amostra */
        examSample_t s;
        navCheck("R-3: a primeira amostra NAO sai estavel",
                 examStoreReadSample(id, 0, &s) && !(s.flags & EXAM_FLAG_STEADY));
        fase1Encher(600);                         /* 5 min de gravacao */
        navCheck("R-3: com 5 min de gravacao estavel, volta a ser estavel",
                 calorimeterIsSteady());

        /* O marcador fantasma: exame com marcador, finalizado, e outro gravado.
         *
         * 41 tiques, e nao 21: a amostra que leva o marcador e o passo da
         * tendencia caem no mesmo tique, e o passo le a contagem ANTES de a
         * amostra a incrementar. So o passo seguinte ve o marcador. Com 21, o
         * fantasma nao tinha como nascer, e a sabotagem que o cria passou verde
         * (25/09/2026). A precondicao agora e cobrada. */
        examFlowMarker();
        fase1Encher(41);
        bool barraNoPrimeiro = false;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++)
            if(calorimeterTrendMarks()[i]) barraNoPrimeiro = true;
        navCheck("R-3: o marcador do primeiro exame aparece na tendencia", barraNoPrimeiro);
        examFlowFinish();
        examFlowEnterMonitoring();
        navCheck("R-3: segunda gravacao comeca", examFlowStartRecording());
        fase1Encher(21);                          /* passa um passo da tendencia */
        navCheck("R-3: o exame novo nao herda barra de marcador",
                 calorimeterTrendMarks()[calorimeterTrendPoints() - 1u] == 0);

        hmbl.settings.general.sampleIntervalS = intervaloAntes;
        examFlowAbort();
    }
}

/* ---- FASE 1: R-4, O RELOGIO DO EXAME (decisao D-4, 06/10/2026) -----------
 *
 * O exame andava 500 ms a cada disparo do timer da tela, e o atraso do timer se
 * perdia: medido, de 81 % a 100 % do tempo real. Agora o tempo entra por
 * examTimerTick(deltaMs), e aqui o delta e INJETADO: o mesmo total de tempo, em
 * passos de tamanhos diferentes, tem de dar o mesmo exame. Cada caso visto
 * falhar com a regra desfeita.
 * ------------------------------------------------------------------------ */
static void r4Sinal(void)
{
    hmbl.sensorData.VO2 = 250.0f; hmbl.sensorData.VCO2 = 200.0f;
    hmbl.sensorData.RQ = 0.80f;   hmbl.sensorData.FiO2 = 21.0f;
    hmbl.sensorData.VE = 8.0f;    hmbl.sensorData.REE = 1728.0f;
}

/* Grava 600 s de exame com o passo pedido; devolve tempo, amostras e energia. */
static void r4Grava(uint32_t passoA, uint32_t passoB,
                    uint32_t * seg, uint32_t * amostras, double * kcal, uint16_t * janela)
{
    examFlowAbort();
    alarmsInit();
    r4Sinal();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    const uint32_t id = examStoreRecordingId();
    uint32_t total = 0;
    bool a = true;
    while(total < 600000u) {
        uint32_t d = a ? passoA : passoB;
        a = !a;
        if(total + d > 600000u) d = 600000u - total;
        examTimerTick(d);
        total += d;
    }
    *seg      = examFlowElapsedSec();
    *amostras = examStoreSampleCount(id);
    *kcal     = (double)calorimeterEnergyKcal();
    *janela   = calorimeterVarCount();
    examFlowAbort();
}

static void runFase1R4Tests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.sampleIntervalS = 10;

    /* --- o mesmo tempo, em passos diferentes, da o mesmo exame --- */
    {
        uint32_t s1, n1, s2, n2, s3, n3; double e1, e2, e3; uint16_t j1, j2, j3;
        r4Grava(500, 500, &s1, &n1, &e1, &j1);     /* o passo de sempre */
        r4Grava(480, 520, &s2, &n2, &e2, &j2);     /* irregular */
        r4Grava(37, 37, &s3, &n3, &e3, &j3);       /* laco rapido, passo quebrado */
        const double esperado = 1728.0 * 600.0 / 86400.0;   /* 12 kcal */

        navCheck("R-4: 600 s em passos de 500 ms sao 600 s de exame", s1 == 600u);
        navCheck("R-4: em passos de 480 e 520 ms tambem", s2 == 600u);
        navCheck("R-4: e em passos de 37 ms tambem", s3 == 600u);
        navCheck("R-4: o numero de amostras nao depende do passo", n1 == n2 && n2 == n3 && n1 >= 60u);
        navCheck("R-4: a energia e REE x tempo real nos tres",
                 fabs(e1 - esperado) < 0.01 && fabs(e2 - esperado) < 0.01 && fabs(e3 - esperado) < 0.01);
        navCheck("R-4: a janela de 5 min recebe uma leitura a cada 500 ms de tempo real",
                 j1 == 600 && j2 >= 598 && j3 >= 598);
        navLog << QString("      R-4: %1/%2/%3 amostras; %4/%5/%6 kcal; janela %7/%8/%9")
                      .arg(n1).arg(n2).arg(n3).arg(e1, 0, 'f', 4).arg(e2, 0, 'f', 4).arg(e3, 0, 'f', 4)
                      .arg(j1).arg(j2).arg(j3);
    }

    /* --- a janela nao enche em segundos num laco rapido --- */
    {
        examFlowAbort();
        r4Sinal();
        examFlowEnterMonitoring();
        calorimeterRestartHistory();
        uint32_t total = 0;
        while(total < 10000u) { examTimerTick(37u); total += 37u; }
        navCheck("R-4: 10 s em passos de 37 ms poem 20 leituras na janela, e nao 270",
                 calorimeterVarCount() >= 19 && calorimeterVarCount() <= 21);
        examFlowAbort();
    }

    /* --- atraso: UMA amostra, com o tempo real, sem rajada para recuperar --- */
    {
        examFlowAbort();
        alarmsInit();
        r4Sinal();
        examFlowEnterMonitoring();
        navCheck("R-4: gravacao para o teste de atraso", examFlowStartRecording());
        const uint32_t id = examStoreRecordingId();
        examTimerTick(500);                               /* a primeira amostra */
        navCheck("R-4: a primeira amostra sai no primeiro passo", examStoreSampleCount(id) == 1u);
        examTimerTick(35000);                             /* 35 s sem rodar */
        examSample_t s;
        navCheck("R-4: depois de 35 s parado, grava UMA amostra",
                 examStoreSampleCount(id) == 2u);
        navCheck("R-4: com o tempo real decorrido",
                 examStoreReadSample(id, 1, &s) && s.t_s == 35u && examFlowElapsedSec() == 35u);
        for(int k = 0; k < 8; k++) examTimerTick(500);    /* 4 s: ainda nao venceu */
        navCheck("R-4: e as chamadas seguintes nao gravam rajada para recuperar",
                 examStoreSampleCount(id) == 2u);
        for(int k = 0; k < 4; k++) examTimerTick(500);    /* completa o intervalo */
        navCheck("R-4: a cadencia segue: a proxima sai quando o intervalo vence",
                 examStoreSampleCount(id) == 3u);
        examFlowAbort();
    }

    /* --- o teto de 24 h finaliza e salva --- */
    {
        examFlowAbort();
        alarmsInit();
        r4Sinal();
        examFlowEnterMonitoring();
        const uint32_t antes = examStoreCount();
        navCheck("R-4: gravacao para o teste do teto", examFlowStartRecording());
        const uint32_t id = examStoreRecordingId();
        examTimerTick(500);
        examTimerTick(EXAM_MAX_DURATION_MS - 10500u);     /* 10 s antes do teto */
        navCheck("R-4: 10 s antes das 24 h ainda grava",
                 examFlowState() == EXAM_RECORDING && !examFlowAutoFinished());
        examTimerTick(10000);                             /* chega ao teto */
        navCheck("R-4: nas 24 h o exame e finalizado sozinho",
                 examFlowState() == EXAM_FINISHED && examFlowAutoFinished());
        navCheck("R-4: e fica salvo, com as amostras",
                 examStoreCount() == antes + 1u && examStoreSampleCount(id) >= 2u &&
                 examFlowLastExamId() == id);
        navCheck("R-4: o tempo para nas 24 h", examFlowElapsedSec() == 86400u);
        examTimerTick(60000);
        navCheck("R-4: e nao anda depois de finalizado", examFlowElapsedSec() == 86400u);
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        navCheck("R-4: o cabecalho mostra a duracao final",
                 QString(lv_label_get_text(calorimeterHeaderMsg())) == "1d 0:00");
        examFlowStartRecording();
        navCheck("R-4: o exame seguinte nao herda a marca do teto", !examFlowAutoFinished());
        examFlowAbort();
    }

    hmbl.settings.general.sampleIntervalS = intervaloAntes;
}

/* ---- FASE 1: R-8, ABORTAR PEDE CONFIRMACAO (decisao D-5), E O P-24 ---------
 *
 * Um toque no botao vermelho da barra apagava a gravacao em curso. Agora o
 * primeiro toque so pergunta, num painel modal no padrao do "Apagar este
 * exame?", e o exame segue gravando enquanto a pergunta esta aberta. O P-24 e
 * o defeito que o roteiro de captura expos em 06/10/2026: entrar no cadastro
 * ou na calibracao GRAVANDO deixava a gravacao aberta no armazenamento.
 * Cada caso visto falhar com a regra desfeita (tools/controles/r8.py).
 * ------------------------------------------------------------------------ */
static bool r8Aberto(void)
{
    return !lv_obj_has_flag(calorimeterAbortPanel(), LV_OBJ_FLAG_HIDDEN) &&
           !lv_obj_has_flag(calorimeterAbortScrim(), LV_OBJ_FLAG_HIDDEN);
}

static lv_point_t r8Centro(lv_obj_t * o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    lv_point_t c = { (a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2 };
    return c;
}

static QString r8Rotulo(lv_obj_t * botao)
{
    return QString(lv_label_get_text(lv_obj_get_child(botao, 0)));
}

/* Um exame gravando ha 20 s, na tela de monitoracao, com a pergunta fechada. */
static uint32_t r8Gravando(void)
{
    examFlowAbort();
    alarmsInit();
    r4Sinal();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    for(int k = 0; k < 41; k++) examTimerTick(500);
    calorimeterTaskForTest();
    return examStoreRecordingId();
}

static void runFase1R8Tests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto     idiomaAntes    = hmbl.settings.general.idiom;
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;

    /* --- o primeiro toque so pergunta; a resposta e que decide --- */
    {
        examFlowAbort();
        const uint32_t salvosAntes = examStoreCount();
        const uint32_t id = r8Gravando();
        const uint32_t n  = examStoreSampleCount(id);

        navCheck("R-8: a pergunta nasce fechada, com o exame gravando",
                 !r8Aberto() && id != 0u && n >= 2u);
        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        navCheck("R-8: gravando, o toque em abortar abre a confirmacao", r8Aberto());
        navCheck("R-8: e o exame continua gravando, com as mesmas amostras",
                 examFlowState() == EXAM_RECORDING && examStoreRecordingId() == id &&
                 examStoreSampleCount(id) == n && visiblePageIs("calorimetro"));
        navCheck("R-8: a pergunta e os dois botoes tem os textos da decisao D-5",
                 QString(lv_label_get_text(calorimeterAbortAsk())) ==
                     "Deseja realmente cancelar este exame?" &&
                 r8Rotulo(calorimeterAbortKeep()) == "Manter Exame" &&
                 r8Rotulo(calorimeterAbortDiscard()) == "Descartar Exame");

        /* O VEU. Painel que parece modal e nao e deixaria "Finalizar teste"
         * receber o toque por tras da pergunta. Com lv_indev_search_obj, a
         * funcao que o LVGL usa para decidir quem recebe o aperto. */
        lv_obj_update_layout(lv_screen_active());
        lv_point_t pFim = r8Centro(calorimeterRecordButton());
        lv_point_t pMar = r8Centro(calorimeterMarkerButton());
        navCheck("R-8: com a pergunta aberta, 'Finalizar' e 'Marcar evento' ficam atras do veu",
                 lv_indev_search_obj(lv_screen_active(), &pFim) == calorimeterAbortScrim() &&
                 lv_indev_search_obj(lv_screen_active(), &pMar) == calorimeterAbortScrim());
        lv_point_t pSim = r8Centro(calorimeterAbortDiscard());
        lv_point_t pNao = r8Centro(calorimeterAbortKeep());
        navCheck("R-8: e cada botao da pergunta recebe o proprio toque",
                 lv_indev_search_obj(lv_screen_active(), &pSim) == calorimeterAbortDiscard() &&
                 lv_indev_search_obj(lv_screen_active(), &pNao) == calorimeterAbortKeep());
        navCheck("R-8: os dois botoes tem o mesmo tamanho, acima do alvo minimo de toque",
                 lv_obj_get_width(calorimeterAbortKeep()) == lv_obj_get_width(calorimeterAbortDiscard()) &&
                 lv_obj_get_height(calorimeterAbortKeep()) == lv_obj_get_height(calorimeterAbortDiscard()) &&
                 lv_obj_get_height(calorimeterAbortKeep()) >= TOUCH_MIN);

        /* O exame nao espera a resposta. */
        for(int k = 0; k < 20; k++) examTimerTick(500);
        navCheck("R-8: com a pergunta aberta o exame segue gravando amostras",
                 examStoreSampleCount(id) == n + 1u && r8Aberto());

        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        navCheck("R-8: tocar de novo em abortar mantem a pergunta, e nao descarta",
                 r8Aberto() && examFlowState() == EXAM_RECORDING &&
                 examStoreRecordingId() == id);

        lv_obj_send_event(calorimeterAbortKeep(), LV_EVENT_CLICKED, NULL);
        navCheck("R-8: 'Manter Exame' fecha a pergunta e nao mexe no exame",
                 !r8Aberto() && examFlowState() == EXAM_RECORDING &&
                 examStoreRecordingId() == id && examStoreSampleCount(id) == n + 1u &&
                 visiblePageIs("calorimetro"));

        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        const bool reabriu = r8Aberto();
        lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
        navCheck("R-8: 'Descartar Exame' apaga a gravacao e volta a tela inicial",
                 reabriu && examFlowState() == EXAM_IDLE && examStoreRecordingId() == 0u &&
                 examStoreCount() == salvosAntes && visiblePageIs("inicial") && !r8Aberto());
    }

    /* --- fora da gravacao nao ha o que perder: o botao so sai --- */
    {
        examFlowAbort();
        r4Sinal();
        examFlowEnterMonitoring();
        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        navCheck("R-8: fora da gravacao o botao so sai da tela, sem pergunta",
                 !r8Aberto() && visiblePageIs("inicial"));
    }

    /* --- o exame acaba com a pergunta aberta (o teto de 24 h faz isso) --- */
    {
        examFlowAbort();
        const uint32_t antes = examStoreCount();
        const uint32_t id = r8Gravando();
        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        const bool aberta = r8Aberto();
        const uint32_t salvo = examFlowFinish();
        /* SEM redesenho entre uma coisa e outra: e a janela em que o toque em
         * "Descartar" chega com o exame ja salvo. */
        lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
        navCheck("R-8: 'Descartar' com o exame ja salvo nao apaga nem sai da tela",
                 aberta && salvo == id && examStoreCount() == antes + 1u &&
                 examFlowState() == EXAM_FINISHED && examFlowLastExamId() == id &&
                 visiblePageIs("calorimetro"));

        r8Gravando();
        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        const bool aberta2 = r8Aberto();
        examFlowFinish();
        calorimeterTaskForTest();          /* o redesenho ve o exame encerrado */
        navCheck("R-8: se o exame acaba com a pergunta aberta, ela fecha sozinha",
                 aberta2 && !r8Aberto() && examFlowState() == EXAM_FINISHED);
    }

    /* --- sair da tela e voltar --- */
    {
        const uint32_t id = r8Gravando();
        lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
        const bool aberta = r8Aberto();
        loadCalChartsGases();
        examFlowEnterMonitoring();
        navCheck("R-8: sair da tela e voltar fecha a pergunta, com o exame gravando",
                 aberta && !r8Aberto() && examFlowState() == EXAM_RECORDING &&
                 examStoreRecordingId() == id);
        examFlowAbort();
    }

    /* --- a pergunta acompanha o idioma --- */
    {
        r8Gravando();
        hmbl.settings.general.idiom = ENGLISH;
        calorimeterTranslateWidgets();
        const bool en = QString(lv_label_get_text(calorimeterAbortAsk())) ==
                            "Do you really want to cancel this exam?" &&
                        r8Rotulo(calorimeterAbortKeep()) == "Keep Exam" &&
                        r8Rotulo(calorimeterAbortDiscard()) == "Discard Exam";
        hmbl.settings.general.idiom = SPANISH;
        calorimeterTranslateWidgets();
        const bool es = QString(lv_label_get_text(calorimeterAbortAsk())) ==
                            QString::fromUtf8("¿Desea realmente cancelar este examen?") &&
                        r8Rotulo(calorimeterAbortKeep()) == "Mantener Examen" &&
                        r8Rotulo(calorimeterAbortDiscard()) == "Descartar Examen";
        hmbl.settings.general.idiom = PORTUGUESE;
        calorimeterTranslateWidgets();
        navCheck("R-8: a pergunta acompanha o idioma (en, es)", en && es);
        examFlowAbort();
    }

    /* --- D1 (17/11/2026): a falha de gravacao sai com o exame descartado ---
     * Controle negativo: sem a linha em forgetPreviousExam(), o alarme fica
     * aceso depois do abortar e o caso falha. */
    {
        const uint32_t idF = r8Gravando();
        examStoreSimFailWrites(true);
        examFlowTick(20000);                 /* forca amostra recusada */
        examStoreSimFailWrites(false);
        const bool subiu = alarmsTechActive(ALARM_TECH_STORAGE_FAIL);
        examFlowAbort();
        navCheck("D1: amostra recusada levanta a falha de gravacao (o controle)",
                 idF != 0u && subiu);
        navCheck("D1: exame descartado leva junto a falha de gravacao dele",
                 examStoreRecordingId() == 0u && !alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    }

    /* --- RS-ALM-10 (revisao de 24/11/2026, D-04): a falha FICA depois que a
     * escrita volta a funcionar, e ate depois de finalizar; so a gravacao
     * seguinte a apaga. Sem este caso, apagar o aviso na primeira amostra boa
     * passava verde -- e o buraco continua no arquivo. */
    {
        const uint32_t idF = r8Gravando();
        examStoreSimFailWrites(true);
        examFlowTick(20000);                 /* amostra recusada */
        examStoreSimFailWrites(false);
        const bool subiu = alarmsTechActive(ALARM_TECH_STORAGE_FAIL);
        examFlowTick(20000);                 /* a seguinte grava */
        const bool aindaGravando = alarmsTechActive(ALARM_TECH_STORAGE_FAIL);
        const uint32_t idFim = examFlowFinish();
        examInfo_t inf[1];
        examSample_t ult;
        const bool listou = examStoreList(inf, 1, 0) == 1u && inf[0].id == idF &&
                            inf[0].sampleCount > 0u &&
                            examStoreReadSample(idF, inf[0].sampleCount - 1u, &ult);
        navLog << QString("      RS-ALM-10: id %1, %2 amostras, a ultima em t = %3 s")
                      .arg(idF).arg(listou ? inf[0].sampleCount : 0u).arg(listou ? ult.t_s : 0u);
        navCheck("RS-ALM-10: a amostra depois da recusa foi gravada (o controle do caso)",
                 idF != 0u && idFim == idF && subiu && listou && ult.t_s >= 50u);
        navCheck("RS-ALM-10: a falha de gravacao fica acesa depois que a escrita volta e depois de finalizar",
                 aindaGravando && alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        examFlowStartRecording();
        navCheck("RS-ALM-10: a gravacao seguinte apaga a falha de gravacao",
                 examFlowState() == EXAM_RECORDING && !alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        examFlowAbort();
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    }

    /* --- D6 (17/11/2026): id de exame apagado nao volta ---
     * O descartado e o mais novo do disco: com "maior existente + 1" o exame
     * seguinte recebia o mesmo id. */
    {
        examFlowAbort();
        const bool b1 = examStoreBegin(1u, 10000u);
        const uint32_t idA = examStoreRecordingId();
        examStoreAbort();
        const bool b2 = examStoreBegin(1u, 10000u);
        const uint32_t idB = examStoreRecordingId();
        examStoreAbort();
        navCheck("D6: o exame seguinte nao recebe o id do exame descartado",
                 b1 && b2 && idA != 0u && idB != 0u && idB != idA);
    }

    /* --- P-24: cadastro e calibracao nao se alcancam gravando --- */
    {
        const uint32_t id = r8Gravando();
        examFlowEnterSetup();
        navCheck("P-24: gravando, examFlowEnterSetup nao troca o estado nem a tela",
                 examFlowState() == EXAM_RECORDING && examStoreRecordingId() == id &&
                 visiblePageIs("calorimetro"));
        examFlowEnterCalibration();
        navCheck("P-24: nem examFlowEnterCalibration",
                 examFlowState() == EXAM_RECORDING && examStoreRecordingId() == id &&
                 visiblePageIs("calorimetro"));
        examFlowAbort();
        examFlowEnterMonitoring();
        navCheck("P-24: e a gravacao seguinte nao e recusada",
                 examFlowStartRecording() && !alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        examFlowAbort();

        examFlowEnterSetup();
        const bool cad = (examFlowState() == EXAM_SETUP) && visiblePageIs("paciente");
        examFlowEnterCalibration();
        const bool cal = (examFlowState() == EXAM_CALIBRATING) && visiblePageIs("calibracao");
        navCheck("P-24: fora da gravacao as duas entram como antes", cad && cal);
        examFlowAbort();
    }

    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    calorimeterTranslateWidgets();
}

/* ---- FASE 2: R-5, PROTECOES NUMERICAS E O CV "SEM DADO" (08/10/2026) ------
 *
 * Tres defeitos da revisao de 23/09 (M-2 e M-3), todos de conta e nenhum de
 * tela: VO2 minusculo dava RQ infinito; com VO2 zero o gasto energetico seguia
 * diferente de zero; e o CV devolvia 0 quando nao havia dado, que a tela
 * mostrava como "0 %" em verde e o resultado, como "estavel". A bateria de
 * 1034 casos passava com os tres presentes. As leituras entram por um backend
 * proprio, para passar por sensors.c inteiro (entrada, derive e alarme).
 * Cada caso visto falhar com a regra desfeita (tools/controles/r5.py).
 * ------------------------------------------------------------------------ */
static sensorReading_t r5Leitura;
static uint32_t        r5Seq;

static void r5Init(void) {}
static bool r5Poll(sensorReading_t * o)
{
    *o = r5Leitura;
    o->seq = ++r5Seq;
    o->fault = false;
    return true;
}
static const sensorBackend_t r5Backend = { r5Init, r5Poll, nullptr };

/* Uma leitura com gases e fluxo normais e o par VO2/VCO2 pedido, ja aplicada. */
static void r5Entrega(float vo2, float vco2)
{
    r5Leitura = sensorReading_t{};
    r5Leitura.VO2 = vo2;     r5Leitura.VCO2 = vco2;
    r5Leitura.FiO2 = 21.0f;  r5Leitura.FeO2 = 17.0f;  r5Leitura.FeCO2 = 3.5f;
    r5Leitura.VE = 8.0f;     r5Leitura.VT = 500;      r5Leitura.FR = 16;
    sensorsTick(500);
}

static bool r5Zeros(void)
{
    return hmbl.sensorData.RQ == 0.0f && hmbl.sensorData.REE == 0.0f;
}

static void runFase2R5Tests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto     idiomaAntes    = hmbl.settings.general.idiom;
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;

    examFlowAbort();
    alarmsInit();
    sensorsSetBackend(&r5Backend);
    sensorsInit();

    /* --- derive(): so com consumo medido --- */
    {
        r5Entrega(250.0f, 200.0f);
        const float ree = (3.941f * 250.0f + 1.106f * 200.0f) * 1.44f;
        navCheck("R-5: com consumo medido, RQ e REE sao os de sempre",
                 fabsf(hmbl.sensorData.RQ - 0.80f) < 1e-4f &&
                 fabsf(hmbl.sensorData.REE - ree) < 0.01f);

        r5Entrega(1e-38f, 200.0f);
        navCheck("R-5: VO2 minusculo nao da RQ infinito: RQ e REE valem zero",
                 hmbl.sensorData.VO2 == 1e-38f && r5Zeros());

        r5Entrega(0.0f, 200.0f);
        navCheck("R-5: sem consumo de oxigenio nao ha gasto energetico",
                 hmbl.sensorData.VCO2 == 200.0f && r5Zeros());

        r5Entrega(0.99f, 0.80f);
        const bool abaixo = r5Zeros();
        r5Entrega(1.0f, 0.80f);
        navCheck("R-5: a fronteira da conta e 1 mL/min de VO2",
                 abaixo && fabsf(hmbl.sensorData.RQ - 0.80f) < 1e-4f &&
                 hmbl.sensorData.REE > 0.0f);

        r5Entrega(250.0f, -5.0f);
        navCheck("R-5: VCO2 negativo nao entra na conta",
                 hmbl.sensorData.VCO2 == -5.0f && r5Zeros());
    }

    /* --- a entrada: finita e de modulo possivel --- */
    {
        r5Entrega(250.0f, 200.0f);                    /* a ultima leitura boa */
        bool recusou = true;
        const float absurdos[4][2] = { {3e38f, 200.0f}, {250.0f, -3e38f},
                                       {2e6f, 200.0f},  {250.0f, 1.5e6f} };
        for(int k = 0; k < 4; k++) {
            r5Entrega(absurdos[k][0], absurdos[k][1]);
            /* nao aplicada: ficam os ultimos validos, e o alarme tecnico sobe */
            if(hmbl.sensorData.VO2 != 250.0f || hmbl.sensorData.VCO2 != 200.0f ||
               !alarmsTechActive(ALARM_TECH_SIGNAL_BAD)) recusou = false;
        }
        navCheck("R-5: grandeza finita e absurda e recusada como a nao-finita", recusou);

        r5Leitura = sensorReading_t{};
        r5Leitura.VO2 = 250.0f; r5Leitura.VCO2 = 200.0f; r5Leitura.FiO2 = 21.0f;
        r5Leitura.FeO2 = 17.0f; r5Leitura.FeCO2 = 3.5f;  r5Leitura.VE = 2e6f;
        sensorsTick(500);
        const bool fluxo = alarmsTechActive(ALARM_TECH_SIGNAL_BAD);
        r5Leitura.VE = 8.0f;    r5Leitura.FiO2 = -2e6f;
        sensorsTick(500);
        navCheck("R-5: e vale para os gases e o fluxo, nao so para VO2 e VCO2",
                 fluxo && alarmsTechActive(ALARM_TECH_SIGNAL_BAD) &&
                 hmbl.sensorData.VE == 8.0f && hmbl.sensorData.FiO2 == 21.0f);

        r5Entrega(9e5f, 9e5f);
        navCheck("R-5: valor grande mas possivel passa, e o que sai e finito",
                 hmbl.sensorData.VO2 == 9e5f && fabsf(hmbl.sensorData.RQ - 1.0f) < 1e-4f &&
                 hmbl.sensorData.REE > 0.0f && hmbl.sensorData.REE < 1e7f);

        /* O sinal NAO e cobrado na entrada, de proposito (ver sensors.c). */
        examFlowAbort();
        calorimeterTaskForTest();                     /* fora do exame nao se julga */
        r5Entrega(-3.0f, 0.0f);
        navCheck("R-5: VO2 um pouco negativo, fora do exame, nao e recusado nem acende alarme",
                 hmbl.sensorData.VO2 == -3.0f && r5Zeros() &&
                 !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        sensorsTick(500);
        navCheck("R-5: durante o exame o mesmo valor e sinal comprometido",
                 !calorimeterSignalOk() && alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        examFlowAbort();
    }

    /* --- o CV da monitoracao: sem dado nao e zero --- */
    {
        examFlowAbort();
        alarmsInit();
        r5Entrega(250.0f, 200.0f);
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        examFlowStartRecording();                     /* a janela zera aqui (R-3) */
        calorimeterTaskForTest();                     /* uma leitura so */
        navCheck("R-5: com a janela vazia o CV e 'sem dado', e nao zero",
                 calorimeterVarCount() == 1 && calorimeterCvVO2() < 0.0f &&
                 calorimeterCvVCO2() < 0.0f);
        navCheck("R-5: e os dois arcos mostram '--', e nao '0%'",
                 QString(lv_label_get_text(calorimeterVarLabel(0))) == "--" &&
                 QString(lv_label_get_text(calorimeterVarLabel(1))) == "--");
        lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
        const QString info = QString::fromUtf8(lv_label_get_text(calorimeterDailyQuality()));
        navCheck("R-5: o painel de Info tambem escreve '--'",
                 info.contains("VO2 --") && info.contains("VCO2 --") && !info.contains("0%"));
        examFlowEnterMonitoring();                    /* fecha o painel de Info */

        calorimeterTaskForTest();                     /* segunda leitura, igual */
        navCheck("R-5: com duas leituras iguais o CV e zero de verdade, e aparece",
                 calorimeterCvVO2() == 0.0f && calorimeterCvVCO2() == 0.0f &&
                 QString(lv_label_get_text(calorimeterVarLabel(0))) == "0%");
        examFlowAbort();

        /* Janela CHEIA de zeros com o exame ENCERRADO, onde o sinal nao e
         * julgado: era aqui que o estado estacionario dava verdadeiro. Ate
         * 12/10/2026 este caso enchia a janela no cadastro; o P-25 tirou a
         * preparacao do historico, e o encerrado e o que sobrou do defeito. */
        r5Entrega(250.0f, 200.0f);
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        examFlowStartRecording();                     /* a janela zera aqui */
        sensorsTick(500);
        examTimerTick(500);
        examFlowFinish();
        r5Entrega(0.0f, 0.0f);                        /* a mascara saiu */
        for(int k = 0; k < (int)calorimeterVarWindow(); k++) examTimerTick(500);
        calorimeterTaskForTest();
        navCheck("R-5: janela cheia de zeros nao tem CV",
                 calorimeterVarCount() == calorimeterVarWindow() &&
                 calorimeterCvVO2() < 0.0f && calorimeterCvVCO2() < 0.0f);
        navCheck("R-5: e nao e estado estacionario", !calorimeterIsSteady());
        examFlowAbort();
    }

    /* --- o resultado do exame: o mesmo predicado, mais tres vezes --- */
    {
        const QString csv = QDir::tempPath() + "/hmbl_r5.csv";

        /* exame so com amostras suspeitas: gravado com o ar, durante o exame */
        examFlowAbort();
        alarmsInit();
        r5Entrega(0.0f, 0.0f);
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        examFlowStartRecording();
        for(int k = 0; k < 41; k++) { sensorsTick(500); examTimerTick(500); }
        const uint32_t idAr = examFlowFinish();
        loadCalResultsScreenFor(idAr);
        const examAverage_t * m = examResultsAverage();
        navCheck("R-5: trecho so com amostras suspeitas nao tem CV",
                 idAr != 0u && m && m->samples == 0u && m->suspect >= 2u &&
                 m->cvVO2 < 0.0f && m->cvVCO2 < 0.0f);
        const QString q1 = QString::fromUtf8(lv_label_get_text(calResultsQualityLabel()));
        navCheck("R-5: a tela de resultado escreve 'CV -- / --', sem '0,0%'",
                 q1.contains("CV -- / --") && !q1.contains("0,0"));
        QFile::remove(csv);
        const bool exportou = examResultsExportCsv(idAr, csv.toLocal8Bit().constData());
        QFile f(csv);
        const bool abriu = f.open(QIODevice::ReadOnly);
        const QString tt = QString::fromLocal8Bit(f.readAll());
        f.close();
        navCheck("R-5: e o CSV deixa o campo do CV vazio, em vez de '0,0'",
                 exportou && abriu && tt.contains("CV VO2 (%);\r\n") && tt.contains("CV VCO2 (%);\r\n"));
        QFile::remove(csv);

        /* exame bom, sinal constante */
        examFlowAbort();
        alarmsInit();
        r5Entrega(250.0f, 200.0f);
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        examFlowStartRecording();
        for(int k = 0; k < 41; k++) { sensorsTick(500); examTimerTick(500); }
        const uint32_t idBom = examFlowFinish();
        loadCalResultsScreenFor(idBom);
        examResultsSetWindow(0, examResultsSampleCount() - 1u);
        const examAverage_t * b = examResultsAverage();
        navCheck("R-5: o zero de verdade continua zero: sinal constante, CV 0",
                 idBom != 0u && b && b->samples >= 3u && b->suspect == 0u &&
                 b->cvVO2 == 0.0f && b->cvVCO2 == 0.0f);

        /* O exame de UMA amostra: gravar e finalizar antes do segundo intervalo.
         * Sem suspeitas, era o caso do "CV 0,0% estavel" em verde. Pelos botoes
         * a tela nao deixa a janela encolher a uma amostra (WINDOW_MIN_SAMPLES);
         * um exame curto chega la sem pedir licenca. */
        examFlowAbort();
        alarmsInit();
        r5Entrega(250.0f, 200.0f);
        examFlowEnterMonitoring();
        calorimeterTaskForTest();
        examFlowStartRecording();
        sensorsTick(500);
        examTimerTick(500);
        const uint32_t idUm = examFlowFinish();
        loadCalResultsScreenFor(idUm);
        const examAverage_t * u = examResultsAverage();
        const QString q2 = QString::fromUtf8(lv_label_get_text(calResultsQualityLabel()));
        navCheck("R-5: exame de uma amostra nao tem CV",
                 idUm != 0u && examResultsSampleCount() == 1u && u &&
                 u->samples == 1u && u->suspect == 0u &&
                 u->cvVO2 < 0.0f && u->cvVCO2 < 0.0f);
        navCheck("R-5: e a tela nao a chama de 'estavel'",
                 q2.contains("CV -- / --") && !q2.contains(QString::fromUtf8("estável")));
    }

    examFlowAbort();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    loadCalHomeScreen();
}

/* ---- FASE 2: R-9, OS VETORES DO RASTERIZADOR DE FONTES (08/10/2026) -------
 *
 * O gl_true_type.c e o stb_truetype com o malloc trocado por vetores fixos de
 * 512 entradas, e nenhum deles tinha limite conferido. O alocador das arestas
 * ativas ainda somava em bytes e indexava em elementos: o segundo bloco caia
 * fora do vetor. Nada disso aparece com a fonte do aparelho, e por isso nenhum
 * teste via.
 *
 * Aqui o rasterizador e chamado direto (stbtt_Rasterize e publico), com formas
 * feitas para passar de cada limite por pouco: retangulos finos lado a lado,
 * que dao duas arestas ativas cada um na mesma linha de varredura. "Recusou"
 * se mede pelo contador e pelo bitmap, que tem de ficar em branco.
 *
 * A guarda de MemVertex (dois sitios) so se alcanca de verdade com um glifo de
 * mais de 511 vertices, e a bateria nao tem fonte assim: desde 14/10/2026 o
 * caso do glifo simples comeca com o vetor quase cheio (ver abaixo). A do
 * glifo COMPOSTO continua sem caso. Cada caso visto falhar com a regra
 * desfeita (tools/controles/r9.py).
 * ------------------------------------------------------------------------ */
/* Os dois sao globais de C, do rasterizador e do motor de fontes. */
extern "C" uint32_t  MemHead;
extern "C" gl_font_t default_font;

static stbtt_vertex r9Vert[4 * 140];
static uint8_t      r9Pix[260 * 48];

/* `nRet` retangulos de 1 px de largura, `porLinha` por fileira de 20 px. */
static int r9Forma(int nRet, int porLinha)
{
    int nv = 0;
    for(int k = 0; k < nRet; k++) {
        const short x0 = (short)(1 + (k % porLinha) * 3);
        const short y0 = (short)(1 + (k / porLinha) * 22);
        const short xs[4] = { x0, (short)(x0 + 1), (short)(x0 + 1), x0 };
        const short ys[4] = { y0, y0, (short)(y0 + 20), (short)(y0 + 20) };
        for(int i = 0; i < 4; i++) {
            stbtt_vertex v = {};
            v.x = xs[i];
            v.y = ys[i];
            v.type = (unsigned char)(i == 0 ? vmove : vline);
            r9Vert[nv++] = v;
        }
    }
    return nv;
}

/* Rasteriza num bitmap de `w` por 46 e devolve quantos pixels sairam pintados. */
static int r9Desenha(int nv, int w)
{
    memset(r9Pix, 0, sizeof(r9Pix));
    stbtt__bitmap bm;
    bm.w = w;
    bm.h = 46;
    bm.stride = w;
    bm.pixels = r9Pix;
    /* o y do glifo cresce para cima; o do bitmap, para baixo */
    stbtt_Rasterize(&bm, 0.35f, r9Vert, nv, 1.0f, 0, -46);
    int pintados = 0;
    for(int i = 0; i < w * 46; i++) if(r9Pix[i] != 0) pintados++;
    return pintados;
}

static void runFase2R9Tests()
{
    /* Tudo o que a bateria desenhou ate aqui, em tres idiomas e tres temas. */
    navLog << QString("      R-9: heap das arestas ativas com pico de %1 de %2 bytes; %3 recusa(s)")
                  .arg(glTrueTypeHeapPeak()).arg(glTrueTypeHeapSize()).arg(glTrueTypeRefusals());
    navCheck("R-9: nenhum glifo do aparelho foi recusado em toda a bateria",
             glTrueTypeRefusals() == 0u && glTrueTypeHeapPeak() > 0u &&
             glTrueTypeHeapPeak() <= glTrueTypeHeapSize());

    /* --- controle: uma forma que cabe e desenhada --- */
    {
        const uint32_t antes = glTrueTypeRefusals();
        const int px = r9Desenha(r9Forma(20, 20), 200);
        navCheck("R-9: uma forma que cabe e desenhada, sem recusa",
                 px > 0 && glTrueTypeRefusals() == antes);
    }

    /* --- 33 retangulos: 66 arestas ativas, duas a mais do que um bloco --- */
    {
        const uint32_t antes = glTrueTypeRefusals();
        const int px = r9Desenha(r9Forma(33, 33), 200);
        navCheck("R-9: com mais arestas ativas do que cabem, o alocador recusa as que sobram",
                 glTrueTypeRefusals() == antes + 2u && px > 0 &&
                 glTrueTypeLastRefusal() == GL_TT_RECUSA_HEAP);
        navCheck("R-9: e o heap das arestas nao passa do tamanho do vetor",
                 glTrueTypeHeapPeak() <= glTrueTypeHeapSize());
    }

    /* --- 129 retangulos: 516 pontos, mais do que Mempoint --- */
    {
        const uint32_t antes = glTrueTypeRefusals();
        const int px = r9Desenha(r9Forma(129, 65), 200);
        navCheck("R-9: forma com mais pontos do que cabem nao e desenhada",
                 px == 0 && glTrueTypeRefusals() == antes + 1u &&
                 glTrueTypeLastRefusal() == GL_TT_RECUSA_PONTOS);
    }

    /* --- 128 retangulos: 512 pontos cabem, a sentinela das arestas nao --- */
    {
        const uint32_t antes = glTrueTypeRefusals();
        const int px = r9Desenha(r9Forma(128, 64), 200);
        navCheck("R-9: nem a que enche MemEdge sem deixar lugar para a sentinela",
                 px == 0 && glTrueTypeRefusals() == antes + 1u &&
                 glTrueTypeLastRefusal() == GL_TT_RECUSA_ARESTAS);
    }

    /* --- 513 contornos de um ponto: um a mais do que Memwinding_lengths --- */
    {
        for(int k = 0; k < 513; k++) {
            stbtt_vertex v = {};
            v.x = (short)(1 + (k % 190));
            v.y = (short)(1 + (k / 190));
            v.type = (unsigned char)vmove;
            r9Vert[k] = v;
        }
        const uint32_t antes = glTrueTypeRefusals();
        const int px = r9Desenha(513, 200);
        navCheck("R-9: nem a que tem mais contornos do que cabem",
                 px == 0 && glTrueTypeRefusals() == antes + 1u &&
                 glTrueTypeLastRefusal() == GL_TT_RECUSA_CONTORNOS);
    }

    /* --- bitmap de 256 px: 2*w + 1 = 513 floats de linha de varredura --- */
    {
        const uint32_t antes = glTrueTypeRefusals();
        const int px = r9Desenha(r9Forma(20, 20), 256);
        const bool varredura = (glTrueTypeLastRefusal() == GL_TT_RECUSA_VARREDURA);
        const int ok255 = r9Desenha(r9Forma(20, 20), 255);
        navCheck("R-9: bitmap largo demais para as linhas de varredura nao e desenhado",
                 px == 0 && varredura && glTrueTypeRefusals() == antes + 1u && ok255 > 0);
    }

    /* --- MemVertex quase cheio (14/10/2026) ---
     * A guarda soma o que o vetor ja tem (MemHead) com o que o glifo pede
     * (m + 1). Nenhuma fonte da bateria tem glifo de mais de 511 vertices, entao
     * o "ja tem" e posto a mao, por outro caminho que nao a regra testada, e o
     * glifo e o "O" de verdade da fonte do aparelho. */
    {
        const int g = stbtt_FindGlyphIndex(&default_font, 'O');
        const float esc = stbtt_ScaleForPixelHeight(&default_font, 40.0f);
        auto desenhaO = [&]() {
            memset(r9Pix, 0, sizeof(r9Pix));
            stbtt__bitmap bm;
            bm.pixels = r9Pix;
            stbtt_MakeGlyphBitmapSubpixel(&default_font, &bm, 40, 46, 40, esc, g);
            int p = 0;
            for(int i = 0; i < 40 * 46; i++) if(r9Pix[i] != 0) p++;
            return p;
        };
        MemHead = 0u;
        const uint32_t antes = glTrueTypeRefusals();
        const int px = desenhaO();
        navCheck("R-9: o O da fonte do aparelho e desenhado, sem recusa (controle do MemVertex)",
                 g > 0 && px > 0 && glTrueTypeRefusals() == antes && MemHead == 0u);

        MemHead = glTrueTypeVertexPoolSize() - 3u;
        const int pxCheio = desenhaO();
        navCheck("R-9: com MemVertex quase cheio, o glifo nao cabe e nao e desenhado",
                 pxCheio == 0 && glTrueTypeRefusals() == antes + 1u &&
                 glTrueTypeLastRefusal() == GL_TT_RECUSA_VERTICES);
        navCheck("R-9: e o vetor de vertices volta a zero depois da recusa",
                 MemHead == 0u);
        MemHead = 0u;
    }

    /* --- e o texto do aparelho continua saindo depois de tudo isto --- */
    {
        loadCalHomeScreen();
        lv_obj_invalidate(lv_screen_active());
        lv_refr_now(NULL);
        const uint32_t antes = glTrueTypeRefusals();
        loadCalLicensesScreen();
        lv_obj_invalidate(lv_screen_active());
        lv_refr_now(NULL);
        navCheck("R-9: depois das recusas o texto do aparelho e desenhado como antes",
                 glTrueTypeRefusals() == antes);
        loadCalHomeScreen();
    }
}

/* ---- P-25: AS CURVAS DO EXAME ANTERIOR NAO APARECEM EM "PRONTO" (12/10/2026) -
 *
 * O historico da monitoracao (os dois graficos e a janela de 5 min) so zerava
 * ao comecar a gravar. Entre o "Novo exame" e o "Iniciar gravacao" a tela de
 * "Pronto" mostrava as curvas do paciente anterior com o nome do novo, seguidas
 * de um trecho no piso: o ar do cadastro e da calibracao. Dava para ver na
 * captura 35. Regra escolhida pelo Thiago em 12/10: zerar ao comecar um exame
 * novo, nao acumular na preparacao, e NAO zerar ao voltar para olhar um exame
 * finalizado. Usa o backend do R-5, para as leituras passarem por sensors.c.
 * Cada caso visto falhar com a regra desfeita (tools/controles/p25.py).
 * ------------------------------------------------------------------------ */
static int p25Pontos(int32_t * menor, int32_t * maior)
{
    const int32_t * v = calorimeterTrendData(CAL_TREND_VO2);
    int n = 0;
    *menor = INT32_MAX;
    *maior = INT32_MIN;
    for(uint32_t k = 0; v && k < calorimeterTrendPoints(); k++) {
        if(v[k] == LV_CHART_POINT_NONE) continue;
        n++;
        if(v[k] < *menor) *menor = v[k];
        if(v[k] > *maior) *maior = v[k];
    }
    return n;
}

/* `seg` segundos de sensor e de relogio, com a leitura que estiver no backend. */
static void p25Passa(int seg)
{
    for(int k = 0; k < seg * 2; k++) { sensorsTick(500); examTimerTick(500); }
}

/* Entra na monitoracao com o paciente de VO2 = `vo2` e grava `seg` segundos. */
static void p25Grava(float vo2, int seg)
{
    r5Entrega(vo2, vo2 * 0.8f);
    examFlowEnterMonitoring();
    calorimeterTaskForTest();
    examFlowStartRecording();
    p25Passa(seg);
}

static void runP25Tests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.sampleIntervalS = 10;

    examFlowAbort();
    alarmsInit();
    sensorsSetBackend(&r5Backend);
    sensorsInit();

    int32_t lo, hi;

    /* --- o exame A, de VO2 = 250, deixa curva --- */
    p25Grava(250.0f, 60);
    const uint32_t idA = examFlowFinish();
    const int nA = p25Pontos(&lo, &hi);
    navCheck("P-25: o exame A deixa curva na monitoracao (preparacao do caso)",
             idA != 0u && nA >= 3 && lo == 250 && hi == 250);

    /* --- voltar para olhar: as curvas dele continuam la --- */
    loadCalHomeScreen();
    examFlowEnterMonitoring();
    const int nVolta = p25Pontos(&lo, &hi);
    navCheck("P-25: voltar a monitoracao depois de finalizar mantem as curvas do exame",
             nVolta == nA && lo == 250 && hi == 250);

    /* --- exame novo: a mascara saiu, o sensor le o ar --- */
    r5Entrega(0.0f, 0.0f);
    examFlowStartSetup();
    navCheck("P-25: comecar um exame novo limpa as curvas e a janela do anterior",
             examFlowState() == EXAM_SETUP && p25Pontos(&lo, &hi) == 0 &&
             calorimeterVarCount() == 0 && calorimeterCvVO2() < 0.0f);

    /* --- dois minutos de cadastro e dois de calibracao, lendo o ar --- */
    p25Passa(120);
    const int nCadastro = p25Pontos(&lo, &hi);
    examFlowEnterCalibration();
    p25Passa(120);
    navCheck("P-25: o ar do cadastro e da calibracao nao entra no historico",
             examFlowState() == EXAM_CALIBRATING && nCadastro == 0 &&
             p25Pontos(&lo, &hi) == 0 && calorimeterVarCount() == 0);

    /* --- em Pronto, com o paciente B (VO2 = 300) --- */
    r5Entrega(300.0f, 240.0f);
    examFlowEnterMonitoring();
    p25Passa(60);
    const int nB = p25Pontos(&lo, &hi);
    navCheck("P-25: em Pronto o grafico so tem o paciente novo",
             examFlowState() == EXAM_READY && nB >= 3 && lo == 300 && hi == 300);
    navCheck("P-25: e a janela de variabilidade tambem",
             calorimeterVarCount() >= 100 && calorimeterCvVO2() == 0.0f);

    /* --- voltar a monitoracao em Pronto tambem nao zera ---
     *
     * Entrar na tela nao e comecar exame: zerar ali era a alternativa recusada
     * no P-25. O caso de cima, que volta depois de finalizar, pegava isso pelo
     * FINISHED que ia a READY; desde a decisao D-12 (16/10/2026) o encerrado nao
     * passa mais por READY ao "Retomar", e este e o caminho que sobra. */
    loadCalHomeScreen();
    examFlowEnterMonitoring();
    navCheck("P-25: voltar a monitoracao em Pronto mantem as curvas do paciente",
             examFlowState() == EXAM_READY && p25Pontos(&lo, &hi) == nB &&
             lo == 300 && hi == 300);

    /* --- abortar a gravacao leva junto as curvas do exame descartado --- */
    examFlowStartRecording();
    p25Passa(60);
    const int nGravando = p25Pontos(&lo, &hi);
    examFlowAbort();
    navCheck("P-25: abortar a gravacao limpa as curvas do exame descartado",
             nGravando >= 3 && p25Pontos(&lo, &hi) == 0 && calorimeterVarCount() == 0);

    /* --- o exame encerrado segue como era: o historico continua recebendo --- */
    p25Grava(250.0f, 60);
    examFlowFinish();
    const int nFim = p25Pontos(&lo, &hi);
    r5Entrega(0.0f, 0.0f);
    p25Passa(60);
    const int nDepois = p25Pontos(&lo, &hi);
    navCheck("P-25: com o exame encerrado o historico segue recebendo, como antes",
             examFlowState() == EXAM_FINISHED && nFim >= 3 && nDepois > nFim && lo == 0);

    examFlowAbort();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    loadCalHomeScreen();
}

/* ---- P-23: O EXAME ENCERRADO PELO TETO DE 24 H DIZ POR QUE (13/10/2026) -----
 *
 * Desde o R-4 o exame para sozinho ao chegar a 24 h, salvo. A tela passava a
 * dizer "Teste finalizado" em verde, igual a quando alguem toca em finalizar:
 * quem voltasse horas depois nao tinha como saber que a gravacao parou sem
 * ninguem mandar. O aviso e um texto proprio, em cor de aviso, na monitoracao
 * e na tela inicial. NAO e alarme e nao tem som; e o exame continuo de varios
 * dias segue sem recomeco automatico (decisao clinica, em aberto).
 * Cada caso visto falhar com a regra desfeita (tools/controles/p23.py).
 * ------------------------------------------------------------------------ */
static QString p23Texto(lv_obj_t * rotulo)
{
    return QString::fromUtf8(lv_label_get_text(rotulo));
}

static bool p23Cor(lv_obj_t * rotulo, lv_color_t cor)
{
    return lv_color_eq(lv_obj_get_style_text_color(rotulo, LV_PART_MAIN), cor);
}

/* Um exame gravando na tela de monitoracao, levado ate o teto de 24 h. */
static void p23AoTeto(void)
{
    examFlowAbort();
    alarmsInit();
    /* Com leitura pelo sensor (16/10/2026): desde a D-10 o paciente segue
     * ligado depois do teto, e sem enlace o cabecalho diria "Sem comunicacao"
     * no lugar do aviso que estes casos conferem. Era r4Sinal(), que escreve
     * no modelo por fora e deixa o enlace como a bateria o tiver deixado. */
    sensorsSetBackend(&r5Backend);
    sensorsInit();
    r5Entrega(250.0f, 200.0f);
    examFlowEnterMonitoring();
    examFlowStartRecording();
    examTimerTick(500);
    examTimerTick(EXAM_MAX_DURATION_MS);      /* chega ao teto: finaliza e salva */
    calorimeterTaskForTest();                 /* o redesenho ve o estado novo */
}

static void runP23Tests()
{
    const auto idiomaAntes = hmbl.settings.general.idiom;
    hmbl.settings.general.idiom = PORTUGUESE;

    /* --- pelo teto --- */
    p23AoTeto();
    navCheck("P-23: encerrado pelo teto de 24 h, a monitoracao diz por que",
             examFlowState() == EXAM_FINISHED && examFlowAutoFinished() &&
             p23Texto(calorimeterStateLabel()) == "Encerrado: limite de 24 h");
    navCheck("P-23: e em cor de aviso, e nao no verde de 'Teste finalizado'",
             p23Cor(calorimeterStateLabel(), COL_WARN) && !lv_color_eq(COL_WARN, COL_OK));
    loadCalHomeScreen();
    navCheck("P-23: a tela inicial tambem diz, no titulo e na linha de baixo",
             p23Texto(calHomeStateLabel()) == QString::fromUtf8("Teste encerrado às 24 h") &&
             p23Cor(calHomeStateLabel(), COL_WARN) &&
             p23Texto(calHomeStateHint()) == "O exame chegou ao limite de 24 h e foi salvo.");

    hmbl.settings.general.idiom = ENGLISH;
    calorimeterTranslateWidgets();
    loadCalHomeScreen();
    const bool en = p23Texto(calorimeterStateLabel()) == "Ended: 24 h limit" &&
                    p23Texto(calHomeStateLabel()) == "Test ended at 24 h" &&
                    p23Texto(calHomeStateHint()) == "The exam reached the 24 h limit and was saved.";
    hmbl.settings.general.idiom = SPANISH;
    calorimeterTranslateWidgets();
    loadCalHomeScreen();
    const bool es = p23Texto(calorimeterStateLabel()) == QString::fromUtf8("Finalizado: límite de 24 h") &&
                    p23Texto(calHomeStateLabel()) == "Finalizada a las 24 h" &&
                    p23Texto(calHomeStateHint()) == QString::fromUtf8("El examen llegó al límite de 24 h y se guardó.");
    hmbl.settings.general.idiom = PORTUGUESE;
    calorimeterTranslateWidgets();
    navCheck("P-23: o aviso acompanha o idioma (en, es)", en && es);

    /* CABE NUMA LINHA, na vista de painel, onde a faixa e estreita. O rotulo
     * quebra linha quando nao cabe: duas linhas de altura e texto que nao coube.
     * "Sinal comprometido - verifique as conexoes" ja sai cortado ali; o aviso
     * novo nao pode nascer com o mesmo defeito. */
    {
        calorimeterSetWide(false);
        loadCalorimeterScreen();
        lv_obj_t * rot = calorimeterStateLabel();
        const int32_t linha = lv_font_get_line_height(lv_obj_get_style_text_font(rot, LV_PART_MAIN));
        bool cabe = true;
        int32_t maior = 0;
        const systemLang_t idiomas[3] = { PORTUGUESE, ENGLISH, SPANISH };
        for(int k = 0; k < 3; k++) {
            hmbl.settings.general.idiom = idiomas[k];
            calorimeterTranslateWidgets();
            lv_obj_update_layout(lv_screen_active());
            const int32_t h = lv_obj_get_height(rot);
            if(h > maior) maior = h;
            if(h <= 0 || h >= 2 * linha) cabe = false;
        }
        hmbl.settings.general.idiom = PORTUGUESE;
        calorimeterTranslateWidgets();
        navLog << QString("      P-23: rotulo do aviso com %1 px de altura, linha de %2 px").arg(maior).arg(linha);
        navCheck("P-23: o aviso cabe numa linha da faixa, nos tres idiomas", cabe);
        loadCalHomeScreen();
    }

    /* --- o exame seguinte nao herda o aviso ---
     *
     * Com uma leitura de verdade no sensor (16/10/2026): desde o R16-02, sem
     * enlace o cabecalho do exame ao vivo diz "Sem comunicacao", e o caso
     * passaria a medir o enlace em vez do aviso. */
    sensorsSetBackend(&r5Backend);
    sensorsInit();
    r5Entrega(250.0f, 200.0f);
    examFlowEnterMonitoring();
    examFlowStartRecording();
    calorimeterTaskForTest();
    navCheck("P-23: ao comecar outro exame o aviso some",
             !examFlowAutoFinished() &&
             p23Texto(calorimeterStateLabel()) == "Coletando dados");

    /* --- finalizar pelo botao continua como era --- */
    for(int k = 0; k < 40; k++) examTimerTick(500);
    examFlowFinish();
    calorimeterTaskForTest();
    navCheck("P-23: finalizar pelo botao continua dizendo 'Teste finalizado', em verde",
             examFlowState() == EXAM_FINISHED && !examFlowAutoFinished() &&
             p23Texto(calorimeterStateLabel()) == "Teste finalizado" &&
             p23Cor(calorimeterStateLabel(), COL_OK));
    loadCalHomeScreen();
    navCheck("P-23: e a tela inicial tambem",
             p23Texto(calHomeStateLabel()) == "Teste finalizado" &&
             !p23Cor(calHomeStateLabel(), COL_WARN));

    examFlowAbort();
    alarmsInit();
    simSensorsUseLoop();        /* o backend com que a bateria seguia ate aqui */
    hmbl.settings.general.idiom = idiomaAntes;
    calorimeterTranslateWidgets();
    loadCalHomeScreen();
}

/* ---- PERSISTENCIA DE AJUSTES E DE LIMITES DE ALARME (13/10/2026) ----------
 *
 * RS-ARM-05 e RS-ALM-11 estavam marcados "implementado, sem verificacao
 * automatica": a bateria roda sem backend para os dois, e por isso gravar,
 * reler, recusar bloco corrompido e levantar o alarme no arranque eram codigo
 * que nenhum caso executava. A calibracao ja tinha os seus (REV-30).
 *
 * Dois backends em RAM, um por store, que o teste le e corrompe. "Reiniciar" e
 * resetSettings() seguido de SplashRestoreSaved(), que e o que o arranque faz.
 * Os casos levam o requisito no nome ("RS-ARM-05:", "RS-ALM-11:"): "persistencia:"
 * ja e o prefixo dos casos do arquivo de pacientes.
 * Cada caso visto falhar com a regra desfeita (tools/controles/persistencia.py).
 * ------------------------------------------------------------------------ */
static uint8_t  persRam[2][256];
static uint32_t persLen[2];            /* 0 = ajustes, 1 = limites; 0 bytes = nunca gravado */
static bool     persFalha[2];          /* o meio recusa a gravacao */

static bool persLe(int qual, void * buf, uint32_t size)
{
    if(persLen[qual] == 0u) return false;
    /* Entrega o que houver, inclusive bloco mais curto: quem tem de recusar e
     * o store, e nao o meio. */
    memset(buf, 0, size);
    memcpy(buf, persRam[qual], persLen[qual] < size ? persLen[qual] : size);
    return true;
}
static bool persGrava(int qual, const void * buf, uint32_t size)
{
    if(persFalha[qual] || size > sizeof(persRam[qual])) return false;
    memcpy(persRam[qual], buf, size);
    persLen[qual] = size;
    return true;
}
static bool persLe0(void * b, uint32_t s)          { return persLe(0, b, s); }
static bool persGrava0(const void * b, uint32_t s) { return persGrava(0, b, s); }
static bool persLe1(void * b, uint32_t s)          { return persLe(1, b, s); }
static bool persGrava1(const void * b, uint32_t s) { return persGrava(1, b, s); }
static const settingsBackend_t persAjustes = { persLe0, persGrava0 };
static const alarmBackend_t    persLimites = { persLe1, persGrava1 };

/* O arranque: padroes de fabrica, e por cima o que estiver gravado. */
static void persReinicia(void)
{
    alarmsInit();
    resetSettings();
    SplashRestoreSaved();
}

static void runPersistenciaTests()
{
    const auto modeloAntes = hmbl.settings;
    persLen[0] = persLen[1] = 0u;
    persFalha[0] = persFalha[1] = false;
    settingsStoreInstall(&persAjustes);
    alarmStoreInstall(&persLimites);

    /* ===== ajustes ===== */
    persReinicia();
    const uint16_t intervaloFab = hmbl.settings.general.sampleIntervalS;
    const uint16_t mediaFab     = hmbl.settings.general.averageIntervalMin;
    const auto     idiomaFab    = hmbl.settings.general.idiom;
    navCheck("RS-ARM-05: sem nada gravado, os ajustes ficam os de fabrica",
             !settingsStoreLoad() && intervaloFab == 10u);

    hmbl.settings.general.sampleIntervalS    = 30;
    hmbl.settings.general.averageIntervalMin = 10;
    hmbl.settings.general.idiom              = SPANISH;
    navCheck("RS-ARM-05: ajuste mudado e gravado",
             settingsStoreSaveIfChanged() && persLen[0] > 0u);
    navCheck("RS-ARM-05: e nao e gravado de novo se nada mudou",
             !settingsStoreSaveIfChanged());

    persReinicia();
    navCheck("RS-ARM-05: os ajustes voltam depois de reiniciar",
             hmbl.settings.general.sampleIntervalS == 30 &&
             hmbl.settings.general.averageIntervalMin == 10 &&
             hmbl.settings.general.idiom == SPANISH);

    /* um bit trocado no meio do bloco */
    persRam[0][persLen[0] / 2u] ^= 0x10u;
    persReinicia();
    navCheck("RS-ARM-05: bloco de ajustes corrompido e recusado inteiro",
             hmbl.settings.general.sampleIntervalS == intervaloFab &&
             hmbl.settings.general.averageIntervalMin == mediaFab &&
             hmbl.settings.general.idiom == idiomaFab);
    persRam[0][persLen[0] / 2u] ^= 0x10u;          /* o bloco bom de volta */
    persReinicia();
    const bool voltou = (hmbl.settings.general.sampleIntervalS == 30);

    /* bloco cortado pela metade */
    const uint32_t inteiro = persLen[0];
    persLen[0] = inteiro / 2u;
    persReinicia();
    navCheck("RS-ARM-05: bloco de ajustes cortado tambem e recusado",
             voltou && hmbl.settings.general.sampleIntervalS == intervaloFab);
    persLen[0] = inteiro;

    /* o meio recusa a gravacao: nao pode parecer que gravou */
    persReinicia();
    persFalha[0] = true;
    hmbl.settings.general.sampleIntervalS = 60;
    const bool recusou = !settingsStoreSaveIfChanged();
    persFalha[0] = false;
    navCheck("RS-ARM-05: gravacao de ajustes que falha nao conta como feita",
             recusou && settingsStoreSaveIfChanged());
    persReinicia();
    navCheck("RS-ARM-05: e o valor entra na tentativa seguinte",
             hmbl.settings.general.sampleIntervalS == 60);

    /* ===== limites de alarme ===== */
    persLen[1] = 0u;
    persReinicia();
    const int16_t vo2MaxFab = hmbl.settings.Alarms[VO2].max;
    const bool    vo2OnFab  = hmbl.settings.Alarms[VO2].maxEnable;
    navCheck("RS-ALM-11: aparelho novo nao alarma por falta de limites gravados",
             alarmStoreLastResult() == ALARM_STORE_EMPTY &&
             !alarmsTechActive(ALARM_TECH_LIMITS_LOST));

    hmbl.settings.Alarms[VO2].max       = 480;
    hmbl.settings.Alarms[VO2].maxEnable = true;
    navCheck("RS-ALM-11: limite mudado e gravado",
             alarmStoreSaveIfChanged() && persLen[1] > 0u && !alarmStoreSaveIfChanged());

    persReinicia();
    navCheck("RS-ALM-11: os limites voltam depois de reiniciar, sem alarme",
             alarmStoreLastResult() == ALARM_STORE_OK &&
             hmbl.settings.Alarms[VO2].max == 480 && hmbl.settings.Alarms[VO2].maxEnable &&
             !alarmsTechActive(ALARM_TECH_LIMITS_LOST));

    persRam[1][persLen[1] / 2u] ^= 0x10u;
    persReinicia();
    navCheck("RS-ALM-11: limites corrompidos sao recusados e voltam ao padrao",
             alarmStoreLastResult() == ALARM_STORE_REJECTED &&
             hmbl.settings.Alarms[VO2].max == vo2MaxFab &&
             hmbl.settings.Alarms[VO2].maxEnable == vo2OnFab);
    navCheck("RS-ALM-11: e o arranque levanta o alarme tecnico de limites perdidos",
             alarmsTechActive(ALARM_TECH_LIMITS_LOST));
    alarmsTick(100);
    navCheck("RS-ALM-11: de prioridade baixa, com a mensagem propria",
             alarmsHighestTech() == ALARM_PRIO_LOW &&
             QString::fromUtf8(alarmsTopMessage()) == QString::fromUtf8(TXT(STR_AL_LIMITS_LOST)));

    /* B-7 (revisao de 24/11/2026): VARIAVEL REPETIDA NO BLOCO. Duas entradas
     * com o mesmo `var` e CRC valido deixavam outra variavel sem restaurar.
     * O bloco e forjado aqui: a entrada 1 vira copia INTEIRA da entrada 0
     * (var, flags e limites, 6 bytes), e o CRC e refeito (os 60 primeiros
     * bytes, guardado no fim). Copiar so o `var` deixava os limites da entrada
     * 1 fora da faixa da variavel 0, e a recusa vinha da checagem de faixa: o
     * controle W1 passou verde assim na primeira versao. A preparacao
     * confere que refazer o CRC sem mudar nada ainda carrega, senao o caso
     * passaria pela razao errada. Controle: tools/controles/limites-repetidos.py. */
    {
        hmbl.settings.Alarms[VO2].max       = 470;
        hmbl.settings.Alarms[VO2].maxEnable = true;
        const bool gravou = alarmStoreSaveIfChanged() && persLen[1] == 64u;
        auto refazCrc = []() {
            const uint32_t c = crc32(persRam[1], 60u);
            memcpy(persRam[1] + 60, &c, sizeof(c));
        };
        refazCrc();
        persReinicia();
        const bool crcCerto = alarmStoreLastResult() == ALARM_STORE_OK &&
                              hmbl.settings.Alarms[VO2].max == 470;
        navCheck("B-7: o bloco com o CRC refeito sem mudanca ainda carrega (a preparacao)", gravou && crcCerto);
        memcpy(persRam[1] + 12 + 6, persRam[1] + 12, 6);
        refazCrc();
        persReinicia();
        navCheck("B-7: bloco de limites com variavel repetida e recusado, com o alarme de limites perdidos",
                 alarmStoreLastResult() == ALARM_STORE_REJECTED &&
                 alarmsTechActive(ALARM_TECH_LIMITS_LOST));
    }

    /* ===== B-4 (revisao de 24/11/2026): a troca do bloco no disco e atomica =====
     * Pelo backend de ARQUIVO do simulador, e nao pelo de RAM acima. Ele gravava
     * por "apaga e renomeia": uma queda entre os dois passos, ou o renomear que
     * falha, deixava nenhum alarms.bin, e o arranque seguinte via EMPTY: os
     * limites de fabrica, sem LIMITS_LOST. Agora a troca e um passo so, e a que
     * falha deixa o bloco anterior. Controle: tools/controles/gravacao-atomica.py. */
    {
        QFile::remove(alarmStoreSimPath());
        alarmStoreInstallSimBackend();
        hmbl.settings.Alarms[VO2].max       = 487;
        hmbl.settings.Alarms[VO2].maxEnable = true;
        const bool gravou = alarmStoreSaveIfChanged();
        hmbl.settings.Alarms[VO2].max = 473;
        alarmStoreSimFailSwap(true);
        const bool falhou = !alarmStoreSaveIfChanged() &&
                            alarmStoreLastSaveResult() == ALARM_SAVE_FAILED;
        alarmStoreSimFailSwap(false);
        hmbl.settings.Alarms[VO2].max = 0;
        const alarmStoreResult_t r = alarmStoreLoad();
        navLog << QString("      B-4: gravou %1, a troca falhou %2; relido: desfecho %3, VO2 max %4")
                      .arg(gravou).arg(falhou).arg((int)r).arg(hmbl.settings.Alarms[VO2].max);
        navCheck("B-4: a troca do bloco de limites que falha deixa o bloco anterior inteiro no disco",
                 gravou && falhou && r == ALARM_STORE_OK && hmbl.settings.Alarms[VO2].max == 487);
        hmbl.settings.Alarms[VO2].max = 473;
        const bool gravouDepois = alarmStoreSaveIfChanged();
        hmbl.settings.Alarms[VO2].max = 0;
        navCheck("B-4: e a gravacao seguinte troca o bloco (o controle)",
                 gravouDepois && alarmStoreLoad() == ALARM_STORE_OK &&
                 hmbl.settings.Alarms[VO2].max == 473);
        QFile::remove(alarmStoreSimPath());
    }

    /* ===== o aparelho volta a ser o da bateria ===== */
    settingsStoreInstall(NULL);
    alarmStoreInstall(NULL);
    alarmsInit();
    hmbl.settings = modeloAntes;
    calorimeterTranslateWidgets();
    loadCalHomeScreen();
}

/* ---- RS-ALM-07: A FAIXA DE ALARME APARECE EM TODAS AS TELAS (13/10/2026) ----
 *
 * A IEC 60601-1-8 quer o sinalizador visivel com qualquer coisa aberta. Estava
 * "implementado; nao verificado em todas as telas": os casos existentes olham a
 * faixa na tela inicial e na monitoracao. Aqui o roteiro inteiro e percorrido, e
 * em cada tela se levanta uma condicao tecnica DEPOIS de carregar (falha de
 * gravacao, que nenhum roteiro mexe dali em diante) e se confere:
 *   - o rotulo da faixa esta visivel, com a mensagem do alarme mais grave, e
 *     dentro da tela;
 *   - nada desenhado POR CIMA da barra de status o cobre (pagina, veu, painel,
 *     camada de cima).
 * Fica so no registro, sem caso, o que ja e anomalia conhecida e aceita: o
 * texto passar por baixo de um botao da propria barra ("i", sino).
 * Cada caso visto falhar com a regra desfeita (tools/controles/alarme-visivel.py).
 * ------------------------------------------------------------------------ */
static bool almVisivel(lv_obj_t * o)
{
    for(lv_obj_t * q = o; q != NULL; q = lv_obj_get_parent(q))
        if(lv_obj_has_flag(q, LV_OBJ_FLAG_HIDDEN)) return false;
    return true;
}

/* A faixa mostra a mensagem: inteira, ou o comeco dela com reticencias quando o
 * "+N" precisa do espaco (D-16, 16/10/2026). O LVGL troca o fim do texto do
 * rotulo pelas reticencias, entao o texto lido deixa de ser igual a mensagem.
 * Nunca outra mensagem: o que sobra antes das reticencias tem de ser o comeco
 * desta. */
static bool faixaMostra(lv_obj_t * la, const char * msg)
{
    const QString t = QString::fromUtf8(lv_label_get_text(la));
    const QString m = QString::fromUtf8(msg ? msg : "");
    if(t == m) return true;
    return t.endsWith("...") && t.size() > 8 && m.startsWith(t.left(t.size() - 3));
}

static bool almCruza(const lv_area_t * a, const lv_area_t * b)
{
    return !(a->x2 < b->x1 || b->x2 < a->x1 || a->y2 < b->y1 || b->y2 < a->y1);
}

static void runAlarmeVisivelTests()
{
    int olhadas = 0;
    QStringList semFaixa, cobertas, sobBotao;

    simSensorsSetMute(false);
    simSensorsUseLoop();
    examFlowAbort();
    alarmsInit();
    for(int i = 0; i < S_TOUR_N; i++) {
        sensorsTick(500);                     /* a volta do laco entre duas telas */
        guiShowPage(NULL);
        simSensorsSetMute(false);
        s_tour[i].load();

        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        settleAnims();                        /* o temporizador da barra redesenha */
        lv_obj_update_layout(lv_screen_active());
        olhadas++;

        lv_obj_t * la = appStatusAlarmLabel();
        const char * msg = alarmsTopMessage();
        lv_area_t ar;
        lv_obj_get_coords(la, &ar);
        const bool naTela = almVisivel(la) && msg != NULL && faixaMostra(la, msg) &&
                            ar.x1 >= 0 && ar.y1 >= 0 && ar.x2 <= 799 && ar.y2 <= 479 &&
                            ar.x2 > ar.x1 && ar.y2 > ar.y1;
        if(!naTela) {
            semFaixa << s_tour[i].name;
        }
        else {
            bool coberta = false;
            lv_obj_t * tela = lv_screen_active();
            const int32_t iBarra = lv_obj_get_index(StatusBar);
            const uint32_t nf = lv_obj_get_child_count(tela);
            for(uint32_t k = 0; k < nf; k++) {
                lv_obj_t * f = lv_obj_get_child(tela, (int32_t)k);
                if(f == StatusBar || (int32_t)k < iBarra) continue;   /* desenhado antes: por baixo */
                if(lv_obj_has_flag(f, LV_OBJ_FLAG_HIDDEN)) continue;
                lv_area_t fa;
                lv_obj_get_coords(f, &fa);
                if(almCruza(&fa, &ar)) coberta = true;
            }
            lv_obj_t * topo = lv_layer_top();
            const uint32_t nt = lv_obj_get_child_count(topo);
            for(uint32_t k = 0; k < nt; k++) {
                lv_obj_t * f = lv_obj_get_child(topo, (int32_t)k);
                if(lv_obj_has_flag(f, LV_OBJ_FLAG_HIDDEN)) continue;
                lv_area_t fa;
                lv_obj_get_coords(f, &fa);
                if(almCruza(&fa, &ar)) coberta = true;
            }
            if(coberta) cobertas << s_tour[i].name;

            /* anomalia conhecida: o texto por baixo de um botao da propria barra */
            const uint32_t nb = lv_obj_get_child_count(StatusBar);
            for(uint32_t k = 0; k < nb; k++) {
                lv_obj_t * f = lv_obj_get_child(StatusBar, (int32_t)k);
                if(f == la || lv_obj_has_flag(f, LV_OBJ_FLAG_HIDDEN)) continue;
                if(!lv_obj_has_flag(f, LV_OBJ_FLAG_CLICKABLE)) continue;
                lv_area_t fa;
                lv_obj_get_coords(f, &fa);
                if(almCruza(&fa, &ar)) { sobBotao << s_tour[i].name; break; }
            }
        }
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    }
    simSensorsSetMute(false);
    examFlowAbort();
    alarmsInit();
    settleAnims();

    navLog << QString("      RS-ALM-07: %1 telas olhadas; sem faixa: %2; cobertas: %3; texto sob botao da barra (anomalia conhecida): %4")
                  .arg(olhadas)
                  .arg(semFaixa.isEmpty() ? QString("nenhuma") : semFaixa.join(", "))
                  .arg(cobertas.isEmpty() ? QString("nenhuma") : cobertas.join(", "))
                  .arg(sobBotao.isEmpty() ? QString("nenhuma") : sobBotao.join(", "));
    navCheck("RS-ALM-07: o roteiro inteiro foi olhado", olhadas == S_TOUR_N && olhadas >= 41);
    navCheck(qPrintable(QString("RS-ALM-07: com alarme ativo, a faixa aparece com a mensagem em "
                                "todas as telas (%1 sem)").arg(semFaixa.size())),
             semFaixa.isEmpty());
    navCheck(qPrintable(QString("RS-ALM-07: e nada desenhado por cima da barra a cobre "
                                "(%1 cobertas)").arg(cobertas.size())),
             cobertas.isEmpty());
    loadCalHomeScreen();
}

/* ---- O ROTEIRO DE CAPTURA NAO GRAVA O AR (06/10/2026) ---------------------
 *
 * As 38 capturas sao conferidas por olho, e por onze dias ninguem olhou. Desde
 * o R-2 o simulador so entrega o paciente com o exame ao vivo, e os roteiros
 * que gravam em laco fechado passaram a gravar a leitura deixada pela tela
 * anterior: o ar. As curvas sairam chapadas no piso (tela 26) e a bateria
 * seguiu verde, porque nenhum caso olhava o que o roteiro grava.
 *
 * Percorre o roteiro NA ORDEM, com uma volta do sensor entre uma tela e outra:
 * e o que o laco do simulador faz enquanto a captura espera, e e essa volta que
 * poe o ar no modelo quando a tela anterior nao tem exame ao vivo. Forcar o ar
 * antes de cada tela acusaria as que herdam, de proposito, a monitoracao da
 * anterior.
 *
 * Conta como "o ar no lugar do paciente":
 *   - a tela termina com o exame ao vivo, o enlace de pe e VO2 zero no modelo;
 *   - a tela salvou, ou esta gravando, um exame cuja primeira amostra tem VO2
 *     zero.
 * Com o enlace caido (o alarme da tela 11) nao se cobra: ali os numeros sao os
 * ultimos validos, de proposito.
 * ------------------------------------------------------------------------ */
/* ---- P-12: SEM RQ NAO HA SUBSTRATO A MOSTRAR (14/10/2026) ------------------
 *
 * derive() devolve RQ zero quando nao ha VO2 mensuravel (R-5). A monitoracao
 * levava esse zero ao pe da letra: os arcos diziam "GORD 100 %" e "CARB 0 %",
 * e o cartao do RQ, "0,00" em ambar, a cor de achado clinico. Visto nas
 * capturas de 13/10 (tela 40, exame encerrado com a mascara fora). As leituras
 * entram pelo backend do R-5, para passar por sensors.c inteiro.
 * Cada caso visto falhar com a regra desfeita (tools/controles/substratos.py).
 * ------------------------------------------------------------------------ */
static bool subMostra(const char * gord, const char * carb)
{
    return lv_streq(lv_label_get_text(calorimeterSubstrateLabel(0)), gord) &&
           lv_streq(lv_label_get_text(calorimeterSubstrateLabel(1)), carb);
}

static void runSubstratosTests()
{
    examFlowAbort();
    alarmsInit();
    sensorsSetBackend(&r5Backend);
    sensorsInit();
    loadCalorimeterScreen();

    /* RQ 0,80: 33,4 % de carboidrato na ENERGIA (tabela de Lusk, decisao D-19 de
     * 16/10/2026). Ate ali o arco era a fracao do O2, (0,80 - 0,707) / 0,293 =
     * 31,7 %, e este caso dizia 32. */
    r5Entrega(250.0f, 200.0f);
    calorimeterTaskForTest();
    navCheck("P-12: com RQ medido, os arcos de substrato mostram a composicao",
             subMostra("67%", "33%") &&
             lv_arc_get_value(calorimeterSubstrateArc(0)) == 67 &&
             lv_arc_get_value(calorimeterSubstrateArc(1)) == 33 &&
             p23Cor(calorimeterSubstrateLabel(0), COL_TEXT));

    r5Entrega(0.0f, 200.0f);
    calorimeterTaskForTest();
    navCheck("P-12: sem VO2, os arcos de substrato mostram '--', vazios e em cor neutra",
             hmbl.sensorData.RQ == 0.0f && subMostra("--", "--") &&
             lv_arc_get_value(calorimeterSubstrateArc(0)) == 0 &&
             lv_arc_get_value(calorimeterSubstrateArc(1)) == 0 &&
             p23Cor(calorimeterSubstrateLabel(0), COL_TEXT_SEC) &&
             p23Cor(calorimeterSubstrateLabel(1), COL_TEXT_SEC));
    navCheck("P-12: e o RQ mostra '--' em cor neutra, e nao '0,00' em ambar, no cartao e na pilula",
             lv_streq(lv_label_get_text(calorimeterRQValue()), "--") &&
             p23Cor(calorimeterRQValue(), COL_TEXT_SEC) &&
             lv_streq(lv_label_get_text(calorimeterPillRQ()), "--") &&
             !lv_color_eq(COL_TEXT_SEC, COL_WARN));

    r5Entrega(250.0f, 200.0f);
    calorimeterTaskForTest();
    navCheck("P-12: com o consumo de volta, arcos e RQ voltam ao numero e a cor normal",
             subMostra("67%", "33%") && p23Cor(calorimeterSubstrateLabel(1), COL_TEXT) &&
             lv_streq(lv_label_get_text(calorimeterRQValue()), "0,80") &&
             p23Cor(calorimeterRQValue(), COL_TEXT));

    /* RQ 1,20 e achado (hiperventilacao, lipogenese): o ambar continua. */
    r5Entrega(250.0f, 300.0f);
    calorimeterTaskForTest();
    navCheck("P-12: RQ medido fora de 0,70-1,00 continua em ambar",
             lv_streq(lv_label_get_text(calorimeterRQValue()), "1,20") &&
             p23Cor(calorimeterRQValue(), COL_WARN));

    examFlowAbort();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- RS-IHM-06 NAS TELAS MODAIS: TECLAS E PAINEL DA NOTA (14/10/2026) --------
 *
 * A varredura de toque pula as telas 27, 28 e 36 (ver s_tour), e um teclado e
 * UM objeto para ela: as teclas ficam dentro da matriz, e nenhuma era medida.
 * Na captura 36 elas tem uns 44 px de altura, no limite. Aqui cada tecla e
 * medida pela AREA DE CLIQUE que o LVGL usa (a desenhada mais meio vao, ate
 * LV_DPI_DEF/10: get_button_from_point, em lv_buttonmatrix.c), em todos os
 * modos que cada teclado mostra.
 * Cada caso visto falhar com a regra desfeita (tools/controles/teclados.py).
 * ------------------------------------------------------------------------ */
static int teclasPequenas(lv_obj_t * kb, const char * onde, int * vistas)
{
    lv_obj_update_layout(kb);
    const lv_buttonmatrix_t * m = (const lv_buttonmatrix_t *)kb;
    const int32_t w = lv_obj_get_width(kb);
    const int32_t h = lv_obj_get_height(kb);
    const int32_t maxe = LV_DPI_DEF / 10;
    const int32_t pl = lv_obj_get_style_pad_left(kb, LV_PART_MAIN);
    const int32_t pr = LV_MIN(lv_obj_get_style_pad_right(kb, LV_PART_MAIN), maxe);
    const int32_t pt = LV_MIN(lv_obj_get_style_pad_top(kb, LV_PART_MAIN), maxe);
    const int32_t pb = LV_MIN(lv_obj_get_style_pad_bottom(kb, LV_PART_MAIN), maxe);
    int32_t prow = lv_obj_get_style_pad_row(kb, LV_PART_MAIN);
    int32_t pcol = lv_obj_get_style_pad_column(kb, LV_PART_MAIN);
    prow = LV_MIN((prow / 2) + 1 + (prow & 1), maxe);
    pcol = LV_MIN((pcol / 2) + 1 + (pcol & 1), maxe);

    int bad = 0;
    int32_t menorW = 9999, menorH = 9999;
    *vistas = 0;
    for(uint32_t i = 0; i < m->btn_cnt; i++) {
        if(m->ctrl_bits[i] & LV_BUTTONMATRIX_CTRL_HIDDEN) continue;
        const lv_area_t a = m->button_areas[i];
        const int32_t x1 = (a.x1 <= pl) ? a.x1 - LV_MIN(pl, maxe) : a.x1 - pcol;
        const int32_t y1 = (a.y1 <= pt) ? a.y1 - pt : a.y1 - prow;
        const int32_t x2 = (a.x2 >= w - pr - 2) ? a.x2 + pr : a.x2 + pcol;
        const int32_t y2 = (a.y2 >= h - pb - 2) ? a.y2 + pb : a.y2 + prow;
        const int32_t cw = x2 - x1 + 1;
        const int32_t ch = y2 - y1 + 1;
        (*vistas)++;
        menorW = LV_MIN(menorW, cw);
        menorH = LV_MIN(menorH, ch);
        if(cw < TOUCH_MIN || ch < TOUCH_MIN) {
            if(bad++ < 4)
                navLog << QString("      tecla pequena em %1: tecla %2, %3x%4 px de toque, minimo %5")
                              .arg(onde).arg(i).arg(cw).arg(ch).arg(TOUCH_MIN);
        }
    }
    navLog << QString("      %1: %2 teclas, a menor com %3x%4 px de toque")
                  .arg(onde).arg(*vistas).arg(menorW).arg(menorH);
    return bad;
}

/* O teclado esta inteiro na tela e sem animacao pela metade. */
static bool tecladoNaTela(lv_obj_t * kb)
{
    if(!kb || lv_obj_has_flag(kb, LV_OBJ_FLAG_HIDDEN)) return false;
    lv_area_t c;
    lv_obj_get_coords(kb, &c);
    return c.x1 >= 0 && c.y1 >= 0 && c.x2 <= 799 && c.y2 <= 479;
}

static void runTecladosTests()
{
    /* --- o teclado da nota, aberto como na captura 36 --- */
    loadMarkerNoteKbDemo();
    settleAnims();
    lv_obj_t * kbNota = calorimeterNoteKeyboard();
    const lv_keyboard_mode_t modoNota = lv_keyboard_get_mode(kbNota);
    const bool notaNaTela = tecladoNaTela(kbNota);
    const lv_keyboard_mode_t modosTexto[] = { LV_KEYBOARD_MODE_TEXT_LOWER,
                                              LV_KEYBOARD_MODE_TEXT_UPPER,
                                              LV_KEYBOARD_MODE_SPECIAL };
    const char * const nomesTexto[] = { "nota, minusculas", "nota, maiusculas", "nota, simbolos" };
    int ruinsNota = 0, teclasNota = 0;
    for(int k = 0; k < 3; k++) {
        lv_keyboard_set_mode(kbNota, modosTexto[k]);
        int v = 0;
        ruinsNota += teclasPequenas(kbNota, nomesTexto[k], &v);
        teclasNota += v;
    }
    lv_keyboard_set_mode(kbNota, modoNota);
    lv_obj_update_layout(lv_screen_active());

    /* O painel da nota com o teclado aberto: cada controle pelo dedo e pelo
     * tamanho, com as mesmas varreduras das outras telas. */
    lv_obj_t * pn = calorimeterNotePanel();
    const int painelInalc = sweepTouch(pn, pn, "36-nota-com-teclado (painel)");
    const int painelPeq   = sweepTouchSize(pn, pn, "36-nota-com-teclado (painel)");

    /* --- o teclado do cadastro, aberto como na captura 28 --- */
    loadSetupKeyboardDemo();
    settleAnims();
    lv_obj_t * kbCad = patientKeyboard();
    const lv_keyboard_mode_t modoCad = lv_keyboard_get_mode(kbCad);
    const bool cadNaTela = tecladoNaTela(kbCad);
    const lv_keyboard_mode_t modosCad[] = { LV_KEYBOARD_MODE_TEXT_LOWER,
                                            LV_KEYBOARD_MODE_TEXT_UPPER,
                                            LV_KEYBOARD_MODE_SPECIAL,
                                            LV_KEYBOARD_MODE_NUMBER,
                                            LV_KEYBOARD_MODE_USER_1 };
    const char * const nomesCad[] = { "cadastro, minusculas", "cadastro, maiusculas",
                                      "cadastro, simbolos", "cadastro, numeros",
                                      "cadastro, data" };
    int ruinsCad = 0, teclasCad = 0;
    for(int k = 0; k < 5; k++) {
        lv_keyboard_set_mode(kbCad, modosCad[k]);
        int v = 0;
        ruinsCad += teclasPequenas(kbCad, nomesCad[k], &v);
        teclasCad += v;
    }
    lv_keyboard_set_mode(kbCad, modoCad);
    lv_obj_update_layout(lv_screen_active());
    const bool campoAlcancado = whoGetsTouchAt(patientWeightField()) == patientWeightField();

    navCheck("RS-IHM-06: os dois teclados abrem inteiros dentro da tela",
             notaNaTela && cadNaTela);
    navCheck("RS-IHM-06: toda tecla do teclado da nota tem alvo de 44 px, nos tres modos de texto",
             teclasNota > 0 && ruinsNota == 0);
    navCheck("RS-IHM-06: toda tecla do teclado do cadastro tem alvo de 44 px, nos cinco modos",
             teclasCad > 0 && ruinsCad == 0);
    navCheck("RS-IHM-06: com o teclado aberto, os controles do painel da nota recebem o proprio toque e tem 44 px",
             painelInalc == 0 && painelPeq == 0);
    navCheck("RS-IHM-06: com o teclado do cadastro aberto, o campo em edicao recebe o proprio toque",
             campoAlcancado);

    examFlowAbort();
    loadCalHomeScreen();
}

/* ---- AUDITORIA DE TEMAS, A-07 E A-11 (14/10/2026) ---------------------------
 *
 * A-07: a cor secundaria do tema da LVGL e a do contorno de foco de widget em
 * edicao, e era o vermelho de alarme. A-11: o indice do seletor de tema vira
 * themeId_t direto, e a ordem das opcoes traduzidas so era contrato por
 * comentario: reordenar um lado fazia "Claro" aplicar outro tema, sem teste que
 * pegasse. Aqui cada opcao e casada pelo NOME com o tema que deve escolher, nos
 * tres idiomas, pelo evento real do seletor.
 * Cada caso visto falhar com a regra desfeita (tools/controles/temas.py).
 * ------------------------------------------------------------------------ */
static void runTemaAuditoriaTests()
{
    const themeId_t ativoAntes    = themeActive();
    const themeId_t pendenteAntes = themePending();

    /* --- A-07: nenhum tema tem o vermelho de alarme como secundaria --- */
    {
        const lv_color_t sec = lv_theme_get_color_secondary(lv_screen_active());
        bool algumAlarme = false, algumAcento2 = false;
        for(int t = 0; t < (int)THEME_COUNT; t++) {
            themeSet((themeId_t)t);
            if(lv_color_eq(sec, COL_ALARM))    algumAlarme  = true;
            if(lv_color_eq(sec, COL_ACCENT_2)) algumAcento2 = true;
        }
        themeSet(ativoAntes);
        themeSetPending(pendenteAntes);
        navCheck("A-07: o contorno de foco em edicao nao e o vermelho de alarme, e sim o segundo acento",
                 !algumAlarme && algumAcento2);
    }

    /* --- A-11: cada opcao do seletor escolhe o tema que o nome diz --- */
    {
        struct { systemLang_t lingua; const char * nome[THEME_COUNT]; } esperado[] = {
            { PORTUGUESE, { "Ard\xc3\xb3" "sia", "Claro", "Alto contraste" } },
            { ENGLISH,    { "Slate",   "Light", "High contrast" } },
            { SPANISH,    { "Pizarra", "Claro", "Alto contraste" } },
        };
        /* O nome esperado de cada tema, pelo ID e nao pela posicao: e isso que
         * faz o caso quebrar quando so um dos dois lados muda de ordem. */
        const themeId_t ordem[THEME_COUNT] = { THEME_ARDOSIA, THEME_CLARO, THEME_CONTRASTE };
        const auto linguaAntes = hmbl.settings.general.idiom;
        loadGeneralScreen();
        lv_obj_t * dd = generalThemeDropdown();
        int erradas = 0, vistas = 0;
        for(const auto & e : esperado) {
            hmbl.settings.general.idiom = e.lingua;
            generalTranslateWidgets();
            if(lv_dropdown_get_option_count(dd) != (uint32_t)THEME_COUNT) { erradas++; continue; }
            for(uint32_t i = 0; i < (uint32_t)THEME_COUNT; i++) {
                lv_dropdown_set_selected(dd, i);
                lv_obj_send_event(dd, LV_EVENT_VALUE_CHANGED, NULL);
                char txt[32] = {0};
                lv_dropdown_get_selected_str(dd, txt, sizeof(txt));
                int qual = -1;
                for(int k = 0; k < (int)THEME_COUNT; k++)
                    if(lv_streq(txt, e.nome[k])) qual = (int)ordem[k];
                vistas++;
                if(qual < 0 || themePending() != (themeId_t)qual) {
                    erradas++;
                    navLog << QString("      A-11: opcao %1 (\"%2\") deixou pendente o tema %3")
                                  .arg(i).arg(txt).arg((int)themePending());
                }
            }
        }
        hmbl.settings.general.idiom = linguaAntes;
        generalTranslateWidgets();
        themeSet(ativoAntes);
        themeSetPending(pendenteAntes);
        lv_dropdown_set_selected(dd, (uint32_t)pendenteAntes);
        navCheck("A-11: cada opcao do seletor de tema escolhe o tema do proprio nome, nos tres idiomas",
                 vistas == 3 * (int)THEME_COUNT && erradas == 0);
        loadCalHomeScreen();
    }
}

/* ---- "1 EXAMES": A CONTAGEM NO SINGULAR (14/10/2026) -----------------------
 *
 * A busca de paciente e o cartao "Exames" da tela inicial juntavam o numero
 * com a palavra sempre no plural: "1 exames", "1 exams", "1 examenes". Visto
 * na captura 23, nos tres idiomas. Paciente com nome unico por rodada, e os
 * exames dele apagados no fim (ver runPatientPersistTests).
 * Cada caso visto falhar com a regra desfeita (tools/controles/plural.py).
 * ------------------------------------------------------------------------ */
static void runPluralTests()
{
    const auto linguaAntes = hmbl.settings.general.idiom;
    const auto pacienteAntes = hmbl.patient;
    hmbl.settings.general.idiom = PORTUGUESE;
    examFlowAbort();
    examStoreInstallSimBackend();

    char nome[40];
    lv_snprintf(nome, sizeof(nome), "Plural %u",
                (unsigned)(QDateTime::currentMSecsSinceEpoch() % 100000000));

    auto gravaUm = [&]() -> uint32_t {
        examFlowEnterSetup();
        patientSetFieldsForTest(nome, "03/04/1970", 70, 170, FEMALE);
        lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
        if(examFlowState() == EXAM_SETUP)          /* primeiro toque so avisava */
            lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
        examFlowEnterMonitoring();
        examFlowStartRecording();
        for(int i = 0; i < 3; i++) examFlowTick(10000);
        return examFlowFinish();
    };
    /* A linha do paciente na busca, no idioma pedido. */
    auto linha = [&](systemLang_t lingua) -> QString {
        hmbl.settings.general.idiom = lingua;
        loadCalPatientsScreen();
        lv_textarea_set_text(calPatientsFilter(), nome);
        lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_t * row = calPatientsRow(0);
        QString t;
        if(row && !lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN) && lv_obj_get_child_count(row) > 0)
            t = QString::fromUtf8(lv_label_get_text(lv_obj_get_child(row, 0)));
        hmbl.settings.general.idiom = PORTUGUESE;
        return t;
    };

    const uint32_t id1 = gravaUm();
    const QString pt1 = linha(PORTUGUESE), en1 = linha(ENGLISH), es1 = linha(SPANISH);
    navLog << QString("      plural: \"%1\" / \"%2\" / \"%3\"").arg(pt1, en1, es1);
    navCheck("plural: paciente com um exame aparece no singular na busca, nos tres idiomas",
             id1 != 0 && pt1.contains(nome) &&
             pt1.contains(" 1 exame ") && en1.contains(" 1 exam ") && es1.contains(" 1 examen "));

    const uint32_t id2 = gravaUm();
    const QString pt2 = linha(PORTUGUESE), en2 = linha(ENGLISH), es2 = linha(SPANISH);
    navCheck("plural: com dois exames a busca volta ao plural, nos tres idiomas",
             id2 != 0 && pt2.contains(" 2 exames ") && en2.contains(" 2 exams ") &&
             es2.contains(QString::fromUtf8(" 2 exámenes ")));

    /* O cartao da tela inicial. A bateria nunca chega aqui com exatamente um
     * exame no arquivo, entao o singular dele fica sem caso na tela; o que se
     * cobra e que ele junte o numero com a mesma regra da busca. */
    loadCalHomeScreen();
    const uint32_t n = examStoreCount();
    const QString cartao = QString::fromUtf8(lv_label_get_text(calHomeExamsHint()));
    navCheck("plural: a regra e um so no singular, e o cartao Exames da tela inicial a segue",
             lv_streq(txtExams(0), "exames") && lv_streq(txtExams(1), "exame") &&
             lv_streq(txtExams(2), "exames") &&
             cartao == QString("%1 %2").arg(n).arg(QString::fromUtf8(txtExams(n))));

    if(id2) examStoreDelete(id2);
    if(id1) examStoreDelete(id1);
    examFlowAbort();
    hmbl.patient = pacienteAntes;
    hmbl.settings.general.idiom = linguaAntes;
    loadCalHomeScreen();
}

/* ---- R16-01 E R16-02: A MEDIDA QUE NAO EXISTE (16/10/2026) -----------------
 *
 * Dois achados altos da revisao de 15-16/10, o mesmo tema. Com o enlace caido,
 * ou com o ultimo quadro recusado (nao-finito), hmbl.sensorData guarda o ultimo
 * valor ACEITO, e tudo o tratava como leitura: a monitoracao mostrava os
 * numeros em cor normal com "Coletando dados"; a janela de 5 min recebia o
 * valor repetido e o CV ia a 0 % verde; a energia somava o REE velho; e a
 * amostra do quadro recusado saia sem motivo de invalidez, e o trecho podia
 * virar os "melhores 5 min" do laudo. As leituras entram por um backend que
 * cala e manda quadro nao-finito, para passar por sensors.c inteiro.
 * Cada caso visto falhar com a regra desfeita (tools/controles/sem-medida.py).
 * ------------------------------------------------------------------------ */
static sensorReading_t smLeitura;
static uint32_t        smSeq;
static uint32_t        smPassos;
static bool            smMudo;
static bool            smRecusa;

static void smInit(void) {}
static bool smPoll(sensorReading_t * o)
{
    if(smMudo) return false;
    *o = smLeitura;
    if(smRecusa) o->VO2 = NAN;                 /* o quadro chega, e e recusado */
    o->seq = ++smSeq;
    o->fault = false;
    return true;
}
static const sensorBackend_t smBackend = { smInit, smPoll, nullptr };

/* O paciente: o VO2 pedido, RQ 0,80, gases e fluxo normais. */
static void smPaciente(float vo2)
{
    smLeitura = sensorReading_t{};
    smLeitura.VO2  = vo2;    smLeitura.VCO2 = vo2 * 0.8f;
    smLeitura.FiO2 = 21.0f;  smLeitura.FeO2 = 17.0f;  smLeitura.FeCO2 = 3.5f;
    smLeitura.VE   = 8.0f;   smLeitura.VT   = 500;    smLeitura.FR    = 16;
}

/* n meios segundos do aparelho: o sensor, depois o exame e a tela. Com `varia`
 * o VO2 muda a cada amostra de 10 s (235, 250, 265), para o trecho medido ter
 * CV de verdade, de uns 5 %, e nao zero. */
static void smPasso(uint32_t n, bool varia = false)
{
    for(uint32_t i = 0; i < n; i++) {
        if(varia) smPaciente(250.0f + 15.0f * (float)((int)((smPassos / 20u) % 3u) - 1));
        smPassos++;
        sensorsTick(500);
        calorimeterTaskForTest();
    }
}

/* O ponto mais recente da curva de VO2. */
static int32_t smUltimoVO2(void)
{
    const uint32_t n = calorimeterTrendPoints();
    return calorimeterTrendData(CAL_TREND_VO2)[(calorimeterTrendStart(CAL_TREND_VO2) + n - 1u) % n];
}

static bool smTraco(lv_obj_t * o)
{
    return o != NULL && lv_streq(lv_label_get_text(o), "--");
}

/* Os numeros da monitoracao, cartoes e pilulas, todos em "--". A fileira
 * secundaria e a do modo espontaneo: FiO2, FeO2 e FeCO2. */
static bool smTudoTraco(void)
{
    for(uint32_t i = 0; i < 7u; i++)
        if(!smTraco(calorimeterValueLabel(i))) return false;
    return smTraco(calorimeterPillREEValue()) && smTraco(calorimeterPillRQ());
}

static bool smEstado(const char * txt)
{
    return lv_streq(lv_label_get_text(calorimeterStateLabel()), txt);
}

static void runSemMedidaTests()
{
    const uint16_t   intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto       idiomaAntes    = hmbl.settings.general.idiom;
    const testMode_t modoAntes      = hmbl.monitor.testMode;
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;

    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());         /* calibrada agora: a amostra medida vale */
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    examDailyReset(0u, 10000u);                /* sem dia gravado: o painel Info e o de agora */
    smMudo = false;
    smRecusa = false;
    smPassos = 0;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    calorimeterSetWide(false);
    hmbl.monitor.testMode = MODE_SPONTANEOUS;
    examFlowEnterMonitoring();
    calorimeterSetMode(MODE_SPONTANEOUS);
    smPasso(4);

    /* --- pronto, com medida: o controle --- */
    navCheck("R16-02: com medida, a monitoracao mostra o numero e o estado",
             lv_streq(lv_label_get_text(calorimeterValueLabel(2)), "250") &&
             !smTraco(calorimeterValueLabel(0)) && smEstado(TXT(STR_READY_TO_START)));

    /* --- estavel, e o enlace cai antes de a janela andar --- */
    smPasso(calorimeterVarWindow() + 4u);      /* 5 min do mesmo VO2: a janela cheia */
    navCheck("R16-01: com 5 min de medida estavel, o exame se diz estavel (o controle)",
             calorimeterIsSteady());
    smMudo = true;
    for(int k = 0; k < 10 && sensorsLinkUp(); k++) sensorsTick(500);   /* so o sensor */
    navCheck("R16-01: sem medida o exame nao se diz estavel, nem antes de a janela recomecar",
             !sensorsLinkUp() && calorimeterVarCount() >= calorimeterVarWindow() &&
             !calorimeterIsSteady());
    smPasso(1);
    lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
    navCheck("R16-02: sem enlace, o painel Info nao mostra o REE velho como de agora, e diz 'Sem comunicacao'",
             strstr(lv_label_get_text(calorimeterDailyQuality()), TXT(STR_INFO_VARIATION)) != NULL &&
             strstr(lv_label_get_text(calorimeterDailyEnergy()), "--") != NULL &&
             strstr(lv_label_get_text(calorimeterDailyStatus()), TXT(STR_LINK_DOWN)) != NULL);
    loadCalorimeterScreen();                   /* fecha o painel */
    smMudo = false;
    smPasso(2);

    /* --- gravando: o enlace cai, volta, e o quadro e recusado --- */
    const bool gravou = examFlowStartRecording();
    smPasso(60);                               /* 30 s medidos */
    navCheck("R16-02: gravando com medida: 'Coletando dados', a janela enchendo e a curva com o valor",
             gravou && smEstado(TXT(STR_COLLECTING)) && calorimeterVarCount() > 0u &&
             smUltimoVO2() == 250);

    smMudo = true;
    for(int k = 0; k < 20 && sensorsLinkUp(); k++) smPasso(1);
    const uint32_t tCaiu    = examFlowElapsedSec();
    const float    kcalCaiu = calorimeterEnergyKcal();
    smPasso(40);                               /* 20 s sem enlace */
    const uint32_t tVolta   = examFlowElapsedSec();
    navCheck("R16-02: sem enlace, cartoes e pilulas mostram '--', e nao o ultimo valor",
             !sensorsLinkUp() && smTudoTraco());
    navCheck("R16-02: sem enlace, o cabecalho diz 'Sem comunicacao' em cor de alarme, e nao 'Coletando dados'",
             smEstado(TXT(STR_LINK_DOWN)) && p23Cor(calorimeterStateLabel(), COL_ALARM));
    navCheck("R16-02: sem enlace, a janela de 5 min recomeca e os arcos de CV mostram '--'",
             calorimeterVarCount() == 0u && calorimeterCvVO2() < 0.0f &&
             smTraco(calorimeterVarLabel(0)) && smTraco(calorimeterVarLabel(1)));
    navCheck("R16-02: sem enlace, a energia nao soma o REE velho",
             calorimeterEnergyKcal() == kcalCaiu);
    navCheck("R16-02: sem enlace, a curva recebe ponto vazio, e nao o ultimo valor",
             smUltimoVO2() == LV_CHART_POINT_NONE);

    smMudo = false;
    smPasso(30);
    navCheck("R16-02: com o enlace de volta, voltam o numero, o estado, a janela e a energia",
             sensorsLinkUp() && lv_streq(lv_label_get_text(calorimeterValueLabel(2)), "250") &&
             smEstado(TXT(STR_COLLECTING)) && calorimeterVarCount() > 0u &&
             calorimeterEnergyKcal() > kcalCaiu);

    const uint32_t tRecusa = examFlowElapsedSec();
    smRecusa = true;
    smPasso(1);
    const float kcalRecusa = calorimeterEnergyKcal();
    smPasso(39);                               /* 20 s de quadros recusados */
    const uint32_t tLimpo = examFlowElapsedSec();
    navCheck("R16-01: quadro recusado: o enlace segue de pe, e os numeros mostram '--'",
             sensorsLinkUp() && sensorsFrameRejected() && smTudoTraco());
    navCheck("R16-01: quadro recusado: o cabecalho diz sinal comprometido, e nao 'Coletando dados'",
             smEstado(TXT(STR_SIGNAL_BAD)));
    navCheck("R16-01: quadro recusado: a janela de 5 min nao recebe o valor velho",
             calorimeterVarCount() == 0u);
    navCheck("R16-01: quadro recusado: a energia nao soma o REE velho",
             calorimeterEnergyKcal() == kcalRecusa);
    smRecusa = false;
    smPasso(30);
    const uint32_t id = examFlowFinish();

    /* O que ficou no arquivo, pelo instante de cada amostra. */
    {
        uint32_t mudas = 0, mudasSensor = 0, mudasImplaus = 0;
        uint32_t lixo = 0, lixoSensor = 0, lixoImplaus = 0;
        uint32_t boas = 0, boasSuspeitas = 0;
        examSample_t s;
        for(uint32_t i = 0; id != 0u && examStoreReadSample(id, i, &s); i++) {
            const bool susp = (s.flags & EXAM_FLAG_SUSPECT) != 0u;
            if(s.t_s > tCaiu && s.t_s <= tVolta) {
                mudas++;
                if(susp && (s.invalidWhy & EXAM_WHY_SENSOR)) mudasSensor++;
                if(s.invalidWhy & EXAM_WHY_IMPLAUSIBLE)      mudasImplaus++;
            }
            else if(s.t_s > tRecusa && s.t_s <= tLimpo) {
                lixo++;
                if(susp && (s.invalidWhy & EXAM_WHY_SENSOR)) lixoSensor++;
                if(s.invalidWhy & EXAM_WHY_IMPLAUSIBLE)      lixoImplaus++;
            }
            else {
                boas++;
                if(susp) boasSuspeitas++;
            }
        }
        navLog << QString("      R16: amostras sem enlace %1 (sensor %2, implausivel %3), "
                          "recusadas %4 (sensor %5, implausivel %6), medidas %7 (suspeitas %8)")
                      .arg(mudas).arg(mudasSensor).arg(mudasImplaus)
                      .arg(lixo).arg(lixoSensor).arg(lixoImplaus).arg(boas).arg(boasSuspeitas);
        navCheck("R16-01: sem enlace, a amostra gravada sai suspeita por sensor, e nao por 'valor implausivel'",
                 mudas >= 1u && mudasSensor == mudas && mudasImplaus == 0u);
        navCheck("R16-01: quadro recusado: a amostra sai suspeita por sensor e por valor implausivel, e nao com motivo zero",
                 lixo >= 1u && lixoSensor == lixo && lixoImplaus == lixo);
        navCheck("R16-01: e as amostras medidas seguem validas", boas >= 4u && boasSuspeitas == 0u);
    }

    /* --- o laudo: o trecho de lixo nao vira os melhores 5 min ---
     *
     * O cenario da revisao: 6 min medidos, 6 min de quadros recusados com o
     * enlace de pe, 6 min medidos. O lixo congela o ultimo valor aceito: 36
     * amostras identicas, CV 0, que antes saiam validas e ganhavam a busca
     * contra os ~10 de um trecho medido. */
    examFlowAbort();
    examFlowEnterMonitoring();
    smPasso(2, true);
    examFlowStartRecording();
    smPasso(720, true);
    const uint32_t tLixo = examFlowElapsedSec();
    smRecusa = true;
    smPasso(720, true);
    const uint32_t tFimLixo = examFlowElapsedSec();
    smRecusa = false;
    smPasso(720, true);
    const uint32_t idL = examFlowFinish();
    {
        /* O trecho de lixo achado pelo INSTANTE de cada amostra, e nao pelo
         * motivo gravado: com a regra desfeita o motivo some, e e justamente
         * esse o caso em que o trecho tem de ser achado. */
        uint32_t r0 = UINT32_MAX, r1 = 0u, nr = 0u;
        examSample_t s;
        for(uint32_t i = 0; idL != 0u && examStoreReadSample(idL, i, &s); i++) {
            if(s.t_s > tLixo && s.t_s <= tFimLixo) {
                if(i < r0) r0 = i;
                r1 = i;
                nr++;
            }
        }
        const bool achou = idL != 0u && examResultsLoad(idL) && examResultsBestWindow(5);
        const examAverage_t * m = examResultsAverage();
        const uint32_t a = examResultsWindowStart(), b = examResultsWindowEnd();
        navLog << QString("      R16: %1 amostras, lixo de %2 a %3 (%4), melhores 5 min de %5 a %6, "
                          "%7 validas e %8 suspeitas, CV VO2 %9")
                      .arg(examResultsSampleCount()).arg(r0).arg(r1).arg(nr).arg(a).arg(b)
                      .arg(m->samples).arg(m->suspect).arg(m->cvVO2, 0, 'f', 1);
        navCheck("R16-01: os melhores 5 min do laudo ficam num trecho medido, e nao no lixo congelado",
                 achou && nr >= 30u && r1 - r0 + 1u == nr && m->suspect == 0u &&
                 m->samples == 30u && (b < r0 || a > r1));
    }

    /* --- o grafico afastado sem arquivo, com o buraco no meio ---
     *
     * Monitorando sem gravar, o afastado sai do buffer ao vivo (fillFromLive,
     * em calCharts.c), que contava os pontos cheios um a um e supunha que eram
     * os ultimos. Com o buraco no meio, a janela comecava depois do primeiro
     * ponto. A 60 s por amostra, 1 h sao 60 pontos: um ponto da tela por ponto
     * do buffer, e da para contar. */
    examFlowAbort();
    hmbl.settings.general.sampleIntervalS = 60;
    smPaciente(400.0f);
    examFlowEnterMonitoring();
    smPasso(1);
    calorimeterRestartHistory();
    smPasso(360);                              /* 3 min a 400: 3 pontos */
    smMudo = true;
    smPasso(300);                              /* 2 min e meio mudo: 2 pontos vazios */
    smMudo = false;
    smPaciente(200.0f);
    smPasso(360);                              /* 3 min a 200: 3 pontos */
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
    {
        const int32_t * yy = calChartsGasesArray();
        int de400 = 0, de200 = 0;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++) {
            if(yy[i] == 400) de400++;
            if(yy[i] == 200) de200++;
        }
        navLog << QString("      R16: afastado sem arquivo, %1 pontos de 400 e %2 de 200").arg(de400).arg(de200);
        navCheck("R16-02: o grafico afastado sem arquivo mostra a historia inteira, com o buraco no meio",
                 calChartsSpanMinutes() == 60u && de400 == 3 && de200 == 3);
    }

    /* --- o rotulo da janela diz o tempo que ela cobre (02/12/2026) ---
     *
     * O primeiro nivel nunca tem menos de um ponto por amostra: a 30 e a 60 s
     * sao 60 amostras, meia hora e uma hora. O botao e as duas legendas diziam
     * "10 min" nos tres intervalos, e o grafico pequeno, "30 min" ou "60 min". */
    {
        const QString mn = QString::fromUtf8(TXT(STR_MIN_SHORT));
        auto tres = [](const QString & quer) {
            for(int q = 0; q < 3; q++)
                if(QString::fromUtf8(calChartsSpanText(q)) != quer) return false;
            return true;
        };
        struct { uint16_t ivl; QString n0; } casos[] = {
            { 10, "10 " + mn }, { 30, "30 " + mn }, { 60, "1 h" } };
        for(auto & c : casos) {
            examFlowAbort();
            hmbl.settings.general.sampleIntervalS = c.ivl;
            examFlowEnterMonitoring();
            smPasso(1);
            calChartsSetSource(0);
            loadCalChartsScreen(CAL_CHART_GASES);
            const bool n0 = tres(c.n0);
            const QString viu = QString::fromUtf8(calChartsSpanText(0));
            lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);   /* nivel de 1 h */
            const bool n1 = tres("1 h");
            navCheck(QString("graficos: a %1 s o primeiro nivel diz '%2' no botao e nas legendas (viu '%3'), e o seguinte '1 h'")
                         .arg(c.ivl).arg(c.n0).arg(viu).toUtf8().constData(), n0 && n1);
        }
    }

    if(id)  examStoreDelete(id);
    if(idL) examStoreDelete(idL);
    examFlowAbort();
    alarmsInit();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    calorimeterSetMode(modoAntes);
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- VALIDADE DO QUADRO DO MAG: 2,5 RESPIRACOES, TETO DE 15 S (30/11/2026) ----
 *
 * O MAG manda um quadro por respiracao; os 3 s fixos acendiam o alarme de
 * comunicacao entre as respiracoes de um exame normal (visto no kit). Pelo
 * backend do MAG, com bytes do protocolo, e o tique de 500 ms do firmware.
 * ------------------------------------------------------------------------ */
static void magQuadroFR(unsigned fr, bool bom = true)
{
    char t[80];
    snprintf(t, sizeof(t), "\x03" "0042;072;0.55;%s;%s;6.60;16.84;4.82;%03u\r\n",
             bom ? "0.26" : "0.00", bom ? "0.22" : "0.00", fr);
    magAlimenta(QByteArray(t));
}

/* Um quadro, e depois silencio: em que milissegundo o enlace cai (0 = nao caiu
 * em 30 s). */
static uint32_t magCaiEm(unsigned fr, bool bom = true)
{
    sensorsInit();
    magQuadroFR(fr, bom);
    sensorsTick(500);
    if(!sensorsLinkUp()) return 1u;
    for(uint32_t ms = 500u; ms <= 30000u; ms += 500u) {
        sensorsTick(500);
        if(!sensorsLinkUp()) return ms;
    }
    return 0u;
}

static void runMagValidadeTests()
{
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    sensorsSetBackend(magSensorBackend());

    navCheck("validade MAG: FR 12, o enlace cai em 12,5 s de silencio", magCaiEm(12u) == 12500u);
    navCheck("validade MAG: FR 20, em 7,5 s",                           magCaiEm(20u) == 7500u);
    navCheck("validade MAG: FR 11, em 14 s (13,6 no tique de 500 ms)",  magCaiEm(11u) == 14000u);
    navCheck("validade MAG: FR 6, no teto de 15 s",                     magCaiEm(6u)  == 15000u);
    navCheck("validade MAG: FR 1, tambem no teto",                      magCaiEm(1u)  == 15000u);
    navCheck("validade MAG: FR 100, no piso de 3 s",                    magCaiEm(100u) == 3000u);
    navCheck("validade MAG: quadro sem FR, no teto, e sem medida",      magCaiEm(0u, false) == 15000u);
    navCheck("validade MAG: a validade e a do ULTIMO quadro (FR 12 e depois FR 30)", [] {
        sensorsInit();
        magQuadroFR(12u); sensorsTick(500);
        magQuadroFR(30u); sensorsTick(500);
        for(int k = 0; k < 9; k++) sensorsTick(500);
        const bool antes = sensorsLinkUp();       /* 4,5 s */
        sensorsTick(500);                          /* 5,0 s */
        return antes && !sensorsLinkUp();
    }());

    /* O exame normal: um quadro a cada respiracao, dois minutos, sem piscar. */
    const unsigned frs[] = { 5u, 6u, 12u, 20u, 35u };
    for(unsigned fr : frs) {
        const uint32_t cada = (60000u / fr + 499u) / 500u;   /* tiques por respiracao */
        sensorsInit();
        alarmsInit();
        uint32_t caiu = 0u, semMedida = 0u;
        for(uint32_t k = 0; k < 240u; k++) {
            if(k % cada == 0u) magQuadroFR(fr);
            sensorsTick(500);
            if(!sensorsLinkUp() || alarmsTechActive(ALARM_TECH_SENSOR_LINK)) caiu++;
            if(!sensorsReadingCurrent()) semMedida++;
        }
        navCheck(qPrintable(QString("validade MAG: FR %1, dois minutos sem o alarme piscar").arg(fr)),
                 caiu == 0u && semMedida == 0u);
    }

    /* Uma respiracao perdida no fio nao derruba; o MAG que para, derruba. */
    sensorsInit();
    alarmsInit();
    bool uma = true;
    for(uint32_t k = 0; k <= 40u; k++) {
        if(k % 10u == 0u && k != 10u) magQuadroFR(12u);
        sensorsTick(500);
        if(!sensorsLinkUp()) uma = false;
    }
    navCheck("validade MAG: FR 12, um quadro perdido nao derruba o enlace", uma);
    for(int k = 0; k < 24; k++) sensorsTick(500);
    const bool ainda = !alarmsTechActive(ALARM_TECH_SENSOR_LINK) && sensorsReadingCurrent();
    sensorsTick(500);
    alarmsTick(100);
    navCheck("validade MAG: o MAG que para acende o alarme alto em 12,5 s, e o valor deixa de ser de agora",
             ainda && alarmsTechActive(ALARM_TECH_SENSOR_LINK) && !sensorsReadingCurrent() &&
             alarmsHighest() == ALARM_PRIO_HIGH);

    /* Quadro com fault no meio: nao ha medida, e o enlace segue de pe. */
    sensorsInit();
    magQuadroFR(12u);        sensorsTick(500);
    magQuadroFR(12u, false); sensorsTick(500);
    for(int k = 0; k < 10; k++) sensorsTick(500);
    navCheck("validade MAG: depois de um quadro com falha nao ha medida, com o enlace de pe",
             sensorsLinkUp() && !sensorsReadingCurrent());

    /* O exame novo nao herda o ultimo valor do anterior. */
    sensorsInit();
    alarmsInit();
    examFlowEnterMonitoring();
    magQuadroFR(12u);
    sensorsTick(500);
    const bool tinha = sensorsReadingCurrent();
    const bool gravou = examFlowStartRecording();
    navCheck("validade MAG: ao iniciar o registro, o valor de antes deixa de ser de agora",
             tinha && gravou && !sensorsReadingCurrent() &&
             alarmsTechActive(ALARM_TECH_SENSOR_LINK));
    navCheck("validade MAG: e a amostra ate o primeiro quadro sai com motivo de sensor",
             (examFlowWhyInvalid() & EXAM_WHY_SENSOR) != 0u);
    magQuadroFR(12u);
    sensorsTick(500);
    navCheck("validade MAG: o primeiro quadro do exame novo traz a medida de volta",
             sensorsReadingCurrent() && !alarmsTechActive(ALARM_TECH_SENSOR_LINK));
    examFlowAbort();

    /* Quem publica em ritmo fixo segue nos 3 s, e o registro novo nao pisca. */
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsTick(500);                             /* o ultimo quadro era do MAG */
    examFlowEnterMonitoring();
    const bool gravou2 = examFlowStartRecording();
    navCheck("validade MAG: em ritmo fixo, iniciar o registro nao derruba o enlace",
             gravou2 && sensorsLinkUp());
    smMudo = true;
    for(int k = 0; k < 5; k++) sensorsTick(500);
    const bool de25 = sensorsLinkUp();
    sensorsTick(500);
    navCheck("validade MAG: em ritmo fixo, o enlace cai em 3 s, mesmo depois de um quadro do MAG",
             de25 && !sensorsLinkUp());
    smMudo = false;
    smLeitura.validoMs = 600000u;                 /* um backend que pede 10 min */
    sensorsTick(500);
    smMudo = true;
    for(int k = 0; k < 29; k++) sensorsTick(500);
    const bool de145 = sensorsLinkUp();
    sensorsTick(500);
    navCheck("validade MAG: nenhum backend passa do teto de 15 s", de145 && !sensorsLinkUp());

    smMudo = false;
    examFlowAbort();
    magProtoReset();
    magReset();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- O MAG ZERANDO: O EXAME SEGUINTE ESPERA O 0xF1 "0" (01/12/2026) -----------
 *
 * Visto no kit: "Repetir exame" 13 s depois de finalizar, com o MAG zerando,
 * gravava um exame sem dado e nao dizia que o MAG tinha recusado. O MAG aqui
 * sao os bytes que ele manda, pelo mesmo leitor do firmware.
 * ------------------------------------------------------------------------ */
static void zmMag(const char * b, int n) { magAlimenta(QByteArray(b, n)); magTick(10); }
static void zmLivre(void)   { zmMag("\xF1" "0\r", 3); }
static void zmRecusa(void)  { zmMag("\xDB" "1\r", 3); }
static void zmTela(int n = 1) { for(int i = 0; i < n; i++) calorimeterTaskForTest(); }
static QString zmBotao(void) { return QString::fromUtf8(lv_label_get_text(calorimeterRecordLabel())); }
static QString zmMsg(void)   { return QString::fromUtf8(lv_label_get_text(calorimeterElapsedLabel())); }
static bool zmDiz(strId_t id) { return zmMsg() == QString::fromUtf8(TXT(id)); }
static int zmComandos(uint8_t c) { return magSaida.count((char)c); }

/* O que a tela mostra do exame: a energia, as curvas com as marcas, e o dia. */
static QByteArray zmEnergia(void)
{
    const float k = calorimeterEnergyKcal();
    QByteArray b((const char *)&k, sizeof(k));
    b.append(QByteArray::number(calorimeterEnergyCount()));
    b.append((const char *)calorimeterTrendData(CAL_TREND_ENERGY), (int)(calorimeterTrendPoints() * sizeof(int32_t)));
    b.append((const char *)calorimeterEnergyMarks(), (int)calorimeterTrendPoints());
    return b;
}
static QByteArray zmCurvas(void)
{
    QByteArray b;
    for(int i = CAL_TREND_VO2; i <= CAL_TREND_FIO2; i++) {
        b.append((const char *)calorimeterTrendData((calTrendId_t)i), (int)(calorimeterTrendPoints() * sizeof(int32_t)));
        b.append(QByteArray::number(calorimeterTrendStart((calTrendId_t)i)) + ";");
    }
    b.append((const char *)calorimeterTrendMarks(), (int)calorimeterTrendPoints());
    b.append((const char *)calorimeterTrendBad(), (int)calorimeterTrendPoints());
    return b;
}
static QByteArray zmDia(void)
{
    QByteArray b = QByteArray::number(examDailyCount()) + ";" + QByteArray::number(examDailyIntervalMs()) + ";" +
                   QByteArray::number((int)examDailyOverflow()) + ";";
    for(uint16_t i = 0; i < examDailyCount(); i++) {
        const examDay_t * d = examDailyDay(i);
        b += QByteArray::number(d->samples) + "," + QByteArray::number(d->valid) + "," + QByteArray::number(d->steady) +
             "," + QByteArray::number(d->markers) + "," + QByteArray::number(d->dayNumber) + "," +
             QByteArray::number(d->mday) + "," + QByteArray::number(d->sumREE, 'f', 3) + ";";
    }
    return b;
}
static int zmMarcas(void)
{
    int n = 0;
    for(uint32_t i = 0; i < calorimeterTrendPoints(); i++) n += calorimeterTrendMarks()[i] ? 1 : 0;
    return n;
}

/* MAG calibrado e livre, na monitoracao, em Pronto. */
static void zmPronto(void)
{
    examFlowAbort();
    magReset();
    magProtoReset();
    magAutoCal();
    magTick(MAG_AUTOCAL_MS);
    magSaida.clear();
    alarmsInit();
    sensorsTick(500);
    examFlowEnterMonitoring();
    loadCalorimeterScreen();
    zmTela(12);                     /* a mensagem do caso anterior sai */
}

static void runMagZeramentoTests()
{
    const auto idiomaAntes = hmbl.settings.general.idiom;
    const uint16_t intervaloAntesZm = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.idiom = PORTUGUESE;
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    magSetTransport(magTransporteDeTeste);
    magEsperaConfirmacao(true);

    /* --- finalizar, e repetir antes e depois do 0xF1 "0" --- */
    zmPronto();
    navCheck("MAG zerando: em Pronto, antes de qualquer exame, nao ha espera",
             magPodeIniciar() && zmBotao() == "Iniciar gravação");
    const bool g1 = examFlowStartRecording();
    zmTela();
    const uint32_t idA = examFlowFinish();
    loadCalorimeterScreen();
    zmTela();
    navCheck("MAG zerando: finalizado, sai 0xCF e o botao diz 'Aguarde, zerando'",
             g1 && idA != 0u && zmComandos(0xCFu) == 1 && !magPodeIniciar() &&
             zmBotao() == "Aguarde, zerando");
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("MAG zerando: tocar no botao nao pergunta nem grava, e diz que o analisador esta ocupado",
             !r8Aberto() && examFlowState() == EXAM_FINISHED && zmDiz(STR_MAG_BUSY));
    const uint32_t exames = examStoreCount();
    navCheck("MAG zerando: por dentro, iniciar tambem recusa, sem 0xCB e sem arquivo",
             !examFlowStartRecording() && examFlowState() == EXAM_FINISHED &&
             zmComandos(0xCBu) == 1 && examStoreRecordingId() == 0u && examStoreCount() == exames &&
             !magIniciaExame());
    zmMag("\xF1" "1\r", 3);
    navCheck("MAG zerando: 0xF1 \"1\" (nada em curso) nao libera", !magPodeIniciar());
    zmLivre();
    zmTela();
    navCheck("MAG zerando: o 0xF1 \"0\" libera, e o botao volta a 'Repetir exame'",
             magPodeIniciar() && zmBotao() == "Repetir exame");
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    const bool perguntou = r8Aberto();
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
    navCheck("MAG zerando: liberado, pergunta e grava, com o segundo 0xCB",
             perguntou && examFlowState() == EXAM_RECORDING && zmComandos(0xCBu) == 2);

    /* --- o 0xF1 de antes do fim nao conta --- */
    magAlimenta(QByteArray("\xF1" "0\r", 3));          /* na fila, sem o magTick */
    examFlowFinish();
    magTick(10);
    navCheck("MAG zerando: um 0xF1 \"0\" que ja esperava na fila nao libera o exame seguinte",
             !magPodeIniciar());

    /* --- o teto --- */
    zmPronto();
    examFlowStartRecording();
    zmTela();
    examFlowFinish();
    loadCalorimeterScreen();
    magTick(MAG_ZERAMENTO_MAX_MS - 1u);
    const bool antes = !magPodeIniciar();
    magTick(1u);
    zmTela();
    navCheck("MAG zerando: sem resposta, o teto de 60 s libera e a tela diz que o analisador nao confirmou",
             antes && magPodeIniciar() && zmDiz(STR_MAG_NO_REPLY) && zmBotao() == "Repetir exame");
    zmTela(12);
    navCheck("MAG zerando: e o aviso do teto sai uma vez so", !zmDiz(STR_MAG_NO_REPLY));

    /* --- abortar tambem manda o MAG zerar --- */
    zmPronto();
    examFlowStartRecording();
    zmTela();
    examFlowAbort();
    navCheck("MAG zerando: abortar tambem espera", zmComandos(0xCFu) == 1 && !magPodeIniciar());
    examFlowEnterMonitoring();
    loadCalorimeterScreen();
    zmTela();
    navCheck("MAG zerando: em Pronto, o botao de iniciar tambem diz 'Aguarde, zerando'",
             examFlowState() == EXAM_READY && zmBotao() == "Aguarde, zerando" &&
             !examFlowStartRecording());

    /* --- recusado logo depois do inicio --- */
    zmPronto();
    hmbl.monitor.urineN_dg = 123u;
    const uint32_t nAntes = examStoreCount();
    const bool g2 = examFlowStartRecording();
    const bool gravando = examStoreRecordingId() != 0u;
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: o inicio recusado desfaz a gravacao, volta a Pronto e diz que o analisador esta ocupado",
             g2 && gravando && examFlowState() == EXAM_READY && examStoreRecordingId() == 0u &&
             examStoreCount() == nAntes && zmDiz(STR_MAG_BUSY));
    navCheck("MAG zerando: e nao manda 0xCF, espera o MAG e guarda o nitrogenio digitado",
             zmComandos(0xCFu) == 0 && !magPodeIniciar() && magEstado() == MAG_PRONTO &&
             hmbl.monitor.urineN_dg == 123u);
    zmLivre();
    navCheck("MAG zerando: depois do 0xF1 \"0\", o inicio e aceito",
             examFlowStartRecording() && examFlowState() == EXAM_RECORDING);
    zmTela();
    navCheck("MAG zerando: e a recusa antiga nao desfaz o exame novo", examFlowState() == EXAM_RECORDING);

    /* --- o que NAO e a recusa do inicio --- */
    zmPronto();
    examFlowStartRecording();
    magTick(MAG_RECUSA_JANELA_MS);
    zmMag("\xDD" "1\r", 3);
    zmTela();
    navCheck("MAG zerando: a recusa de outro comando nao desfaz o exame",
             examFlowState() == EXAM_RECORDING);
    magTick(1u);
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: 0xDB \"1\" depois de 5 s nao derruba um exame em curso",
             examFlowState() == EXAM_RECORDING && magEstado() == MAG_EM_EXAME);
    zmPronto();
    examFlowStartRecording();
    magQuadroFR(12u);
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: nem depois de o MAG mandar quadro deste exame",
             examFlowState() == EXAM_RECORDING && magEstado() == MAG_EM_EXAME);
    zmPronto();
    magQuadroFR(12u);                                   /* quadro de ANTES do inicio */
    examFlowStartRecording();
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: quadro de antes do inicio nao esconde a recusa",
             examFlowState() == EXAM_READY);

    /* --- os textos cabem, nas tres linguas --- */
    zmPronto();
    examFlowStartRecording();
    zmTela();
    examFlowFinish();
    loadCalorimeterScreen();
    for(auto idi : { PORTUGUESE, ENGLISH, SPANISH }) {
        hmbl.settings.general.idiom = idi;
        calorimeterTranslateWidgets();
        lv_obj_update_layout(calorimeterRecordButton());
        lv_area_t b, l;
        lv_obj_get_coords(calorimeterRecordButton(), &b);
        lv_obj_get_coords(calorimeterRecordLabel(), &l);
        /* O cabecalho da 348 px ao estado e a mensagem (ver headerMsg). */
        int32_t pior = 0;
        for(strId_t id : { STR_MAG_BUSY, STR_MAG_NO_REPLY }) {
            lv_point_t t;
            lv_text_get_size(&t, TXT(id), &lv_font_tt_20, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
            if(t.x > pior) pior = t.x;
        }
        navLog << QString("      MAG zerando, lingua %1: rotulo %2..%3 no botao %4..%5; mensagem %6 px")
                      .arg((int)idi).arg(l.x1).arg(l.x2).arg(b.x1).arg(b.x2).arg(pior);
        navCheck(qPrintable(QString("MAG zerando: os textos cabem no botao e no cabecalho (lingua %1)").arg((int)idi)),
                 zmBotao() == QString::fromUtf8(TXT(STR_MAG_WAIT_BTN)) &&
                 l.x1 >= b.x1 + 8 && l.x2 <= b.x2 - 8 && pior <= 348);
    }
    hmbl.settings.general.idiom = PORTUGUESE;

    /* ==== da revisao de 01/12/2026 ==== */
    navCheck("MAG zerando: os prazos sao 60 s, 5 s e 2 s",
             MAG_ZERAMENTO_MAX_MS == 60000u && MAG_RECUSA_JANELA_MS == 5000u && MAG_REENVIA_FIM_MS == 2000u);

    /* --- a janela da recusa, nos dois lados --- */
    zmPronto();
    examFlowStartRecording();
    magTick(5000u);
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: a recusa aos 5 s exatos ainda desfaz", examFlowState() == EXAM_READY);
    zmPronto();
    examFlowStartRecording();
    magTick(5001u);
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: aos 5,001 s nao desfaz mais", examFlowState() == EXAM_RECORDING);

    /* --- sem magReset no meio: o segundo exame tambem tem a sua janela --- */
    zmLivre();
    const uint32_t idS = examFlowFinish();
    zmLivre();
    const bool s2 = examFlowStartRecording();
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: depois de um exame longo, a recusa do seguinte ainda desfaz",
             idS != 0u && s2 && examFlowState() == EXAM_FINISHED);

    /* --- o "Repetir" recusado volta a ENCERRADO --- */
    zmPronto();
    examFlowStartRecording();
    zmTela(8);
    const uint32_t idR = examFlowFinish();
    zmLivre();
    hmbl.monitor.urineN_dg = 77u;
    const uint32_t segR = examFlowElapsedSec();
    loadCalorimeterScreen();
    zmTela();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
    const bool repetiu = examFlowState() == EXAM_RECORDING && hmbl.monitor.urineN_dg == 0u;
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: o Repetir recusado volta a encerrado, com o tempo e o nitrogenio do exame salvo",
             idR != 0u && repetiu && examFlowState() == EXAM_FINISHED && segR > 0u &&
             examFlowElapsedSec() == segR && hmbl.monitor.urineN_dg == 77u &&
             examFlowLastExamId() == idR && examFlowMonitorExamId() == idR && zmDiz(STR_MAG_BUSY));
    zmLivre();
    passaTempoDaTela(1200);
    zmTela();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("MAG zerando: e o toque seguinte ainda pergunta o nome",
             r8Aberto() && examFlowState() == EXAM_FINISHED);
    lv_obj_send_event(calorimeterAbortKeep(), LV_EVENT_CLICKED, NULL);

    /* --- e com a tela que tinha: energia, curvas, marcas e o dia ---
     * Visto no kit em 01/12/2026: 3,757 kcal viravam 0, o resumo do dia sumia,
     * e no passo seguinte nascia um marcador que ninguem fez. */
    {
        zmPronto();
        hmbl.settings.general.sampleIntervalS = 10;
        examFlowStartRecording();
        smPasso(90);
        examFlowMarker();
        smPasso(60);
        smLeitura.VO2 = 5000.0f;                  /* um trecho que nao vale */
        smPasso(30);
        smPaciente(250.0f);
        smPasso(47);
        examSample_t doOutroDia = {};             /* um segundo dia no resumo */
        doOutroDia.t_s = 86400u;
        doOutroDia.REE = 1500.0f;
        examDailyAdd(&doOutroDia);
        examStoreSimFailWrites(true);             /* e um buraco no arquivo */
        examFlowTick(10000u);
        examStoreSimFailWrites(false);
        smPasso(1);
        const uint32_t idH = examFlowFinish();
        zmLivre();
        smPasso(3);
        const QByteArray eA = zmEnergia(), cA = zmCurvas(), dA = zmDia();
        const int   mA = zmMarcas();
        const float kA = calorimeterEnergyKcal();
        int ruins = 0;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++) ruins += calorimeterTrendBad()[i] ? 1 : 0;
        const bool prepH = idH != 0u && kA > 0.5f && mA == 1 && ruins > 0 && examDailyCount() == 2u &&
                           examFlowMarkerCount() == 1u && alarmsTechActive(ALARM_TECH_STORAGE_FAIL);

        const bool comecou = examFlowStartRecording();
        smPasso(8);                               /* 4 s do exame que o MAG recusa */
        const bool zerou = calorimeterEnergyKcal() < kA && zmMarcas() == 0 && zmDia() != dA;
        zmRecusa();
        zmTela();
        navLog << QString("      MAG zerando: antes %1 kcal e %2 marca; depois do Repetir recusado %3 kcal e %4")
                      .arg(kA, 0, 'f', 3).arg(mA).arg(calorimeterEnergyKcal(), 0, 'f', 3).arg(zmMarcas());
        navCheck("MAG zerando: o exame encerrado tinha energia, curva, marca, trecho invalido e dia, e o Repetir os zerou (a preparacao)",
                 prepH && comecou && zerou && examFlowState() == EXAM_FINISHED);
        navCheck("MAG zerando: o Repetir recusado devolve a energia do exame encerrado", zmEnergia() == eA);
        navCheck("MAG zerando: e as curvas, com as marcas e os trechos invalidos", zmCurvas() == cA);
        navCheck("MAG zerando: e o resumo do dia", zmDia() == dA);
        smPasso(25);                              /* mais de um ponto de 10 s */
        navCheck("MAG zerando: e nenhum marcador nasce depois dele", zmMarcas() == mA);
        loadCalorimeterScreen();
        navCheck("MAG zerando: e a falha de gravacao do exame encerrado segue acesa",
                 alarmsTechActive(ALARM_TECH_STORAGE_FAIL));

        /* outra recusa, agora achada na fila pelo Finalizar, com o Info aberto */
        zmLivre();
        const QByteArray e2 = zmEnergia(), d2 = zmDia();
        const bool comecou2 = examFlowStartRecording();
        smPasso(4);
        const bool apagou2 = !alarmsTechActive(ALARM_TECH_STORAGE_FAIL);
        loadCalorimeterScreen();
        lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
        const uint32_t dias1 = lv_dropdown_get_option_count(calorimeterDailyDropdown());
        magAlimenta(QByteArray("\xDB" "1\r", 3));
        const uint32_t idNada = examFlowFinish();
        zmTela();
        navCheck("MAG zerando: a segunda recusa, achada pelo Finalizar, devolve tudo de novo",
                 comecou2 && apagou2 && idNada == 0u && examFlowState() == EXAM_FINISHED &&
                 zmEnergia() == e2 && zmDia() == d2 && alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        navCheck("MAG zerando: e o Info aberto relista os dias do exame encerrado",
                 dias1 == 1u && lv_dropdown_get_option_count(calorimeterDailyDropdown()) == 2u);
        lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
        loadCalorimeterScreen();

        /* Em Pronto nao ha o que devolver: fica zerado como o inicio deixou. */
        zmLivre();
        zmPronto();
        smPasso(30);
        examFlowStartRecording();
        smPasso(4);
        zmRecusa();
        zmTela();
        navCheck("MAG zerando: de Pronto, a recusa nao traz a tela de exame nenhum de volta",
                 examFlowState() == EXAM_READY && calorimeterEnergyKcal() == 0.0f &&
                 zmMarcas() == 0 && examDailyCount() == 0u);
        hmbl.settings.general.sampleIntervalS = intervaloAntesZm;
    }

    zmPronto();
    examFlowStartRecording();
    examFlowTick(24u * 3600u * 1000u);
    const bool teto = examFlowState() == EXAM_FINISHED && examFlowAutoFinished();
    zmLivre();
    examFlowStartRecording();
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: recusado o Repetir, o aviso do teto de 24 h nao se perde",
             teto && examFlowState() == EXAM_FINISHED && examFlowAutoFinished());

    /* --- recusa depois da primeira amostra e de um marcador --- */
    zmPronto();
    hmbl.monitor.urineN_dg = 0u;
    const uint32_t nAm = examStoreCount();
    examFlowStartRecording();
    zmTela(4);
    examFlowMarker();
    zmRecusa();
    zmTela();
    navCheck("MAG zerando: recusa depois da primeira amostra apaga o arquivo, o relogio, a marca e o resumo do dia",
             examFlowState() == EXAM_READY && examStoreCount() == nAm && examFlowElapsedSec() == 0u &&
             examFlowMarkerCount() == 0u && examDailyCount() == 0u);

    /* --- recusa velha, e resposta que nao e recusa --- */
    zmPronto();
    magAlimenta(QByteArray("\xDB" "1\r", 3));          /* na fila, de antes do inicio */
    examFlowStartRecording();
    magTick(10);
    zmTela();
    navCheck("MAG zerando: 0xDB \"1\" que ja esperava na fila nao desfaz o exame novo",
             examFlowState() == EXAM_RECORDING);
    zmPronto();
    examFlowStartRecording();
    zmMag("\xDB" "0\r", 3);
    zmTela();
    navCheck("MAG zerando: 0xDB \"0\" logo depois do inicio e aceite, e segue gravando",
             examFlowState() == EXAM_RECORDING);

    /* --- finalizar com a recusa ainda na fila --- */
    zmPronto();
    const uint32_t nF = examStoreCount();
    examFlowStartRecording();
    magAlimenta(QByteArray("\xDB" "1\r", 3));
    const uint32_t idF = examFlowFinish();
    navCheck("MAG zerando: finalizar com a recusa na fila nao manda 0xCF, nao salva exame vazio e volta a Pronto",
             idF == 0u && zmComandos(0xCFu) == 0 && examFlowState() == EXAM_READY && examStoreCount() == nF);
    zmTela();
    navCheck("MAG zerando: e a tela diz que o analisador esta ocupado, e nao que falhou salvar",
             zmDiz(STR_MAG_BUSY));

    /* --- finalizar com a escrita falhando: o 0xCF so sai depois de salvar ---
     * Revisao de 01/12/2026: o 0xCF saia antes de salvar; com a escrita
     * falhando o exame seguia gravando com o MAG ja fora dele. */
    zmPronto();
    examFlowStartRecording();
    examFlowTick(20000);
    examStoreSimFailWrites(true);
    const uint32_t idFalha = examFlowFinish();
    examStoreSimFailWrites(false);
    navCheck("MAG zerando: finalizar com a escrita falhando nao manda 0xCF, e o MAG e o exame seguem gravando",
             idFalha == 0u && zmComandos(0xCFu) == 0 && magEstado() == MAG_EM_EXAME &&
             examFlowState() == EXAM_RECORDING);
    const uint32_t idDepois = examFlowFinish();
    navCheck("MAG zerando: e a tentativa seguinte salva e manda um 0xCF",
             idDepois != 0u && zmComandos(0xCFu) == 1 && magEstado() == MAG_PRONTO &&
             examFlowState() == EXAM_FINISHED);
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);

    zmPronto();
    examFlowStartRecording();
    zmTela();
    passaTempoDaTela(1200);                             /* a trava do toque duplo */
    magAlimenta(QByteArray("\xDB" "1\r", 3));
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("MAG zerando: pelo botao, o finalizar que acha a recusa nao pisca 'falha ao salvar'",
             examFlowState() == EXAM_READY && !zmDiz(STR_SAVE_FAIL));

    /* --- comeca e se desfaz entre dois passos da tela --- */
    zmPronto();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    const bool finaliza = zmBotao() == QString::fromUtf8(TXT(STR_SAVE_FINISH));
    zmRecusa();
    examFlowTick(10u);
    zmLivre();
    zmTela();
    navCheck("MAG zerando: gravacao desfeita entre dois passos da tela, o botao volta a 'Iniciar gravação'",
             finaliza && examFlowState() == EXAM_READY && zmBotao() == "Iniciar gravação");

    /* --- o aviso do teto espera a tela, e o 0xF1 "0" o cancela --- */
    zmPronto();
    examFlowStartRecording();
    zmTela();
    examFlowFinish();
    loadCalHomeScreen();
    magTick(60000u);
    zmTela(12);
    loadCalorimeterScreen();
    zmTela();
    navCheck("MAG zerando: teto vencido noutra tela, o aviso aparece ao voltar a monitoracao",
             zmDiz(STR_MAG_NO_REPLY));
    zmPronto();
    examFlowStartRecording();
    zmTela();
    examFlowFinish();
    loadCalHomeScreen();
    magTick(60000u);
    zmTela(2);
    zmLivre();
    loadCalorimeterScreen();
    zmTela();
    navCheck("MAG zerando: se o 0xF1 \"0\" chega depois do teto, o aviso nao aparece",
             !zmDiz(STR_MAG_NO_REPLY) && magPodeIniciar());
    zmPronto();
    examFlowStartRecording();
    zmTela();
    examFlowFinish();
    loadCalorimeterScreen();
    zmMag("\xF1" "1\r", 3);
    magTick(60000u);
    zmTela();
    navCheck("MAG zerando: com 0xF1 \"1\" o teto libera sem dizer que o analisador nao respondeu",
             magPodeIniciar() && !zmDiz(STR_MAG_NO_REPLY));

    /* --- o MAG ficou em exame e o kit nao --- */
    zmPronto();
    magTick(3000u);
    magQuadroFR(12u);
    magTick(10);
    navCheck("MAG zerando: quadro de exame com o kit fora de exame manda 0xCF e espera",
             zmComandos(0xCFu) == 1 && !magPodeIniciar() && magEstado() == MAG_PRONTO);
    zmLivre();
    navCheck("MAG zerando: e o 0xF1 \"0\" libera o inicio", magPodeIniciar() && examFlowStartRecording());
    magQuadroFR(12u); magTick(3000u);
    magQuadroFR(12u); magTick(3000u);
    navCheck("MAG zerando: em exame, quadro nenhum manda 0xCF", zmComandos(0xCFu) == 1);
    examFlowFinish();
    magQuadroFR(12u); magTick(1000u);
    navCheck("MAG zerando: o quadro que ja vinha quando o 0xCF saiu nao manda outro", zmComandos(0xCFu) == 2);
    magTick(4000u);
    magQuadroFR(12u); magTick(10);
    navCheck("MAG zerando: 0xCF perdido: o MAG segue mandando quadro, e o 0xCF vai de novo",
             zmComandos(0xCFu) == 3);
    magTick(54989u);
    const bool aindaZ = !magPodeIniciar();
    magTick(1u);
    navCheck("MAG zerando: e o reenvio nao estica o teto", aindaZ && magPodeIniciar());
    zmPronto();
    examFlowStartRecording();
    zmRecusa();
    zmTela();
    magQuadroFR(12u);
    magTick(10);
    const bool mandou = zmComandos(0xCFu) == 1;
    zmLivre();
    navCheck("MAG zerando: inicio recusado por MAG preso em exame: o quadro seguinte manda 0xCF, e depois o inicio e aceito",
             mandou && examFlowStartRecording() && examFlowState() == EXAM_RECORDING);

    /* --- sem MAG (DEMO=1 e simulador): como antes --- */
    magEsperaConfirmacao(false);
    zmPronto();
    magTick(3000u);
    magQuadroFR(12u);
    magTick(10);
    navCheck("MAG zerando: sem a espera ligada, quadro fora de exame nao manda nada",
             zmComandos(0xCFu) == 0 && magPodeIniciar());
    magEsperaConfirmacao(false);
    zmPronto();
    examFlowStartRecording();
    zmRecusa();
    zmTela();
    const bool segue = examFlowState() == EXAM_RECORDING;
    examFlowFinish();
    loadCalorimeterScreen();
    zmTela();
    navCheck("MAG zerando: sem a espera ligada (DEMO=1), nada muda: repete na hora, e a recusa nao desfaz",
             segue && magPodeIniciar() && zmBotao() == "Repetir exame" && examFlowStartRecording());

    examFlowAbort();
    magSetTransport(nullptr);
    magReset();
    magProtoReset();
    hmbl.monitor.urineN_dg = 0u;
    hmbl.settings.general.idiom = idiomaAntes;
    calorimeterTranslateWidgets();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-04, 06, 08, 10 E 12: O QUE VAI PARA O LAUDO E PARA O CSV (16/10/2026)
 *
 * Cinco achados da revisao de 15-16/10 sobre o resultado e o arquivo:
 *  - R16-04: o CSV de um exame continuo saia com os melhores 5 min quando
 *    exportado da lista sem abrir, e com o exame inteiro depois de aberto;
 *  - R16-06: o "% do predito" de um exame aberto pela lista usava o paciente
 *    cadastrado agora, e a tela nao dizia de quem nem de quando era o exame;
 *  - R16-08: escrita ou leitura que falhava no meio da exportacao saia como
 *    "Exportado", com o arquivo cortado;
 *  - R16-10: o CSV nao trazia a data do exame nem a versao;
 *  - R16-12: janela sem amostra valida mostrava REE 0 e "0% do predito", o CSV
 *    gravava "REE medio;0", e "Exame curto demais" saia sobre exame de horas.
 * Os exames passam pelo sensor (o backend do R16-01/02) e pelo arquivo.
 * Cada caso visto falhar com a regra desfeita (tools/controles/laudo.py).
 * ------------------------------------------------------------------------ */
static QString lauCsv(uint32_t id, bool * exportou = nullptr)
{
    const QString csv = QDir::tempPath() + "/hmbl_laudo.csv";
    QFile::remove(csv);
    const bool ok = examResultsExportCsv(id, csv.toLocal8Bit().constData());
    if(exportou) *exportou = ok;
    QString t;
    QFile f(csv);
    if(f.open(QIODevice::ReadOnly)) {
        t = QString::fromUtf8(f.readAll());
        f.close();
    }
    QFile::remove(csv);
    return t;
}

/* O valor da linha "Rotulo;valor" do CSV, ou "<sem linha>". */
static QString lauCampo(const QString & t, const QString & rotulo)
{
    for(const QString & l : t.split("\r\n"))
        if(l.startsWith(rotulo + ";")) return l.mid(rotulo.size() + 1);
    return QString("<sem linha>");
}

/* Um exame gravado pelo sensor: `min` minutos, com o paciente e o tipo pedidos. */
static uint32_t lauGrava(uint32_t min, examType_t tipo, bool varia)
{
    examFlowAbort();
    hmbl.monitor.examType = tipo;
    examFlowEnterMonitoring();
    smPasso(2, varia);
    examFlowStartRecording();
    smPasso(min * 120u, varia);
    return examFlowFinish();
}

static void runLaudoTests()
{
    const uint16_t      intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto          idiomaAntes    = hmbl.settings.general.idiom;
    const auto          pacienteAntes  = hmbl.patient;
    const examType_t    tipoAntes      = hmbl.monitor.examType;
    const predictedEq_t equacaoAntes   = predictedSelected();
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;
    predictedSelect(PRED_HARRIS_BENEDICT);

    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    examStoreSimFailExportAt(-1);
    examStoreSimFailReadsFrom(0u, 0u);
    smMudo = false;
    smRecusa = false;
    smPassos = 0;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();

    /* O paciente A, do exame. */
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Laudo A");
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "10/03/1980");
    hmbl.patient.gender   = MALE;
    hmbl.patient.weightKg = 80;
    hmbl.patient.heightCm = 175;

    /* Pontual de 12 min, o VO2 variando: os melhores 5 min sao 30 amostras. */
    const uint32_t idP = lauGrava(12u, EXAM_SPOT, true);

    /* Continuo de 12 min: 6 variando, 6 parados em 200. Os melhores 5 min caem
     * no trecho parado, e a media do exame inteiro e outra. */
    examFlowAbort();
    hmbl.monitor.examType = EXAM_CONTINUOUS;
    examFlowEnterMonitoring();
    smPasso(2, true);
    examFlowStartRecording();
    smPasso(720, true);
    smPaciente(200.0f);
    smPasso(720);
    const uint32_t idC = examFlowFinish();

    /* --- R16-04: a janela do continuo nao depende de ter sido aberto --- */
    {
        loadCalResultsScreenFor(idP);            /* outro exame aberto na tela */
        const QString daLista = lauCsv(idC);
        loadCalResultsScreenFor(idC);
        const uint32_t n = examResultsSampleCount();
        const bool inteiro = examResultsWindowStart() == 0u && examResultsWindowEnd() == n - 1u;
        const QString aberto = lauCsv(idC);
        navLog << QString("      R16-04: continuo de %1 amostras; da lista %2 na media, REE %3; aberto %4, REE %5")
                      .arg(n).arg(lauCampo(daLista, "Amostras na media")).arg(lauCampo(daLista, "REE medio (kcal/dia)"))
                      .arg(lauCampo(aberto, "Amostras na media")).arg(lauCampo(aberto, "REE medio (kcal/dia)"));
        navCheck("R16-04: o exame continuo abre inteiro na tela de resultado",
                 idC != 0u && n > 60u && inteiro);
        navCheck("R16-04: exportado da lista sem abrir, o continuo sai com o exame inteiro, como aberto",
                 lauCampo(daLista, "Amostras na media") == QString::number(n) &&
                 lauCampo(daLista, "REE medio (kcal/dia)") == lauCampo(aberto, "REE medio (kcal/dia)") &&
                 lauCampo(daLista, "Intervalo de media") == lauCampo(aberto, "Intervalo de media"));
        loadCalResultsScreenFor(idC);
        const QString pontual = lauCsv(idP);
        navCheck("R16-04: e o pontual exportado da lista segue com os melhores 5 min (o controle)",
                 lauCampo(pontual, "Amostras na media") == "30");
    }

    /* --- R16-06: o predito e o do paciente do exame --- */
    {
        /* O paciente B, cadastrado agora. */
        memset(&hmbl.patient, 0, sizeof(hmbl.patient));
        lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Laudo B");
        lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "01/01/2000");
        hmbl.patient.gender   = FEMALE;
        hmbl.patient.weightKg = 50;
        hmbl.patient.heightCm = 150;

        loadCalResultsScreenFor(idP);
        const examAverage_t * m = examResultsAverage();
        examHeader_t h;
        struct tm quando = {};
        const bool temCab = examStoreReadHeader(idP, &h) && appLocalTimeFromEpoch(h.startEpoch, &quando);
        /* Harris-Benedict revisada, homem, com A: 80 kg, 175 cm, e a idade na
         * data do exame, contada aqui por fora da funcao do aparelho. */
        int idade = (quando.tm_year + 1900) - 1980;
        if(quando.tm_mon + 1 < 3 || (quando.tm_mon + 1 == 3 && quando.tm_mday < 10)) idade--;
        const float predA = 88.362f + 13.397f * 80.0f + 4.799f * 175.0f - 5.677f * (float)idade;
        /* Com a sigla da equacao desde a decisao 5 do RT (18/11/2026). */
        const QString esperado = QString("%1% %2 (%3)").arg((int)((m->REE / predA) * 100.0f + 0.5f))
                                                  .arg(QString::fromUtf8(TXT(STR_PRED_PCT_RES)))
                                                  .arg(QString::fromUtf8(predictedShortName(predictedSelected())));
        const QString na = QString::fromUtf8(lv_label_get_text(calResultsPredLabel()));
        navLog << QString("      R16-06: REE %1, predito de A %2 (%3 anos): '%4', na tela '%5'")
                      .arg(m->REE, 0, 'f', 0).arg(predA, 0, 'f', 0).arg(idade).arg(esperado).arg(na);
        navCheck("R16-06: o % do predito do exame aberto pela lista e o do paciente do exame, e nao o do cadastrado agora",
                 temCab && m->samples > 0u && na == esperado);

        char data[16];
        lv_snprintf(data, sizeof(data), "%02d/%02d/%04d", quando.tm_mday, quando.tm_mon + 1, quando.tm_year + 1900);
        const QString quem = QString::fromUtf8(lv_label_get_text(calResultsWhoLabel()));
        navCheck("R16-06: a tela de resultado diz de quem e o exame e quando comecou",
                 quem.startsWith("Laudo A") && quem.contains(data) && !quem.contains("Laudo B"));

        struct tm ref = {};
        ref.tm_year = 2020 - 1900; ref.tm_mon = 2; ref.tm_mday = 9;
        const uint16_t vespera = predictedAgeAt("10/03/1980", &ref);
        ref.tm_mday = 10;
        const uint16_t no_dia = predictedAgeAt("10/03/1980", &ref);
        const uint16_t malFeita = predictedAgeAt("1980-03-10", &ref);
        ref.tm_year = 0;
        const uint16_t semAno = predictedAgeAt("10/03/1980", &ref);
        navCheck("R16-06: a idade e a da data pedida: 39 na vespera do aniversario, 40 no dia, nada sem ano",
                 vespera == 39u && no_dia == 40u && semAno == 0u && malFeita == 0u);
    }

    /* --- R16-10: a data do exame e a versao no CSV --- */
    {
        const QString t = lauCsv(idP);
        examHeader_t h;
        struct tm tmv = {};
        const bool temCab = examStoreReadHeader(idP, &h) && appLocalTimeFromEpoch(h.startEpoch, &tmv);
        const QString inicio = QString::asprintf("%02d/%02d/%04d %02d:%02d:%02d",
                                                 tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900,
                                                 tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
        navCheck("R16-10: o CSV diz quando o exame comecou, na hora local",
                 temCab && lauCampo(t, "Inicio") == inicio);
        navCheck("R16-10: e com que versao foi exportado",
                 lauCampo(t, "Exportado pela versao") == QString(HM_BL_VERSION));
    }

    /* --- R16-08: a exportacao que falha no meio diz que falhou --- */
    {
        bool ok = true;
        examStoreSimFailExportAt(5);
        lauCsv(idP, &ok);
        const bool falhouEscrita = !ok;
        examStoreSimFailExportAt(-1);
        lauCsv(idP, &ok);
        navCheck("R16-08: escrita que falha no meio da exportacao devolve falha, e nao 'Exportado'",
                 falhouEscrita && ok);

        const QString csv = QDir::tempPath() + "/hmbl_laudo_leitura.csv";
        examStoreSimFailReadsFrom(idP, (uint32_t)(sizeof(examHeader_t) + 3u * sizeof(examSample_t)));
        const bool leuComFalha = examStoreExportCsv(idP, csv.toLocal8Bit().constData(), NULL);
        examStoreSimFailReadsFrom(0u, 0u);
        const bool leuSemFalha = examStoreExportCsv(idP, csv.toLocal8Bit().constData(), NULL);
        QFile::remove(csv);
        navCheck("R16-08: leitura do exame que falha no meio da exportacao tambem devolve falha",
                 !leuComFalha && leuSemFalha);
    }

    /* --- R16-12: sem amostra valida, nada de zero com cara de medida --- */
    {
        /* 12 min sem ventilacao: toda amostra suspeita, e o exame nao e curto. */
        smPaciente(250.0f);
        smLeitura.VE = 0.1f;
        const uint32_t idS = lauGrava(12u, EXAM_SPOT, false);
        smPaciente(250.0f);
        loadCalResultsScreenFor(idS);
        const examAverage_t * m = examResultsAverage();
        bool tracos = true;
        for(uint32_t i = 0; i < 4u; i++)
            if(!lv_streq(lv_label_get_text(calResultsCellValue(i)), "--")) tracos = false;
        const QString pred = QString::fromUtf8(lv_label_get_text(calResultsPredLabel()));
        navCheck("R16-12: sem amostra valida, REE, RQ, VO2 e VCO2 mostram '--', e o predito '--%'",
                 idS != 0u && m->samples == 0u && m->suspect > 0u && tracos &&
                 pred.startsWith("--%"));

        lv_obj_send_event(calResultsBestButton(), LV_EVENT_CLICKED, NULL);
        const QString q = QString::fromUtf8(lv_label_get_text(calResultsQualityLabel()));
        navCheck("R16-12: e o botao dos melhores minutos diz que nao ha trecho valido, e nao que o exame e curto",
                 q.startsWith(QString::fromUtf8(TXT(STR_NO_VALID_WINDOW))) &&
                 !q.startsWith(QString::fromUtf8(TXT(STR_EXAM_TOO_SHORT))));

        const QString t = lauCsv(idS);
        navCheck("R16-12: e o CSV deixa as quatro medias vazias, em vez de zero",
                 lauCampo(t, "Amostras na media") == "0" &&
                 lauCampo(t, "REE medio (kcal/dia)").isEmpty() && lauCampo(t, "RQ medio").isEmpty() &&
                 lauCampo(t, "VO2 medio (mL/min)").isEmpty() && lauCampo(t, "VCO2 medio (mL/min)").isEmpty());

        const uint32_t idCurto = lauGrava(2u, EXAM_SPOT, false);
        loadCalResultsScreenFor(idCurto);
        lv_obj_send_event(calResultsBestButton(), LV_EVENT_CLICKED, NULL);
        const QString qc = QString::fromUtf8(lv_label_get_text(calResultsQualityLabel()));
        navCheck("R16-12: o exame curto de verdade segue dizendo que e curto (o controle)",
                 qc.startsWith(QString::fromUtf8(TXT(STR_EXAM_TOO_SHORT))));
        if(idS)     examStoreDelete(idS);
        if(idCurto) examStoreDelete(idCurto);
    }

    if(idP) examStoreDelete(idP);
    if(idC) examStoreDelete(idC);
    examFlowAbort();
    alarmsInit();
    hmbl.patient = pacienteAntes;
    hmbl.monitor.examType = tipoAntes;
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    predictedSelect(equacaoAntes);
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-03, DECISAO D-10: DEPOIS DO TETO DE 24 H O PACIENTE SEGUE LIGADO ----
 *
 * O teto (D-4) finaliza e salva o exame sozinho, e o contexto ia para DONE,
 * onde a D-1 inibe os alarmes fisiologicos ("mascara retirada"). Com o
 * paciente ventilado, na 24a hora um alarme de FiO2 ativo apagava sozinho, e
 * nenhum outro tocava ate alguem tocar em "Novo exame". O Thiago decidiu em
 * 16/10/2026 (D-10): depois do teto os alarmes do paciente continuam. Seguem
 * com eles a plausibilidade, o cabecalho da monitoracao e o paciente do
 * simulador; o exame encerrado pelo operador continua inibindo (D-1).
 * Cada caso visto falhar com a regra desfeita (tools/controles/d10.py).
 * ------------------------------------------------------------------------ */
static void d10Grava(void)
{
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(4);
}

/* Algum alarme de pe, e nenhum tecnico: e o fisiologico que toca. */
static bool d10Fisiologico(void)
{
    alarmsTick(100);
    return alarmsHighestTech() == ALARM_PRIO_NONE && alarmsHighest() != ALARM_PRIO_NONE;
}

static void runD10Tests()
{
    const auto modeloAntes = hmbl.settings;
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);

    /* O paciente tem VO2 250, e o minimo de 900 esta ligado: medindo, toca. */
    hmbl.settings.Alarms[VO2].min = 900;
    hmbl.settings.Alarms[VO2].minEnable = true;

    d10Grava();
    navCheck("D-10: gravando, o limite de VO2 dispara (o controle)", d10Fisiologico());

    examTimerTick(EXAM_MAX_DURATION_MS);      /* chega ao teto: finaliza e salva */
    smPasso(1);
    const uint32_t id1 = examFlowLastExamId();
    const bool noTeto = examFlowState() == EXAM_FINISHED && examFlowAutoFinished();
    navCheck("D-10: encerrado pelo teto de 24 h, o alarme fisiologico continua",
             noTeto && d10Fisiologico());
    navCheck("D-10: e o cabecalho segue dizendo que o exame encerrou no teto",
             smEstado(TXT(STR_AUTO_FINISHED)));

    /* A plausibilidade vem junto: com o paciente ligado, VO2 zero e circuito
     * solto, e nao "VO2 abaixo do minimo". */
    hmbl.settings.Alarms[VO2].minEnable = false;
    smPaciente(0.0f);
    smPasso(2);
    alarmsTick(100);
    navCheck("D-10: depois do teto, leitura impossivel acende o sinal ruim, e o cabecalho o diz",
             alarmsTechActive(ALARM_TECH_SIGNAL_BAD) && smEstado(TXT(STR_SIGNAL_BAD)));
    smPaciente(250.0f);
    smPasso(2);

    smMudo = true;
    for(int k = 0; k < 20 && sensorsLinkUp(); k++) smPasso(1);
    navCheck("D-10: depois do teto, sem enlace o cabecalho diz 'Sem comunicacao'",
             !sensorsLinkUp() && smEstado(TXT(STR_LINK_DOWN)));
    smMudo = false;
    smPasso(2);
    navCheck("D-10: e com o enlace de volta, de novo o aviso do teto",
             sensorsLinkUp() && smEstado(TXT(STR_AUTO_FINISHED)));

    /* Sair do encerrado devolve a regra ao contexto: no cadastro de outro
     * exame o analisador le ar ou gas de referencia. */
    hmbl.settings.Alarms[VO2].minEnable = true;
    examFlowStartSetup();
    alarmsTick(100);
    navCheck("D-10: ao comecar outro exame (cadastro), os fisiologicos param",
             examFlowContext() == EXAM_CTX_PREP && alarmsHighest() == ALARM_PRIO_NONE);

    /* D-1: encerrado pelo operador, a mascara saiu. */
    d10Grava();
    const uint32_t id2 = examFlowFinish();
    smPasso(1);
    alarmsTick(100);
    navCheck("D-10: encerrado pelo operador, os fisiologicos seguem inibidos (D-1)",
             examFlowState() == EXAM_FINISHED && !examFlowAutoFinished() &&
             alarmsHighest() == ALARM_PRIO_NONE);
    hmbl.settings.Alarms[VO2].minEnable = false;
    smPaciente(0.0f);
    smPasso(2);
    alarmsTick(100);
    navCheck("D-10: e o ar, depois de o operador finalizar, nao acende o sinal ruim (D-1)",
             !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
    smPaciente(250.0f);

    /* O simulador: depois do teto o sensor segue no paciente. */
    d10Grava();
    examTimerTick(EXAM_MAX_DURATION_MS);
    const uint32_t id3 = examFlowLastExamId();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    sensorsTick(500);
    const float vo2Teto = hmbl.sensorData.VO2;
    d10Grava();
    const uint32_t id4 = examFlowFinish();
    simSensorsUseLoop();
    sensorsTick(500);
    const float vo2Operador = hmbl.sensorData.VO2;
    navLog << QString("      D-10: VO2 no simulador depois do teto %1, depois de finalizar %2")
                  .arg(vo2Teto, 0, 'f', 0).arg(vo2Operador, 0, 'f', 0);
    navCheck("D-10: no simulador, depois do teto o sensor segue no paciente; finalizado pelo operador, no ar",
             vo2Teto > 50.0f && vo2Operador == 0.0f);

    const uint32_t ids[4] = { id1, id2, id3, id4 };
    for(uint32_t k = 0; k < 4u; k++) if(ids[k]) examStoreDelete(ids[k]);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-13, DECISAO D-13: A GRAVACAO DE AJUSTES QUE FALHA VIRA ALARME -------
 *
 * Limites de alarme, ajustes e calibracao gravam ao sair das telas deles, e o
 * retorno das oito chamadas era descartado: a gravacao que falhava passava
 * calada, e a tela de limites ainda apagava o aviso de limites perdidos.
 * Depois de reiniciar voltavam o registro recusado ou os valores antigos, sem
 * alarme. Decidido pelo Thiago em 16/10/2026 (D-13): a falha vira alarme
 * tecnico de prioridade baixa, que fica ate o bloco gravar. Os backends em RAM
 * sao os dos casos de persistencia, que recusam a gravacao quando se pede.
 * Cada caso visto falhar com a regra desfeita (tools/controles/gravacao.py).
 * ------------------------------------------------------------------------ */
static bool gcMensagem(strId_t id)
{
    alarmsTick(100);
    const char * m = alarmsTopMessage();
    return m != NULL && QString::fromUtf8(m) == QString::fromUtf8(TXT(id));
}

static void runGravacaoConfigTests()
{
    const auto     modeloAntes = hmbl.settings;
    const float    ganhoAntes  = calFactorsValue(CAL_F_O2_GAIN);
    const uint32_t calAntes    = calFactorsLastEpoch();
    persLen[0] = persLen[1] = 0u;
    persFalha[0] = persFalha[1] = false;
    calRamLen = 0u;
    calRamFalha = false;
    settingsStoreInstall(&persAjustes);
    alarmStoreInstall(&persLimites);
    calStoreInstall(&calRamBackend);
    persReinicia();
    hmbl.settings.general.idiom = PORTUGUESE;
    calFactorsMarkDone(appNowEpoch());

    /* --- limites --- */
    hmbl.settings.Alarms[VO2].max       = 470;
    hmbl.settings.Alarms[VO2].maxEnable = true;
    navCheck("D-13: limite que grava nao acende alarme (o controle)",
             alarmStoreSaveIfChanged() && alarmStoreLastSaveResult() == ALARM_SAVE_OK &&
             !alarmsTechActive(ALARM_TECH_CONFIG_SAVE));

    persFalha[1] = true;
    hmbl.settings.Alarms[VO2].max = 490;
    const bool gravou = alarmStoreSaveIfChanged();
    navCheck("D-13: limite que nao grava acende 'Ajustes nao gravados', de prioridade baixa",
             !gravou && alarmStoreLastSaveResult() == ALARM_SAVE_FAILED &&
             alarmsTechActive(ALARM_TECH_CONFIG_SAVE) && gcMensagem(STR_AL_CONFIG_SAVE) &&
             alarmsHighestTech() == ALARM_PRIO_LOW);

    /* A tela: o Voltar grava, e com a gravacao falhando o aviso de limites
     * perdidos fica. */
    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);
    loadCalSettingsScreen();
    loadCalAlarmsScreen();
    lv_obj_send_event(calAlarmsBackButton(), LV_EVENT_CLICKED, NULL);
    navCheck("R16-13: com a gravacao falhando, sair da tela de limites nao apaga o aviso de limites perdidos",
             alarmsTechActive(ALARM_TECH_LIMITS_LOST) && alarmsTechActive(ALARM_TECH_CONFIG_SAVE));
    persFalha[1] = false;
    loadCalAlarmsScreen();
    lv_obj_send_event(calAlarmsBackButton(), LV_EVENT_CLICKED, NULL);
    navCheck("R16-13: gravando de novo pela tela, os dois avisos apagam",
             alarmStoreLastSaveResult() == ALARM_SAVE_OK &&
             !alarmsTechActive(ALARM_TECH_LIMITS_LOST) && !alarmsTechActive(ALARM_TECH_CONFIG_SAVE));
    persReinicia();
    navCheck("R16-13: e o limite que volta depois de reiniciar e o que estava valendo",
             hmbl.settings.Alarms[VO2].max == 490 && hmbl.settings.Alarms[VO2].maxEnable);

    /* --- um bit por bloco: os ajustes gravando nao apagam a falha dos limites --- */
    persFalha[1] = true;
    hmbl.settings.Alarms[VO2].max = 500;
    alarmStoreSaveIfChanged();
    hmbl.settings.general.sampleIntervalS = 30;
    const bool ajusteGravou = settingsStoreSaveIfChanged();
    navCheck("D-13: os ajustes gravando nao apagam a falha dos limites",
             ajusteGravou && alarmsTechActive(ALARM_TECH_CONFIG_SAVE));
    persFalha[1] = false;
    alarmStoreSaveIfChanged();
    navCheck("D-13: e os limites gravando, apaga", !alarmsTechActive(ALARM_TECH_CONFIG_SAVE));

    /* --- ajustes --- */
    persFalha[0] = true;
    hmbl.settings.general.sampleIntervalS = 60;
    settingsStoreSaveIfChanged();
    navCheck("D-13: ajustes que nao gravam tambem acendem", alarmsTechActive(ALARM_TECH_CONFIG_SAVE));
    /* Voltar ao valor que esta em disco: nada a gravar, e o disco ja tem o que
     * esta em uso. */
    hmbl.settings.general.sampleIntervalS = 30;
    settingsStoreSaveIfChanged();
    navCheck("D-13: voltar ao valor gravado apaga, porque o disco ja tem o que esta em uso",
             !alarmsTechActive(ALARM_TECH_CONFIG_SAVE));
    persFalha[0] = false;

    /* --- calibracao --- */
    calStoreSaveIfChanged();
    calRamFalha = true;
    calFactorsSet(CAL_F_O2_GAIN, ganhoAntes + 0.01f);
    calStoreSaveIfChanged();
    navCheck("D-13: calibracao que nao grava tambem acende",
             calStoreLastSaveResult() == CAL_SAVE_FAILED && alarmsTechActive(ALARM_TECH_CONFIG_SAVE));
    calRamFalha = false;
    calStoreSaveIfChanged();
    navCheck("D-13: e apaga quando grava",
             calStoreLastSaveResult() == CAL_SAVE_OK && !alarmsTechActive(ALARM_TECH_CONFIG_SAVE));

    /* o aparelho volta a ser o da bateria */
    settingsStoreInstall(NULL);
    alarmStoreInstall(NULL);
    calRamLen = 0u;
    calStoreInstall(NULL);
    calFactorsSet(CAL_F_O2_GAIN, ganhoAntes);
    calFactorsMarkDone(calAntes);
    alarmsInit();
    hmbl.settings = modeloAntes;
    calorimeterTranslateWidgets();
    loadCalHomeScreen();
}

/* ---- AJUSTES GERAIS GRAVAM AO ESCOLHER, SEM O VOLTAR (25/11/2026) ----------
 *
 * Idioma, formatos e tema so iam a disco no Voltar da tela de ajustes gerais.
 * Quem escolhia o tema e fechava o programa sem voltar reabria no tema antigo,
 * e a tela dizia "vale no proximo arranque". Aqui cada seletor e acionado pelo
 * proprio widget, o Voltar NUNCA e tocado, e o "reinicio" e o da bateria
 * (persReinicia, que rele o bloco gravado).
 * ------------------------------------------------------------------------ */
static void runGravaAoEscolherTests()
{
    const auto      modeloAntes   = hmbl.settings;
    const themeId_t ativoAntes    = themeActive();
    const themeId_t pendenteAntes = themePending();
    persLen[0] = 0u;
    persFalha[0] = false;
    settingsStoreInstall(&persAjustes);
    persReinicia();
    themeSet(ativoAntes);
    settingsStoreSaveIfChanged();          /* o disco parte do que esta em uso */

    loadGeneralScreen();

    /* --- tema --- */
    const themeId_t outroTema = (ativoAntes == THEME_CLARO) ? THEME_CONTRASTE : THEME_CLARO;
    uint8_t noDisco = 0xFFu;
    const bool antes = settingsStorePeekTheme(&noDisco) && noDisco == (uint8_t)ativoAntes;
    lv_obj_t * ddTema = generalThemeDropdown();
    lv_dropdown_set_selected(ddTema, (uint32_t)outroTema);
    lv_obj_send_event(ddTema, LV_EVENT_VALUE_CHANGED, NULL);
    noDisco = 0xFFu;
    navCheck("ajustes gerais: o tema escolhido vai ao disco na hora, sem tocar em Voltar",
             antes && settingsStorePeekTheme(&noDisco) && noDisco == (uint8_t)outroTema);
    navCheck("ajustes gerais: e a tela segue no tema de antes (vale no proximo arranque)",
             themeActive() == ativoAntes);

    /* Fechar sem Voltar: o modelo em RAM se perde, e o arranque le o disco.
     *
     * UM REINICIO POR SELETOR. Na primeira versao os tres eram escolhidos e
     * so entao se reiniciava: como cada gravacao leva o registro INTEIRO, a do
     * idioma levava junto a hora e o tema, e tirar a gravacao da hora passava
     * verde (controle G4, tools/controles/grava-ao-escolher.py). */
    persReinicia();
    navCheck("ajustes gerais: reiniciado sem Voltar, volta o tema escolhido",
             themeActive() == outroTema && themePending() == outroTema);

    /* --- formato de hora --- */
    lv_obj_t * ddHora = generalHourFormatDropdown();
    const hourFormat_t outraHora =
        (hmbl.settings.general.hourFormat == HH_24) ? HH_12 : HH_24;
    lv_dropdown_set_selected(ddHora, (uint32_t)outraHora);
    lv_obj_send_event(ddHora, LV_EVENT_VALUE_CHANGED, NULL);
    persReinicia();
    navCheck("ajustes gerais: e o formato de hora escolhido",
             hmbl.settings.general.hourFormat == outraHora);

    /* --- idioma, por ultimo: retraduz a tela, e o teste so le numeros --- */
    lv_obj_t * ddIdioma = generalIdiomDropdown();
    const uint32_t outroIdioma = (hmbl.settings.general.idiom == SPANISH) ? (uint32_t)ENGLISH
                                                                          : (uint32_t)SPANISH;
    lv_dropdown_set_selected(ddIdioma, outroIdioma);
    lv_obj_send_event(ddIdioma, LV_EVENT_VALUE_CHANGED, NULL);
    persReinicia();
    navCheck("ajustes gerais: e o idioma escolhido",
             (uint32_t)hmbl.settings.general.idiom == outroIdioma);

    /* o aparelho volta a ser o da bateria */
    settingsStoreInstall(NULL);
    persLen[0] = 0u;
    alarmsInit();
    hmbl.settings = modeloAntes;
    themeSet(ativoAntes);
    themeSetPending(pendenteAntes);
    i18nRetranslateAll();
    lv_dropdown_set_selected(ddTema, (uint32_t)pendenteAntes);
    lv_dropdown_set_selected(ddHora, (uint32_t)hmbl.settings.general.hourFormat);
    lv_dropdown_set_selected(ddIdioma, (uint32_t)hmbl.settings.general.idiom);
    loadCalHomeScreen();
}

/* ---- R16-15: O ESPELHO DOS GRAFICOS PARA AO SAIR DA TELA (16/10/2026) -------
 *
 * O timer de 500 ms dos graficos ampliados e retomado ao abrir a tela e nunca
 * era pausado: depois de sair, com a vista afastada ou no passado, ele relia o
 * arquivo do exame para sempre, em qualquer tela (no alvo, uns 30 ms por vez).
 * Agora o primeiro disparo com a tela escondida o pausa, e abrir o retoma.
 * Cada caso visto falhar com a regra desfeita (tools/controles/gravacao.py).
 * ------------------------------------------------------------------------ */
static void runEspelhoGraficosTests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.sampleIntervalS = 10;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(240);                             /* 2 min gravados: ha arquivo */

    calChartsSetSource(examStoreRecordingId());
    loadCalChartsScreen(CAL_CHART_GASES);
    lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);   /* afastado: do arquivo */
    calChartsMirrorTickForTest();
    navCheck("R16-15: com a tela dos graficos a frente, o espelho do arquivo roda (o controle)",
             calChartsMirrorRunning());

    loadCalorimeterScreen();                  /* sai da tela */
    calChartsMirrorTickForTest();
    navCheck("R16-15: saindo da tela, o espelho para no primeiro disparo, e nao rele o arquivo para sempre",
             !calChartsMirrorRunning());

    calChartsSetSource(examStoreRecordingId());
    loadCalChartsScreen(CAL_CHART_GASES);
    navCheck("R16-15: e abrir a tela de novo o retoma", calChartsMirrorRunning());

    loadCalorimeterScreen();
    calChartsMirrorTickForTest();
    const uint32_t id = examFlowFinish();
    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- AS ESCALAS COMO IMAGEM (bancada 4, 13/11/2026) ----
 *
 * As quatro escalas fixas dos graficos ampliados sao desenhadas uma vez numa
 * imagem (calCharts.c, "Escalas como imagem"). O caso que vale e o da TELA: com
 * a imagem e com a escala no lugar, o quadro inteiro sai igual, pixel a pixel.
 * Os outros guardam os tropecos vistos no kit: o tile que virava rolavel com a
 * imagem mais alta que ele, e a escala da energia, que muda e nao pode congelar. */
static QImage eiTela()
{
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(NULL);
    return _lvglSimulator->screenImage()->copy();
}

static void eiEscalaNoLugar(bool escala)
{
    for(uint32_t i = 0; i < calChartsScaleCount(); i++) {
        lv_obj_t * sc = calChartsScale(i);
        lv_obj_t * im = calChartsScaleImage(i);
        if(sc == NULL || im == NULL) continue;
        if(escala) { lv_obj_remove_flag(sc, LV_OBJ_FLAG_HIDDEN); lv_obj_add_flag(im, LV_OBJ_FLAG_HIDDEN); }
        else       { lv_obj_add_flag(sc, LV_OBJ_FLAG_HIDDEN);    lv_obj_remove_flag(im, LV_OBJ_FLAG_HIDDEN); }
    }
}

static void runEscalaImagemTests()
{
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();

    /* ABRIR NUM GRAFICO DIFERENTE NAO E DESLIZAR (revisao independente de
     * 13/11/2026). O posicionamento do tileview na abertura tambem gera
     * LV_EVENT_SCROLL, e escondia os marcadores por 150 ms sem ninguem ter
     * deslizado. E o vizinho: uma rolagem de verdade continua escondendo. */
    loadCalorimeterScreen();
    settleAnims();
    loadCalChartsScreen(CAL_CHART_FIO2);
    const int32_t aoAbrir = lv_obj_get_style_width(calChartsGasesChart(), LV_PART_INDICATOR);
    lv_obj_t * tvm = calChartsTileview();
    lv_obj_scroll_by(tvm, 0, 40, LV_ANIM_OFF);
    const int32_t rolando = lv_obj_get_style_width(calChartsGasesChart(), LV_PART_INDICATOR);
    navLog << QString("      marcadores: %1 px ao abrir em outro grafico, %2 px rolando").arg(aoAbrir).arg(rolando);
    navCheck("marcadores: abrir os graficos em outro grafico nao os esconde (so o deslize esconde)",
             aoAbrir == 5 && rolando == 0);
    lv_obj_scroll_by(tvm, 0, -40, LV_ANIM_OFF);
    for(int i = 0; i < 30; i++) { lv_timer_handler(); QThread::msleep(10); }   /* os 150 ms da volta */
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();

    uint32_t feitas = 0, escondidas = 0, flutuantes = 0, clicaveis = 0;
    for(uint32_t i = 0; i < calChartsScaleCount(); i++) {
        lv_obj_t * sc = calChartsScale(i);
        lv_obj_t * im = calChartsScaleImage(i);
        if(im != NULL && !lv_obj_has_flag(im, LV_OBJ_FLAG_HIDDEN)) feitas++;
        if(sc != NULL && lv_obj_has_flag(sc, LV_OBJ_FLAG_HIDDEN)) escondidas++;
        if(im != NULL && lv_obj_has_flag(im, LV_OBJ_FLAG_FLOATING)) flutuantes++;
        if(im != NULL && lv_obj_has_flag(im, LV_OBJ_FLAG_CLICKABLE)) clicaveis++;
    }
    navLog << QString("      escalas como imagem: %1 escalas, %2 imagens a mostra, %3 escalas escondidas, %4 flutuantes, %5 clicaveis")
                  .arg(calChartsScaleCount()).arg(feitas).arg(escondidas).arg(flutuantes).arg(clicaveis);
    navCheck("escalas como imagem: ao abrir os graficos, as quatro escalas fixas viram imagem e saem do desenho",
             calChartsScaleCount() == 4u && feitas == 4u && escondidas == 4u);
    navCheck("escalas como imagem: a imagem e flutuante e nao pega o toque (o arrasto no tempo atravessa)",
             flutuantes == 4u && clicaveis == 0u);

    /* A escala da energia muda com o exame: nao pode ser uma delas. */
    bool energiaFora = true;
    for(uint32_t i = 0; i < calChartsScaleCount(); i++) {
        if(lv_obj_get_parent(calChartsScale(i)) == lv_obj_get_parent(calChartsEnergyLabel())) energiaFora = false;
    }
    navCheck("escalas como imagem: a escala da energia, que muda de faixa, continua sendo desenhada",
             energiaFora);

    /* A tela, pixel a pixel, em cada grafico que tem escala virada imagem. */
    static const calChartTile_t comEscala[] = { CAL_CHART_GASES, CAL_CHART_METAB, CAL_CHART_FIO2 };
    int iguais = 0, conferidos = 0;
    long diferentes = 0;
    for(calChartTile_t tile : comEscala) {
        loadCalChartsScreen(tile);
        settleAnims();
        const QImage comImagem = eiTela();
        eiEscalaNoLugar(true);
        const QImage comEscalaDesenhada = eiTela();
        eiEscalaNoLugar(false);
        conferidos++;
        long d = 0;
        for(int y = 0; y < comImagem.height(); y++) {
            const uint16_t * a = (const uint16_t *)comImagem.constScanLine(y);
            const uint16_t * c = (const uint16_t *)comEscalaDesenhada.constScanLine(y);
            for(int x = 0; x < comImagem.width(); x++) if(a[x] != c[x]) d++;
        }
        diferentes += d;
        if(d == 0) iguais++;
        navLog << QString("      escalas como imagem, grafico %1: %2 pixels diferentes entre a imagem e a escala desenhada")
                      .arg((int)tile).arg(d);
    }
    navCheck("escalas como imagem: com a imagem ou com a escala desenhada, a tela sai igual pixel a pixel (VO2, RQ/EE, FiO2)",
             conferidos == 3 && iguais == 3 && diferentes == 0);

    /* O tropeco do kit: imagem mais alta que o tile fazia o tile rolavel. */
    int rolaveis = 0;
    for(uint32_t i = 0; i < calChartsScaleCount(); i++) {
        lv_obj_t * tile = lv_obj_get_parent(calChartsScale(i));
        if(lv_obj_get_scroll_top(tile) > 0 || lv_obj_get_scroll_bottom(tile) > 0 ||
           lv_obj_get_scroll_left(tile) > 0 || lv_obj_get_scroll_right(tile) > 0) rolaveis++;
    }
    navCheck("escalas como imagem: nenhum tile fica com conteudo para rolar (nao rouba o deslize do tileview)",
             rolaveis == 0);

    /* Sair e voltar nao refaz nem perde: a mesma imagem, no mesmo lugar, e uma
     * imagem so por escala em cada tile (refazer deixaria as velhas por baixo,
     * e a bateria abre os graficos dezenas de vezes antes daqui). */
    lv_obj_t * antes = calChartsScaleImage(1);
    loadCalorimeterScreen();
    settleAnims();
    loadCalChartsScreen(CAL_CHART_METAB);
    settleAnims();
    uint32_t imagensNosTiles = 0;
    lv_obj_t * tv = calChartsTileview();
    for(uint32_t t = 0; t < lv_obj_get_child_count(tv); t++) {
        lv_obj_t * tile = lv_obj_get_child(tv, (int32_t)t);
        for(uint32_t c = 0; c < lv_obj_get_child_count(tile); c++) {
            if(lv_obj_check_type(lv_obj_get_child(tile, (int32_t)c), &lv_image_class)) imagensNosTiles++;
        }
    }
    navLog << QString("      escalas como imagem: %1 imagens nos tiles depois de sair e voltar").arg(imagensNosTiles);
    navCheck("escalas como imagem: sair e voltar aos graficos mantem as mesmas imagens, sem refazer",
             antes != NULL && calChartsScaleImage(1) == antes && !lv_obj_has_flag(antes, LV_OBJ_FLAG_HIDDEN) &&
             imagensNosTiles == calChartsScaleCount());

    loadCalHomeScreen();
    settleAnims();
}

/* ---- UM GESTO, UM SENTIDO: arrasto no tempo x troca de grafico (14/11/2026) ----
 *
 * Pelo caminho do dedo (setLeft_button_down e o indev do LVGL), e nao por
 * calChartsPanForTest: o defeito estava justamente em o LVGL mandar PRESSING ao
 * grafico com o tileview rolando. Exame maior que a janela, ao vivo. */
static int adTileAtivo(void)
{
    lv_obj_t * tv = calChartsTileview();
    return (int)lv_obj_get_index(lv_tileview_get_tile_active(tv));
}

/* Aperta em (x0, y0), passa pelos pontos (relativos), e solta no ultimo.
 * `meio` roda com o dedo ainda apertado, depois do ultimo passo. */
template<typename F> static void adArrasta(int32_t x0, int32_t y0, const QVector<QPoint> & passos, F meio)
{
    lv_indev_reset(NULL, NULL);
    _lvglSimulator->setLeft_button_down(false, 0, 0);
    bombeiaIndev(25);
    _lvglSimulator->setLeft_button_down(true, x0, y0);
    bombeiaIndev(40);
    for(const QPoint & p : passos) {
        _lvglSimulator->setLeft_button_down(true, x0 + p.x(), y0 + p.y());
        bombeiaIndev(30);
    }
    meio();
    const QPoint u = passos.isEmpty() ? QPoint(0, 0) : passos.last();
    _lvglSimulator->setLeft_button_down(false, x0 + u.x(), y0 + u.y());
    bombeiaIndev(40);
    settleAnims();
}

static void runArrastoDirecaoTests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.sampleIntervalS = 10;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(1500, true);                      /* 12,5 min: maior que a janela de 10 min */

    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    lv_obj_t * ch = calChartsGasesChart();
    lv_obj_update_layout(ch);
    lv_area_t a;
    lv_obj_get_coords(ch, &a);
    const int32_t cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;

    /* 1. O defeito: deslize vertical para cima (proximo grafico), escorregando
     *    16 px para a direita. Troca de grafico, e o tempo nao anda. */
    QVector<QPoint> vertical;
    for(int i = 1; i <= 8; i++) vertical << QPoint(2 * i, -20 * i);
    adArrasta(cx, cy, vertical, [] {});
    const int tileDepois = adTileAtivo();
    const uint32_t backDepois = calChartsViewBack();
    navLog << QString("      gesto: deslize vertical com 16 px de escorregao -> grafico %1, viewBack %2")
                  .arg(tileDepois).arg(backDepois);
    navCheck("gesto: o deslize vertical troca de grafico e nao anda no tempo, mesmo com o dedo escorregando de lado",
             tileDepois == 1 && backDepois == 0u);

    /* 2. O vizinho: arraste no tempo que comeca de lado (12 px) e depois SOBE
     *    30 px e continua de lado, com o dedo ainda la em cima. Sem a trava, a
     *    subida faria o LVGL rolar o tileview (no instante em que a soma passa
     *    de 20 px, a vertical domina: 30 contra 14). Com a trava, anda no tempo
     *    e o tileview nao se mexe nem no meio do gesto. (Um tremor que vai e
     *    volta nao serve: com a horizontal dominando, o LVGL nunca rolaria um
     *    tileview vertical, com ou sem trava -- foi o que o T2 mostrou.) */
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    lv_obj_t * tv = calChartsTileview();
    const int32_t yAntes = lv_obj_get_scroll_y(tv);
    QVector<QPoint> horizontal;
    horizontal << QPoint(12, 2) << QPoint(14, -30) << QPoint(16, -35);
    for(int i = 1; i <= 8; i++) horizontal << QPoint(16 + 25 * i, -30);
    int32_t yNoMeio = 0;
    adArrasta(cx - 100, cy, horizontal, [&] { yNoMeio = lv_obj_get_scroll_y(tv); });
    const uint32_t backTempo = calChartsViewBack();
    navLog << QString("      gesto: arraste de lado que sobe 30 px -> viewBack %1, tileview de %2 para %3 no meio, grafico %4")
                  .arg(backTempo).arg(yAntes).arg(yNoMeio).arg(adTileAtivo());
    navCheck("gesto: o arraste horizontal anda no tempo, e subir o dedo no meio nao rola o tileview (nem durante o gesto)",
             backTempo > 0u && yNoMeio == yAntes && adTileAtivo() == 0);

    /* 3. A trava acaba ao soltar: o deslize seguinte troca de grafico. */
    adArrasta(cx, cy, vertical, [] {});
    navCheck("gesto: depois de um arraste no tempo, o deslize vertical volta a trocar de grafico",
             adTileAtivo() == 1 && lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE));

    /* 2b. Diagonal nao e intencao horizontal: 12 px de lado com 9 de subida
     *     (menos que o dobro) e depois so subida. O tempo nao anda, e o grafico
     *     troca. */
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);   /* de volta ao vivo */
    QVector<QPoint> diagonal;
    diagonal << QPoint(12, -9);
    for(int i = 1; i <= 8; i++) diagonal << QPoint(12 + i, -9 - 20 * i);
    adArrasta(cx, cy, diagonal, [] {});
    navLog << QString("      gesto: diagonal que vira subida -> grafico %1, viewBack %2").arg(adTileAtivo()).arg(calChartsViewBack());
    navCheck("gesto: um comeco na diagonal nao prende o gesto no tempo; a subida troca de grafico",
             adTileAtivo() == 1 && calChartsViewBack() == 0u);

    /* 4. Exame CURTO (cabe na janela): nao ha passado, e a trava nao entra. O
     *    mesmo arraste do caso 2, que la prendia o gesto no tempo, aqui deixa o
     *    tileview rolar: comeca de lado, sobe, e o grafico troca. */
    {
        lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
        loadCalorimeterScreen();
        calChartsMirrorTickForTest();
        const uint32_t longo = examFlowFinish();
        if(longo) examStoreDelete(longo);
        examFlowAbort();
        examFlowEnterMonitoring();
        smPasso(2);
        examFlowStartRecording();
        smPasso(120, true);                   /* 1 min: cabe na janela de 10 */
        calChartsSetSource(0);
        loadCalChartsScreen(CAL_CHART_GASES);
        settleAnims();
        QVector<QPoint> sobe;
        sobe << QPoint(12, 2) << QPoint(14, -30) << QPoint(16, -60);
        for(int i = 1; i <= 6; i++) sobe << QPoint(16, -60 - 20 * i);
        adArrasta(cx, cy, sobe, [] {});
        navLog << QString("      gesto: exame curto, arraste de lado que sobe -> grafico %1, viewBack %2")
                      .arg(adTileAtivo()).arg(calChartsViewBack());
        navCheck("gesto: com exame que cabe na janela nao ha trava; o deslize meio torto troca de grafico",
                 adTileAtivo() == 1 && calChartsViewBack() == 0u && lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE));
    }

    lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);   /* volta ao vivo */
    loadCalorimeterScreen();
    calChartsMirrorTickForTest();
    const uint32_t id = examFlowFinish();
    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
    settleAnims();
}

/* ---- O BRILHO CHEGA AO PAINEL (13/11/2026) ----
 *
 * Ate aqui o slider de brilho so guardava o numero: no kit o painel ficava nos
 * 100 % do arranque, e na placa do produto nos 80 % do main_app(). O simulador
 * nao tem painel; backlightApplied() diz o que teria ido ao hardware. */
static void runBrilhoTests()
{
    const auto ajustesAntes = hmbl.settings;
    const predictedEq_t equacaoAntes = predictedSelected();   /* restaurar a fabrica mexe nela */

    navCheck("brilho: o arranque aplica ao painel o brilho gravado nos ajustes",
             backlightApplied() == hmbl.settings.general.backLigth);

    loadCalSettingsScreen();
    settleAnims();
    lv_obj_t * sl = calSettingsBrightSlider();
    const uint8_t antes = backlightApplied();
    const int32_t alvo = (antes == 35) ? 55 : 35;
    lv_slider_set_value(sl, alvo, LV_ANIM_OFF);
    lv_obj_send_event(sl, LV_EVENT_VALUE_CHANGED, NULL);
    navLog << QString("      brilho: %1 -> slider em %2 -> painel em %3").arg(antes).arg(alvo).arg(backlightApplied());
    navCheck("brilho: mexer no slider muda o painel na hora, para o valor do slider",
             backlightApplied() == alvo && hmbl.settings.general.backLigth == alvo);

    backlightApply(0);
    const uint8_t piso = backlightApplied();
    backlightApply(250);
    const uint8_t teto = backlightApplied();
    navCheck("brilho: abaixo do minimo o painel fica no minimo (nunca apaga), e acima de 100 fica em 100",
             piso == BACKLIGHT_MIN && teto == 100u);

    lv_slider_set_value(sl, 90, LV_ANIM_OFF);
    lv_obj_send_event(sl, LV_EVENT_VALUE_CHANGED, NULL);
    loadCalServiceScreen();
    settleAnims();

    /* RS-IHM-11 PELO CAMINHO DO OPERADOR (revisao de 24/11/2026, D-05). Ate
     * aqui o caso mandava o clique direto ao "restaurar" de DENTRO da pergunta,
     * que o operador so ve depois do primeiro toque: ligar o botao do rodape
     * direto a restauracao, apagando os limites de alarme sem perguntar,
     * passava verde. Agora: o rodape so pergunta, o cancelar nao apaga, e so
     * o "restaurar" da pergunta restaura. Um limite ligado de proposito para
     * o apagamento ser visivel. */
    hmbl.settings.Alarms[VO2].maxEnable = true;
    /* A struct inteira: `auto` de um vetor C copiaria so o ponteiro, e o
     * memcmp compararia o vetor com ele mesmo (foi assim ate a correcao). */
    const auto copiaDosAjustes = hmbl.settings;
    lv_obj_t * pergunta = lv_obj_get_parent(calServiceRestoreButton());
    lv_obj_send_event(calServiceAskResetButton(), LV_EVENT_CLICKED, NULL);
    navCheck("RS-IHM-11: restaurar a fabrica pergunta antes e o primeiro toque nao apaga nada",
             !lv_obj_has_flag(pergunta, LV_OBJ_FLAG_HIDDEN) &&
             memcmp(hmbl.settings.Alarms, copiaDosAjustes.Alarms, sizeof(hmbl.settings.Alarms)) == 0 &&
             hmbl.settings.general.backLigth == 90 && backlightApplied() == 90);
    lv_obj_send_event(calServiceCancelResetButton(), LV_EVENT_CLICKED, NULL);
    navCheck("RS-IHM-11: cancelar fecha a pergunta e nao apaga nada",
             lv_obj_has_flag(pergunta, LV_OBJ_FLAG_HIDDEN) &&
             memcmp(hmbl.settings.Alarms, copiaDosAjustes.Alarms, sizeof(hmbl.settings.Alarms)) == 0 &&
             hmbl.settings.general.backLigth == 90);
    lv_obj_send_event(calServiceAskResetButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calServiceRestoreButton(), LV_EVENT_CLICKED, NULL);
    navCheck("RS-IHM-11: confirmado, os limites de alarme voltam aos de fabrica e a pergunta fecha",
             !hmbl.settings.Alarms[VO2].maxEnable && lv_obj_has_flag(pergunta, LV_OBJ_FLAG_HIDDEN));
    navCheck("brilho: restaurar a fabrica devolve o painel ao brilho de fabrica na hora",
             backlightApplied() == DEFAULT_BACKLIGHT && hmbl.settings.general.backLigth == DEFAULT_BACKLIGHT);

    /* A PERGUNTA DIZ O QUE VOLTA, E CABE (bancada 9, 24/11/2026). Falava so
     * dos limiares; o brilho, o volume e o idioma voltavam sem aviso. Nos
     * tres idiomas: o texto dentro da caixa e acima dos botoes. */
    {
        bool cabe = true, diz = false;
        const systemLang_t lgs[] = { PORTUGUESE, ENGLISH, SPANISH };
        for(systemLang_t lg : lgs) {
            hmbl.settings.general.idiom = lg;
            i18nRetranslateAll();
            lv_obj_send_event(calServiceAskResetButton(), LV_EVENT_CLICKED, NULL);
            lv_obj_update_layout(pergunta);
            lv_obj_t * texto = lv_obj_get_child(pergunta, 0);
            lv_area_t t, bt, cx;
            lv_obj_get_coords(texto, &t);
            lv_obj_get_coords(calServiceRestoreButton(), &bt);
            lv_obj_get_content_coords(pergunta, &cx);
            const bool ok = t.x1 >= cx.x1 && t.x2 <= cx.x2 && t.y2 < bt.y1 && bt.y2 <= cx.y2;
            if(!ok) navLog << QString("      pergunta do restaurar no idioma %1: texto (%2,%3)-(%4,%5), "
                                      "conteudo ate x %6, botoes de y %7 a %8")
                                  .arg((int)lg).arg(t.x1).arg(t.y1).arg(t.x2).arg(t.y2)
                                  .arg(cx.x2).arg(bt.y1).arg(bt.y2);
            cabe = cabe && ok;
            if(lg == PORTUGUESE) {
                const QString s = QString::fromUtf8(lv_label_get_text(texto));
                diz = s.contains("limiares", Qt::CaseInsensitive) && s.contains("brilho") &&
                      s.contains("idioma") && s.contains(QString::fromUtf8("calibração"));
            }
            lv_obj_send_event(calServiceCancelResetButton(), LV_EVENT_CLICKED, NULL);
        }
        navCheck("RS-IHM-11: a pergunta do restaurar diz que limiares, brilho e idioma voltam e que a calibracao fica", diz);
        navCheck("RS-IHM-11: a pergunta do restaurar cabe na caixa e acima dos botoes nos tres idiomas", cabe);

        /* Restaurar volta o idioma ao portugues e as telas ja montadas vao
         * junto, sem reiniciar (achado na bancada 9). */
        hmbl.settings.general.idiom = SPANISH;
        i18nRetranslateAll();
        const QString rodapeEs = QString::fromUtf8(lv_label_get_text(lv_obj_get_child(calServiceAskResetButton(), 0)));
        lv_obj_send_event(calServiceAskResetButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(calServiceRestoreButton(), LV_EVENT_CLICKED, NULL);
        const QString rodapePt = QString::fromUtf8(lv_label_get_text(lv_obj_get_child(calServiceAskResetButton(), 0)));
        navCheck("RS-IHM-11: restaurar em espanhol volta o idioma e a tela ja aparece em portugues, sem reiniciar",
                 hmbl.settings.general.idiom == PORTUGUESE &&
                 rodapeEs == QString::fromUtf8("Restaurar valores de fábrica") &&
                 rodapePt == QString::fromUtf8("Restaurar padrão de fábrica"));
    }

    hmbl.settings = ajustesAntes;
    predictedSelect(equacaoAntes);
    i18nRetranslateAll();   /* o caso do idioma deixou as telas em portugues */
    backlightApply(hmbl.settings.general.backLigth);
    settingsStoreSaveIfChanged();
    alarmStoreSaveIfChanged();
    loadCalHomeScreen();
    settleAnims();
}

/* ---- R16-07, DECISAO D-14: O EXAME QUE O REINICIO INTERROMPEU (16/10/2026) ---
 *
 * Um reinicio no meio da gravacao (energia, travamento, um watchdog no futuro)
 * deixava o aparelho parado, sem gravar e sem dizer nada, e o arquivo igual ao
 * de um exame completo. Decidido pelo Thiago em 16/10 (D-14): o exame fica
 * marcado "interrompido" no arquivo, na lista e no CSV, a tela inicial avisa
 * como no teto de 24 h, e a gravacao nao recomeca sozinha. O "reinicio" aqui e
 * o arranque do armazenamento e do fluxo do exame, sem fechar nada, seguido da
 * restauracao que o SplashInit faz.
 * Cada caso visto falhar com a regra desfeita (tools/controles/gravacao.py).
 * ------------------------------------------------------------------------ */
static void itReinicia(void)
{
    examStoreInit();
    SplashRestoreSaved();    /* no SplashInit */
    examFlowInit();          /* no SplashTask, DEPOIS: a ordem do aparelho (AUD-001) */
    loadCalHomeScreen();
    lv_obj_update_layout(lv_screen_active());
}

static int itLinhaDaLista(uint32_t id)
{
    loadExamListScreen();
    for(uint32_t i = 0; i < examListRowCount(); i++)
        if(examListRowId(i) == id) return (int)i;
    return -1;
}

/* ---- RS-MED-03: CADA LIMITE DE PLAUSIBILIDADE, DOS DOIS LADOS (revisao de 24/11/2026, D-06)
 *
 * So o ar (VO2 0, que tambem poe o RQ fora) tinha caso: afrouxar o RQ maximo
 * para 3,00, ou tirar a FiO2 do predicado, passava verde. Aqui, com o exame ao
 * vivo, um valor logo fora e outro logo dentro de cada limite; o resto da
 * leitura e o paciente normal. Os numeros sao do RT (provisorios, DOC-SW-03
 * §2) e nao mudam aqui. Controles: tools/controles/plausibilidade.py.
 * ------------------------------------------------------------------------ */
static bool plJulga(float vo2, float vco2, float fio2)
{
    smPaciente(vo2);
    smLeitura.VCO2 = vco2;
    smLeitura.FiO2 = fio2;
    smLeitura.FeO2 = fio2 - 4.0f;
    smPasso(2);
    alarmsTick(100);
    return alarmsTechActive(ALARM_TECH_SIGNAL_BAD);
}

static void runPlausibilidadeTests()
{
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    smPasso(2);

    navCheck("RS-MED-03: o paciente normal, ao vivo, nao acende sinal implausivel (o controle)",
             examFlowPatientConnected() && !plJulga(250.0f, 200.0f, 21.0f));
    navCheck("RS-MED-03: RQ 1,40 ao vivo acende sinal implausivel",   plJulga(250.0f, 350.0f, 21.0f));
    navCheck("RS-MED-03: RQ 1,28 nao acende",                         !plJulga(250.0f, 320.0f, 21.0f));
    navCheck("RS-MED-03: RQ 0,55 ao vivo acende sinal implausivel",   plJulga(250.0f, 137.5f, 21.0f));
    navCheck("RS-MED-03: RQ 0,62 nao acende",                         !plJulga(250.0f, 155.0f, 21.0f));
    navCheck("RS-MED-03: VO2 1300 ao vivo acende sinal implausivel",  plJulga(1300.0f, 1040.0f, 21.0f));
    navCheck("RS-MED-03: VO2 1190 nao acende",                        !plJulga(1190.0f, 952.0f, 21.0f));
    navCheck("RS-MED-03: VO2 25 ao vivo acende sinal implausivel",    plJulga(25.0f, 20.0f, 21.0f));
    navCheck("RS-MED-03: VO2 35 nao acende",                          !plJulga(35.0f, 28.0f, 21.0f));
    navCheck("RS-MED-03: FiO2 12 % ao vivo acende sinal implausivel", plJulga(250.0f, 200.0f, 12.0f));
    navCheck("RS-MED-03: FiO2 16 % nao acende",                       !plJulga(250.0f, 200.0f, 16.0f));
    /* O teto da FiO2 nao tinha caso (revisao de 01/12/2026). */
    navCheck("RS-MED-03: FiO2 105 % ao vivo acende sinal implausivel", plJulga(250.0f, 200.0f, 105.0f));
    navCheck("RS-MED-03: FiO2 95 % nao acende",                       !plJulga(250.0f, 200.0f, 95.0f));

    examFlowAbort();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

static void runInterrompidoTests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto     idiomaAntes    = hmbl.settings.general.idiom;
    const auto     pacienteAntes  = hmbl.patient;
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Interrompido");
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();

    /* --- grava, e o aparelho reinicia no meio --- */
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(130);                             /* 65 s gravados */
    const uint32_t id = examStoreRecordingId();
    const uint32_t nAntes = id ? examStoreSampleCount(id) : 0u;
    navCheck("R16-07: gravando, o exame em curso nao se diz interrompido (o controle)",
             id != 0u && nAntes >= 6u && !examStoreIsInterrupted(id));

    itReinicia();
    const QString titulo = QString::fromUtf8(lv_label_get_text(calHomeStateLabel()));
    const QString dica   = QString::fromUtf8(lv_label_get_text(calHomeStateHint()));
    struct tm ult = {};
    appLocalTimeFromEpoch(examFlowInterruptedLastEpoch(), &ult);
    char diaMes[8];
    lv_snprintf(diaMes, sizeof(diaMes), "%02d/%02d", ult.tm_mday, ult.tm_mon + 1);
    navLog << QString("      R16-07: depois do reinicio, '%1' / '%2'").arg(titulo, dica);
    navCheck("R16-07: depois de reiniciar no meio da gravacao, a tela inicial avisa que o exame foi interrompido",
             examFlowInterruptedId() == id && examStoreIsInterrupted(id) &&
             titulo == QString::fromUtf8(TXT(STR_INTERRUPTED_HOME)) &&
             p23Cor(calHomeStateLabel(), COL_WARN) &&
             dica.startsWith(QString::fromUtf8(TXT(STR_INTERRUPTED_LAST))) && dica.contains(diaMes));
    navCheck("R16-07: e a gravacao nao recomecou sozinha (D-14)",
             examFlowState() == EXAM_IDLE && examStoreRecordingId() == 0u);
    navCheck("R16-07: as amostras do exame interrompido continuam todas legiveis",
             examStoreSampleCount(id) == nAntes);

    /* O aviso cabe no painel, nos tres idiomas. */
    {
        bool cabe = true;
        int32_t folga = 9999;
        const systemLang_t idiomas[3] = { PORTUGUESE, ENGLISH, SPANISH };
        for(int k = 0; k < 3; k++) {
            hmbl.settings.general.idiom = idiomas[k];
            loadCalHomeScreen();
            lv_obj_update_layout(lv_screen_active());
            lv_area_t a, p;
            lv_obj_get_coords(calHomeStateHint(), &a);
            lv_obj_get_coords(lv_obj_get_parent(calHomeStateHint()), &p);
            const int32_t f = p.x2 - a.x2;
            if(f < folga) folga = f;
            if(a.x2 > p.x2 - 4) cabe = false;
            lv_obj_get_coords(calHomeStateLabel(), &a);
            if(a.x2 > p.x2 - 4) cabe = false;
        }
        hmbl.settings.general.idiom = PORTUGUESE;
        loadCalHomeScreen();
        navLog << QString("      R16-07: folga do aviso no painel, a menor dos tres idiomas: %1 px").arg(folga);
        navCheck("D-14: o aviso do exame interrompido cabe no painel, nos tres idiomas", cabe);
    }

    const int linha = itLinhaDaLista(id);
    navCheck("R16-07: a lista de exames diz que ele foi interrompido",
             linha >= 0 &&
             QString::fromUtf8(lv_label_get_text(examListRowMeta((uint32_t)linha)))
                 .contains(QString::fromUtf8(TXT(STR_INTERRUPTED))));
    navCheck("R16-07: e o CSV tambem", lauCampo(lauCsv(id), "Gravacao") == "interrompida por reinicio");

    /* --- um exame encerrado pelo operador: nada disso (o controle) --- */
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    navCheck("R16-07: comecar outro exame apaga o aviso", examFlowInterruptedId() == 0u);
    smPasso(40);
    const uint32_t id2 = examFlowFinish();
    const int linha2 = itLinhaDaLista(id2);
    navCheck("R16-07: o exame encerrado pelo operador nao se diz interrompido, na lista nem no CSV",
             id2 != 0u && !examStoreIsInterrupted(id2) && linha2 >= 0 &&
             !QString::fromUtf8(lv_label_get_text(examListRowMeta((uint32_t)linha2)))
                  .contains(QString::fromUtf8(TXT(STR_INTERRUPTED))) &&
             lauCampo(lauCsv(id2), "Gravacao") == "encerrada");
    itReinicia();
    navCheck("R16-07: e reiniciar com o mais recente encerrado nao avisa nada",
             examFlowInterruptedId() == 0u &&
             QString::fromUtf8(lv_label_get_text(calHomeStateLabel())) != QString::fromUtf8(TXT(STR_INTERRUPTED_HOME)));

    /* --- B-1 e B-2 (revisao de 24/11/2026): o cabecalho rasgado pela queda ---
     * O cabecalho e reescrito no lugar durante a gravacao, e a queda no meio
     * dessa escrita deixa parte nova e parte velha: o CRC nao confere. Aqui o
     * rasgo e feito no arquivo, 20 bytes trocados no meio do nome, como no
     * relatorio B; as amostras ficam intactas. Antes o exame sumia da lista,
     * nao se apagava, e a tela inicial nao avisava. Cada caso visto falhar com
     * a regra desfeita (tools/controles/exame-ilegivel.py). */
    {
        examFlowEnterMonitoring();
        smPasso(2);
        examFlowStartRecording();
        smPasso(130);
        const uint32_t idR = examStoreRecordingId();
        bool rasgou = false;
        if(idR != 0u) {
            QFile f(examStoreSimPath(idR));
            char lixo[20];
            memset(lixo, 0x5A, sizeof(lixo));
            if(f.open(QIODevice::ReadWrite)) {
                rasgou = f.seek((qint64)offsetof(examHeader_t, patientName)) &&
                         f.write(lixo, sizeof(lixo)) == (qint64)sizeof(lixo);
                f.close();
            }
        }
        itReinicia();
        examHeader_t hR;
        navCheck("B-1: o exame gravando teve o cabecalho rasgado e o aparelho reiniciou (a preparacao)",
                 idR != 0u && rasgou && !examStoreReadHeader(idR, &hR));
        examInfo_t inf[1];
        const uint32_t nl = examStoreList(inf, 1, 0);
        navLog << QString("      B-1: id %1; lista %2, id %3, ilegivel %4; aviso id %5, '%6'")
                      .arg(idR).arg(nl).arg(nl ? inf[0].id : 0u).arg(nl ? (int)inf[0].unreadable : -1)
                      .arg(examFlowInterruptedId())
                      .arg(QString::fromUtf8(lv_label_get_text(calHomeStateHint())));
        navCheck("B-2: o exame de cabecalho ilegivel aparece na lista, marcado como danificado",
                 nl == 1u && inf[0].id == idR && inf[0].unreadable == EXAM_UNREADABLE_DAMAGED);
        navCheck("B-1: e a tela inicial avisa a interrupcao, com o id dele e sem inventar a hora",
                 examFlowInterruptedId() == idR &&
                 QString::fromUtf8(lv_label_get_text(calHomeStateLabel())) == QString::fromUtf8(TXT(STR_INTERRUPTED_HOME)) &&
                 QString::fromUtf8(lv_label_get_text(calHomeStateHint())) == QString::fromUtf8(TXT(STR_INTERRUPTED_NOTE)));
        const int lr = itLinhaDaLista(idR);
        if(lr >= 0) lv_obj_send_event(examListRow((uint32_t)lr), LV_EVENT_CLICKED, NULL);
        navCheck("B-2: na tela de exames, a linha diz que o exame esta danificado e so o apagar fica disponivel",
                 lr >= 0 &&
                 QString::fromUtf8(lv_label_get_text(examListRowLabel((uint32_t)lr))) == QString::fromUtf8(TXT(STR_EXAM_DAMAGED)) &&
                 QString::fromUtf8(lv_label_get_text(examListRowMeta((uint32_t)lr))) == QString::fromUtf8(TXT(STR_ONLY_DELETE)) &&
                 lv_obj_has_state(examListOpenButton(), LV_STATE_DISABLED) &&
                 lv_obj_has_state(examListExportButton(), LV_STATE_DISABLED) &&
                 !lv_obj_has_state(examListDeleteButton(), LV_STATE_DISABLED));
        const uint32_t totalAntes = examStoreCount();
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
        const bool perguntou = !lv_obj_has_flag(examListConfirmPanel(), LV_OBJ_FLAG_HIDDEN);
        lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()), LV_EVENT_CLICKED, NULL);
        navCheck("B-2: e apagar, com a pergunta, tira o exame do armazenamento e o aviso da tela inicial",
                 perguntou && examStoreCount() + 1u == totalAntes && itLinhaDaLista(idR) < 0 &&
                 examFlowInterruptedId() == 0u);

        /* O vizinho: exame de firmware MAIS NOVO (depois de um downgrade).
         * Integro, so que este firmware nao o le: aparece como tal, e nao e
         * interrupcao. */
        examFlowEnterMonitoring();
        smPasso(2);
        examFlowStartRecording();
        smPasso(40);
        const uint32_t idN = examFlowFinish();
        bool forjou = false;
        if(idN != 0u) {
            QFile f(examStoreSimPath(idN));
            const uint16_t v = (uint16_t)(EXAM_FORMAT_VERSION + 1);
            if(f.open(QIODevice::ReadWrite)) {
                forjou = f.seek((qint64)offsetof(examHeader_t, formatVersion)) &&
                         f.write((const char *)&v, sizeof(v)) == (qint64)sizeof(v);
                f.close();
            }
        }
        itReinicia();
        const uint32_t nn = examStoreList(inf, 1, 0);
        navCheck("B-2: o exame de versao mais nova aparece na lista como tal, e nao como interrompido",
                 idN != 0u && forjou && nn == 1u && inf[0].id == idN &&
                 inf[0].unreadable == EXAM_UNREADABLE_NEWER && examFlowInterruptedId() == 0u);
        const int ln = itLinhaDaLista(idN);
        navCheck("B-2: e a linha dele diz que e de versao mais nova",
                 ln >= 0 &&
                 QString::fromUtf8(lv_label_get_text(examListRowLabel((uint32_t)ln))) == QString::fromUtf8(TXT(STR_EXAM_NEWER)));
        if(idN) examStoreDelete(idN);
        /* A lista guarda as linhas num vetor estatico: o legivel que cai na
         * linha onde estava o ilegivel nao pode herdar a marca dele. */
        const int l2 = itLinhaDaLista(id2);
        navCheck("B-2: o exame legivel listado no lugar de um ilegivel nao herda a marca",
                 l2 >= 0 &&
                 QString::fromUtf8(lv_label_get_text(examListRowLabel((uint32_t)l2))) != QString::fromUtf8(TXT(STR_EXAM_NEWER)) &&
                 QString::fromUtf8(lv_label_get_text(examListRowMeta((uint32_t)l2))) != QString::fromUtf8(TXT(STR_ONLY_DELETE)));
    }

    if(id)  examStoreDelete(id);
    if(id2) examStoreDelete(id2);
    examFlowAbort();
    alarmsInit();
    hmbl.patient = pacienteAntes;
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-11, DECISAO D-15: RELOGIO ANTES DE 2026 E RELOGIO SEM HORA (16/10/2026)
 *
 * O RTC que perde o dominio de backup volta a 01/01/2000, e esse dia passava
 * por hora certa: o exame saia datado de 2000, a idade do paciente saia contra
 * o ano 2000 (o predito de outra pessoa), e nada avisava. Decidido pelo Thiago
 * em 16/10/2026 (D-15): antes de 2026 o aparelho esta sem hora. O exame fica
 * sem data, o predito que pede idade fica indisponivel, a idade da calibracao
 * nao e julgada, e um alarme tecnico baixo pede para acertar. O relogio do
 * simulador vai a 2000 pelo mesmo updateDateTime() da tela de ajustes.
 * Cada caso visto falhar com a regra desfeita (tools/controles/relogio.py).
 * ------------------------------------------------------------------------ */
static void rsVoltaRelogio(void)
{
    /* O relogio do PC de novo: o simulador guarda so a diferenca para ele. */
    time_t agora = time(NULL);
    struct tm l = {};
    localtime_s(&l, &agora);
    l.tm_isdst = -1;
    updateDateTime(&l);
}

static void rsPoeRelogio(int ano, int mes, int dia, int hora, int min)
{
    struct tm t = {};
    t.tm_year = ano - 1900; t.tm_mon = mes - 1; t.tm_mday = dia;
    t.tm_hour = hora;       t.tm_min = min;     t.tm_isdst = -1;
    updateDateTime(&t);
}

static void rsRola(lv_obj_t * r, uint32_t i)
{
    lv_roller_set_selected(r, i, LV_ANIM_OFF);
    lv_obj_send_event(r, LV_EVENT_VALUE_CHANGED, NULL);
}
static QString rsDiz(lv_obj_t * r)
{
    char t[32];
    lv_roller_get_selected_str(r, t, sizeof(t));
    return QString::fromUtf8(t);
}
static QString rsRtc(void)
{
    struct tm t = {};
    appGetDateTime(&t);
    return QString("%1-%2-%3 %4:%5").arg(t.tm_year + 1900).arg(t.tm_mon + 1).arg(t.tm_mday).arg(t.tm_hour).arg(t.tm_min);
}
static int rsSeg(void) { struct tm t = {}; appGetDateTime(&t); return t.tm_sec; }

/* ---- A TELA DE DATA E HORA NAO INVENTA CAMPO (01/12/2026) ---------------------
 * Visto no kit: com o RTC em 01/01/2000, mudar so a hora gravava 01/01/2026 e
 * apagava o "Relogio sem hora". E, com hora, mexer num campo regravava os
 * outros com o instante em que a tela abriu. */
static void runTelaDoRelogioTests()
{
    lv_obj_t * const h = generalRollerHour(),  * const m = generalRollerMin(), * const s = generalRollerSec();
    lv_obj_t * const d = generalRollerDay(),   * const me = generalRollerMonth(), * const a = generalRollerYear();
    lv_obj_t * const cinco[5] = { h, m, d, me, a };
    const uint32_t alvo[5]    = { 15u, 31u, 15u, 3u, 2u };      /* 14:30, dia 15, marco, 2027 */
    const auto idiomaAntes = hmbl.settings.general.idiom;

    alarmsInit();
    rsPoeRelogio(2000, 1, 1, 0, 5);
    loadGeneralScreen();
    bool vazios = true;
    for(int i = 0; i < 5; i++) vazios = vazios && rsDiz(cinco[i]) == "--";
    navCheck("relogio: sem hora, hora, minuto, dia, mes e ano abrem em '--'", vazios);

    rsRola(h, alvo[0]);
    alarmsTick(100);
    navCheck("relogio: sem hora, mudar so a hora nao grava data nenhuma, e o alarme fica",
             rsRtc() == "2000-1-1 0:5" && appNowEpoch() == 0u && alarmsTechActive(ALARM_TECH_CLOCK_UNSET) &&
             rsDiz(h) == "14");
    rsRola(s, 20u);
    navCheck("relogio: e o segundo tambem nao grava", rsRtc() == "2000-1-1 0:5" && rsSeg() < 15);

    for(int falta = 0; falta < 5; falta++) {
        rsPoeRelogio(2000, 1, 1, 0, 5);
        loadGeneralScreen();
        for(int i = 0; i < 5; i++) if(i != falta) rsRola(cinco[i], alvo[i]);
        /* O segundo nao completa o que falta. Com quatro escolhidos, um
         * segundo que gravasse levaria um -1 adiante; na hora, o mktime o
         * normaliza para 23h da vespera, data valida que o RTC aceita. So
         * com a hora escolhida (acima) o -1 ia num campo que o RTC recusa. */
        rsRola(s, 20u);
        const bool nada = rsRtc() == "2000-1-1 0:5" && appNowEpoch() == 0u && rsDiz(cinco[falta]) == "--";
        rsRola(cinco[falta], alvo[falta]);
        alarmsTick(100);
        static const char * const nome[5] = { "a hora", "o minuto", "o dia", "o mes", "o ano" };
        navCheck(QString("relogio: faltando so %1, nada grava; escolhido, grava os cinco e o alarme sai").arg(nome[falta]).toUtf8().constData(),
                 nada && rsRtc() == "2027-3-15 14:30" && !alarmsTechActive(ALARM_TECH_CLOCK_UNSET));
    }
    bool sairam = true;
    for(int i = 0; i < 5; i++)
        sairam = sairam && !QString::fromUtf8(lv_roller_get_options(cinco[i])).contains("--");
    navCheck("relogio: acertado, o '--' sai das cinco listas e a tela mostra o que gravou",
             sairam && rsDiz(h) == "14" && rsDiz(m) == "30" && rsDiz(d) == "15" && rsDiz(a) == "2027" &&
             lv_roller_get_selected(me) == 2u);

    /* voltar ao '--' desfaz a escolha */
    rsPoeRelogio(2000, 1, 1, 0, 5);
    loadGeneralScreen();
    rsRola(d, alvo[2]);
    rsRola(d, 0u);
    for(int i = 0; i < 5; i++) if(i != 2) rsRola(cinco[i], alvo[i]);
    navCheck("relogio: voltar o dia ao '--' desfaz a escolha dele", appNowEpoch() == 0u);

    /* Nenhum dia que o operador nao escolheu (revisao de 01/12/2026): sem ano,
     * fevereiro oferece 29; com 2026 o 29 nao existe, e o dia volta ao '--'. */
    loadGeneralScreen();
    rsRola(me, 2u);
    const uint32_t opcSemAno = lv_roller_get_option_count(d);
    rsRola(d, 29u);
    rsRola(h, alvo[0]);
    rsRola(m, alvo[1]);
    rsRola(a, 1u);
    const bool voltou = rsDiz(d) == "--" && appNowEpoch() == 0u;
    rsRola(d, 28u);
    navCheck("relogio: sem ano, fevereiro oferece 29 dias; com 2026 o 29 volta ao '--' e nada grava ate escolher outro",
             opcSemAno == 30u && voltou && rsRtc() == "2026-2-28 14:30");
    rsPoeRelogio(2000, 1, 1, 0, 5);
    loadGeneralScreen();
    rsRola(h, alvo[0]);
    rsRola(m, alvo[1]);
    rsRola(d, 31u);
    rsRola(me, 2u);                               /* a caminho de marco */
    rsRola(me, 3u);
    rsRola(a, 2u);
    navCheck("relogio: o dia 31 que passou por fevereiro nao vira 29 de marco",
             rsDiz(d) == "--" && appNowEpoch() == 0u);

    /* o relogio acertado por fora, com a tela aberta */
    rsPoeRelogio(2026, 11, 20, 14, 0);
    passaTempoDaTela(1500);
    navCheck("relogio: se a hora aparece com a tela aberta, o '--' sai", rsDiz(h) == "14" && rsDiz(a) == "2026");
    rsPoeRelogio(2000, 1, 1, 0, 5);
    passaTempoDaTela(1500);
    navCheck("relogio: e se ela se perde, o '--' volta", rsDiz(h) == "--" && rsDiz(a) == "--");
    rsRola(h, alvo[0]);
    passaTempoDaTela(1500);
    navCheck("relogio: o passo da tela nao desfaz a escolha de quem esta acertando", rsDiz(h) == "14");

    /* trocar de idioma no meio guarda o '--' e o que ja foi escolhido */
    rsPoeRelogio(2000, 1, 1, 0, 5);
    loadGeneralScreen();
    rsRola(me, 3u);
    hmbl.settings.general.idiom = ENGLISH;
    i18nRetranslateAll();
    const bool mesFica = rsDiz(me) == "March" && QString::fromUtf8(lv_roller_get_options(me)).startsWith("--\n");
    hmbl.settings.general.idiom = idiomaAntes;
    i18nRetranslateAll();
    navCheck("relogio: trocar de idioma guarda o '--' e o mes escolhido", mesFica);

    /* o RTC que nao aceita: continua sem hora, e a tela volta ao '--' */
    Rtc::failing() = true;
    loadGeneralScreen();
    for(int i = 0; i < 5; i++) rsRola(cinco[i], alvo[i]);
    const bool recusou = rsDiz(h) == "--" && rsDiz(a) == "--" && appNowEpoch() == 0u;
    Rtc::failing() = false;
    navCheck("relogio: se o RTC recusa, a tela volta ao '--' em vez de dizer que acertou", recusou);

    /* COM hora: o relogio andou com a tela aberta, e so o campo mexido muda */
    struct { lv_obj_t * r; uint32_t i; const char * quer; const char * nome; } campo[] = {
        { h,  9u,  "2026-11-20 9:6",   "a hora" },
        { m,  45u, "2026-11-20 14:45", "o minuto" },
        { d,  20u, "2026-11-21 14:6",  "o dia" },
        { me, 11u, "2026-12-20 14:6",  "o mes" },
        { a,  1u,  "2027-11-20 14:6",  "o ano" },
        { s,  30u, "2026-11-20 14:6",  "o segundo" },
    };
    for(auto & c : campo) {
        rsPoeRelogio(2026, 11, 20, 14, 0);
        loadGeneralScreen();
        rsPoeRelogio(2026, 11, 20, 14, 6);        /* seis minutos com a tela aberta */
        rsRola(c.r, c.i);
        struct tm t = {};
        appGetDateTime(&t);
        const bool seg = (c.r != s) || (t.tm_sec >= 30 && t.tm_sec <= 33);
        navCheck(QString("relogio: com hora, mudar so %1 nao regrava os outros").arg(c.nome).toUtf8().constData(),
                 rsRtc() == c.quer && seg);
        if(c.r == d)
            navCheck("relogio: e os outros seletores acompanham o relogio", rsDiz(m) == "06" && rsDiz(d) == "21");
    }
    /* Os seletores andam com o relogio: a base que se ve e a que se grava. */
    rsPoeRelogio(2026, 11, 20, 14, 59);
    loadGeneralScreen();
    rsPoeRelogio(2026, 11, 20, 15, 0);
    passaTempoDaTela(1500);
    navCheck("relogio: os seletores andam com o relogio", rsDiz(h) == "15" && rsDiz(m) == "00");
    lv_obj_add_state(d, LV_STATE_PRESSED);
    rsPoeRelogio(2026, 11, 20, 16, 1);
    passaTempoDaTela(1500);
    const bool parado = rsDiz(h) == "15";
    lv_obj_remove_state(d, LV_STATE_PRESSED);
    passaTempoDaTela(1500);
    navCheck("relogio: com o dedo num seletor, nenhum anda; solto, andam", parado && rsDiz(h) == "16");
    rsPoeRelogio(2026, 1, 31, 23, 59);
    loadGeneralScreen();
    rsPoeRelogio(2026, 2, 1, 0, 1);
    passaTempoDaTela(1500);
    navCheck("relogio: na virada do mes o dia, a lista de dias e o mes acompanham",
             rsDiz(d) == "01" && lv_roller_get_selected(me) == 1u && lv_roller_get_option_count(d) == 28u);

    /* O LVGL avisa VALUE_CHANGED mesmo sem mudanca. */
    bool intacto = true;
    for(auto & c : campo) {
        rsPoeRelogio(2026, 11, 20, 14, 0);
        loadGeneralScreen();
        rsPoeRelogio(2027, 12, 21, 15, 6);
        rsRola(c.r, lv_roller_get_selected(c.r));
        intacto = intacto && rsRtc() == "2027-12-21 15:6";
    }
    navCheck("relogio: encostar num seletor sem mudar nada nao grava", intacto);

    /* AUD-CORE-APP-036 (02/12/2026): COM hora, o RTC que recusa. Antes a tela
     * ficava com a hora pedida e o RTC seguia na dele, sem aviso. Agora os
     * seletores voltam ao que o RTC tem. O controle: o mesmo gesto, aceito,
     * mostra o que pediu (a hora 09). */
    {
        rsPoeRelogio(2026, 11, 20, 14, 0);
        loadGeneralScreen();
        Rtc::refusing() = true;
        rsRola(h, 9u);
        rsRola(a, 1u);
        const bool hFica = rsDiz(h) == "14", aFica = rsDiz(a) == "2026";
        const QString rtcRecusado = rsRtc();
        Rtc::refusing() = false;
        rsRola(h, 9u);
        const bool aceitoMostra = rsDiz(h) == "09" && rsRtc() == "2026-11-20 9:0";
        navCheck("relogio: com hora, se o RTC recusa, a hora e o ano voltam ao que o RTC tem; aceito, mostra o pedido",
                 hFica && aFica && rtcRecusado == "2026-11-20 14:0" && aceitoMostra);
    }

    loadCalHomeScreen();
    guiShowPage(NULL);
    rsPoeRelogio(2000, 1, 1, 0, 5);
    passaTempoDaTela(1500);
    rsVoltaRelogio();
    alarmsInit();
    loadCalHomeScreen();
}

static void runRelogioSemHoraTests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto     idiomaAntes    = hmbl.settings.general.idiom;
    const auto     pacienteAntes  = hmbl.patient;
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Sem hora");
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "10/03/1960");
    hmbl.patient.gender   = MALE;
    hmbl.patient.weightKg = 80;
    hmbl.patient.heightCm = 175;
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    smPasso(2);

    /* --- o controle: com o relogio do PC ha hora, idade, e nenhum alarme --- */
    alarmsTick(100);
    const uint16_t idadeComHora = patientAgeYears();
    navCheck("D-15: com o relogio certo ha hora, idade, e nenhum alarme de relogio (o controle)",
             appNowEpoch() != 0u && idadeComHora > 0u && !alarmsTechActive(ALARM_TECH_CLOCK_UNSET));

    /* --- o RTC que voltou a 01/01/2000 --- */
    rsPoeRelogio(2000, 1, 1, 0, 5);
    struct tm lido = {};
    appGetDateTime(&lido);
    navCheck("D-15: o relogio do simulador foi a 2000 (a preparacao)", lido.tm_year + 1900 == 2000);
    navCheck("R16-11: relogio em 01/01/2000 nao e hora valida", appNowEpoch() == 0u);
    navCheck("D-15: sem hora, a idade do paciente fica indisponivel, e nao a contada de 2000",
             patientAgeYears() == 0u);
    const bool topo = gcMensagem(STR_AL_CLOCK_UNSET);
    navLog << QString("      D-15: mensagem do alarme no topo: '%1'")
                  .arg(QString::fromUtf8(alarmsTopMessage() ? alarmsTopMessage() : "(nenhuma)"));
    navCheck("D-15: sem hora, acende o alarme tecnico 'Relogio sem hora', de prioridade baixa",
             topo && alarmsTechActive(ALARM_TECH_CLOCK_UNSET) && alarmsHighestTech() == ALARM_PRIO_LOW);

    /* --- o exame comecado sem hora --- */
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(80);                                  /* 40 s gravados */
    const uint32_t id = examFlowFinish();
    examHeader_t h = {};
    navCheck("D-15: o exame comecado sem hora fica com inicio 0, e nao datado de 2000",
             id != 0u && examStoreReadHeader(id, &h) && h.startEpoch == 0u);

    const int linha = itLinhaDaLista(id);
    const QString principal = (linha >= 0)
        ? QString::fromUtf8(lv_label_get_text(examListRowLabel((uint32_t)linha))) : QString();
    navLog << QString("      D-15: a linha da lista diz '%1'").arg(principal);
    navCheck("D-15: a lista diz 'sem data', e nao 00/01/1900",
             principal.startsWith(QString::fromUtf8(TXT(STR_NO_DATE))) && !principal.contains("1900"));
    QString quando;
    if(linha >= 0) {
        lv_obj_send_event(examListRow((uint32_t)linha), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
        quando = QString::fromUtf8(lv_label_get_text(examListConfirmWhen()));
        lv_obj_send_event(lv_obj_get_parent(examListConfirmNo()), LV_EVENT_CLICKED, NULL);
    }
    navCheck("D-15: a confirmacao de apagar tambem diz 'sem data'",
             quando == QString::fromUtf8(TXT(STR_NO_DATE)) && examStoreSampleCount(id) > 0u);

    loadCalResultsScreenFor(id);
    const QString quem = QString::fromUtf8(lv_label_get_text(calResultsWhoLabel()));
    navCheck("D-15: o resultado diz de quem e o exame e que ele nao tem data",
             quem.startsWith("Sem hora") && quem.endsWith(QString::fromUtf8(TXT(STR_NO_DATE))));
    navCheck("D-15: e o CSV diz que o inicio nao foi registrado",
             lauCampo(lauCsv(id), "Inicio") == "nao registrado");

    /* A busca de paciente ficou de fora do R16-11 e dizia "00/01/1900"
     * (revisao de 01/12/2026). O paciente so tem este exame, sem hora. */
    {
        const QString nomeSemHora = QString::fromUtf8(hmbl.patient.name);
        loadCalPatientsScreen();
        lv_textarea_set_text(calPatientsFilter(), hmbl.patient.name);
        lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
        const QString busca = QString::fromUtf8(lv_label_get_text(calPatientsRowLabel(0)));
        navLog << QString("      D-15: a linha da busca diz '%1'").arg(busca);
        navCheck("D-15: a busca de paciente diz 'sem data', e nao 00/01/1900",
                 busca.startsWith(nomeSemHora) && busca.endsWith(QString::fromUtf8(TXT(STR_NO_DATE))) &&
                 !busca.contains("1900"));
        lv_textarea_set_text(calPatientsFilter(), "");
        lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
    }

    /* --- acertar o relogio apaga o alarme no tique seguinte --- */
    rsVoltaRelogio();
    alarmsTick(100);
    navCheck("D-15: acertar o relogio apaga o alarme, e a idade volta",
             appNowEpoch() != 0u && !alarmsTechActive(ALARM_TECH_CLOCK_UNSET) &&
             patientAgeYears() == idadeComHora);

    /* PEN-123: o "ultimo exame" da busca de paciente e o de id mais novo. Com
     * um exame datado e, depois, um sem hora do mesmo paciente, a busca pegava
     * o maior epoch e mostrava a data do exame ANTIGO. O controle: com os dois
     * datados, a busca mostra a data do mais novo. */
    {
        char nomeAntes[sizeof(hmbl.patient.name)];
        lv_snprintf(nomeAntes, sizeof(nomeAntes), "%s", hmbl.patient.name);
        static const char * const NOME = "Pen Cento Vinte Tres";

        /* O nome entra DEPOIS de abrir o cadastro, que o reescreve com o do
         * campo: posto antes, os exames saiam com o nome do caso anterior e a
         * busca olhava outro paciente (visto na primeira rodada, 03/12). */
        auto gravaUm = [&]() -> uint32_t {
            examFlowStartSetup();
            lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", NOME);
            examFlowEnterMonitoring();
            smPasso(2);
            if(!examFlowStartRecording()) return 0u;
            smPasso(80);
            return examFlowFinish();
        };
        auto linhaDaBusca = [&]() -> QString {
            loadCalPatientsScreen();
            lv_textarea_set_text(calPatientsFilter(), NOME);
            lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
            const QString t = (patientArchiveCount() == 1u)
                ? QString::fromUtf8(lv_label_get_text(calPatientsRowLabel(0))) : QString("(%1 linhas)").arg(patientArchiveCount());
            lv_textarea_set_text(calPatientsFilter(), "");
            lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
            return t;
        };

        const uint32_t datado = gravaUm();
        rsPoeRelogio(2000, 1, 1, 0, 5);
        const uint32_t semHora = gravaUm();
        rsVoltaRelogio();
        examHeader_t h1 = {}, h2 = {};
        navCheck("PEN-123: preparacao, um exame datado e depois um sem hora do mesmo paciente",
                 datado != 0u && semHora > datado &&
                 examStoreReadHeader(datado, &h1) && h1.startEpoch != 0u &&
                 examStoreReadHeader(semHora, &h2) && h2.startEpoch == 0u);
        const QString busca = linhaDaBusca();
        navLog << QString("      PEN-123: com o ultimo sem hora, a busca diz '%1'").arg(busca);
        navCheck("PEN-123: o ultimo exame gravado sem hora faz a busca dizer 'sem data', e nao a data do exame antigo",
                 busca.startsWith(NOME) && busca.contains("2 exames") &&
                 busca.endsWith(QString::fromUtf8(TXT(STR_NO_DATE))));

        const uint32_t novo = gravaUm();
        examHeader_t h3 = {};
        struct tm tmv = {};
        const bool dataOk = novo > semHora && examStoreReadHeader(novo, &h3) && h3.startEpoch != 0u &&
                            appLocalTimeFromEpoch(h3.startEpoch, &tmv);
        const QString dia = QString::asprintf("%02d/%02d/%04d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900);
        const QString busca2 = linhaDaBusca();
        navLog << QString("      PEN-123: com um terceiro exame datado, a busca diz '%1'").arg(busca2);
        navCheck("PEN-123: com o ultimo exame datado, a busca mostra a data dele (o controle)",
                 dataOk && busca2.startsWith(NOME) && busca2.contains("3 exames") &&
                 busca2.contains(dia) && !busca2.endsWith(QString::fromUtf8(TXT(STR_NO_DATE))));

        for(uint32_t id : { datado, semHora, novo }) if(id) examStoreDelete(id);
        lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", nomeAntes);
    }

    /* --- o piso: 31/12/2025 ainda e sem hora, 01/01/2026 ja e hora --- */
    rsPoeRelogio(2025, 12, 31, 23, 50);
    const bool antesDoPiso = (appNowEpoch() == 0u);
    rsPoeRelogio(2026, 1, 1, 0, 10);
    const bool noPiso = (appNowEpoch() != 0u);
    rsVoltaRelogio();
    navCheck("D-15: 31/12/2025 ainda e sem hora, e 01/01/2026 ja e hora", antesDoPiso && noPiso);

    /* --- o seletor de ano comeca no piso --- */
    loadGeneralScreen();
    const QString anos = QString::fromUtf8(lv_roller_get_options(generalRollerYear()));
    navCheck("D-15: o seletor de ano comeca em 2026; 2024 e 2025 deixariam o aparelho sem hora",
             anos.startsWith(QString::number(APP_CLOCK_YEAR_MIN) + "\n") &&
             !anos.contains("2025") && !anos.contains("2024"));

    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    hmbl.patient = pacienteAntes;
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-09, DECISAO D-11: "ESTAVEL" NO RESULTADO SO COM 5 MIN (16/10/2026) --
 *
 * A tela de resultado dizia "estavel" de qualquer trecho com CV abaixo de 10 %,
 * ate de tres amostras (30 s), enquanto a monitoracao exige 5 min e CV ate
 * 10 %. Decidido pelo Thiago em 16/10/2026 (D-11): a regra da monitoracao, e o
 * trecho mais curto nao se diz estavel nem instavel. As amostras saem do
 * sensor simulado uma a uma, cada valor esperando a sua amostra. O padrao de
 * k amostras a 275, k a 225 e uma a 250 tem desvio de exatamente 25 sobre 250:
 * CV de 10,0 % exato, a fronteira.
 * Cada caso visto falhar com a regra desfeita (tools/controles/estavel.py).
 * ------------------------------------------------------------------------ */
static void erAmostra(uint32_t id, uint32_t n, float vo2)
{
    smPaciente(vo2);
    for(int k = 0; k < 60 && examStoreSampleCount(id) < n; k++) smPasso(1);
}

static QString erJanela(uint32_t a, uint32_t b)
{
    examResultsSetWindow(a, b);
    refreshResultsForTest();
    return QString::fromUtf8(lv_label_get_text(calResultsQualityLabel()));
}

static void runEstavelResultadoTests()
{
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    const auto     idiomaAntes    = hmbl.settings.general.idiom;
    const auto     pacienteAntes  = hmbl.patient;
    hmbl.settings.general.sampleIntervalS = 10;
    hmbl.settings.general.idiom = PORTUGUESE;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Estavel");
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();

    /* 92 amostras de 10 s: [0..30] CV 10,0 %; [31..60] constantes; [61..91] CV 20 %. */
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    const uint32_t gravando = examStoreRecordingId();
    float pedido[92];
    uint32_t n = 0;
    auto poe = [&](float v) { pedido[n] = v; erAmostra(gravando, n + 1u, v); n++; };
    poe(250.0f);
    for(int k = 0; k < 15; k++) { poe(275.0f); poe(225.0f); }
    for(int k = 0; k < 30; k++) poe(250.0f);
    poe(250.0f);
    for(int k = 0; k < 15; k++) { poe(300.0f); poe(200.0f); }
    const uint32_t id = examFlowFinish();

    bool comoPedido = (id != 0u && examStoreSampleCount(id) == 92u);
    for(uint32_t i = 0; comoPedido && i < 92u; i++) {
        examSample_t s;
        comoPedido = examStoreReadSample(id, i, &s) && s.VO2 == pedido[i] &&
                     s.invalidWhy == 0u;
    }
    navCheck("D-11: as 92 amostras sairam como pedidas, nenhuma suspeita (a preparacao)", comoPedido);

    loadCalResultsScreenFor(id);
    const QString curto  = QString::fromUtf8(TXT(STR_STEADY_SHORT));
    const QString sim    = QString::fromUtf8(TXT(STR_STEADY_YES));
    const QString nao    = QString::fromUtf8(TXT(STR_STEADY_NO));

    const QString q1 = erJanela(31, 34);
    navLog << QString("      D-11: 40 s constantes: '%1'").arg(q1);
    navCheck("R16-09: 40 s com CV 0 nao se dizem estaveis: 'trecho curto', na cor neutra",
             q1.endsWith(curto) && !q1.contains(sim) && p23Cor(calResultsQualityLabel(), COL_TEXT_SEC));

    const QString q2 = erJanela(0, 4);
    const examAverage_t * m2 = examResultsAverage();
    navCheck("D-11: e 50 s com CV de 10 % tambem nao se dizem instaveis",
             m2 && m2->cvVO2 == 10.0f && q2.endsWith(curto) && !q2.contains(nao));

    const QString q3 = erJanela(31, 60);
    navCheck("D-11: 30 amostras de 10 s, os 5 min, com CV 0 sao estaveis",
             q3.endsWith(sim) && p23Cor(calResultsQualityLabel(), COL_OK));

    const QString q4 = erJanela(0, 30);
    const examAverage_t * m4 = examResultsAverage();
    navLog << QString("      D-11: 5 min com CV 10,0 %: '%1'").arg(q4);
    navCheck("D-11: CV de exatamente 10,0 % em 5 min e estavel: ate 10 %, como na monitoracao",
             m4 && m4->samples == 31u && m4->cvVO2 == 10.0f && m4->cvVCO2 == 10.0f &&
             q4.endsWith(sim));

    const QString q5 = erJanela(61, 91);
    navCheck("D-11: CV de 20 % em 5 min e instavel (o controle)",
             q5.endsWith(nao) && p23Cor(calResultsQualityLabel(), COL_WARN));

    /* O texto mais longo, com "10,0%" nos dois CVs, cabe na tela nos tres idiomas. */
    {
        bool cabe = true;
        int32_t folga = 9999;
        const systemLang_t idiomas[3] = { PORTUGUESE, ENGLISH, SPANISH };
        for(int k = 0; k < 3; k++) {
            hmbl.settings.general.idiom = idiomas[k];
            calResultsTranslateWidgets();
            erJanela(0, 4);
            lv_obj_update_layout(lv_screen_active());
            lv_area_t a;
            lv_obj_get_coords(calResultsQualityLabel(), &a);
            const int32_t f = (800 - 24) - a.x2;
            if(f < folga) folga = f;
            if(f < 0) cabe = false;
        }
        hmbl.settings.general.idiom = PORTUGUESE;
        calResultsTranslateWidgets();
        navLog << QString("      D-11: folga do 'trecho curto' ate a margem, a menor dos tres idiomas: %1 px").arg(folga);
        navCheck("D-11: 'trecho curto' cabe na tela, nos tres idiomas", cabe);
    }

    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    hmbl.patient = pacienteAntes;
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    hmbl.settings.general.idiom = idiomaAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-18, DECISAO D-12: "RETOMAR" O EXAME ENCERRADO (16/10/2026) ---------
 *
 * O cartao "Retomar" da tela inicial levava FINISHED a READY: apagava o aviso
 * do teto de 24 h e religava alarmes fisiologicos e plausibilidade com a
 * mascara fora (D-1). Decidido pelo Thiago em 16/10/2026 (D-12): a monitoracao
 * abre no exame encerrado, e o exame novo comeca pelo botao "Novo exame" dela.
 * O toque entra pelo evento do cartao, como o dedo.
 * Cada caso visto falhar com a regra desfeita (tools/controles/retomar.py).
 * ------------------------------------------------------------------------ */
static void reRetoma(void)
{
    loadCalHomeScreen();
    lv_obj_send_event(lv_obj_get_parent(calHomeStateLabel()), LV_EVENT_CLICKED, NULL);
    smPasso(1);
}

static void runRetomarEncerradoTests()
{
    const auto modeloAntes = hmbl.settings;
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    /* O paciente tem VO2 250, e o minimo de 900 esta ligado: medindo, toca. */
    hmbl.settings.Alarms[VO2].min = 900;
    hmbl.settings.Alarms[VO2].minEnable = true;

    /* --- encerrado pelo teto de 24 h --- */
    d10Grava();
    examTimerTick(EXAM_MAX_DURATION_MS);
    smPasso(1);
    const uint32_t id1 = examFlowLastExamId();
    navCheck("D-12: o exame chega ao teto e encerra (a preparacao)",
             examFlowState() == EXAM_FINISHED && examFlowAutoFinished());
    reRetoma();
    navCheck("R16-18: retomar o exame encerrado pelo teto nao volta a 'Pronto'",
             examFlowState() == EXAM_FINISHED && visiblePageIs("calorimetro"));
    navCheck("D-12: e o aviso do teto continua no cabecalho",
             examFlowAutoFinished() && smEstado(TXT(STR_AUTO_FINISHED)));
    navCheck("D-12: com o paciente ligado para os alarmes, como depois do teto (D-10)",
             d10Fisiologico());
    navCheck("D-12: o botao da monitoracao e 'Novo exame'",
             lv_streq(lv_label_get_text(calorimeterRecordLabel()), TXT(STR_NEW_EXAM_BTN)));

    /* --- encerrado pelo operador: a mascara saiu (D-1) --- */
    d10Grava();
    const uint32_t id2 = examFlowFinish();
    smPasso(1);
    reRetoma();
    alarmsTick(100);
    navCheck("R16-18: retomar o exame encerrado pelo operador continua encerrado",
             id2 != 0u && examFlowState() == EXAM_FINISHED && !examFlowAutoFinished() &&
             visiblePageIs("calorimetro"));
    navCheck("D-12: e os alarmes fisiologicos seguem inibidos (D-1)",
             alarmsHighest() == ALARM_PRIO_NONE);
    hmbl.settings.Alarms[VO2].minEnable = false;
    smPaciente(0.0f);
    smPasso(2);
    alarmsTick(100);
    navCheck("D-12: e a plausibilidade tambem: o ar nao acende o sinal ruim",
             !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
    smPaciente(250.0f);
    smPasso(2);

    /* --- o exame novo, pelo botao: desde a decisao 3 do RT (18/11/2026) ele
     * se chama "Repetir exame" e pergunta antes; a confirmacao grava. --- */
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
    navCheck("D-12: 'Repetir exame' na monitoracao, confirmado, comeca a gravar outro exame",
             examFlowState() == EXAM_RECORDING && examStoreRecordingId() != 0u &&
             examStoreRecordingId() != id2);

    examFlowAbort();
    if(id1) examStoreDelete(id1);
    if(id2) examStoreDelete(id2);
    alarmsInit();
    hmbl.settings = modeloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-19, R16-22, R16-26 E R16-27: AS DECISOES D-16 A D-19 (16/10/2026) ---
 *
 * Quatro baixos da revisao de 15-16/10 que pediam decisao do Thiago, tomadas na
 * noite de 16/10: "+N" ao lado da mensagem do alarme mais grave (D-16); o botao
 * de gravar ignora toques no primeiro segundo depois de mudar de funcao (D-17);
 * predito so a partir de 18 anos, e percentual absurdo vira "--" (D-18); os
 * arcos GORD/CARB na fracao da energia, pelos equivalentes da tabela de Lusk
 * (D-19). Cada caso visto falhar com a regra desfeita
 * (tools/controles/grupo3a.py).
 * ------------------------------------------------------------------------ */
static void acRedesenha(void)
{
    /* O temporizador da barra e de 100 ms: adianta o relogio do LVGL e roda. */
    s_tickSalto += 150;
    lv_timer_handler();
    lv_obj_update_layout(lv_screen_active());
}

static QString acTexto(lv_obj_t * o)
{
    return QString::fromUtf8(lv_label_get_text(o));
}

/* ---- C-M4: A SINALIZACAO DE ALARME, CONFERIDA PELO QUE A BARRA DESENHA (revisao de 24/11/2026)
 *
 * A cor da faixa por prioridade, o sino com a pausa armada e a prioridade dos
 * fisiologicos nao tinham caso: trocar o vermelho da alta pelo ambar, fixar o
 * sino, ou rebaixar a FiO2 passava verde. Pelo appAlarmTaskForTest(), que e o
 * tique da barra do produto. A pausa diante de condicao nova de mesma
 * prioridade e decisao do RT e fica sem caso de proposito.
 * Controles: tools/controles/alarme-sinalizacao.py.
 * ------------------------------------------------------------------------ */
static bool sgCorDaFaixa(alarmTech_t t, lv_color_t esperada)
{
    alarmsInit();
    alarmsSetCondition(t, true);
    lv_obj_t * faixa = appStatusAlarmLabel();
    bool acesa = false, outra = false;
    for(int i = 0; i < 24; i++) {
        appAlarmTaskForTest();
        const lv_color_t c = lv_obj_get_style_text_color(faixa, LV_PART_MAIN);
        if(lv_color_eq(c, esperada))          acesa = true;
        else if(!lv_color_eq(c, COL_TEXT_TER)) outra = true;
    }
    const bool sino = lv_color_eq(lv_obj_get_style_text_color(appStatusBellIcon(), LV_PART_MAIN), esperada);
    alarmsSetCondition(t, false);
    alarmsInit();
    return acesa && !outra && sino;
}

static void runAlarmeSinalizacaoTests()
{
    const auto idiomaAntes = hmbl.settings.general.idiom;
    /* A struct inteira, e nao o vetor: `auto` de um vetor C copia so o ponteiro. */
    const auto ajustesAntes = hmbl.settings;
    hmbl.settings.general.idiom = PORTUGUESE;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    loadCalHomeScreen();

    navCheck("C-M4: alarme de prioridade alta pinta a faixa e o sino de vermelho",
             sgCorDaFaixa(ALARM_TECH_SENSOR_LINK, COL_ALARM));
    navCheck("C-M4: alarme de prioridade media pinta a faixa e o sino de ambar",
             sgCorDaFaixa(ALARM_TECH_STORAGE_FAIL, COL_WARN));
    navCheck("C-M4: alarme de prioridade baixa pinta a faixa e o sino da cor da baixa",
             sgCorDaFaixa(ALARM_TECH_LIMITS_LOST, COL_ACCENT_2));

    /* O sino: o de sempre com o som ativo, o de pausa com a pausa armada. */
    alarmsInit();
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
    appAlarmTaskForTest();
    const QString semPausa = QString::fromUtf8(lv_label_get_text(appStatusBellIcon()));
    alarmsSilence();
    appAlarmTaskForTest();
    const QString comPausa = QString::fromUtf8(lv_label_get_text(appStatusBellIcon()));
    navCheck("C-M4: com a pausa armada o sino muda para o de pausa, e sem ela e o sino de sempre",
             alarmsAudioPaused() && semPausa == QString::fromUtf8(ICON_BELL) &&
             comPausa == QString::fromUtf8(ICON_BLOCK));
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    alarmsInit();

    /* O DEDO no sino (02/12/2026). O caso acima chama alarmsSilence() direto;
     * nenhum caso passava pelo toque na barra (silenceEvent, app.cpp). Este
     * toca pelo indev, o mesmo caminho do painel: pega o callback desligado, a
     * funcao errada no callback e o sino que deixou de ser clicavel. O
     * controle: sem alarme, o mesmo toque nao arma pausa nenhuma. */
    {
        lv_obj_t * const sinoBarra = appStatusBellIcon();
        alarmsInit();
        appAlarmTaskForTest();
        (void)toqueComEscorregao(sinoBarra, 0);
        const bool semAlarmeNada = !alarmsAudioPaused() && alarmsSilenceRemainingMs() == 0u;

        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        appAlarmTaskForTest();
        const bool antesSino = !alarmsAudioPaused() &&
                               QString::fromUtf8(lv_label_get_text(sinoBarra)) == QString::fromUtf8(ICON_BELL);
        (void)toqueComEscorregao(sinoBarra, 0);
        appAlarmTaskForTest();
        const uint32_t resta = alarmsSilenceRemainingMs();
        const bool pausou = alarmsAudioPaused() && alarmsTechActive(ALARM_TECH_STORAGE_FAIL) &&
                            resta > ALARM_SILENCE_MS - 2000u && resta <= ALARM_SILENCE_MS;
        const bool telaMudou = QString::fromUtf8(lv_label_get_text(sinoBarra)) == QString::fromUtf8(ICON_BLOCK);
        navLog << QString("      sino pelo dedo: sem alarme %1, antes %2, pausa restante %3 ms, icone de pausa %4")
                      .arg(semAlarmeNada).arg(antesSino).arg(resta).arg(telaMudou);
        navCheck("sino da barra: o dedo no sino, com alarme ativo, arma a pausa de 120 s e o sino vira o de pausa; sem alarme, nada",
                 semAlarmeNada && antesSino && pausou && telaMudou);
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
        alarmsInit();
        lv_indev_reset(NULL, NULL);
    }

    /* A prioridade dos fisiologicos, com o paciente ao vivo. */
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    smLeitura.FiO2 = 18.0f;
    smLeitura.FeO2 = 14.0f;
    sensorsSetBackend(&smBackend);
    sensorsInit();
    for(int v = 0; v < (int)(sizeof(hmbl.settings.Alarms) / sizeof(hmbl.settings.Alarms[0])); v++) {
        hmbl.settings.Alarms[v].minEnable = false;
        hmbl.settings.Alarms[v].maxEnable = false;
    }
    hmbl.settings.Alarms[FiO2].min       = 21;
    hmbl.settings.Alarms[FiO2].minEnable = true;
    examFlowEnterMonitoring();
    smPasso(4);
    for(int i = 0; i < 30; i++) appAlarmTaskForTest();
    navLog << QString("      C-M4: FiO2 18 com minimo 21: prioridade %1, '%2'")
                  .arg((int)alarmsHighest())
                  .arg(QString::fromUtf8(alarmsTopMessage() ? alarmsTopMessage() : "(nenhuma)"));
    navCheck("C-M4: FiO2 abaixo do minimo e alarme de prioridade ALTA, com a mensagem da FiO2",
             alarmsHighest() == ALARM_PRIO_HIGH &&
             QString::fromUtf8(alarmsTopMessage() ? alarmsTopMessage() : "") == QString::fromUtf8(TXT(STR_AL_FIO2_LOW)));

    hmbl.settings.Alarms[FiO2].minEnable = false;
    hmbl.settings.Alarms[VO2].min        = 300;
    hmbl.settings.Alarms[VO2].minEnable  = true;
    smLeitura.FiO2 = 21.0f;
    smLeitura.FeO2 = 17.0f;
    smPasso(4);
    for(int i = 0; i < 30; i++) appAlarmTaskForTest();
    navCheck("C-M4: VO2 abaixo do minimo e alarme de prioridade MEDIA, com a mensagem do VO2",
             alarmsHighest() == ALARM_PRIO_MEDIUM &&
             QString::fromUtf8(alarmsTopMessage() ? alarmsTopMessage() : "") == QString::fromUtf8(TXT(STR_AL_VO2_LOW)));

    /* C-B3 (revisao de 24/11/2026): o maximo, o valor IGUAL ao limite e o RQ
     * em centesimos. A comparacao e estrita dos dois lados: no limite exato
     * nao alarma. hmbl.sensorData posto direto e so alarmsTick depois, sem
     * tique de sensor no meio; a leitura de agora segue valida do smPasso
     * acima. Conta-se contra a base, que pode ter alarme tecnico. */
    {
        for(int v = 0; v < (int)(sizeof(hmbl.settings.Alarms) / sizeof(hmbl.settings.Alarms[0])); v++) {
            hmbl.settings.Alarms[v].minEnable = false;
            hmbl.settings.Alarms[v].maxEnable = false;
        }
        const auto dadoAntes = hmbl.sensorData;
        for(int i = 0; i < 3; i++) alarmsTick(100);
        const uint32_t base = alarmsActiveCount();
        auto mede = [&](float vo2, float rq, float fio2) -> uint32_t {
            hmbl.sensorData      = dadoAntes;
            hmbl.sensorData.VO2  = vo2;
            hmbl.sensorData.RQ   = rq;
            hmbl.sensorData.FiO2 = fio2;
            for(int i = 0; i < 3; i++) alarmsTick(100);
            return alarmsActiveCount() - base;
        };
        auto topo = []() { return QString::fromUtf8(alarmsTopMessage() ? alarmsTopMessage() : ""); };
        const float vo2 = 250.0f, rq = 0.85f, fio2 = 21.0f;

        hmbl.settings.Alarms[VO2].max = 300;
        hmbl.settings.Alarms[VO2].maxEnable = true;
        const uint32_t vAcima = mede(301.0f, rq, fio2);
        const QString  mAcima = topo();
        const alarmPriority_t pAcima = alarmsHighest();
        const uint32_t vIgual = mede(300.0f, rq, fio2);
        navCheck("C-B3: VO2 acima do maximo alarma (media, mensagem de VO2 alto) e VO2 igual ao maximo nao",
                 vAcima == 1u && pAcima == ALARM_PRIO_MEDIUM &&
                 mAcima == QString::fromUtf8(TXT(STR_AL_VO2_HIGH)) && vIgual == 0u);
        hmbl.settings.Alarms[VO2].maxEnable = false;

        hmbl.settings.Alarms[VO2].min = 200;
        hmbl.settings.Alarms[VO2].minEnable = true;
        const uint32_t vBaixo = mede(199.0f, rq, fio2);
        const uint32_t vNoMin = mede(200.0f, rq, fio2);
        navCheck("C-B3: VO2 igual ao minimo nao alarma, e um abaixo alarma", vBaixo == 1u && vNoMin == 0u);
        hmbl.settings.Alarms[VO2].minEnable = false;

        hmbl.settings.Alarms[RQ].min = 70;
        hmbl.settings.Alarms[RQ].max = 100;
        hmbl.settings.Alarms[RQ].minEnable = true;
        hmbl.settings.Alarms[RQ].maxEnable = true;
        const uint32_t rAlto = mede(vo2, 1.01f, fio2);
        const QString  mAlto = topo();
        const uint32_t rNoMax = mede(vo2, 1.00f, fio2);
        const uint32_t rDentro = mede(vo2, 0.80f, fio2);
        const uint32_t rBaixo = mede(vo2, 0.69f, fio2);
        const QString  mBaixo = topo();
        navLog << QString("      C-B3: RQ limites 0,70 a 1,00: 1,01 -> %1, 1,00 -> %2, 0,80 -> %3, 0,69 -> %4")
                      .arg(rAlto).arg(rNoMax).arg(rDentro).arg(rBaixo);
        navCheck("C-B3: o limite do RQ e em centesimos: 1,01 e 0,69 alarmam com a mensagem certa, 1,00 e 0,80 nao",
                 rAlto == 1u && mAlto == QString::fromUtf8(TXT(STR_AL_RQ_HIGH)) &&
                 rNoMax == 0u && rDentro == 0u &&
                 rBaixo == 1u && mBaixo == QString::fromUtf8(TXT(STR_AL_RQ_LOW)));
        hmbl.settings.Alarms[RQ].minEnable = false;
        hmbl.settings.Alarms[RQ].maxEnable = false;

        hmbl.settings.Alarms[FiO2].max = 30;
        hmbl.settings.Alarms[FiO2].maxEnable = true;
        const uint32_t fAlta = mede(vo2, rq, 40.0f);
        const QString  mFAlta = topo();
        const alarmPriority_t pFAlta = alarmsHighest();
        const uint32_t fNoMax = mede(vo2, rq, 30.0f);
        navCheck("C-B3: FiO2 acima do maximo e alarme ALTO com a mensagem de FiO2 alta, e no maximo exato nao",
                 fAlta == 1u && pFAlta == ALARM_PRIO_HIGH &&
                 mFAlta == QString::fromUtf8(TXT(STR_AL_FIO2_HIGH)) && fNoMax == 0u);
        hmbl.settings.Alarms[FiO2].maxEnable = false;

        /* VCO2, REE e FR, e a prioridade do RQ (revisao de 01/12/2026): nenhum
         * caso os fazia disparar. As doze pontas, com os limites sugeridos:
         * um passo fora alarma com a prioridade e a mensagem da variavel, e o
         * limite exato nao. A FR so e vigiada no modo ventilador. */
        {
            const auto modoAntes = hmbl.monitor.testMode;
            hmbl.monitor.testMode = MODE_VENTILATOR;
            struct { sensor_t v; int16_t mn, mx; strId_t lo, hi; const char * nome; } p[] = {
                { VCO2,  80,  450, STR_AL_VCO2_LOW, STR_AL_VCO2_HIGH, "VCO2" },
                { REE,  800, 3000, STR_AL_REE_LOW,  STR_AL_REE_HIGH,  "REE"  },
                { FR,     8,   35, STR_AL_FR_LOW,   STR_AL_FR_HIGH,   "FR"   },
            };
            auto poe = [&](sensor_t v, float x) {
                hmbl.sensorData = dadoAntes;
                hmbl.sensorData.VO2 = vo2; hmbl.sensorData.RQ = rq; hmbl.sensorData.FiO2 = fio2;
                hmbl.sensorData.VCO2 = 212.0f; hmbl.sensorData.REE = 1756.0f; hmbl.sensorData.FR = 16;
                if(v == VCO2) hmbl.sensorData.VCO2 = x;
                if(v == REE)  hmbl.sensorData.REE  = x;
                if(v == FR)   hmbl.sensorData.FR   = (decltype(hmbl.sensorData.FR))x;
                for(int i = 0; i < 3; i++) alarmsTick(100);
                return alarmsActiveCount() - base;
            };
            for(auto & c : p) {
                hmbl.settings.Alarms[c.v].min = c.mn;
                hmbl.settings.Alarms[c.v].max = c.mx;
                hmbl.settings.Alarms[c.v].minEnable = true;
                hmbl.settings.Alarms[c.v].maxEnable = true;
                const uint32_t nAlto = poe(c.v, (float)c.mx + 1.0f);
                const QString  mAl = topo();
                const alarmPriority_t pAl = alarmsHighest();
                const uint32_t nNoMax = poe(c.v, (float)c.mx);
                const uint32_t nNoMin = poe(c.v, (float)c.mn);
                const uint32_t nBaixo = poe(c.v, (float)c.mn - 1.0f);
                const QString  mBx = topo();
                const alarmPriority_t pBx = alarmsHighest();
                navLog << QString("      C-B3: %1 %2..%3: acima %4 '%5', max %6, min %7, abaixo %8 '%9'")
                              .arg(c.nome).arg(c.mn).arg(c.mx).arg(nAlto).arg(mAl).arg(nNoMax).arg(nNoMin).arg(nBaixo).arg(mBx);
                navCheck(QString("C-B3: %1 acima do maximo e abaixo do minimo alarma (media, mensagem de %1), e nos limites exatos nao")
                             .arg(c.nome).toUtf8().constData(),
                         nAlto == 1u && pAl == ALARM_PRIO_MEDIUM && mAl == QString::fromUtf8(TXT(c.hi)) &&
                         nNoMax == 0u && nNoMin == 0u &&
                         nBaixo == 1u && pBx == ALARM_PRIO_MEDIUM && mBx == QString::fromUtf8(TXT(c.lo)));
                hmbl.settings.Alarms[c.v].minEnable = false;
                hmbl.settings.Alarms[c.v].maxEnable = false;
            }
            hmbl.monitor.testMode = MODE_SPONTANEOUS;
            hmbl.settings.Alarms[FR].max = 35;
            hmbl.settings.Alarms[FR].maxEnable = true;
            const uint32_t frEsp = poe(FR, 40.0f);
            hmbl.settings.Alarms[FR].maxEnable = false;
            hmbl.monitor.testMode = modoAntes;
            navCheck("C-B3: fora do modo ventilador a FR nao e vigiada", frEsp == 0u);

            hmbl.settings.Alarms[RQ].max = 100;
            hmbl.settings.Alarms[RQ].maxEnable = true;
            hmbl.sensorData = dadoAntes;
            hmbl.sensorData.VO2 = vo2; hmbl.sensorData.FiO2 = fio2; hmbl.sensorData.RQ = 1.01f;
            for(int i = 0; i < 3; i++) alarmsTick(100);
            navCheck("C-B3: o alarme do RQ e de prioridade media", alarmsHighest() == ALARM_PRIO_MEDIUM);
            hmbl.settings.Alarms[RQ].maxEnable = false;
        }
        hmbl.sensorData = dadoAntes;
    }

    memcpy(hmbl.settings.Alarms, ajustesAntes.Alarms, sizeof(hmbl.settings.Alarms));
    examFlowAbort();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    hmbl.settings.general.idiom = idiomaAntes;
    appAlarmTaskForTest();
    loadCalHomeScreen();
}

static void runAlarmeContagemTests()
{
    const auto idiomaAntes = hmbl.settings.general.idiom;
    hmbl.settings.general.idiom = PORTUGUESE;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    loadCalHomeScreen();
    lv_obj_t * faixa = appStatusAlarmLabel();
    lv_obj_t * mais  = appStatusAlarmMoreLabel();
    lv_obj_t * sino  = appStatusBellIcon();
    lv_area_t af, am, as;

    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
    acRedesenha();
    navCheck("D-16: com um alarme so, a faixa mostra a mensagem e nenhum '+N' (o controle)",
             alarmsActiveCount() == 1u &&
             acTexto(faixa) == QString::fromUtf8(TXT(STR_AL_STORAGE_FAIL)) &&
             lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN));

    /* Sem "+N" a faixa e a de sempre: uma linha, na largura do texto inteiro. */
    const lv_font_t * fonteFaixa = lv_obj_get_style_text_font(faixa, LV_PART_MAIN);
    const int32_t     linhaFaixa = lv_font_get_line_height(fonteFaixa);
    lv_point_t tamTexto;
    lv_text_get_size(&tamTexto, TXT(STR_AL_STORAGE_FAIL), fonteFaixa, 0, 0, LV_COORD_MAX,
                     LV_TEXT_FLAG_NONE);
    lv_obj_get_coords(faixa, &af);
    navLog << QString("      D-16: um alarme so: faixa %1-%2 x %3-%4, texto de %5 px, linha de %6 px")
                  .arg(af.x1).arg(af.x2).arg(af.y1).arg(af.y2).arg(tamTexto.x).arg(linhaFaixa);
    navCheck("D-16: sem outras, a faixa e a de sempre: uma linha, na largura do texto inteiro",
             af.y1 >= 0 && (af.y2 - af.y1 + 1) <= linhaFaixa + 2 && (af.x2 - af.x1 + 1) == tamTexto.x);

    /* tres ativos: armazenamento (media), limites perdidos e ajustes (baixas) */
    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);
    alarmsReportConfigSave(ALARM_CFG_SETTINGS, true);
    acRedesenha();
    lv_obj_get_coords(faixa, &af);
    lv_obj_get_coords(mais, &am);
    lv_obj_get_coords(sino, &as);
    navLog << QString("      D-16: faixa %1-%2, '+N' %3-%4, sino em %5")
                  .arg(af.x1).arg(af.x2).arg(am.x1).arg(am.x2).arg(as.x1);
    navCheck("R16-19: com tres ativos, a faixa mostra o mais grave e '+2' ao lado",
             alarmsActiveCount() == 3u && faixaMostra(faixa, TXT(STR_AL_STORAGE_FAIL)) &&
             !lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN) && acTexto(mais) == "+2");
    navCheck("D-16: o '+2' vem logo depois da mensagem e antes do sino",
             am.x1 > af.x2 && am.x1 - af.x2 <= 16 && am.x2 < as.x1);
    /* Com a altura livre o LVGL 9 quebrava a faixa em duas linhas, por cima da
     * borda da barra (16/10/2026): reticencias pedem a altura de uma linha. */
    navCheck("D-16: com '+N' a faixa fica em uma linha, dentro da barra",
             af.y1 >= 0 && (af.y2 - af.y1 + 1) <= linhaFaixa + 2);

    /* No empate vence a primeira da tabela, como antes; o "+N" conta a outra. */
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    acRedesenha();
    navCheck("D-16: no empate segue a primeira da tabela, e o '+1' conta a outra",
             faixaMostra(faixa, TXT(STR_AL_LIMITS_LOST)) && acTexto(mais) == "+1");

    /* A mensagem mais longa e a de limites perdidos. Nos tres idiomas o '+1'
     * fica antes do sino: e a mensagem que perde letras, nunca a contagem. */
    {
        bool cabe = true;
        int32_t folga = 9999;
        const systemLang_t idiomas[3] = { PORTUGUESE, ENGLISH, SPANISH };
        for(int k = 0; k < 3; k++) {
            hmbl.settings.general.idiom = idiomas[k];
            acRedesenha();
            lv_obj_get_coords(faixa, &af);
            lv_obj_get_coords(mais, &am);
            lv_obj_get_coords(sino, &as);
            navLog << QString("      D-16: idioma %1: faixa %2-%3, '+1' %4-%5, sino em %6")
                          .arg(k).arg(af.x1).arg(af.x2).arg(am.x1).arg(am.x2).arg(as.x1);
            const int32_t f = as.x1 - am.x2;
            if(f < folga) folga = f;
            if(f < 4 || lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN) || acTexto(mais) != "+1")
                cabe = false;
        }
        hmbl.settings.general.idiom = PORTUGUESE;
        navLog << QString("      D-16: folga do '+1' ate o sino, a menor dos tres idiomas: %1 px").arg(folga);
        navCheck("D-16: com a mensagem mais longa, o '+1' fica antes do sino, nos tres idiomas", cabe);
    }

    /* Todos apagam e voltam os mesmos dois: o "+1" tem de voltar. O leiaute do
     * "+N" so e refeito quando a mensagem ou a contagem mudam, e a faixa vazia
     * tem de esquecer o que mostrava.
     *
     * O redesenho em portugues ANTES de apagar e o que faz o caso valer: o laco
     * acima termina em espanhol, e sem ele a volta trocaria o ponteiro da
     * mensagem, e o leiaute se refaria pela troca de idioma, esquecendo ou nao
     * (o A4 do grupo3a.py passou verde assim, 17/10/2026). */
    acRedesenha();
    const bool comMais = !lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN) && acTexto(mais) == "+1";
    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);
    alarmsReportConfigSave(ALARM_CFG_SETTINGS, false);
    acRedesenha();
    const bool apagou = lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN) && lv_obj_has_flag(faixa, LV_OBJ_FLAG_HIDDEN);
    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);
    alarmsReportConfigSave(ALARM_CFG_SETTINGS, true);
    acRedesenha();
    navCheck("D-16: depois de apagar tudo, os mesmos dois de volta mostram o '+1' de novo",
             comMais && apagou && !lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN) && acTexto(mais) == "+1");

    alarmsReportConfigSave(ALARM_CFG_SETTINGS, false);
    acRedesenha();
    navCheck("D-16: voltando a um alarme so, o '+N' some",
             alarmsActiveCount() == 1u && lv_obj_has_flag(mais, LV_OBJ_FLAG_HIDDEN));

    alarmsInit();
    acRedesenha();
    hmbl.settings.general.idiom = idiomaAntes;
    loadCalHomeScreen();
}

static void runToqueDuploTests()
{
    const auto modeloAntes = hmbl.settings;
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    d10Grava();                                   /* gravando, na monitoracao */
    const uint32_t id0 = examFlowFinish();
    loadCalorimeterScreen();                      /* o botao visto em "Novo exame" */
    smPasso(1);

    /* --- abrir a tela nao trava: o primeiro toque vale na hora --- */
    examFlowAbort();
    examFlowEnterMonitoring();
    smPasso(2);
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("D-17: abrir a tela nao trava o botao: o primeiro toque comeca a gravar",
             examFlowState() == EXAM_RECORDING);

    /* --- o segundo toque do duplo cai na funcao nova --- */
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("R16-22: o segundo toque de um duplo nao encerra o exame que acabou de comecar",
             examFlowState() == EXAM_RECORDING && visiblePageIs("calorimetro"));
    smPasso(40);                                  /* 20 s gravados */
    s_tickSalto += 1100;
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    const uint32_t id1 = examFlowLastExamId();
    navCheck("D-17: passado um segundo, o toque encerra e leva ao resultado",
             examFlowState() == EXAM_FINISHED && visiblePageIs("resultado") && id1 != 0u);

    /* --- vindo do encerrado: o duplo nao grava um exame vazio --- */
    reRetoma();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);   /* decisao 3: confirma */
    const uint32_t gravando = examStoreRecordingId();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("R16-22: vindo do encerrado, o duplo toque nao grava um exame vazio",
             examFlowState() == EXAM_RECORDING && gravando != 0u &&
             examStoreRecordingId() == gravando && examFlowLastExamId() == id1);

    examFlowAbort();
    if(id0) examStoreDelete(id0);
    if(id1) examStoreDelete(id1);
    alarmsInit();
    hmbl.settings = modeloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

static void runPreditoAdultoTests()
{
    const predictedEq_t equacaoAntes  = predictedSelected();
    const auto          pacienteAntes = hmbl.patient;
    const auto          modeloAntes   = hmbl.settings;
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;

    /* --- as seis equacoes, pela idade --- */
    predictedSubject_t s;
    s.weightKg = 30;
    s.heightCm = 140;
    s.gender   = (uint8_t)MALE;
    const predictedEq_t eqs[6] = { PRED_HARRIS_BENEDICT, PRED_ESPEN, PRED_MIFFLIN,
                                   PRED_OWEN, PRED_SCHOFIELD, PRED_WHO };
    bool onze = true, dezessete = true, dezoito = true;
    for(int k = 0; k < 6; k++) {
        predictedSelect(eqs[k]);
        s.ageYears = 11; if(predictedREEFor(&s) != 0.0f)     onze      = false;
        s.ageYears = 17; if(predictedREEFor(&s) != 0.0f)     dezessete = false;
        s.ageYears = 18; if(!(predictedREEFor(&s) > 0.0f))   dezoito   = false;
    }
    navCheck("R16-26: crianca de 11 anos nao tem predito, em nenhuma das seis equacoes", onze);
    navCheck("D-18: 17 anos tambem nao; 18 anos tem, nas seis", dezessete && dezoito);

    s.ageYears = 0;                               /* idade desconhecida */
    predictedSelect(PRED_ESPEN);
    const bool espen = predictedREEFor(&s) > 0.0f;
    predictedSelect(PRED_OWEN);
    const bool owen = predictedREEFor(&s) > 0.0f;
    predictedSelect(PRED_HARRIS_BENEDICT);
    const bool hb = predictedREEFor(&s) == 0.0f;
    navCheck("D-18: com a idade desconhecida, ESPEN e Owen seguem calculando, e Harris-Benedict pede a idade",
             espen && owen && hb);

    navCheck("D-18: o percentual so sai entre 0 e 999 %",
             predictedPercent(1500.0f, 1500.0f) == 100 && predictedPercent(9990.0f, 1000.0f) == 999 &&
             predictedPercent(9996.0f, 1000.0f) == -1 && predictedPercent(1500.0f, 0.25f) == -1 &&
             predictedPercent(1500.0f, 0.0f) == -1 && predictedPercent(NAN, 1500.0f) == -1);

    /* --- na tela: o adulto de cadastro absurdo --- */
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    /* 30 anos hoje, para nao depender do calendario: com 1 kg e 33 cm o Mifflin
     * da 71 kcal/d, positivo e absurdo. Com mais de 44 anos ele ficaria
     * negativo, e a tela diria "predito indisponivel" por outro motivo. */
    struct tm hoje = {};
    appGetDateTime(&hoje);
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Predito");
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "%02d/%02d/%04d",
                hoje.tm_mday, hoje.tm_mon + 1, hoje.tm_year + 1900 - 30);
    hmbl.patient.gender   = MALE;
    hmbl.patient.weightKg = 1;
    hmbl.patient.heightCm = 33;
    predictedSelect(PRED_MIFFLIN);
    examFlowEnterMonitoring();
    smPasso(4);
    const QString absurdo = acTexto(calorimeterREEPredLabel());
    navLog << QString("      D-18: 1 kg e 33 cm, Mifflin %1 kcal/d: '%2'")
                  .arg(predictedREE(), 0, 'f', 1).arg(absurdo);
    navCheck("R16-26: adulto com cadastro absurdo nao mostra '800000 %' na monitoracao, e sim '--'",
             predictedREE() > 0.0f && absurdo.startsWith("--%") && !absurdo.contains("000"));

    /* e no resultado de um exame com esse cadastro */
    examFlowStartRecording();
    smPasso(80);
    const uint32_t id = examFlowFinish();
    loadCalResultsScreenFor(id);
    navCheck("D-18: e o resultado do exame tambem diz '--'",
             id != 0u && acTexto(calResultsPredLabel()).startsWith("--%"));

    /* --- a crianca: faz 11 anos hoje, para nao depender do calendario --- */
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "%02d/%02d/%04d",
                hoje.tm_mday, hoje.tm_mon + 1, hoje.tm_year + 1900 - 11);
    hmbl.patient.weightKg = 35;
    hmbl.patient.heightCm = 140;
    examFlowAbort();
    examFlowEnterMonitoring();
    smPasso(4);
    navCheck("D-18: na monitoracao, a crianca de 11 anos tem 'predito indisponivel'",
             patientAgeYears() == 11u &&
             acTexto(calorimeterREEPredLabel()) == QString::fromUtf8(TXT(STR_PRED_NA)));

    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    predictedSelect(equacaoAntes);
    hmbl.patient  = pacienteAntes;
    hmbl.settings = modeloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* O texto do arco de carboidrato com o RQ pedido (VO2 250). */
static QString d19Carb(float rq)
{
    smPaciente(250.0f);
    smLeitura.VCO2 = 250.0f * rq;
    smPasso(2);
    return acTexto(calorimeterSubstrateLabel(1));
}

static void runSubstratosEnergiaTests()
{
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    smPasso(2);

    const QString c85 = d19Carb(0.85f);
    const QString g85 = acTexto(calorimeterSubstrateLabel(0));
    const QString c80 = d19Carb(0.80f);
    const QString c90 = d19Carb(0.90f);
    const QString c95 = d19Carb(0.95f);
    navLog << QString("      D-19: CARB com RQ 0,80 / 0,85 / 0,90 / 0,95: %1 / %2 / %3 / %4 (GORD %5 em 0,85)")
                  .arg(c80, c85, c90, c95, g85);
    navCheck("R16-27: RQ 0,85 da 51 % de carboidrato na energia (Lusk: 50,7), e nao os 49 % da reta",
             c85 == "51%" && g85 == "49%");
    navCheck("D-19: RQ 0,80, 0,90 e 0,95 batem com a tabela de Lusk (33,4, 67,5 e 84,0 %)",
             c80 == "33%" && c90 == "68%" && c95 == "84%");
    navCheck("D-19: nos extremos, gordura pura e carboidrato puro",
             d19Carb(0.707f) == "0%" && d19Carb(1.0f) == "100%");

    examFlowAbort();
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- D-20: A PROTEINA PELO NITROGENIO URINARIO (27/10/2026) -----------------
 *
 * O arco PROT voltou por decisao do Thiago (D-20): o operador digita o
 * nitrogenio urinario de 24 h tocando no arco, e a proteina sai do VO2 e do
 * VCO2 antes da divisao entre gordura e carboidrato (5,92 L de O2 e 4,75 L de
 * CO2 por grama de N). Sem o nitrogenio, o PROT fica "--" e o resto e a D-19,
 * ponto por ponto. O valor vai no cabecalho do exame (formato v3, 108 bytes),
 * sai no resultado e no CSV, e pode ser digitado depois, no resultado de um
 * exame encerrado; exame v1 ou v2 le "nao informado" e nao o guarda.
 * Os numeros esperados foram calculados FORA do firmware, em Python, com as
 * mesmas constantes, e nenhum fica a menos de 0,08 ponto do arredondamento.
 * Cada caso visto falhar com a regra desfeita (tools/controles/proteina.py).
 * ------------------------------------------------------------------------ */

/* b1Prepara mora com os baixos tecnicos, logo abaixo. */
static void b1Prepara(void);

/* Os tres arcos de substrato da monitoracao, "GORD/CARB/PROT". */
static QString d20Arcos(void)
{
    return acTexto(calorimeterSubstrateLabel(0)) + "/" +
           acTexto(calorimeterSubstrateLabel(1)) + "/" +
           acTexto(calorimeterSubstrateLabel(2));
}

/* COM O PAINEL FECHADO, os auxiliares nao tocam em objeto nenhum. Uma
 * sabotagem que fecha o painel antes da hora fazia o caso seguinte escrever
 * num campo que nao existe mais, e a bateria caia antes de gravar o registro:
 * o controle saia "sem registro" em vez de "pego" (N24 e N26, 28/10/2026).
 * Com o painel aberto, fazem o mesmo de antes. */
static QString d20Campo(void)
{
    if(!nitroPanelIsOpen()) return QString("<painel fechado>");
    return QString::fromUtf8(lv_textarea_get_text(nitroPanelTextarea()));
}

static bool d20Desligado(lv_obj_t * o) { return o != NULL && lv_obj_has_state(o, LV_STATE_DISABLED); }
static bool d20Ligado(lv_obj_t * o)    { return o != NULL && !lv_obj_has_state(o, LV_STATE_DISABLED); }
static bool d20MsgEm(lv_color_t cor)
{
    return nitroPanelMessageLabel() != NULL && p23Cor(nitroPanelMessageLabel(), cor);
}

/* Escreve no campo do painel aberto (se `txt`) e aperta o botao. O painel se
 * apaga no proximo lv_timer_handler (lv_obj_delete_async); sem ele, o veu
 * ainda estaria por cima e pegaria o toque seguinte. */
static void d20Aperta(const char * txt, lv_obj_t * botao)
{
    if(nitroPanelIsOpen() && botao) {
        if(txt) lv_textarea_set_text(nitroPanelTextarea(), txt);
        lv_obj_send_event(botao, LV_EVENT_CLICKED, NULL);
    }
    lv_timer_handler();
}

/* A caixa do painel inteira acima do teclado, dentro da pagina. */
static bool d20CaixaAcimaDoTeclado(void)
{
    if(!nitroPanelIsOpen() || !nitroPanelKeyboard()) return false;
    lv_obj_update_layout(lv_screen_active());
    lv_area_t cx, kx;
    lv_obj_get_coords(lv_obj_get_parent(nitroPanelTextarea()), &cx);
    lv_obj_get_coords(nitroPanelKeyboard(), &kx);
    return cx.y1 >= SCR_Y0 && cx.y2 < kx.y1 && kx.y2 <= SCR_Y0 + SCR_H;
}

/* O cabecalho como esta no ARQUIVO, sem passar pelo examStore: os 108 bytes
 * da v3, e se o crc dos 104 primeiros confere. */
static bool d20CabecalhoCru(uint32_t id, examHeader_t * h, bool * crcOk)
{
    QFile f(examStoreSimPath(id));
    if(!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray b = f.read(EXAM_HEADER_BYTES_V3);
    f.close();
    if(b.size() != (int)EXAM_HEADER_BYTES_V3) return false;
    memcpy(h, b.constData(), sizeof(*h));
    uint32_t crc;
    memcpy(&crc, b.constData() + EXAM_HEADER_BYTES_V3 - 4u, sizeof(crc));
    *crcOk = (crc == crc32(b.constData(), EXAM_HEADER_BYTES_V3 - 4u));
    return true;
}

static int32_t d20Largura(const char * txt, const lv_font_t * fonte)
{
    lv_point_t p;
    lv_text_get_size(&p, txt, fonte, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return p.x;
}

static QString d20Linha(const char * l)
{
    return QString::fromUtf8(l);
}

static void runProteinaTests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    const examType_t tipoAntes = hmbl.monitor.examType;
    b1Prepara();
    hmbl.monitor.urineN_dg = 0;
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Proteina");

    /* --- a conta, sem a tela --- */
    {
        /* A D-19 copiada aqui, operacao por operacao: sem o nitrogenio, nada
         * pode ter mudado. */
        bool igual = true;
        for(int k = 0; k <= 80; k++) {
            const float rq    = 0.65f + 0.005f * (float)k;
            const float r     = rq < 0.707f ? 0.707f : (rq > 1.0f ? 1.0f : rq);
            const float o2Cho = (r - 0.707f) / (1.0f - 0.707f);
            const float eCho  = o2Cho * 5.047f;
            const float eFat  = (1.0f - o2Cho) * 4.686f;
            const int   cho   = (int)((eCho / (eCho + eFat)) * 100.0f + 0.5f);
            const substrates_t c = substratesCompute(rq, 250.0f, 250.0f * rq, 0u);
            if(!c.ok || c.hasProt || c.cho != cho || c.fat != 100 - cho) igual = false;
        }
        navCheck("D-20: sem o nitrogenio, a composicao e a da D-19 em todo RQ de 0,650 a 1,050, e sem PROT", igual);
    }
    const substrates_t n12 = substratesCompute(0.85f, 250.0f, 212.5f, 120u);
    const substrates_t n85 = substratesCompute(0.85f, 250.0f, 212.5f, 85u);
    navLog << QString("      D-20: VO2 250, RQ 0,85: N 12 -> %1/%2/%3, N 8,5 -> %4/%5/%6")
                  .arg(n12.fat).arg(n12.cho).arg(n12.prot).arg(n85.fat).arg(n85.cho).arg(n85.prot);
    navCheck("D-20: VO2 250, RQ 0,85 e N 12 g/24 h dao GORD 37, CARB 45 e PROT 18 % (conta de fora: 18,44 % de proteina)",
             n12.ok && n12.hasProt && n12.fat == 37 && n12.cho == 45 && n12.prot == 18);
    navCheck("D-20: com N 8,5 g/24 h, 41, 46 e 13 %; e os tres somam 100 nos dois",
             n85.ok && n85.hasProt && n85.fat == 41 && n85.cho == 46 && n85.prot == 13 &&
             n12.fat + n12.cho + n12.prot == 100 && n85.fat + n85.cho + n85.prot == 100);
    {
        /* VO2 100 sao 144 L de O2 por dia, e 25 g de N gastariam 148. */
        const substrates_t alto = substratesCompute(0.85f, 100.0f, 85.0f, 250u);
        const substrates_t zero = substratesCompute(0.0f, 0.0f, 0.0f, 120u);
        const substrates_t nan1 = substratesCompute(NAN, NAN, NAN, 120u);
        navCheck("D-20: nitrogenio que nao cabe no O2 consumido (25 g com VO2 100) nao da composicao, e nao uma negativa",
                 !alto.ok);
        navCheck("D-20: sem VO2 mensuravel, ou com NaN, tambem nao", !zero.ok && !nan1.ok);
    }

    /* --- a digitacao --- */
    {
        uint16_t dg = 0;
        const bool aceita =
            nitroParse("12,5", &dg) && dg == 125u &&
            nitroParse("12.5", &dg) && dg == 125u &&
            nitroParse("0,5", &dg)  && dg == 5u   &&
            nitroParse("60", &dg)   && dg == 600u &&
            nitroParse("8", &dg)    && dg == 80u;
        dg = 77u;
        const bool recusa =
            !nitroParse("", &dg)     && !nitroParse(",", &dg)     && !nitroParse("0,4", &dg) &&
            !nitroParse("60,1", &dg) && !nitroParse("12,55", &dg) && !nitroParse("1,2,3", &dg) &&
            !nitroParse("12a", &dg)  && !nitroParse("1000", &dg)  && !nitroParse("-5", &dg) &&
            !nitroParse("0", &dg)    && dg == 77u;
        char b1[12], b2[12];
        nitroFormat(125u, b1, sizeof(b1));
        nitroFormat(5u, b2, sizeof(b2));
        navCheck("D-20: a digitacao aceita virgula ou ponto e uma casa, de 0,5 a 60 g/24 h", aceita);
        navCheck("D-20: e recusa vazio, letra, sinal, duas casas, duas virgulas e fora da faixa, sem mexer no valor", recusa);
        navCheck("D-20: o valor volta com virgula: 12,5 e 0,5", QString(b1) == "12,5" && QString(b2) == "0,5");
    }

    /* --- na monitoracao, em Pronto --- */
    examFlowEnterMonitoring();
    smPaciente(250.0f);
    smLeitura.VCO2 = 212.5f;
    smPasso(2);
    navLog << QString("      D-20: arcos sem o nitrogenio: %1").arg(d20Arcos());
    navCheck("D-20: sem o nitrogenio, os arcos sao os da D-19 e o PROT mostra \"--\" na cor neutra",
             d20Arcos() == "49%/51%/--" && p23Cor(calorimeterSubstrateLabel(2), COL_TEXT_SEC));
    {
        lv_obj_update_layout(lv_screen_active());
        lv_area_t a, v;
        lv_obj_get_coords(calorimeterSubstrateArc(2), &a);
        lv_obj_get_coords(calorimeterSubstrateLabel(2), &v);
        lv_point_t pArco  = { (a.x1 + a.x2) / 2, a.y1 + 6 };
        lv_point_t pValor = { (v.x1 + v.x2) / 2, (v.y1 + v.y2) / 2 };
        navCheck("D-20: o toque no arco e no numero do PROT chega a celula, e nao para no arco",
                 lv_indev_search_obj(lv_screen_active(), &pArco)  == calorimeterProtCell() &&
                 lv_indev_search_obj(lv_screen_active(), &pValor) == calorimeterProtCell());
    }
    toqueComEscorregao(calorimeterProtCell(), 0);
    navCheck("D-20: o toque de verdade no arco PROT abre o painel do nitrogenio, vazio, com a faixa e sem Remover",
             nitroPanelIsOpen() && d20Campo().isEmpty() &&
             d20Desligado(nitroPanelRemoveButton()) &&
             d20Linha(nitroPanelMessage()) == d20Linha(TXT(STR_UREN_RANGE)) &&
             !d20MsgEm(COL_ALARM));
    navCheck("D-20: na monitoracao, a caixa do painel fica inteira acima do teclado",
             d20CaixaAcimaDoTeclado());
    d20Aperta("70", nitroPanelSaveButton());
    navCheck("D-20: 70 g/24 h nao grava: o painel fica aberto, com o numero digitado e a faixa em vermelho",
             nitroPanelIsOpen() && d20Campo() == "70" && hmbl.monitor.urineN_dg == 0u &&
             d20MsgEm(COL_ALARM));
    d20Aperta("12", nitroPanelSaveButton());
    navLog << QString("      D-20: arcos com 12 g/24 h: %1").arg(d20Arcos());
    navCheck("D-20: 12 g/24 h grava, fecha o painel e os arcos mudam na hora: GORD 37, CARB 45 e PROT 18 %",
             !nitroPanelIsOpen() && hmbl.monitor.urineN_dg == 120u && d20Arcos() == "37%/45%/18%" &&
             p23Cor(calorimeterSubstrateLabel(2), COL_TEXT));
    smPasso(2);
    navCheck("D-20: e continuam assim no tique seguinte, com a medida nova", d20Arcos() == "37%/45%/18%");

    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    const QString campo12 = d20Campo();
    const bool removivel = d20Ligado(nitroPanelRemoveButton());
    d20Aperta(NULL, nitroPanelRemoveButton());
    navCheck("D-20: reaberto, o painel traz 12,0; Remover apaga, e o PROT volta a \"--\"",
             campo12 == "12,0" && removivel && !nitroPanelIsOpen() &&
             hmbl.monitor.urineN_dg == 0u && d20Arcos() == "49%/51%/--");

    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    d20Aperta("30", nitroPanelCancelButton());
    navCheck("D-20: Cancelar fecha sem gravar o que foi digitado",
             !nitroPanelIsOpen() && hmbl.monitor.urineN_dg == 0u);

    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    if(nitroPanelIsOpen()) {
        lv_textarea_set_text(nitroPanelTextarea(), "8,5");
        lv_obj_send_event(nitroPanelKeyboard(), LV_EVENT_READY, NULL);
    }
    lv_timer_handler();
    navCheck("D-20: o OK do teclado grava como o Salvar: 8,5 g/24 h, PROT 13 %",
             !nitroPanelIsOpen() && hmbl.monitor.urineN_dg == 85u && d20Arcos() == "41%/46%/13%");

    /* --- o digitado em Pronto vai para o exame que comeca --- */
    navCheck("D-20: comecar a gravar", examFlowStartRecording());
    const uint32_t id1 = examStoreRecordingId();
    examHeader_t cru;
    bool crcOk = false;
    bool leu = d20CabecalhoCru(id1, &cru, &crcOk);
    navLog << QString("      D-20: cabecalho novo: versao %1, %2 bytes, N %3 dg, crc %4")
                  .arg(EXAM_VERSION_OF(cru.formatVersion)).arg(cru.headerSize).arg(cru.urineN_dg)
                  .arg(crcOk ? "confere" : "NAO confere");
    navCheck("D-20: o cabecalho novo e v3, de 108 bytes, com o crc nos quatro ultimos",
             leu && crcOk && EXAM_VERSION_OF(cru.formatVersion) == 3u &&
             cru.headerSize == EXAM_HEADER_BYTES_V3);
    navCheck("D-20: o nitrogenio digitado em Pronto foi para o cabecalho do exame que comecou",
             leu && cru.urineN_dg == 85u);

    smPasso(20);
    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    d20Aperta("10", nitroPanelSaveButton());
    leu = d20CabecalhoCru(id1, &cru, &crcOk);
    navCheck("D-20: digitado durante a gravacao, vai ao arquivo na hora, sem esperar o flush, e o exame segue aberto",
             leu && crcOk && cru.urineN_dg == 100u && (cru.formatVersion & EXAM_VERSION_OPEN) != 0u &&
             examStoreRecordingId() == id1);

    /* Com o armazenamento recusando, nao grava em lugar nenhum: o painel fica
     * aberto dizendo que falhou, e nem a RAM do exame guarda o numero, que
     * iria para o arquivo no flush seguinte sem a tela saber (o fechamento,
     * logo abaixo, tem de sair com os 10 g, e nao com 20). */
    examStoreSimFailWrites(true);
    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    d20Aperta("20", nitroPanelSaveButton());
    const bool falhaGravando = nitroPanelIsOpen() &&
        d20Linha(nitroPanelMessage()) == d20Linha(TXT(STR_UREN_FAIL)) &&
        d20MsgEm(COL_ALARM);
    d20Aperta(NULL, nitroPanelCancelButton());
    examStoreSimFailWrites(false);
    navCheck("D-20: com o armazenamento recusando, o painel fica aberto dizendo que nao gravou, e os arcos seguem no valor de antes",
             falhaGravando && hmbl.monitor.urineN_dg == 100u && d20Arcos() == "39%/46%/15%");

    smPasso(6u * 120u);
    const uint32_t fim1 = examFlowFinish();
    examHeader_t h;
    navCheck("D-20: o exame encerra com o nitrogenio no cabecalho",
             fim1 == id1 && examStoreReadHeader(id1, &h) && h.urineN_dg == 100u);

    /* Encerrado, a monitoracao ainda mostra o exame (D-12), e o toque no arco
     * grava no arquivo dele. */
    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    const QString campoFim = d20Campo();
    const bool podeFim = d20Ligado(nitroPanelSaveButton());
    d20Aperta("11", nitroPanelSaveButton());
    navCheck("D-20: encerrado, o toque no arco reabre com 10,0 e grava 11 no exame salvo, com o crc valido",
             campoFim == "10,0" && podeFim && !nitroPanelIsOpen() &&
             examStoreReadHeader(id1, &h) && h.urineN_dg == 110u &&
             hmbl.monitor.urineN_dg == 110u && d20Arcos() == "38%/45%/17%");

    /* --- o resultado e o CSV --- */
    loadCalResultsScreenFor(id1);
    lv_obj_update_layout(lv_screen_active());
    const QString comp1 = acTexto(calResultsCompLabel());
    const QString csv1  = lauCsv(id1);
    navLog << QString("      D-20: resultado: '%1'; CSV: N %2, GORD %3, CARB %4, PROT %5")
                  .arg(comp1, lauCampo(csv1, "Nitrogenio urinario (g/24h)"),
                       lauCampo(csv1, "Gordura (% da energia)"),
                       lauCampo(csv1, "Carboidrato (% da energia)"),
                       lauCampo(csv1, "Proteina (% da energia)"));
    navCheck("D-20: o resultado mostra a composicao com a proteina, e o nitrogenio de que ela saiu",
             comp1 == d20Linha("GORD 38% \xC2\xB7 CARB 45% \xC2\xB7 PROT 17% \xC2\xB7 N 11,0 g/24 h"));
    navCheck("D-20: o CSV traz o nitrogenio e a composicao com proteina, iguais aos da tela",
             lauCampo(csv1, "Nitrogenio urinario (g/24h)") == "11,0" &&
             lauCampo(csv1, "Gordura (% da energia)") == "38" &&
             lauCampo(csv1, "Carboidrato (% da energia)") == "45" &&
             lauCampo(csv1, "Proteina (% da energia)") == "17");

    examStoreSimFailWrites(true);
    lv_obj_send_event(calResultsNitroButton(), LV_EVENT_CLICKED, NULL);
    d20Aperta("13", nitroPanelSaveButton());
    const bool falhaRes = nitroPanelIsOpen() &&
        d20Linha(nitroPanelMessage()) == d20Linha(TXT(STR_UREN_FAIL));
    d20Aperta(NULL, nitroPanelCancelButton());
    examStoreSimFailWrites(false);
    navCheck("D-20: num exame encerrado, com o armazenamento recusando, tambem: nada muda no arquivo nem na tela",
             falhaRes && examStoreReadHeader(id1, &h) && h.urineN_dg == 110u &&
             hmbl.monitor.urineN_dg == 110u && acTexto(calResultsCompLabel()) == comp1);

    lv_obj_send_event(calResultsNitroButton(), LV_EVENT_CLICKED, NULL);
    const QString campoRes = d20Campo();
    navCheck("D-20: no resultado, a caixa do painel tambem fica inteira acima do teclado",
             d20CaixaAcimaDoTeclado());
    d20Aperta("12", nitroPanelSaveButton());
    navCheck("D-20: pelo resultado, o botao Nitrogenio reabre com 11,0, grava 12 e a linha muda na hora",
             campoRes == "11,0" && !nitroPanelIsOpen() &&
             examStoreReadHeader(id1, &h) && h.urineN_dg == 120u &&
             acTexto(calResultsCompLabel()) ==
                 d20Linha("GORD 37% \xC2\xB7 CARB 45% \xC2\xB7 PROT 18% \xC2\xB7 N 12,0 g/24 h"));
    navCheck("D-20: e, sendo o exame que a monitoracao mostra, os arcos dela passam ao mesmo valor",
             hmbl.monitor.urineN_dg == 120u);

    /* --- um exame novo nao herda --- */
    loadCalorimeterScreen();
    navCheck("D-20: um exame novo, a partir do encerrado", examFlowStartRecording());
    const uint32_t id2 = examStoreRecordingId();
    leu = d20CabecalhoCru(id2, &cru, &crcOk);
    smPasso(2);
    navCheck("D-20: o exame novo comeca SEM o nitrogenio do anterior, no arquivo e nos arcos",
             id2 != 0u && id2 != id1 && leu && cru.urineN_dg == 0u &&
             hmbl.monitor.urineN_dg == 0u && d20Arcos() == "49%/51%/--");
    smPasso(6u * 120u);
    examFlowFinish();
    loadCalResultsScreenFor(id2);
    const QString comp2 = acTexto(calResultsCompLabel());
    const QString csv2  = lauCsv(id2);
    navCheck("D-20: sem o nitrogenio, o resultado diz PROT \"--\" e nao fala em N",
             comp2 == d20Linha("GORD 49% \xC2\xB7 CARB 51% \xC2\xB7 PROT --"));
    navCheck("D-20: e o CSV diz \"nao informado\", com a proteina vazia e gordura e carboidrato da D-19",
             lauCampo(csv2, "Nitrogenio urinario (g/24h)") == "nao informado" &&
             lauCampo(csv2, "Proteina (% da energia)") == "" &&
             lauCampo(csv2, "Gordura (% da energia)") == "49" &&
             lauCampo(csv2, "Carboidrato (% da energia)") == "51");
    navCheck("D-20: o exame anterior continua com os 12 g dele",
             examStoreReadHeader(id1, &h) && h.urineN_dg == 120u);

    loadCalResultsScreenFor(id1);
    lv_obj_send_event(calResultsNitroButton(), LV_EVENT_CLICKED, NULL);
    d20Aperta("9", nitroPanelSaveButton());
    navCheck("D-20: gravar no resultado de um exame mais antigo muda so ele, e nao a monitoracao, que mostra outro",
             examStoreReadHeader(id1, &h) && h.urineN_dg == 90u && hmbl.monitor.urineN_dg == 0u &&
             acTexto(calResultsCompLabel()) ==
                 d20Linha("GORD 40% \xC2\xB7 CARB 46% \xC2\xB7 PROT 14% \xC2\xB7 N 9,0 g/24 h"));

    /* --- cabe, nos tres idiomas: o rodape de quatro botoes, a linha da
     *     composicao (com o N, a mais longa) e os textos do painel --- */
    {
        const systemLang_t idiomas[3] = { PORTUGUESE, ENGLISH, SPANISH };
        bool rodape = true, linha = true, painel = true;
        int32_t folgaBotao = 9999, folgaEntre = 9999, folgaLinha = 9999;
        QString rotulos;
        for(int k = 0; k < 3; k++) {
            hmbl.settings.general.idiom = idiomas[k];
            loadCalResultsScreenFor(id1);
            lv_obj_update_layout(lv_screen_active());
            lv_area_t nb;
            lv_obj_get_coords(calResultsNitroButton(), &nb);
            lv_obj_t * pag = lv_obj_get_parent(calResultsNitroButton());
            QVector<lv_area_t> bts;
            for(uint32_t i = 0; i < lv_obj_get_child_count(pag); i++) {
                lv_obj_t * c = lv_obj_get_child(pag, (int32_t)i);
                if(!lv_obj_check_type(c, &lv_button_class)) continue;
                lv_area_t a;
                lv_obj_get_coords(c, &a);
                if(a.y1 != nb.y1) continue;
                bts.append(a);
                lv_obj_t * l = lv_obj_get_child(c, 0);
                if(!l) { rodape = false; continue; }
                lv_area_t la;
                lv_obj_get_coords(l, &la);
                const int32_t f = qMin(la.x1 - a.x1, a.x2 - la.x2);
                if(f < folgaBotao) folgaBotao = f;
                if(f < 8) rodape = false;
                if(k == 0) rotulos += QString::fromUtf8(lv_label_get_text(l)) + " | ";
            }
            std::sort(bts.begin(), bts.end(),
                      [](const lv_area_t & p, const lv_area_t & q) { return p.x1 < q.x1; });
            if(bts.size() != 4 || bts.first().x1 < 24 || bts.last().x2 > 800 - 24) rodape = false;
            for(int i = 1; i < bts.size(); i++) {
                const int32_t e = bts[i].x1 - bts[i - 1].x2 - 1;
                if(e < folgaEntre) folgaEntre = e;
                if(e < 8) rodape = false;
            }
            for(const lv_area_t & a : bts)
                if(a.y2 - a.y1 + 1 < TOUCH_MIN) rodape = false;

            lv_area_t pc, pp;
            lv_obj_get_coords(calResultsCompLabel(), &pc);
            lv_obj_get_coords(calResultsPredLabel(), &pp);
            const int32_t fl = qMin(pc.x1 - pp.x2 - 1, (int32_t)(800 - 24) - pc.x2);
            if(fl < folgaLinha) folgaLinha = fl;
            if(fl < 8) linha = false;

            const char * curtos[4] = { TXT(STR_UREN_HINT), TXT(STR_UREN_RANGE),
                                       TXT(STR_UREN_OLD), TXT(STR_UREN_FAIL) };
            for(int i = 0; i < 4; i++)
                if(d20Largura(curtos[i], &lv_font_tt_14) > 480 - 48) painel = false;
            if(d20Largura(TXT(STR_UREN_TITLE), &lv_font_tt_20) > 480 - 48) painel = false;
            const char * botoes[3] = { TXT(STR_CANCEL), TXT(STR_UREN_REMOVE), TXT(STR_UREN_SAVE) };
            for(int i = 0; i < 3; i++)
                if(d20Largura(botoes[i], &lv_font_tt_20) > 136 - 16) painel = false;
        }
        hmbl.settings.general.idiom = PORTUGUESE;
        navLog << QString("      D-20: rodape (pt): %1menor folga do rotulo %2 px, entre botoes %3 px; "
                          "linha da composicao: folga %4 px").arg(rotulos).arg(folgaBotao)
                          .arg(folgaEntre).arg(folgaLinha);
        navCheck("D-20: o rodape do resultado tem quatro botoes de toque, sem encostar, com o rotulo dentro, nos tres idiomas",
                 rodape);
        navCheck("D-20: a linha da composicao, com o N, nao encosta no % do predito nem passa da margem, nos tres idiomas",
                 linha);
        navCheck("D-20: os textos do painel cabem na caixa e nos botoes, nos tres idiomas", painel);
    }

    /* --- paciente novo: o nitrogenio e do exame, e nao passa ao proximo --- */
    loadCalorimeterScreen();
    lv_obj_send_event(calorimeterProtCell(), LV_EVENT_CLICKED, NULL);
    d20Aperta("7", nitroPanelSaveButton());
    const uint16_t antesDoCadastro = hmbl.monitor.urineN_dg;
    examFlowStartSetup();
    navCheck("D-20: comecar o cadastro de um paciente novo esquece o nitrogenio do exame anterior",
             antesDoCadastro == 70u && hmbl.monitor.urineN_dg == 0u);

    /* --- interrompido: o nitrogenio grava e a marca fica --- */
    examFlowAbort();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(130);
    const uint32_t id3 = examStoreRecordingId();
    const uint32_t n3  = id3 ? examStoreSampleCount(id3) : 0u;
    itReinicia();
    const bool interrompido = (id3 != 0u) && examStoreIsInterrupted(id3);
    loadCalResultsScreenFor(id3);
    lv_obj_send_event(calResultsNitroButton(), LV_EVENT_CLICKED, NULL);
    d20Aperta("11", nitroPanelSaveButton());
    navCheck("D-20: num exame interrompido o nitrogenio grava, e ele continua interrompido, com as amostras todas",
             interrompido && n3 >= 6u && examStoreReadHeader(id3, &h) && h.urineN_dg == 110u &&
             examStoreIsInterrupted(id3) && examStoreSampleCount(id3) == n3);

    /* --- exame v2: le "nao informado" e nao guarda ---
     *
     * FORJADO byte a byte no layout v2, [cabecalho de 104][notas][amostras],
     * como o caso do v1 la embaixo: nenhum codigo do projeto grava mais assim. */
    {
        const uint32_t idV2 = 999002u;
        const QString caminho = examStoreSimPath(idV2);
        QFile::remove(caminho);
        examHeader_t h2;
        memset(&h2, 0, sizeof(h2));
        h2.magic            = EXAM_MAGIC;
        h2.formatVersion    = 2u;
        h2.headerSize       = (uint16_t)EXAM_HEADER_BYTES_V2;
        h2.startEpoch       = 1700000000u;
        h2.sampleIntervalMs = 10000u;
        h2.sampleCount      = 36u;
        strncpy(h2.patientName, "paciente v2", EXAM_NAME_LEN - 1);
        uint8_t cab[EXAM_HEADER_BYTES_V2];
        memcpy(cab, &h2, EXAM_HEADER_BYTES_V2 - 4u);
        const uint32_t crcV2 = crc32(cab, EXAM_HEADER_BYTES_V2 - 4u);
        memcpy(cab + EXAM_HEADER_BYTES_V2 - 4u, &crcV2, sizeof(crcV2));
        QByteArray arq((const char *)cab, (int)sizeof(cab));
        arq.append(QByteArray((int)(EXAM_NOTE_MAX * sizeof(examNote_t)), '\0'));
        /* O COMECO DA AREA DE NOTAS traz justamente o crc que uma leitura de 108
         * bytes conferiria, o crc32 dos 104 primeiros. Exame v2 de verdade so faz
         * isso por acaso, mas assim a recusa pela VERSAO e a unica guarda do
         * caso: em 28/10 o N9 passou verde porque o crc errado tambem recusava. */
        const uint32_t armadilha = crc32(arq.constData(), EXAM_HEADER_BYTES_V2);
        memcpy(arq.data() + EXAM_HEADER_BYTES_V2, &armadilha, sizeof(armadilha));
        for(uint32_t i = 0; i < 36u; i++) {
            examSample_t s;
            memset(&s, 0, sizeof(s));
            s.t_s  = 10u * (i + 1u);
            s.VO2  = 250.0f;
            s.VCO2 = 212.5f;
            s.RQ   = 0.85f;
            s.REE  = 1750.0f;
            arq.append((const char *)&s, (int)sizeof(s));
        }
        QFile f(caminho);
        const bool forjou = f.open(QIODevice::WriteOnly) && f.write(arq) == arq.size();
        f.close();
        navCheck("D-20: arquivo v2 forjado", forjou);

        examHeader_t lido;
        const bool le = examStoreReadHeader(idV2, &lido);
        const bool recusou = !examStoreSetUrineN(idV2, 100u);
        QFile g(caminho);
        QByteArray depois;
        if(g.open(QIODevice::ReadOnly)) { depois = g.readAll(); g.close(); }
        navCheck("D-20: o exame v2 continua abrindo, com o nitrogenio \"nao informado\"",
                 le && lido.urineN_dg == 0u && lido.sampleCount == 36u && !examStoreHasUrineN(idV2));
        navCheck("D-20: e recusa guardar o nitrogenio, sem mexer em um byte do arquivo",
                 recusou && depois == arq);

        loadCalResultsScreenFor(idV2);
        lv_obj_send_event(calResultsNitroButton(), LV_EVENT_CLICKED, NULL);
        navCheck("D-20: no resultado dele, o painel abre para dizer que o formato antigo nao guarda, sem Salvar nem teclado",
                 nitroPanelIsOpen() &&
                 d20Linha(nitroPanelMessage()) == d20Linha(TXT(STR_UREN_OLD)) &&
                 d20Desligado(nitroPanelSaveButton()) && nitroPanelKeyboard() != NULL &&
                 lv_obj_has_flag(nitroPanelKeyboard(), LV_OBJ_FLAG_HIDDEN));
        d20Aperta(NULL, nitroPanelCancelButton());
        navCheck("D-20: e a composicao dele e a da D-19, com o PROT em \"--\"",
                 acTexto(calResultsCompLabel()) == d20Linha("GORD 49% \xC2\xB7 CARB 51% \xC2\xB7 PROT --"));
        navCheck("D-20: o CSV do v2 diz \"nao informado\"",
                 lauCampo(lauCsv(idV2), "Nitrogenio urinario (g/24h)") == "nao informado");
        loadCalHomeScreen();
        QFile::remove(caminho);   /* nao deixa exame forjado na lista */
    }

    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    hmbl.monitor.examType  = tipoAntes;
    hmbl.monitor.urineN_dg = 0;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-20, R16-21, R16-23, R16-24 E R16-25: BAIXOS TECNICOS (17/10/2026) ---
 *
 * Cinco baixos da revisao de 15-16/10 que nao pedem decisao: o fechamento no
 * teto com o armazenamento falhando era tentado a cada volta do laco (R16-20);
 * a cor do RQ julgava o valor sem arredondar, e os tempos do resultado e do CSV
 * eram indice vezes intervalo (R16-21); a segunda nota antes da amostra
 * marcada apagava a primeira (R16-23); os graficos de um exame salvo contavam
 * o tempo com o intervalo do ajuste corrente (R16-24); e o CSV nao tratava
 * aspas nem comeco de formula no nome e nas notas (R16-25).
 * Cada caso visto falhar com a regra desfeita (tools/controles/grupo3b1.py).
 * ------------------------------------------------------------------------ */
static void b1Prepara(void)
{
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    examStoreSimFailWritesKeepCreate(false);
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
}

/* O texto e a cor do cartao do RQ com o RQ pedido (VO2 250). */
static QString b1RQ(float rq, lv_color_t * cor)
{
    smPaciente(250.0f);
    smLeitura.VCO2 = 250.0f * rq;
    smPasso(2);
    *cor = lv_obj_get_style_text_color(calorimeterRQValue(), LV_PART_MAIN);
    return acTexto(calorimeterRQValue());
}

static void runBaixosTecnicosATests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;

    /* --- R16-20: o teto com o armazenamento falhando --- */
    b1Prepara();
    d10Grava();
    examStoreSimFailWrites(true);
    const int antes = examStoreSimWriteAttempts();
    examTimerTick(EXAM_MAX_DURATION_MS);             /* chega ao teto: a primeira falha */
    for(int k = 0; k < 100; k++) examTimerTick(5);   /* meio segundo de laco */
    const int emMeio = examStoreSimWriteAttempts() - antes;
    navLog << QString("      R16-20: tentativas de escrita em meio segundo de laco no teto: %1").arg(emMeio);
    navCheck("R16-20: no teto com o armazenamento falhando, o fechamento nao e tentado a cada volta do laco",
             examFlowState() == EXAM_RECORDING && emMeio >= 1 && emMeio <= 4);
    for(int k = 0; k < 120; k++) examTimerTick(5);   /* passa de um segundo */
    navCheck("R16-20: e e tentado de novo passado um segundo",
             examStoreSimWriteAttempts() - antes > emMeio);
    examStoreSimFailWrites(false);
    for(int k = 0; k < 220; k++) examTimerTick(5);
    const uint32_t idTeto = examFlowLastExamId();
    navCheck("R16-20: com o armazenamento de volta, o exame fecha no teto",
             examFlowState() == EXAM_FINISHED && examFlowAutoFinished() && idTeto != 0u);
    if(idTeto) examStoreDelete(idTeto);

    /* --- R16-21: a cor do RQ pelo numero mostrado --- */
    b1Prepara();
    examFlowEnterMonitoring();
    smPasso(2);
    lv_color_t c1, c2, c3, c4;
    const QString r1 = b1RQ(1.004f, &c1);
    const QString r2 = b1RQ(1.006f, &c2);
    const QString r3 = b1RQ(0.6951f, &c3);
    const QString r4 = b1RQ(0.694f, &c4);
    navLog << QString("      R16-21: RQ 1,004 / 1,006 / 0,6951 / 0,694 na tela: %1 / %2 / %3 / %4")
                  .arg(r1, r2, r3, r4);
    navCheck("R16-21: RQ 1,004 aparece '1,00' na cor normal, e nao em ambar",
             r1 == "1,00" && lv_color_eq(c1, COL_TEXT));
    navCheck("R16-21: e o '1,01', o '0,70' e o '0,69' tem a cor do numero que mostram",
             r2 == "1,01" && lv_color_eq(c2, COL_WARN) &&
             r3 == "0,70" && lv_color_eq(c3, COL_TEXT) &&
             r4 == "0,69" && lv_color_eq(c4, COL_WARN));

    /* --- R16-21: os tempos pelo instante gravado, depois de um atraso --- */
    b1Prepara();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(120);                                    /* 60 s */
    examTimerTick(35000);                            /* o laco parado 35 s */
    smPasso(40);                                     /* mais 20 s */
    const uint32_t idAtraso = examFlowFinish();
    loadCalResultsScreenFor(idAtraso);
    const uint32_t nAtraso = examResultsSampleCount();
    examSample_t ult = {};
    examStoreReadSample(idAtraso, nAtraso - 1u, &ult);
    examResultsSetWindow(0, nAtraso - 1u);
    refreshResultsForTest();
    char fim[16];
    lv_snprintf(fim, sizeof(fim), "%02u:%02u", (unsigned)(ult.t_s / 60u), (unsigned)(ult.t_s % 60u));
    const QString janela = acTexto(calResultsWindowLabel());
    navLog << QString("      R16-21: %1 amostras, a ultima em %2 s; a janela diz '%3'")
                  .arg(nAtraso).arg(ult.t_s).arg(janela);
    navCheck("R16-21: depois de um atraso, o fim da janela no resultado e o instante gravado",
             idAtraso != 0u && ult.t_s > (nAtraso - 1u) * 10u && janela.contains(QString::fromLatin1(fim)));
    navCheck("R16-21: e o 'Intervalo de media' do CSV tambem",
             lauCampo(lauCsv(idAtraso), "Intervalo de media").endsWith(QString::fromLatin1(fim)));
    if(idAtraso) examStoreDelete(idAtraso);

    /* --- R16-23: duas notas para a mesma amostra marcada --- */
    b1Prepara();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(4);
    examFlowMarker();
    examFlowMarkerNote("aspiracao");
    examFlowMarkerNote("troca de posicao");
    smPasso(24);                                     /* a amostra marcada sai */
    const uint32_t idNotas = examFlowFinish();
    const QString csvNotas = lauCsv(idNotas);
    navCheck("R16-23: a segunda nota antes da amostra marcada se junta a primeira, e nao a apaga",
             idNotas != 0u && csvNotas.contains("aspiracao / troca de posicao"));
    if(idNotas) examStoreDelete(idNotas);

    /* --- R16-24: o intervalo do exame mostrado, nos graficos --- */
    b1Prepara();
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    for(int i = 0; i < 240; i++) { examFlowTick(10000); calorimeterTaskForTest(); }   /* 40 min */
    const uint32_t idGraf = examFlowFinish();
    hmbl.settings.general.sampleIntervalS = 60;      /* o ajuste muda depois do exame */
    calChartsSetSource(idGraf);
    loadCalChartsScreen(CAL_CHART_GASES);
    lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);   /* de "tudo" a uma janela */
    calChartsPanForTest(lv_obj_get_content_width(calChartsGasesChart()) * 3 / 2);
    const uint32_t volta = calChartsViewBack();
    const uint32_t segVolta = volta * 10u;
    char esperado[24];
    if(segVolta < 3600u)
        lv_snprintf(esperado, sizeof(esperado), "-%u %s", (unsigned)(segVolta / 60u), TXT(STR_MIN_SHORT));
    else
        lv_snprintf(esperado, sizeof(esperado), "-%uh%02u", (unsigned)(segVolta / 3600u),
                    (unsigned)((segVolta / 60u) % 60u));
    const QString rotuloVolta = r8Rotulo(calChartsLiveButton());
    navLog << QString("      R16-24: %1 amostras para tras; o botao diz '%2', o esperado e '%3'")
                  .arg(volta).arg(rotuloVolta, QString::fromUtf8(esperado));
    navCheck("R16-24: num exame de 10 s aberto com o ajuste em 60 s, os graficos contam 10 s por amostra",
             idGraf != 0u && volta > 0u && rotuloVolta == QString::fromUtf8(esperado));
    calChartsSetSource(0u);
    if(idGraf) examStoreDelete(idGraf);

    /* --- R16-25: nome e nota no CSV --- */
    b1Prepara();
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "=1+1;\"ok\"");
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(4);
    examFlowMarker();
    examFlowMarkerNote("@soma(1;2)");
    smPasso(24);
    const uint32_t idCsv = examFlowFinish();
    const QString csv = lauCsv(idCsv);
    const QString nome = lauCampo(csv, "Paciente");
    navLog << QString("      R16-25: Paciente;%1").arg(nome);
    navCheck("R16-25: o nome no CSV nao vira formula nem parte a linha: apostrofo, ';' trocado e aspas dobradas",
             nome == QString::fromUtf8("\"'=1+1,\"\"ok\"\"\""));
    navCheck("R16-25: e a nota que comeca com '@' tambem nao vira formula, nos dois lugares do CSV",
             csv.contains(";'@soma(1,2)\r\n") && csv.contains(";'@soma(1,2);"));
    if(idCsv) examStoreDelete(idCsv);

    examFlowAbort();
    alarmsInit();
    examStoreSimFailWrites(false);
    examStoreSimFailWritesKeepCreate(false);
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ---- R16-28, R16-29, R16-30 E R16-36: BAIXOS TECNICOS, SEGUNDA PARTE (17/10/2026)
 *
 * O que vem do disco sem conferencia: o cabecalho relido sem terminador no
 * nome nem sexo conhecido, e a amostra com valor que nao e medida (R16-28); o
 * arquivo criado que fica vazio quando o cabecalho nao grava (R16-29); a
 * cobertura do pixel do rasterizador sem teto de 255 (R16-30); e o 31/02 no
 * cadastro, com a exportacao que falha levando junto o exame da tela (R16-36).
 * Os arquivos sao forjados direto no armazenamento do simulador, com o CRC
 * refeito pelo crc32() do projeto.
 * Cada caso visto falhar com a regra desfeita (tools/controles/grupo3b2.py).
 * ------------------------------------------------------------------------ */
static void runBaixosTecnicosBTests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;

    /* --- R16-28: o cabecalho relido --- */
    b1Prepara();
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Cabecalho");
    hmbl.patient.gender = MALE;
    examFlowEnterMonitoring();
    smPasso(2);
    examFlowStartRecording();
    smPasso(80);                                     /* 40 s, umas 5 amostras */
    const uint32_t id = examFlowFinish();
    bool forjou = false;
    {
        QFile f(examStoreSimPath(id));
        examHeader_t h;
        if(id != 0u && f.open(QIODevice::ReadWrite) &&
           f.read((char *)&h, sizeof(h)) == (qint64)sizeof(h)) {
            memset(h.patientName, 'A', sizeof(h.patientName));   /* sem terminador */
            h.gender = 7u;
            h.crc = crc32(&h, (uint32_t)(sizeof(examHeader_t) - sizeof(uint32_t)));
            forjou = f.seek(0) && f.write((const char *)&h, sizeof(h)) == (qint64)sizeof(h);
        }
        f.close();
    }
    examHeader_t lido = {};
    const bool leu = forjou && examStoreReadHeader(id, &lido);
    navCheck("R16-28: cabecalho relido com o nome sem terminador sai com o nome cortado no tamanho do campo",
             leu && strlen(lido.patientName) == (size_t)EXAM_NAME_LEN - 1u);
    navCheck("R16-28: e o sexo fora dos valores conhecidos sai 'nao informado'",
             leu && lido.gender == (uint8_t)UNKNOW);

    /* --- R16-28: uma amostra do meio com VO2 que nao e numero --- */
    bool estragou = false;
    {
        QFile f(examStoreSimPath(id));
        const qint64 off = (qint64)sizeof(examHeader_t)
                         + (qint64)EXAM_NOTE_MAX * (qint64)sizeof(examNote_t)
                         + 2 * (qint64)sizeof(examSample_t)
                         + (qint64)offsetof(examSample_t, VO2);
        const float nan = NAN;
        if(f.open(QIODevice::ReadWrite) && f.seek(off))
            estragou = f.write((const char *)&nan, sizeof(nan)) == (qint64)sizeof(nan);
        f.close();
    }
    loadCalResultsScreenFor(id);
    examResultsSetWindow(0, examResultsSampleCount() - 1u);
    const examAverage_t * m = examResultsAverage();
    navLog << QString("      R16-28: %1 amostras; media de VO2 %2, %3 suspeita(s)")
                  .arg(examResultsSampleCount()).arg(m ? m->VO2 : -1.0f).arg(m ? m->suspect : 0u);
    navCheck("R16-28: amostra relida com VO2 que nao e numero conta como suspeita, e a media segue finita",
             estragou && m && m->suspect == 1u && std::isfinite(m->VO2) && std::isfinite(m->REE));

    /* E a curva do resultado: o REE estragado de outra amostra vira buraco, e
     * nao um (int32_t) de NaN. Reabre o exame para esvaziar o cache. */
    bool estragouREE = false;
    {
        QFile f(examStoreSimPath(id));
        const qint64 off = (qint64)sizeof(examHeader_t)
                         + (qint64)EXAM_NOTE_MAX * (qint64)sizeof(examNote_t)
                         + 3 * (qint64)sizeof(examSample_t)
                         + (qint64)offsetof(examSample_t, REE);
        const float nan = NAN;
        if(f.open(QIODevice::ReadWrite) && f.seek(off))
            estragouREE = f.write((const char *)&nan, sizeof(nan)) == (qint64)sizeof(nan);
        f.close();
    }
    loadCalResultsScreenFor(id);
    float reeBom = 0.0f, reeRuim = 0.0f;
    const bool leuBom  = examResultsSampleREE(0, &reeBom);
    const bool leuRuim = examResultsSampleREE(3, &reeRuim);
    navCheck("R16-28: na curva do resultado, a amostra com REE que nao e numero fica de fora, e as outras nao",
             estragouREE && leuBom && std::isfinite(reeBom) && !leuRuim);

    /* --- R16-36: a exportacao que falha nao descarrega o exame da tela --- */
    examResultsSetWindow(1, 3);
    const QString csvFalha = QDir::tempPath() + "/hmbl_r16_36.csv";
    const bool exportou = examResultsExportCsv(999999u, csvFalha.toLocal8Bit().constData());
    navCheck("R16-36: exportar um exame que nao abre falha e deixa o exame da tela aberto, com a mesma janela",
             !exportou && examResultsId() == id &&
             examResultsWindowStart() == 1u && examResultsWindowEnd() == 3u);
    QFile::remove(csvFalha);
    if(id) examStoreDelete(id);

    /* --- R16-29: o cabecalho que nao grava --- */
    b1Prepara();
    examStoreSimFailWritesKeepCreate(true);
    const int arqAntes = examStoreSimFileCount();
    const bool comecou = examStoreBegin(appNowEpoch(), 10000u);
    const int arqDepois = examStoreSimFileCount();
    examStoreSimFailWritesKeepCreate(false);
    navLog << QString("      R16-29: arquivos de exame antes %1, depois %2").arg(arqAntes).arg(arqDepois);
    navCheck("R16-29: o cabecalho que nao grava nao deixa um arquivo vazio para tras",
             !comecou && arqDepois == arqAntes && examStoreRecordingId() == 0u);

    /* --- R16-30: dois contornos sobrepostos --- */
    {
        int nv = 0;
        for(int k = 0; k < 2; k++) {                 /* o mesmo quadrado, duas vezes */
            const short xs[4] = { 10, 30, 30, 10 };
            const short ys[4] = { 10, 10, 30, 30 };
            for(int i = 0; i < 4; i++) {
                stbtt_vertex v = {};
                v.x = xs[i];
                v.y = ys[i];
                v.type = (unsigned char)(i == 0 ? vmove : vline);
                r9Vert[nv++] = v;
            }
        }
        r9Desenha(nv, 60);
        int menor = 999, maior = -1;
        for(int linha = 18; linha <= 34; linha++)
            for(int x = 12; x <= 28; x++) {
                const int p = r9Pix[linha * 60 + x];
                if(p < menor) menor = p;
                if(p > maior) maior = p;
            }
        navLog << QString("      R16-30: miolo de dois contornos sobrepostos, de %1 a %2").arg(menor).arg(maior);
        navCheck("R16-30: dois contornos sobrepostos pintam o miolo cheio, 255, sem dar a volta no byte",
                 menor == 255 && maior == 255);
    }

    /* --- R16-36: o dia conferido contra o mes --- */
    examFlowAbort();
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    examFlowEnterSetup();
    patientSetFieldsForTest("Data", "31/02/1980", 70, 170, MALE);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    const bool recusou3102 = (hmbl.patient.dateOfBirth[0] == '\0');
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    examFlowEnterSetup();
    patientSetFieldsForTest("Data", "29/02/1983", 70, 170, MALE);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    const bool recusou2983 = (hmbl.patient.dateOfBirth[0] == '\0');
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    examFlowEnterSetup();
    patientSetFieldsForTest("Data", "29/02/1984", 70, 170, MALE);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    const bool aceitou2984 = (strcmp(hmbl.patient.dateOfBirth, "29/02/1984") == 0);
    navCheck("R16-36: 31/02 nao passa como data de nascimento", recusou3102);
    navCheck("R16-36: e 29/02 passa so em ano bissexto", recusou2983 && aceitou2984);

    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* O que o roteiro tinha em 07/10/2026, com a tela 39. Tela nova com exame so
 * aumenta. */
static const int ROTEIRO_MIN_AO_VIVO  = 20;
static const int ROTEIRO_MIN_GRAVADAS = 15;

static void runRoteiroTests()
{
    int comAr = 0, aoVivo = 0, gravadas = 0, janela34 = -1;
    int comFalha = 0, pontos09 = -1, pontos35 = -1;
    QStringList quais, quaisFalha;

    simSensorsSetMute(false);
    simSensorsUseLoop();
    examFlowAbort();
    for(int i = 0; i < S_TOUR_N; i++) {
        sensorsTick(500);                     /* a volta do laco entre duas telas */
        const uint32_t ultimoAntes = examFlowLastExamId();

        guiShowPage(NULL);
        simSensorsSetMute(false);
        s_tour[i].load();

        bool ar = false;
        if(examFlowContext() == EXAM_CTX_LIVE && sensorsLinkUp()) {
            aoVivo++;
            if(!(hmbl.sensorData.VO2 > 0.0f)) ar = true;
        }
        uint32_t id = 0;
        if(examFlowState() == EXAM_RECORDING) id = examStoreRecordingId();
        else if(examFlowLastExamId() != ultimoAntes) id = examFlowLastExamId();
        examSample_t s;
        if(id != 0u && examStoreSampleCount(id) > 0u && examStoreReadSample(id, 0, &s)) {
            gravadas++;
            if(!(s.VO2 > 0.0f)) ar = true;
            /* Paciente no sensor, e a amostra carimbada com o julgamento da
             * leitura de ANTES: e o mesmo defeito, um passo adiante. */
            if(s.invalidWhy & EXAM_WHY_IMPLAUSIBLE) ar = true;
        }
        if(ar) { comAr++; quais << s_tour[i].name; }
        if(alarmsTechActive(ALARM_TECH_STORAGE_FAIL)) { comFalha++; quaisFalha << s_tour[i].name; }
        if(strncmp(s_tour[i].name, "09-", 3) == 0 || strncmp(s_tour[i].name, "35-", 3) == 0) {
            const int32_t * v = calorimeterTrendData(CAL_TREND_VO2);
            int pontos = 0;
            for(uint32_t k = 0; v && k < calorimeterTrendPoints(); k++)
                if(v[k] != LV_CHART_POINT_NONE && v[k] > 0) pontos++;
            if(s_tour[i].name[0] == '0') pontos09 = pontos;
            else                         pontos35 = pontos;
        }
        if(strncmp(s_tour[i].name, "34-", 3) == 0) janela34 = (int)calorimeterVarCount();
    }
    simSensorsSetMute(false);
    examFlowAbort();

    navLog << QString("      roteiro: %1 telas com exame ao vivo, %2 com exame gravado, "
                      "janela da tela 34 com %3 leituras, tela 09 com %4 pontos%5%6")
                  .arg(aoVivo).arg(gravadas).arg(janela34).arg(pontos09)
                  .arg(comAr ? QString("; COM AR: ") + quais.join(", ") : QString())
                  .arg(comFalha ? QString("; FALHA AO GRAVAR: ") + quaisFalha.join(", ") : QString());
    /* O piso existe para o caso nao passar verde sem olhar nada: se o roteiro
     * mudar e as telas com exame sumirem, isto acusa antes do caso de baixo. */
    navCheck("roteiro de captura: ha telas com exame ao vivo e com exame gravado para olhar",
             aoVivo >= ROTEIRO_MIN_AO_VIVO && gravadas >= ROTEIRO_MIN_GRAVADAS);
    navCheck(qPrintable(QString("roteiro de captura: nenhuma tela grava o ar no lugar do "
                                "paciente (%1)").arg(comAr)),
             comAr == 0);
    /* A tela 34 grava dez minutos e mostra a MONITORACAO. Avancar so o exame
     * deixava o cronometro em 10:00 sobre dois graficos vazios, porque a
     * gravacao zera o historico (R-3) e quem o enche e o modelo. */
    /* Janela CHEIA, e nao "alguma leitura": a leitura do paciente poe uma na
     * janela, e com "> 0" o caso passava verde com o defeito de volta. */
    navCheck("roteiro de captura: na tela 34 o modelo andou junto com o exame",
             janela34 >= (int)calorimeterVarWindow());
    /* Uma tela que deixa a gravacao aberta e troca o estado faz o armazenamento
     * recusar todas as seguintes: duas capturas sairam assim por semanas. */
    navCheck(qPrintable(QString("roteiro de captura: nenhuma tela termina com falha de "
                                "gravacao (%1)").arg(comFalha)),
             comFalha == 0);
    navCheck("roteiro de captura: o grafico ampliado da tela 09 tem curva", pontos09 >= 30);
    /* A tela 35 mostra a monitoracao SEM gravar, afastada para uma hora: o que
     * ela existe para mostrar sao dez minutos de medida num sexto da janela. */
    navCheck("roteiro de captura: o grafico afastado da tela 35 tem os dez minutos de medida",
             pontos35 >= 55);
}

/* ---- AUDITORIA DE 30/10/2026, PRIORIDADE 1 (HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md)
 *
 * Cada caso foi visto FALHAR no codigo de antes da correcao, e por isso os
 * caminhos aqui sao os do produto: o toque no grafico pequeno, e nao
 * calChartsSetSource() a mao; o arranque pelo SplashTask de verdade, e nao uma
 * sequencia parecida; o alarme com o tique que o aparelho usa. A auditoria achou
 * esses defeitos justamente onde a bateria passava por um atalho.
 * Cada caso visto falhar com a regra desfeita (tools/controles/auditoria-p1.py).
 * ------------------------------------------------------------------------ */
static uint32_t ap1Aberto;

/** ANTES do main_app, e so na bateria: o disco de um aparelho que caiu gravando.
 *  examStoreInit() e o reinicio: a RAM esquece, e o arquivo fica aberto. */
static void ap1DeixaExameAberto(void)
{
    if(!examStoreBegin(1790000000u, 10000u)) return;
    const uint32_t id = examStoreRecordingId();
    examSample_t s;
    memset(&s, 0, sizeof(s));
    s.t_s = 10u; s.REE = 1500.0f; s.RQ = 0.85f; s.VO2 = 220.0f; s.VCO2 = 187.0f;
    s.FiO2 = 21.0f;
    if(examStoreAppend(&s)) ap1Aberto = id;
    examStoreInit();
}

static void runArranqueRealTests()
{
    examInfo_t info[1];
    const uint32_t n = examStoreList(info, 1, 0);
    navLog << QString("      AUD-001: semeado %1; splash %2; %3 exame(s) na lista, id %4, interrompido %5")
                  .arg(ap1Aberto).arg(wd_splashPage == NULL ? "encerrado" : "ainda existe").arg(n)
                  .arg(n ? info[0].id : 0u).arg(n ? (int)info[0].interrupted : -1);
    navCheck("AUD-001: a bateria arrancou pelo splash de verdade, com um exame aberto no disco (o controle)",
             ap1Aberto != 0u && wd_splashPage == NULL && n == 1u &&
             info[0].id == ap1Aberto && info[0].interrupted);
    loadCalHomeScreen();
    lv_obj_update_layout(lv_screen_active());
    navLog << QString("      AUD-001: id do aviso %1, tela '%2'")
                  .arg(examFlowInterruptedId()).arg(acTexto(calHomeStateLabel()));
    navCheck("AUD-001: depois do arranque real, a tela inicial avisa o exame interrompido",
             examFlowInterruptedId() == ap1Aberto &&
             acTexto(calHomeStateLabel()) == QString::fromUtf8(TXT(STR_INTERRUPTED_HOME)));

    /* A D-14 diz "ate comecar outro exame": abrir o cadastro e desistir nao e
     * comecar. */
    examFlowStartSetup();
    examFlowAbort();
    loadCalHomeScreen();
    lv_obj_update_layout(lv_screen_active());
    navCheck("AUD-001: tocar em Novo exame e voltar nao apaga o aviso",
             examFlowInterruptedId() == ap1Aberto &&
             acTexto(calHomeStateLabel()) == QString::fromUtf8(TXT(STR_INTERRUPTED_HOME)));

    if(ap1Aberto) examStoreDelete(ap1Aberto);
    examFlowCheckInterrupted();
    loadCalHomeScreen();
}

static int32_t ap1UltimoGas(void)
{
    calChartsMirrorTickForTest();
    const int32_t * y = calChartsGasesArray();
    const int n = (int)calorimeterTrendPoints();
    for(int i = n - 1; i >= 0; i--) if(y[i] != LV_CHART_POINT_NONE) return y[i];
    return -1;
}

static bool ap1Perto(int32_t v, int32_t alvo) { return v >= alvo - 8 && v <= alvo + 8; }

static void ap1Nome(const char * n)
{
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", n);
}

static void ap1Toca(lv_obj_t * o) { lv_obj_send_event(o, LV_EVENT_CLICKED, NULL); }

/** A i-esima linha de dados do CSV, em colunas. */
static QStringList ap1Linha(const QString & csv, int i)
{
    const QStringList l = csv.split("\r\n");
    int h = -1;
    for(int k = 0; k < l.size(); k++) if(l[k].startsWith("Tempo (s);")) h = k;
    return (h >= 0 && h + 1 + i < l.size()) ? l[h + 1 + i].split(';') : QStringList();
}

/* Pendencias de 03/12/2026, feitas sem o kit (painel do cofre):
 *  PEN-124: o RQ do grafico afastado era truncado. VO2 151 e VCO2 105,7 (RQ
 *           0,70) dao 69,99999... em double, e o grafico desenhava 0,69;
 *  PEN-118: o topo do eixo da energia so subia, e o exame seguinte herdava o
 *           topo do anterior. */
static void runPendencias0312Tests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    b1Prepara();

    /* --- PEN-124 --- */
    ap1Nome("Pen Cento Vinte Quatro");
    examFlowEnterMonitoring();
    smPaciente(151.0f);
    smLeitura.VCO2 = 105.7f;
    smPasso(2);
    const bool gravando = examFlowStartRecording();
    smPasso(1440);                                        /* 12 min */
    ap1Toca(calorimeterGasChart());
    ap1Toca(calChartsSpanButton());
    calChartsMirrorTickForTest();
    int32_t ultimoRq = -1;
    {
        const int32_t * y = calChartsRqArray();
        const int n = (int)calorimeterTrendPoints();
        for(int i = n - 1; i >= 0; i--) if(y[i] != LV_CHART_POINT_NONE) { ultimoRq = y[i]; break; }
    }
    navLog << QString("      PEN-124: afastado (%1 min), VO2 151 e VCO2 105,7: o grafico desenha RQ %2")
                  .arg(calChartsSpanMinutes()).arg(ultimoRq);
    navCheck("PEN-124: preparacao, gravando e com o grafico afastado em 60 min",
             gravando && calChartsSpanMinutes() == 60u);
    navCheck("PEN-124: o RQ 0,70 do grafico afastado sai 70, arredondado, e nao 69",
             ultimoRq == 70);
    loadCalorimeterScreen();
    const uint32_t idRq = examFlowFinish();

    /* --- PEN-118 --- */
    examFlowStartSetup();
    ap1Nome("Pen Cento Dezoito");
    examFlowEnterMonitoring();
    smPaciente(250.0f);
    smPasso(2);
    calorimeterTaskForTest();
    const bool gravandoE = examFlowStartRecording();
    hmbl.sensorData.REE = 1200.0f;
    for(int k = 0; k < 20000; k++) calorimeterTaskForTest();   /* ~139 kcal */
    /* A fonte volta ao ao vivo: o caso de cima deixou a vista no exame dele,
     * e com outra fonte o tile da energia se esconde sem mexer no eixo. */
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_ENERGY);
    calChartsMirrorTickForTest();
    const int32_t topoAntes = calChartsEnergyScaleTop();
    navLog << QString("      PEN-118: %1 kcal no primeiro exame, topo do eixo %2")
                  .arg(calorimeterEnergyKcal(), 0, 'f', 1).arg(topoAntes);
    navCheck("PEN-118: preparacao, o primeiro exame leva o eixo da energia a 250 kcal",
             gravandoE && topoAntes == 250);
    loadCalorimeterScreen();
    const uint32_t idE = examFlowFinish();

    examFlowStartSetup();
    ap1Nome("Pen Cento Dezoito B");
    examFlowEnterMonitoring();
    smPaciente(250.0f);
    smPasso(2);
    const bool gravandoE2 = examFlowStartRecording();
    smPasso(4);
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_ENERGY);
    calChartsMirrorTickForTest();
    const int32_t topoDepois = calChartsEnergyScaleTop();
    navLog << QString("      PEN-118: %1 kcal no exame seguinte, topo do eixo %2")
                  .arg(calorimeterEnergyKcal(), 0, 'f', 2).arg(topoDepois);
    navCheck("PEN-118: o exame seguinte comeca com o eixo da energia em 25 kcal, e nao no topo do anterior",
             gravandoE2 && calorimeterEnergyKcal() < 25.0f && topoDepois == 25);
    loadCalorimeterScreen();
    const uint32_t idE2 = examFlowFinish();

    /* --- PEN-088: a pausa do som conta o tempo real da tarefa do alarme ---
     * O laco preso 1 s (busca dos melhores minutos, CSV) faz o timer de 100 ms
     * disparar uma vez so. A tarefa passava 100 ms fixos ao motor, e a pausa
     * andava 100 ms por segundo parado. */
    examFlowAbort();
    alarmsInit();
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
    appAlarmTaskRealForTest();                 /* o tique de agora fica como o ultimo */
    alarmsSilence();
    const uint32_t r0 = alarmsSilenceRemainingMs();
    QElapsedTimer relogio;
    relogio.start();
    QThread::msleep(1000);
    appAlarmTaskRealForTest();
    const qint64 passou = relogio.elapsed();
    const uint32_t r1 = alarmsSilenceRemainingMs();
    const uint32_t andou = r0 - r1;
    navLog << QString("      PEN-088: laco parado %1 ms, a pausa andou %2 ms (de %3 para %4)")
                  .arg(passou).arg(andou).arg(r0).arg(r1);
    navCheck("PEN-088: preparacao, alarme ativo e pausa armada em 120 s",
             alarmsHighest() != ALARM_PRIO_NONE && r0 == 120000u);
    navCheck("PEN-088: com o laco parado 1 s, a pausa desconta o segundo inteiro, e nao 100 ms",
             andou >= 900u && andou <= (uint32_t)passou + 50u);
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    alarmsInit();

    /* O vizinho: o pisca anda no maximo um tique por chamada. Sem o teto, o
     * segundo parado viraria uma rajada de trocas a cada 100 ms ate o
     * acumulador esvaziar: o painel piscaria quatro vezes mais rapido. */
    {
        alarmsInit();
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
        for(int i = 0; i < 5; i++) alarmsTick(100);
        const bool alta = alarmsHighest() == ALARM_PRIO_HIGH;
        alarmsTick(1000);                      /* o laco parado 1 s */
        bool antes = alarmsFlashOn();
        uint32_t trocas = 0;
        for(int i = 0; i < 5; i++) {
            alarmsTick(100);
            if(alarmsFlashOn() != antes) { trocas++; antes = alarmsFlashOn(); }
        }
        navLog << QString("      PEN-088: depois de 1 s parado, %1 trocas do pisca em 500 ms (alta: meio periodo de 250 ms)")
                      .arg(trocas);
        navCheck("PEN-088: depois do laco parado, o pisca da alta segue no ritmo, sem rajada (no maximo 3 trocas em 500 ms)",
                 alta && trocas >= 1u && trocas <= 3u);
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
        alarmsInit();
    }

    /* O mesmo teto nos pulsos sonoros (revisao de 03/12): 150 ms ligado e
     * 120 desligado. Em 1 s andando 100 ms por chamada cabem 3 ou 4 pulsos;
     * sem o teto, o acumulador cheio troca o pulso a cada chamada e saem 5. */
    {
        alarmsInit();
        hmbl.settings.general.volume = 60;
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
        alarmsTick(100);
        alarmsTick(100);
        alarmsTick(1000);                      /* o laco parado 1 s, dentro da rajada */
        audioResetStats();
        for(int i = 0; i < 10; i++) alarmsTick(100);
        const uint32_t pulsos = audioPulseCount();
        navLog << QString("      PEN-088: depois de 1 s parado, %1 pulsos sonoros em 1 s").arg(pulsos);
        navCheck("PEN-088: depois do laco parado, a rajada sonora segue no ritmo (3 ou 4 pulsos em 1 s, e nao 5)",
                 pulsos >= 3u && pulsos <= 4u);
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
        alarmsInit();
    }

    /* PEN-124, o vivo: o grafico de 10 min e o afastado sem arquivo tambem
     * arredondam (revisao de 03/12). VO2 151 e VCO2 125,3: RQ 0,8298, que
     * truncado desenhava 82 e o resultado diz 0,83. */
    {
        examFlowAbort();
        examFlowStartSetup();
        ap1Nome("Pen Cento Vinte Quatro B");
        examFlowEnterMonitoring();
        smPaciente(151.0f);
        smLeitura.VCO2 = 125.3f;
        smPasso(1440);                         /* 12 min monitorando, sem gravar */
        const float rqSensor = hmbl.sensorData.RQ;
        auto ultimo = [](const int32_t * y) -> int32_t {
            const int n = (int)calorimeterTrendPoints();
            for(int i = n - 1; i >= 0; i--) if(y[i] != LV_CHART_POINT_NONE) return y[i];
            return -1;
        };
        calChartsSetSource(0);
        loadCalChartsScreen(CAL_CHART_METAB);
        calChartsMirrorTickForTest();
        const uint32_t janela10 = calChartsSpanMinutes();
        const int32_t rq10 = ultimo(calChartsRqArray());
        ap1Toca(calChartsSpanButton());
        calChartsMirrorTickForTest();
        const uint32_t janela60 = calChartsSpanMinutes();
        const int32_t rq60 = ultimo(calChartsRqArray());
        navLog << QString("      PEN-124: RQ do sensor %1; ao vivo %2 min desenha %3, afastado %4 min sem arquivo desenha %5")
                      .arg(rqSensor, 0, 'f', 4).arg(janela10).arg(rq10).arg(janela60).arg(rq60);
        navCheck("PEN-124: preparacao, o RQ do sensor e 0,8298 e as vistas sao 10 e 60 min",
                 rqSensor > 0.8290f && rqSensor < 0.8305f && janela10 == 10u && janela60 == 60u);
        navCheck("PEN-124: o grafico de 10 min desenha o RQ 0,8298 como 83, e nao 82",
                 rq10 == 83);
        navCheck("PEN-124: e o afastado sem arquivo tambem desenha 83",
                 rq60 == 83);
        loadCalorimeterScreen();
        examFlowAbort();
    }

    const uint32_t apaga[] = { idRq, idE, idE2 };
    for(uint32_t id : apaga) if(id) examStoreDelete(id);
    calChartsSetSource(0);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/* ===== Pendencias de 03/12/2026, lote B (sem kit e sem MAG) ===== */

/* PEN-141, PEN-142 */
static void runPendencias0312bSimTests()
{
/* Para runPendencias0312bTests(). Nao precisa de include nem declaracao nova:
 * lvglsimulator.cpp ja inclui <mainwindow.h> (que traz <QKeyEvent>), <QApplication>
 * e <QFileInfo>; simulateExamRecording (linha ~94) e simLoopPacienteSempre
 * (~362) ja tem extern; simSensorsSetMute/simSensorsUseLoop (~112); examFlowInit,
 * examFlowAbort e examFlowPatientConnected ja sao usados na bateria.
 * O caso PEN-136 esta no proprio trecho da varredura, nao aqui. */

    /* --- PEN-141: teclado do PC chega ao keypad do LVGL sem reenviar tecla ---
     *
     * Pelo keyPressEvent de verdade: QKeyEvent mandado a MainWindow, e o que
     * vale e o que ela poe em _lvglSimulator->act_key (o que o keypad_read
     * entrega ao LVGL). Zerado antes e depois de cada tecla, para nada chegar
     * ao LVGL no tique seguinte. Ordem de proposito: um ENTER e uma seta antes
     * das letras, que antes repetiam a tecla anterior. */
    {
        MainWindow * mw = NULL;
        for(QWidget * w : QApplication::topLevelWidgets())
            if(MainWindow * m = qobject_cast<MainWindow *>(w)) mw = m;
        navCheck("PEN-141: a janela principal foi encontrada para as teclas", mw != NULL);
        if(mw) {
            auto tecla = [&](int k) {
                _lvglSimulator->act_key = 0;
                QKeyEvent ev(QEvent::KeyPress, k, Qt::NoModifier);
                QApplication::sendEvent(mw, &ev);
                const int r = _lvglSimulator->act_key;
                _lvglSimulator->act_key = 0;
                return r;
            };
            navCheck("PEN-141: Enter do teclado principal (Key_Return) chega como LV_KEY_ENTER",
                     tecla(Qt::Key_Return) == (int)LV_KEY_ENTER);
            navCheck("PEN-141: letra depois de um Enter nao reenvia o Enter (act_key 0)",
                     tecla(Qt::Key_A) == 0);
            navCheck("PEN-141: vizinho: Enter do teclado numerico segue LV_KEY_ENTER",
                     tecla(Qt::Key_Enter) == (int)LV_KEY_ENTER);
            navCheck("PEN-141: vizinho: seta para cima segue LV_KEY_UP",
                     tecla(Qt::Key_Up) == (int)LV_KEY_UP);
            navCheck("PEN-141: letra depois de uma seta nao reenvia a seta (act_key 0)",
                     tecla(Qt::Key_B) == 0);
            navCheck("PEN-141: vizinho: Esc segue LV_KEY_ESC",
                     tecla(Qt::Key_Escape) == (int)LV_KEY_ESC);
        }
    }

    /* --- PEN-142: a gravacao de demonstracao grava o PACIENTE, nao o ar ---
     *
     * Pelo caminho do arranque: simulateExamRecording() com NENHUM exame ao
     * vivo (a regra real le o ar), como no HM_BL_EXAM_CSV. O loop recomeca da
     * linha 1, entao a amostra 1 tem de ser a linha 1 do exame e a 2, a linha 2
     * (20 quadros de 500 ms por amostra). Depois, a regra real tem de voltar:
     * sem exame, o ar. O exame criado e apagado no fim. */
    {
        auto perto = [](float a, float b, float tol) { return fabsf(a - b) <= tol; };
        simLoopPacienteSempre(false);
        simSensorsSetMute(false);
        examFlowAbort();
        examFlowInit();                         /* nenhum exame */
        simSensorsUseLoop();                    /* recomeca da linha 1 */
        navCheck("PEN-142: preparo: sem exame o paciente nao esta ligado",
                 !examFlowPatientConnected());

        const QString csv = QDir::tempPath() + "/hmbl_pen142_demo.csv";
        QFile::remove(csv);
        simulateExamRecording(QDir::toNativeSeparators(csv).toLocal8Bit().constData());

        examInfo_t inf[1];
        const uint32_t nl = examStoreList(inf, 1, 0);
        const uint32_t id = nl ? inf[0].id : 0u;
        const uint32_t amostras = nl ? examStoreSampleCount(id) : 0u;
        uint32_t lidas = 0, comPaciente = 0, estavelSemPaciente = 0, marcadores = 0;
        bool marcadorNa61 = false;
        examSample_t s0 = {}, s1 = {};
        for(uint32_t i = 0; i < amostras; i++) {
            examSample_t s = {};
            if(!examStoreReadSample(id, i, &s)) continue;
            lidas++;
            if(i == 0) s0 = s;
            if(i == 1) s1 = s;
            if(s.VO2 > 0.0f && s.VCO2 > 0.0f) comPaciente++;
            else if(s.flags & EXAM_FLAG_STEADY) estavelSemPaciente++;
            if(s.flags & EXAM_FLAG_MARKER) { marcadores++; if(i == 60) marcadorNa61 = true; }
        }
        navCheck("PEN-142: a gravacao de demonstracao tem as 180 amostras, todas lidas",
                 nl == 1u && amostras == 180u && lidas == 180u);
        navCheck("PEN-142: as 180 amostras sao do paciente (VO2 e VCO2 > 0), nenhuma do ar",
                 comPaciente == 180u);
        navCheck("PEN-142: a amostra 1 e a linha 1 do exame (VO2 340, VCO2 270, FeCO2 2,41)",
                 perto(s0.VO2, 340.0f, 0.05f) && perto(s0.VCO2, 270.0f, 0.05f) &&
                 perto(s0.FeCO2, 2.41f, 0.005f));
        navCheck("PEN-142: a amostra 2 e a linha 2 (VO2 362,5, VCO2 285)",
                 perto(s1.VO2, 362.5f, 0.05f) && perto(s1.VCO2, 285.0f, 0.05f));
        navCheck("PEN-142: nenhuma amostra sem paciente sai estavel",
                 estavelSemPaciente == 0u);
        /* vizinhos: o que nao devia mudar */
        navCheck("PEN-142: vizinho: o marcador segue so na amostra 61",
                 marcadores == 1u && marcadorNa61);
        navCheck("PEN-142: vizinho: o CSV de demonstracao continua saindo",
                 QFileInfo::exists(csv));
        sensorsTick(500);
        navCheck("PEN-142: depois da gravacao, sem exame, o sensor volta ao ar (VO2 0, FeCO2 0,03)",
                 hmbl.sensorData.VO2 == 0.0f && hmbl.sensorData.VCO2 == 0.0f &&
                 perto(hmbl.sensorData.FeCO2, 0.03f, 0.005f));

        if(nl) examStoreDelete(id);
        QFile::remove(csv);
    }
}

/* PEN-119, PEN-120, PEN-129 */
static void runPendencias0312bTelasTests()
{
/* Includes/declaracoes extras para runPendencias0312bTests():
 *   #include "misc/lv_timer_private.h"   (le lv_anim_get_timer()->period; mesmo estilo do
 *                                          "display/lv_display_private.h" ja incluido)
 *   gui/splash.h, calPatients.h e general.h ja estao incluidos; splash.h ganhou
 *   SplashShineForTest, SplashShineDoneForTest e SplashLogoForTest.
 * Usa os helpers que ja existem: b1Prepara, ap1Nome, smPasso, passaTempoDaTela e navCheck.
 * ATENCAO, A-11 (lvglsimulator.cpp:5583): trocar "Ardosia" por "Ard\xc3\xb3sia", senao fica vermelho. */

    /* --- PEN-119: nome longo na busca de paciente --- */
    {
        const auto settingsAntes = hmbl.settings;
        const auto pacienteAntes = hmbl.patient;
        b1Prepara();
        /* Maiusculas e acento: largo o bastante para estourar a linha, e o corte
         * tem de respeitar o UTF-8. 46 bytes, cabe nos 50 do nome. */
        /* O primeiro nome (46 bytes de letras comuns) cabia inteiro: 686 px de sala.
         * Letras largas no comeco e letras de dois bytes no fim, para o corte
         * cair no meio dos caracteres de dois bytes. 49 bytes, o maximo do campo. */
        static const char * const LONGO = "MMMMMMMMMMMMMMMMMMMMMMMM "
            "\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83\xc3\x83";
        static const char * const CURTO = "Pen Dezenove Curto";
        auto gravaUm = [&](const char * nome) -> uint32_t {
            examFlowStartSetup();
            ap1Nome(nome);              /* depois do cadastro, que reescreve o nome */
            examFlowEnterMonitoring();
            smPasso(2);
            if(!examFlowStartRecording()) return 0u;
            smPasso(80);
            return examFlowFinish();
        };
        auto quandoDe = [](uint32_t id) -> QString {
            examHeader_t h = {};
            struct tm tmv = {};
            if(examStoreReadHeader(id, &h) && appLocalTimeFromEpoch(h.startEpoch, &tmv))
                return QString::asprintf("%02d/%02d/%04d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900);
            return QString::fromUtf8(TXT(STR_NO_DATE));
        };
        auto largura = [](const QString & s) -> int32_t {
            const QByteArray b = s.toUtf8();
            lv_point_t p;
            lv_text_get_size(&p, b.constData(), &lv_font_tt_20, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
            return p.x;
        };
        /* Pela tela: filtro digitado, a linha que aparece, e onde o rotulo termina. */
        auto busca = [&](const char * nome, QString * texto, bool * cabe, int32_t * sala) {
            loadCalPatientsScreen();
            lv_textarea_set_text(calPatientsFilter(), nome);
            lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
            lv_obj_update_layout(lv_screen_active());
            lv_obj_t * row = calPatientsRow(0);
            lv_obj_t * lb  = calPatientsRowLabel(0);
            lv_area_t c, l;
            lv_obj_get_content_coords(row, &c);
            lv_obj_get_coords(lb, &l);
            *texto = (patientArchiveCount() == 1u && !lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN))
                     ? QString::fromUtf8(lv_label_get_text(lb))
                     : QString("(%1 linhas)").arg(patientArchiveCount());
            *cabe = (l.x2 <= c.x2);
            *sala = c.x2 - l.x1 + 1;
            lv_textarea_set_text(calPatientsFilter(), "");
            lv_obj_send_event(calPatientsFilter(), LV_EVENT_VALUE_CHANGED, NULL);
        };

        const uint32_t idL = gravaUm(LONGO);
        const uint32_t idC = gravaUm(CURTO);
        QString longo, curto;
        bool cabeL = false, cabeC = false;
        int32_t salaL = 0, salaC = 0;
        busca(LONGO, &longo, &cabeL, &salaL);
        busca(CURTO, &curto, &cabeC, &salaC);
        navLog << QString("      PEN-119: longa \"%1\" (cabe %2, sala %3 px)").arg(longo).arg(cabeL).arg(salaL);
        navLog << QString("      PEN-119: curta \"%1\" (cabe %2)").arg(curto).arg(cabeC);

        const QString nomeL = QString::fromUtf8(LONGO);
        const int corte = longo.indexOf("   ");            /* o nome nao tem espaco triplo */
        const QString parteNome = corte > 0 ? longo.left(corte) : QString();
        const QString cauda     = corte > 0 ? longo.mid(corte)  : QString();
        navLog << QString("      PEN-119: ids %1 e %2, corte %3, largura do nome inteiro com a cauda %4 px")
                      .arg(idL).arg(idC).arg(corte).arg(largura(nomeL + cauda));
        navCheck("PEN-119: preparacao, dois pacientes gravados e o nome longo inteiro nao caberia na linha",
                 idL != 0u && idC != 0u && corte > 0 && largura(nomeL + cauda) > salaL);
        navCheck("PEN-119: nome longo sai encurtado com reticencias, e a linha inteira cabe no botao",
                 cabeL && parteNome.endsWith("...") && parteNome.length() > 3 &&
                 nomeL.startsWith(parteNome.left(parteNome.length() - 3)) &&
                 !parteNome.contains(QChar(0xFFFD)));
        navCheck("PEN-119: e o fim da linha sai inteiro: 1 exame e a data do exame",
                 cauda.endsWith(QString(" 1 %1   %2").arg(QString::fromUtf8(txtExams(1)), quandoDe(idL))));
        navCheck("PEN-119: nome curto sai inteiro, sem reticencias, com a mesma cauda (o vizinho)",
                 cabeC && curto.startsWith(QString::fromUtf8(CURTO) + "   ") && !curto.contains("...") &&
                 curto.endsWith(QString(" 1 %1   %2").arg(QString::fromUtf8(txtExams(1)), quandoDe(idC))));

        for(uint32_t id : { idL, idC }) if(id) examStoreDelete(id);
        hmbl.patient  = pacienteAntes;
        hmbl.settings = settingsAntes;
    }

    /* --- PEN-120: acentos na escolha de tema --- */
    {
        const auto linguaAntes = hmbl.settings.general.idiom;
        loadGeneralScreen();
        lv_obj_t * dd = generalThemeDropdown();
        auto opcoes = [&](systemLang_t l) -> QString {
            hmbl.settings.general.idiom = l;
            generalTranslateWidgets();
            return dd ? QString::fromUtf8(lv_dropdown_get_options(dd)) : QString();
        };
        auto dica = [&](systemLang_t l) -> QString {
            hmbl.settings.general.idiom = l;
            return QString::fromUtf8(TXT(STR_GEN_THEME_HINT));
        };
        const QString pt = opcoes(PORTUGUESE), en = opcoes(ENGLISH), es = opcoes(SPANISH);
        const QString dPt = dica(PORTUGUESE), dEn = dica(ENGLISH), dEs = dica(SPANISH);
        hmbl.settings.general.idiom = linguaAntes;
        generalTranslateWidgets();
        navLog << QString("      PEN-120: \"%1\" / \"%2\" / \"%3\"").arg(pt, dPt, dEs);

        navCheck("PEN-120: o seletor de tema, pela tela, diz Ard\xc3\xb3sia com acento",
                 pt == QString::fromUtf8("Ard\xc3\xb3sia\nClaro\nAlto contraste"));
        navCheck("PEN-120: a dica do tema diz pr\xc3\xb3ximo com acento, em portugues e espanhol",
                 dPt == QString::fromUtf8("Vale no pr\xc3\xb3ximo arranque do aparelho.") &&
                 dEs == QString::fromUtf8("Se aplica en el pr\xc3\xb3ximo arranque."));
        navCheck("PEN-120: ingles e as outras opcoes nao mudam (o vizinho)",
                 en == "Slate\nLight\nHigh contrast" && es == "Pizarra\nClaro\nAlto contraste" &&
                 dEn == "Takes effect on the next start-up.");
        lv_font_glyph_dsc_t g20 = {}, g16 = {};
        const bool tem20 = lv_font_get_glyph_dsc(&lv_font_tt_20, &g20, 0xF3, 0);
        const bool tem16 = lv_font_get_glyph_dsc(&lv_font_tt_16, &g16, 0xF3, 0);
        navCheck("PEN-120: as fontes do seletor (tt_20) e da dica (tt_16) desenham o o agudo elas mesmas",
                 tem20 && g20.resolved_font == &lv_font_tt_20 && g20.box_w > 0 &&
                 tem16 && g16.resolved_font == &lv_font_tt_16 && g16.box_w > 0);
    }

    /* --- PEN-129: o brilho da abertura termina tambem ao apagar a pagina --- */
    {
        /* No relogio virtual (03/12/2026): no real, os 400 ms de espera sao 40
         * msleep(10) com desenho, e com a maquina ocupada passavam dos 1550 ms
         * do brilho -- a preparacao falhou uma vez na linha de base de um
         * controle. Continuo na ida e na volta: o tique nunca anda para tras. */
        const bool virtualAntes = s_tickVirtual;
        if(!virtualAntes) {
            s_tickVirtualMs = (qint64)lv_tick_get() - s_tickSalto;
            s_tickVirtual = true;
        }
        lv_timer_t * tAnim = lv_anim_get_timer();
        SplashShineForTest();                       /* startShine de verdade */
        lv_obj_t * pagina = wd_splashPage;
        passaTempoDaTela(400);                      /* no meio: 150 ms de espera + 1400 */
        navCheck("PEN-129: preparacao, o brilho real corre preso a pagina, com o temporizador a 8 ms",
                 pagina != NULL && lv_anim_get(pagina, NULL) != NULL && !SplashShineDoneForTest() &&
                 SplashLogoForTest() != NULL && tAnim->period == 8u);
        if(pagina) lv_obj_delete(pagina);
        navCheck("PEN-129: apagar a pagina no meio do brilho encerra o brilho e devolve o periodo de sempre",
                 SplashShineDoneForTest() && tAnim->period == (uint32_t)LV_DEF_REFR_PERIOD);
        navCheck("PEN-129: e nao deixa a marca nem a pagina apontando para objeto apagado",
                 SplashLogoForTest() == NULL && wd_splashPage == NULL);

        /* O vizinho: o brilho que corre ate o fim termina como antes, e a marca
         * continua valendo enquanto a pagina vive. */
        SplashShineForTest();
        pagina = wd_splashPage;
        passaTempoDaTela(1900);
        navCheck("PEN-129: o brilho que corre ate o fim termina sozinho, e a marca segue com a pagina viva (o vizinho)",
                 pagina != NULL && SplashShineDoneForTest() && lv_anim_get(pagina, NULL) == NULL &&
                 tAnim->period == (uint32_t)LV_DEF_REFR_PERIOD &&
                 SplashLogoForTest() != NULL && wd_splashPage == pagina);
        if(wd_splashPage) lv_obj_delete(wd_splashPage);
        lv_timer_set_period(tAnim, LV_DEF_REFR_PERIOD);
        if(!virtualAntes) {
            const uint32_t tVirtual = lv_tick_get();
            s_tickVirtual = false;
            const uint32_t tReal = lv_tick_get();
            if(tVirtual > tReal) s_tickSalto += (qint64)(tVirtual - tReal);
        }
        loadCalHomeScreen();
    }
}

/* ===== runPendencias0312bTests =====
 * Colar INTEIRO (helpers de escopo de arquivo + funcao) DEPOIS de
 * runPendencias0312Tests() e de runPersistenciaTests() no arquivo: usa
 * persRam/persLen/persFalha/persLimites/persReinicia (bloco de persistencia,
 * ~l.5003), r8Gravando() (~l.4046), visiblePageIs(), navCheck(), navLog,
 * examStoreInstallSimBackend() (extern ~l.97), crc32 (crc32.h ja incluido),
 * EXAM_MAGIC (examStore.h), CAL_REF_O2_MIN/MAX (calibration.h),
 * calCalibRefO2Plus/Minus (gui/calCalib.h), loadCalHomeScreen (gui/calHome.h),
 * std::vector (<vector> ja incluido). Nenhum include novo.
 * Chamar runPendencias0312bTests(); logo depois de runPendencias0312Tests();.
 */

/* PEN-115: backend de exame em RAM que falha SO o que o caso pede. O do
 * simulador falha todas as escritas de uma vez, e a nota grava o texto e depois
 * o cabecalho: para ver o segundo falhar com o primeiro gravado, e preciso
 * falhar so o deslocamento 0. */
static uint8_t  p115Arq[65536];   /* 108 + 256 notas x 64 = 16.492 B antes da 1a amostra */
static uint32_t p115Tam;
static bool     p115Existe, p115FalhaCab, p115FalhaRemove;
static int      p115FalhasRemove;  /* recusa so as N primeiras remocoes (segunda tentativa) */
static uint32_t p115TamFixo;       /* != 0: size() defasado, como FatFS sem f_sync */
static bool     p115Init(void) { return true; }
static uint32_t p115Create(void)
{
    memset(p115Arq, 0, sizeof(p115Arq));
    p115Tam = 0u;
    p115Existe = true;
    return 115u;
}
static bool p115Write(uint32_t id, uint32_t off, const void * d, uint32_t n)
{
    if(id != 115u || !p115Existe) return false;
    if(p115FalhaCab && off == 0u) return false;            /* so o cabecalho */
    if(off > sizeof(p115Arq) || n > sizeof(p115Arq) - off) return false;
    memcpy(p115Arq + off, d, n);
    if(off + n > p115Tam) p115Tam = off + n;
    return true;
}
static bool p115Read(uint32_t id, uint32_t off, void * d, uint32_t n)
{
    if(id != 115u || !p115Existe || off > p115Tam || n > p115Tam - off) return false;
    memcpy(d, p115Arq + off, n);
    return true;
}
static uint32_t p115Size(uint32_t id)
{
    if(id != 115u || !p115Existe) return 0u;
    return p115TamFixo ? p115TamFixo : p115Tam;
}
static uint32_t p115List(uint32_t * ids, uint32_t max, uint32_t skip)
{
    if(!p115Existe || max == 0u || skip != 0u) return 0u;
    ids[0] = 115u;
    return 1u;
}
static uint32_t p115Count(void) { return p115Existe ? 1u : 0u; }
static bool p115Remove(uint32_t id)
{
    if(p115FalhaRemove || id != 115u || !p115Existe) return false;
    if(p115FalhasRemove > 0) { p115FalhasRemove--; return false; }
    p115Existe = false;
    p115Tam = 0u;
    return true;
}
static const examBackend_t p115Be = {
    p115Init, p115Create, p115Write, p115Read, p115Size,
    p115List, p115Count, p115Remove, NULL, NULL, NULL,
};

/* Pendencias de 03/12/2026, segunda leva, sem o kit:
 *  PEN-115: examStore ignorava a falha do cabecalho da nota e a do remover;
 *  PEN-116: magico proprio dos limites, lendo ainda o antigo;
 *  PEN-117: referencia do cilindro em centesimos inteiros;
 *  PEN-169: tabela das entradas de tela do examFlow, uma origem proibida por caso. */
static void runPendencias0312bLogicaTests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    hmbl.settings.general.sampleIntervalS = 10;

    /* ===== PEN-115: nota e abortar com o backend que falha ===== */
    {
        examFlowAbort();                       /* fecha o que houver no backend do simulador */
        p115FalhaCab = p115FalhaRemove = false;
        p115FalhasRemove = 0;
        p115TamFixo = 0u;
        p115Existe = false;
        examStoreSetBackend(&p115Be);
        examStoreInit();

        const uint32_t id = r8Gravando();      /* t = 0, 10 e 20 s gravados */
        examFlowMarker();
        examTimerTick(10000);                  /* a amostra marcada */
        const uint32_t tMarca = examFlowElapsedSec();
        const bool prep = (id == 115u) && examFlowState() == EXAM_RECORDING &&
                          examFlowMarkerCount() == 1u && examStoreNoteCount() == 0u;
        navLog << QString("      PEN-115: id %1, estado %2, marcadores %3, notas %4, t da marca %5")
                      .arg(id).arg((int)examFlowState()).arg(examFlowMarkerCount())
                      .arg(examStoreNoteCount()).arg(tMarca);
        navCheck("PEN-115: preparacao, gravando no backend de RAM com um marcador e nenhuma nota", prep);

        /* o texto vai para a vaga, o cabecalho com a contagem e recusado */
        p115FalhaCab = true;
        const bool aceitou = examFlowMarkerNote("PEN115-A");
        const uint16_t notasDepois = examStoreNoteCount();
        navCheck("PEN-115: com o cabecalho recusado, a nota devolve falso e a contagem nao anda",
                 prep && !aceitou && notasDepois == 0u);

        /* o vizinho: a amostra nao depende do cabecalho (so a cada 60) */
        examTimerTick(10000);
        navCheck("PEN-115: com o cabecalho recusado, a amostra seguinte grava sem falha de gravacao (o vizinho)",
                 prep && !alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        p115FalhaCab = false;

        const bool aceitouB = examFlowMarkerNote("PEN115-B");
        examNote_t n0;
        memset(&n0, 0, sizeof(n0));
        const bool leu = examStoreNoteAt(0u, &n0);
        examHeader_t h;
        const bool cab = examStoreReadHeader(115u, &h);
        navLog << QString("      PEN-115: nota seguinte %1, notas %2, vaga 0 '%3' em t = %4, noteCount no disco %5")
                      .arg(aceitouB).arg(examStoreNoteCount()).arg(QString::fromUtf8(n0.text))
                      .arg(n0.t_s).arg(cab ? h.noteCount : 999u);
        navCheck("PEN-115: com o cabecalho de volta, a nota seguinte ocupa a vaga 0, e o disco conta 1",
                 prep && aceitouB && examStoreNoteCount() == 1u && leu &&
                 QString::fromUtf8(n0.text) == "PEN115-B" && n0.t_s == tMarca &&
                 cab && h.noteCount == 1u);

        /* nota pendente: e o gravaAmostra que a leva ao disco, e a tela ja disse
         * "Nota registrada" (AUD-CORE-APP-006): a recusa tem de virar alarme */
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
        examFlowMarker();
        const bool pendente = examFlowMarkerNote("PEN115-C");
        p115FalhaCab = true;
        examTimerTick(10000);
        p115FalhaCab = false;
        navCheck("PEN-115: nota pendente com o cabecalho recusado acende a falha de gravacao e nao conta",
                 prep && pendente && examFlowMarkerCount() == 2u &&
                 alarmsTechActive(ALARM_TECH_STORAGE_FAIL) && examStoreNoteCount() == 1u);
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);

        /* PEN-111, segunda revisao de 03/12: o exame QUE GRAVA nao e cortado
         * pelo tamanho. Com size() defasado (so o cabecalho e as vagas de
         * nota, nenhuma amostra), o recorte o zeraria. */
        {
            examHeader_t hg;
            p115TamFixo = 108u + 256u * 64u;
            const bool leuG = examStoreReadHeader(115u, &hg);
            const uint32_t cortG = examStoreSamplesCut(115u);
            p115TamFixo = 0u;
            navLog << QString("      PEN-111: gravando com size() defasado, contagem %1, cortadas %2")
                          .arg(leuG ? hg.sampleCount : 999u).arg(cortG);
            navCheck("PEN-111: o exame que grava nao e cortado por um size() defasado",
                     prep && leuG && hg.sampleCount > 0u && cortG == 0u);
        }

        /* abortar com o remover recusado */
        p115FalhaRemove = true;
        const bool abortou = examStoreAbort();
        p115FalhaRemove = false;
        navCheck("PEN-115: o remover que falha faz examStoreAbort devolver falso, e a gravacao acaba",
                 prep && !abortou && p115Existe && examStoreRecordingId() == 0u &&
                 !examStoreIsRecording());
        examFlowAbort();
        const bool semNada = !examStoreAbort();
        const bool b2 = examStoreBegin(1u, 10000u);
        const bool abortou2 = examStoreAbort();
        navCheck("PEN-115: sem gravacao devolve falso; com o remover bom, verdadeiro e o arquivo sai (o vizinho)",
                 semNada && b2 && abortou2 && !p115Existe);

        /* segunda tentativa: a primeira remocao falha, a segunda tira o arquivo */
        const bool b3 = examStoreBegin(1u, 10000u);
        p115FalhasRemove = 1;
        const bool abortou3 = examStoreAbort();
        const int sobrou = p115FalhasRemove;
        p115FalhasRemove = 0;
        navCheck("PEN-115: a remocao que falha uma vez e tentada de novo, e o arquivo sai",
                 b3 && abortou3 && !p115Existe && sobrou == 0);

        /* pelo examFlow: o Abortar com o remover recusado guarda o id */
        const uint32_t idF = r8Gravando();
        p115FalhaRemove = true;
        examFlowAbort();
        p115FalhaRemove = false;
        const uint32_t ficou = examFlowDescarteQueFicou();
        navLog << QString("      PEN-115: gravando %1, descarte que ficou %2, arquivo %3")
                      .arg(idF).arg(ficou).arg(p115Existe);
        navCheck("PEN-115: o Abortar cujo arquivo nao sai guarda o id dele",
                 idF == 115u && ficou == 115u && p115Existe);
        /* o vizinho: o descarte seguinte que da certo apaga a marca */
        const uint32_t idG = r8Gravando();
        examFlowAbort();
        navCheck("PEN-115: o descarte seguinte que da certo zera o id guardado (o vizinho)",
                 idG == 115u && examFlowDescarteQueFicou() == 0u && !p115Existe);

        /* terceira revisao de 04/12: cada chamador do descarte, nao so o
         * Abortar. Cadastro novo com gravacao em curso e o remover recusado. */
        const uint32_t idS = r8Gravando();
        p115FalhaRemove = true;
        examFlowStartSetup();
        p115FalhaRemove = false;
        const uint32_t ficouS = examFlowDescarteQueFicou();
        navCheck("PEN-115: cadastro novo durante a gravacao, com o remover recusado, guarda o id",
                 idS == 115u && ficouS == 115u && p115Existe && examFlowState() == EXAM_SETUP);
        examFlowAbort();
        p115Existe = false;
        /* o id do caso anterior sai por um descarte que da certo: sem isso o
         * caso seguinte leria o 115 velho e passaria verde (controle C6). */
        (void)r8Gravando();
        examFlowAbort();
        const bool limpo = examFlowDescarteQueFicou() == 0u && !p115Existe;

        /* Inicio recusado pelo MAG (desfazInicio), com o remover recusado. */
        smMudo = false;
        smRecusa = false;
        smPaciente(250.0f);
        sensorsSetBackend(&smBackend);
        sensorsInit();
        magSetTransport(magTransporteDeTeste);
        magEsperaConfirmacao(true);
        calFactorsMarkDone(appNowEpoch());
        zmPronto();
        const bool gD = examFlowStartRecording();
        const uint32_t idD = examStoreRecordingId();
        p115FalhaRemove = true;
        zmRecusa();
        zmTela();
        p115FalhaRemove = false;
        const uint32_t ficouD = examFlowDescarteQueFicou();
        navLog << QString("      PEN-115: inicio recusado, gravava %1, estado %2, descarte que ficou %3")
                      .arg(idD).arg((int)examFlowState()).arg(ficouD);
        navCheck("PEN-115: inicio recusado pelo MAG, com o remover recusado, guarda o id",
                 limpo && gD && idD == 115u && examStoreRecordingId() == 0u && ficouD == 115u && p115Existe);
        examFlowAbort();
        p115Existe = false;
        magEsperaConfirmacao(false);
        magSetTransport(nullptr);
        magReset();
        magProtoReset();
        hmbl.monitor.urineN_dg = 0u;
        simSensorsSetMute(false);
        simSensorsUseLoop();

        examStoreInstallSimBackend();          /* devolve o backend da bateria */
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
        alarmsInit();
    }

    /* ===== PEN-117: referencia do cilindro em centesimos, pelo botao ===== */
    {
        calFactorsRestoreDefaults();
        loadCalCalibScreen();
        const float co2Antes = calFactorsRefCO2();
        const float o2Inicio = calFactorsRefO2();
        for(int i = 0; i < 100; i++) lv_obj_send_event(calCalibRefO2Plus(), LV_EVENT_CLICKED, NULL);
        const float o2Cem = calFactorsRefO2();
        for(int i = 0; i < 400; i++) lv_obj_send_event(calCalibRefO2Plus(), LV_EVENT_CLICKED, NULL);
        const float o2Teto = calFactorsRefO2();          /* 450 passos bastam; 500 insistem */
        for(int i = 0; i < 900; i++) lv_obj_send_event(calCalibRefO2Minus(), LV_EVENT_CLICKED, NULL);
        const float o2Piso = calFactorsRefO2();          /* 850 passos bastam */
        navLog << QString("      PEN-117: O2 %1 -> 100 toques %2 -> teto %3 -> piso %4; CO2 %5 -> %6")
                      .arg(o2Inicio, 0, 'f', 6).arg(o2Cem, 0, 'f', 6).arg(o2Teto, 0, 'f', 6)
                      .arg(o2Piso, 0, 'f', 6).arg(co2Antes, 0, 'f', 6).arg(calFactorsRefCO2(), 0, 'f', 6);
        navCheck("PEN-117: preparacao, a referencia de O2 parte de 16,00", o2Inicio == 16.00f);
        navCheck("PEN-117: cem toques no + levam 16,00 a 17,00 exatos, sem erro acumulado",
                 o2Inicio == 16.00f && o2Cem == 17.00f);
        navCheck("PEN-117: o + chega ao teto exato da faixa (20,50) e para nele",
                 o2Teto == CAL_REF_O2_MAX);
        navCheck("PEN-117: o - chega ao piso exato da faixa (12,00) e para nele",
                 o2Piso == CAL_REF_O2_MIN);
        navCheck("PEN-117: os botoes do O2 nao mexem na referencia de CO2 (o vizinho)",
                 calFactorsRefCO2() == co2Antes);
        calFactorsRestoreDefaults();
    }

    /* ===== PEN-169: as entradas de tela por origem ===== */
    {
        std::vector<uint32_t> encerrados;
        /* A preparacao vai pelos caminhos do fluxo (StartSetup, SetupDone,
         * CalibrationPassed, gravar e finalizar), e cada caso confere que a
         * origem foi alcancada: sem isso uma origem errada passaria verde. */
        auto poe = [&](examState_t o) -> bool {
            examFlowAbort();
            switch(o) {
            case EXAM_IDLE:        break;
            case EXAM_SETUP:       examFlowStartSetup(); break;
            case EXAM_CALIBRATING: examFlowStartSetup(); examFlowSetupDone(); break;
            case EXAM_READY:       examFlowStartSetup(); examFlowSetupDone(); examFlowCalibrationPassed(); break;
            case EXAM_RECORDING:   r8Gravando(); break;
            case EXAM_FINISHED: {
                r8Gravando();
                const uint32_t idF = examFlowFinish();
                if(idF) encerrados.push_back(idF);
                break;
            }
            }
            return examFlowState() == o;
        };

        /* origens proibidas, uma por caso */
        {
            const bool prep = poe(EXAM_RECORDING);
            const uint32_t id = examStoreRecordingId();
            examFlowEnterSetup();
            navCheck("PEN-169: de RECORDING, examFlowEnterSetup nao troca o estado nem abre o cadastro",
                     prep && id != 0u && examFlowState() == EXAM_RECORDING &&
                     examStoreRecordingId() == id && visiblePageIs("calorimetro"));
        }
        {
            const bool prep = poe(EXAM_RECORDING);
            const uint32_t id = examStoreRecordingId();
            examFlowEnterCalibration();
            navCheck("PEN-169: de RECORDING, examFlowEnterCalibration nao troca o estado nem abre a calibracao",
                     prep && id != 0u && examFlowState() == EXAM_RECORDING &&
                     examStoreRecordingId() == id && visiblePageIs("calorimetro"));
        }
        {
            const bool prep = poe(EXAM_RECORDING);
            const uint32_t id = examStoreRecordingId();
            loadCalHomeScreen();
            examFlowEnterMonitoring();
            navCheck("PEN-169: de RECORDING, examFlowEnterMonitoring abre a tela e segue gravando o mesmo exame",
                     prep && id != 0u && examFlowState() == EXAM_RECORDING &&
                     examStoreRecordingId() == id && visiblePageIs("calorimetro"));
        }
        {
            const bool prep = poe(EXAM_FINISHED);
            const uint32_t id = examFlowLastExamId();
            loadCalHomeScreen();
            examFlowEnterMonitoring();
            navCheck("PEN-169: de FINISHED, examFlowEnterMonitoring abre a tela e mantem o encerrado (D-12)",
                     prep && id != 0u && examFlowState() == EXAM_FINISHED &&
                     examFlowMonitorExamId() == id && visiblePageIs("calorimetro"));
        }

        /* o vizinho: toda origem permitida da tabela entra como antes */
        const examState_t origens[] = { EXAM_IDLE, EXAM_SETUP, EXAM_CALIBRATING, EXAM_READY, EXAM_FINISHED };
        QString falhasCad, falhasCal, falhasMon;
        for(examState_t o : origens) {
            const bool p1 = poe(o);
            examFlowEnterSetup();
            if(!(p1 && examFlowState() == EXAM_SETUP && visiblePageIs("paciente")))
                falhasCad += QString(" %1").arg((int)o);

            const bool p2 = poe(o);
            examFlowEnterCalibration();
            if(!(p2 && examFlowState() == EXAM_CALIBRATING && visiblePageIs("calibracao")))
                falhasCal += QString(" %1").arg((int)o);

            if(o == EXAM_FINISHED) continue;     /* proibida para a monitoracao: caso acima */
            const bool p3 = poe(o);
            loadCalHomeScreen();
            examFlowEnterMonitoring();
            if(!(p3 && examFlowState() == EXAM_READY && visiblePageIs("calorimetro")))
                falhasMon += QString(" %1").arg((int)o);
        }
        navLog << QString("      PEN-169: origens que falharam: cadastro [%1], calibracao [%2], monitoracao [%3]")
                      .arg(falhasCad, falhasCal, falhasMon);
        navCheck("PEN-169: das origens permitidas (IDLE, SETUP, CALIBRATING, READY, FINISHED), examFlowEnterSetup leva ao cadastro",
                 falhasCad.isEmpty());
        navCheck("PEN-169: das origens permitidas, examFlowEnterCalibration leva a calibracao",
                 falhasCal.isEmpty());
        navCheck("PEN-169: das origens permitidas (IDLE, SETUP, CALIBRATING, READY), examFlowEnterMonitoring leva a READY",
                 falhasMon.isEmpty());

        examFlowAbort();
        for(uint32_t id : encerrados) if(id) examStoreDelete(id);
        examFlowCheckInterrupted();
    }

    /* ===== PEN-116: magico proprio dos limites, lendo ainda o antigo ===== */
    {
        persLen[1] = 0u;
        persFalha[1] = false;
        alarmStoreInstall(&persLimites);
        persReinicia();
        hmbl.settings.Alarms[VO2].max       = 465;
        hmbl.settings.Alarms[VO2].maxEnable = true;
        const bool gravou = alarmStoreSaveIfChanged() && persLen[1] == 64u;
        uint32_t magico = 0u;
        memcpy(&magico, persRam[1], sizeof(magico));
        navLog << QString("      PEN-116: magico gravado 0x%1").arg(magico, 8, 16, QChar('0'));
        navCheck("PEN-116: o bloco de limites grava com magico proprio (MDCL), e nao o EXAM_MAGIC do exame",
                 gravou && magico == 0x4D44434Cu && magico != EXAM_MAGIC);

        /* Forja: o mesmo bloco com outro magico e o CRC refeito (60 bytes,
         * guardado no fim), como no caso B-7. */
        auto poeMagico = [](uint32_t m) {
            memcpy(persRam[1], &m, sizeof(m));
            const uint32_t c = crc32(persRam[1], 60u);
            memcpy(persRam[1] + 60, &c, sizeof(c));
        };

        poeMagico(0x4D444341u);                /* "MDCA": quem gravou antes de 03/12 */
        persReinicia();
        navCheck("PEN-116: bloco gravado com o magico antigo (MDCA) ainda carrega os limites, sem limites perdidos",
                 gravou && alarmStoreLastResult() == ALARM_STORE_OK &&
                 hmbl.settings.Alarms[VO2].max == 465 && hmbl.settings.Alarms[VO2].maxEnable &&
                 !alarmsTechActive(ALARM_TECH_LIMITS_LOST));

        const bool regravou = alarmStoreSaveIfChanged();
        memcpy(&magico, persRam[1], sizeof(magico));
        persReinicia();
        navCheck("PEN-116: a primeira gravacao depois do antigo regrava com o magico novo e os mesmos limites",
                 regravou && magico == 0x4D44434Cu && alarmStoreLastResult() == ALARM_STORE_OK &&
                 hmbl.settings.Alarms[VO2].max == 465);

        poeMagico(0x4D444343u);                /* "MDCC", o da calibracao: nao e de limites */
        persReinicia();
        navCheck("PEN-116: bloco com magico de outro store e recusado, com limites perdidos (o vizinho)",
                 alarmStoreLastResult() == ALARM_STORE_REJECTED &&
                 alarmsTechActive(ALARM_TECH_LIMITS_LOST) &&
                 hmbl.settings.Alarms[VO2].max != 465);

        alarmStoreInstall(NULL);
        persLen[1] = 0u;
        alarmsInit();
    }

    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    calorimeterTranslateWidgets();
    loadCalHomeScreen();
}

/* Nenhum include novo: usa calCharts.h (calChartsGasesArray, calChartsRqArray,
 * calChartsEnergyLabel, calChartsWhoLabel, calChartsSpanText, calChartsSpanMinutes,
 * calChartsViewBack, calChartsMirrorRunning, calChartsMirrorTickForTest,
 * calChartsTileview, calChartsGasesChart, calChartsLiveButton, wd_calChartsPage),
 * calResults.h (loadCalResultsScreenFor, calResultsTrendsButton) e os auxiliares
 * ja definidos antes no arquivo: b1Prepara, smPasso, smPaciente, ap1Toca,
 * adArrasta, adTileAtivo, settleAnims, passaTempoDaTela, zmPronto, zmLivre,
 * zmRecusa, zmTela, magTransporteDeTeste. Colar DEPOIS de runPendencias0312Tests
 * e chamar runPendencias0312bTests() logo depois de runPendencias0312Tests(). */

/* Pendencias de 03/12/2026, segunda leva (sem o kit):
 *  PEN-128: a trava de gesto nao tratava LV_EVENT_INDEV_RESET, e a bateria nao
 *           tinha PRESS_LOST, troca de tela no meio do arraste nem arraste
 *           comecado na faixa da escala;
 *  PEN-127: o grafico ampliado aberto durante um "Repetir" recusado mostrava o
 *           exame desfeito ate sair e entrar. */
static void runPendencias0312bGraficosTests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    b1Prepara();

    /* --- PEN-128: a trava de gesto, pelo dedo --- */
    {
        examFlowAbort();
        examFlowEnterMonitoring();
        smPasso(2);
        const bool gravando = examFlowStartRecording();
        smPasso(1500, true);                       /* 12,5 min: maior que a janela de 10 min */
        loadCalorimeterScreen();
        ap1Toca(calorimeterGasChart());            /* o ampliado pelo toque, ao vivo */
        settleAnims();
        lv_obj_t * ch = calChartsGasesChart();
        lv_obj_t * tv = calChartsTileview();
        lv_obj_update_layout(ch);
        lv_area_t a;
        lv_obj_get_coords(ch, &a);
        const int32_t cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;

        /* O teto do arraste (panBy): o comeco do exame encostado na borda. A
         * janela, a 10 s, tem minutos * 6 amostras. Conferido antes e depois do
         * gesto, para uma amostra que entre no meio nao virar falha falsa. */
        const uint32_t janela = calChartsSpanMinutes() * 60u / 10u;
        auto teto = [&]() {
            const uint32_t n = examStoreSampleCount(examStoreRecordingId());
            return n > janela ? n - janela : 0u;
        };
        const uint32_t tetoAntes = teto();
        auto chegou = [&](uint32_t b) { return b > 0u && b >= tetoAntes && b <= teto(); };

        QVector<QPoint> lado;                      /* de lado, 332 px: passa do teto no grafico e no tile */
        lado << QPoint(12, 2);
        for(int i = 1; i <= 8; i++) lado << QPoint(12 + 40 * i, 2);

        /* 1. lv_indev_reset no meio do arraste no tempo (B-4). */
        bool travou1 = false;
        uint32_t back1 = 0;
        adArrasta(cx - 200, cy, lado, [&] {
            travou1 = !lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE);
            back1 = calChartsViewBack();
            lv_indev_reset(NULL, NULL);            /* o que uma troca de tela ou um alarme faria */
        });
        const bool rola1 = lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE);
        navLog << QString("      PEN-128: reset no meio do arraste: travou %1, viewBack %2 (teto %3), tileview rolavel ao soltar %4")
                      .arg(travou1).arg(back1).arg(tetoAntes).arg(rola1);
        navCheck("PEN-128: lv_indev_reset no meio do arraste no tempo devolve a rolagem ao tileview ja ao soltar, e a janela fica onde o dedo a deixou",
                 gravando && travou1 && chegou(back1) && rola1 && calChartsViewBack() == back1 && adTileAtivo() == 0);

        /* 2. PRESS_LOST no lugar do RELEASED (B-5). */
        lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
        const bool vivo2 = calChartsViewBack() == 0u;
        bool travou2 = false;
        uint32_t back2 = 0;
        adArrasta(cx - 200, cy, lado, [&] {
            travou2 = !lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE);
            back2 = calChartsViewBack();
            for(lv_indev_t * i = lv_indev_get_next(NULL); i != NULL; i = lv_indev_get_next(i))
                if(lv_indev_get_type(i) == LV_INDEV_TYPE_POINTER) lv_indev_wait_release(i);
        });
        const bool rola2 = lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE);
        navLog << QString("      PEN-128: PRESS_LOST no arraste: travou %1, viewBack %2, tileview rolavel ao soltar %3")
                      .arg(travou2).arg(back2).arg(rola2);
        navCheck("PEN-128: PRESS_LOST no fim do arraste no tempo devolve a rolagem ao tileview, e a janela fica onde o dedo a deixou",
                 vivo2 && travou2 && chegou(back2) && rola2 && calChartsViewBack() == back2 && adTileAtivo() == 0);

        /* 3. O arraste comecado na faixa da escala (o tile, e nao o grafico). */
        lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
        lv_point_t pe;
        pe.x = a.x1 - 20;
        pe.y = cy;
        const bool naFaixa = lv_indev_search_obj(lv_screen_active(), &pe) == lv_obj_get_parent(ch);
        const int32_t yAntes3 = lv_obj_get_scroll_y(tv);
        QVector<QPoint> ladoSobe;                  /* comeca de lado, sobe 30 px, segue de lado */
        ladoSobe << QPoint(12, 2) << QPoint(14, -30) << QPoint(16, -35);
        for(int i = 1; i <= 8; i++) ladoSobe << QPoint(16 + 40 * i, -30);
        int32_t yMeio3 = 0;
        adArrasta(a.x1 - 20, cy, ladoSobe, [&] { yMeio3 = lv_obj_get_scroll_y(tv); });
        navLog << QString("      PEN-128: arraste na faixa da escala: no tile %1, viewBack %2 (teto %3), tileview %4 -> %5, grafico %6")
                      .arg(naFaixa).arg(calChartsViewBack()).arg(tetoAntes).arg(yAntes3).arg(yMeio3).arg(adTileAtivo());
        navCheck("PEN-128: o arraste no tempo comecado na faixa da escala anda ate o comeco do exame e nao rola o tileview",
                 naFaixa && chegou(calChartsViewBack()) && yMeio3 == yAntes3 && adTileAtivo() == 0 &&
                 lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE));

        /* 4. A tela troca com o dedo no arraste no tempo; solta; reabre pelo toque. */
        lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
        bool travou4 = false;
        adArrasta(cx - 200, cy, lado, [&] {
            travou4 = !lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE);
            loadCalorimeterScreen();               /* a monitoracao volta com o dedo apertado */
        });
        const bool rola4 = lv_obj_has_flag(tv, LV_OBJ_FLAG_SCROLLABLE);
        ap1Toca(calorimeterGasChart());
        settleAnims();
        QVector<QPoint> vertical;
        for(int i = 1; i <= 8; i++) vertical << QPoint(2 * i, -20 * i);
        adArrasta(cx, cy, vertical, [] {});
        navLog << QString("      PEN-128: troca de tela no arraste: travou %1, rolavel ao soltar %2; reaberta, o deslize vai ao grafico %3, viewBack %4")
                      .arg(travou4).arg(rola4).arg(adTileAtivo()).arg(calChartsViewBack());
        navCheck("PEN-128: trocar de tela com o dedo no arraste no tempo: ao soltar o tileview rola, e reaberta a tela o deslize vertical troca de grafico",
                 travou4 && rola4 && adTileAtivo() == 1 && calChartsViewBack() == 0u);

        lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
        loadCalorimeterScreen();
        const uint32_t id128 = examFlowFinish();
        if(id128) examStoreDelete(id128);
        examFlowAbort();
    }

    /* --- PEN-127: o ampliado aberto durante o "Repetir" recusado --- */
    auto p127Vista = []() {                        /* o que o ampliado mostra */
        QByteArray b;
        const int n = (int)calorimeterTrendPoints();
        b.append((const char *)calChartsGasesArray(), n * (int)sizeof(int32_t));
        b.append((const char *)calChartsRqArray(),    n * (int)sizeof(int32_t));
        b.append(QByteArray(lv_label_get_text(calChartsEnergyLabel())) + ";");
        b.append(QByteArray(lv_label_get_text(calChartsWhoLabel())) + ";");
        b.append(QByteArray(calChartsSpanText(0)) + ";");
        b.append(QByteArray::number(calChartsSpanMinutes()) + ";" + QByteArray::number(calChartsViewBack()));
        return b;
    };
    auto p127Energia = []() { return QString::fromUtf8(lv_label_get_text(calChartsEnergyLabel())); };
    auto p127Aberto  = []() { return !lv_obj_has_flag(wd_calChartsPage, LV_OBJ_FLAG_HIDDEN); };

    alarmsInit();
    smPaciente(250.0f);
    magSetTransport(magTransporteDeTeste);
    magEsperaConfirmacao(true);

    /* Um exame salvo antes, para o vizinho do Resultado. */
    zmPronto();
    examFlowStartRecording();
    smPasso(240);                                  /* 2 min */
    const uint32_t idOld = examFlowFinish();
    zmLivre();

    zmPronto();
    examFlowStartRecording();
    smPasso(180);                                  /* 90 s */
    const uint32_t idR = examFlowFinish();
    zmLivre();
    smPasso(3);
    const float kA = calorimeterEnergyKcal();
    loadCalorimeterScreen();
    ap1Toca(calorimeterGasChart());                /* o ampliado do encerrado: a referencia */
    const QByteArray vistaA = p127Vista();
    const QString energiaA = p127Energia();

    loadCalorimeterScreen();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);   /* "Repetir" confirmado */
    const bool repetiu = examFlowState() == EXAM_RECORDING;
    ap1Toca(calorimeterGasChart());                /* o ampliado aberto antes de o MAG responder */
    smPasso(4);
    const QByteArray vistaB = p127Vista();
    const QString energiaB = p127Energia();
    zmRecusa();
    zmTela();                                      /* o tique em que a recusa e tratada, sem timer do LVGL */
    const QByteArray vistaLogo = p127Vista();
    navLog << QString("      PEN-127: encerrado %1 (\"%2\"); no Repetir \"%3\"; logo depois da recusa \"%4\", estado %5")
                  .arg(idR).arg(energiaA).arg(energiaB).arg(p127Energia()).arg((int)examFlowState());
    navCheck("PEN-127: preparacao, encerrado com energia, Repetir aceito e o ampliado aberto nele mostrando outra coisa",
             idOld != 0u && idR != 0u && idOld != idR && kA > 0.5f && repetiu && vistaB != vistaA &&
             examFlowState() == EXAM_FINISHED && examFlowMonitorExamId() == idR && p127Aberto());
    navCheck("PEN-127: Repetir recusado com o ampliado aberto: logo depois da recusa, o ampliado mostra o exame encerrado como ao abri-lo",
             vistaLogo == vistaA);
    passaTempoDaTela(1200);
    navCheck("PEN-127: Repetir recusado com o ampliado aberto: e depois de passar o tempo da tela continua no encerrado",
             p127Aberto() && p127Vista() == vistaA && calChartsMirrorRunning());

    /* Vizinho: o ampliado aberto pelo Resultado de OUTRO exame nao segue nada. */
    loadCalResultsScreenFor(idOld);
    ap1Toca(calResultsTrendsButton());
    const QByteArray vistaRes = p127Vista();
    passaTempoDaTela(1200);
    navLog << QString("      PEN-127: Resultado do exame %1 com a monitoracao no %2: energia \"%3\"")
                  .arg(idOld).arg(examFlowMonitorExamId()).arg(p127Energia());
    navCheck("PEN-127: vizinho, o ampliado aberto pelo Resultado de outro exame fica nele e nao segue a monitoracao",
             p127Aberto() && examFlowMonitorExamId() == idR && p127Energia() == "--" && p127Vista() == vistaRes);

    /* Vizinho: o exame que encerra e fica salvo com o ampliado aberto (o teto de 24 h). */
    zmLivre();
    loadCalorimeterScreen();
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
    const bool repetiuN = examFlowState() == EXAM_RECORDING;
    ap1Toca(calorimeterGasChart());
    smPasso(30);
    const QString quemN = QString::fromUtf8(lv_label_get_text(calChartsWhoLabel()));
    const uint32_t idN = examFlowFinish();
    zmTela();
    passaTempoDaTela(1200);
    navLog << QString("      PEN-127: encerrado %1 com o ampliado aberto: janela %2 min, viewBack %3, energia \"%4\"")
                  .arg(idN).arg(calChartsSpanMinutes()).arg(calChartsViewBack()).arg(p127Energia());
    navCheck("PEN-127: vizinho, o exame que encerra e fica salvo com o ampliado aberto segura a tela nele, na janela de 10 min",
             repetiuN && idN != 0u && examFlowMonitorExamId() == idN && p127Aberto() &&
             calChartsSpanMinutes() == 10u && calChartsViewBack() == 0u &&
             quemN == QString::fromUtf8(lv_label_get_text(calChartsWhoLabel())) && p127Energia() != "--");

    /* O "Iniciar" recusado em Pronto: so o espelho de 500 ms o percebe. */
    zmPronto();
    smPasso(4);
    const bool comecouP = examFlowStartRecording();
    ap1Toca(calorimeterGasChart());
    smPasso(4);
    zmRecusa();
    zmTela();
    passaTempoDaTela(1200);
    calChartsMirrorTickForTest();
    const QByteArray vistaS = p127Vista();
    const QString energiaS = p127Energia();
    loadCalorimeterScreen();
    ap1Toca(calorimeterGasChart());                /* sair e entrar: a referencia */
    const QByteArray vistaR = p127Vista();
    navLog << QString("      PEN-127: inicio recusado em Pronto: energia no ampliado \"%1\", reaberto \"%2\"")
                  .arg(energiaS).arg(p127Energia());
    navCheck("PEN-127: inicio recusado em Pronto com o ampliado aberto: passado o espelho, a tela e a que reabrir daria",
             comecouP && examFlowState() == EXAM_READY && energiaS != "--" && vistaS == vistaR);

    loadCalorimeterScreen();
    examFlowAbort();
    magEsperaConfirmacao(false);
    magSetTransport(nullptr);
    magReset();
    magProtoReset();
    hmbl.monitor.urineN_dg = 0u;
    const uint32_t apaga[] = { idOld, idR, idN };
    for(uint32_t id : apaga) if(id) examStoreDelete(id);
    calChartsSetSource(0);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

static void runPendencias0312bTests()
{
    runPendencias0312bSimTests();
    runPendencias0312bTelasTests();
    runPendencias0312bLogicaTests();
    runPendencias0312bGraficosTests();
}

static void runAuditoriaP1Tests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    const examType_t tipoAntes = hmbl.monitor.examType;
    b1Prepara();
    hmbl.monitor.urineN_dg = 0;

    /* --- AUD-002: a fonte dos graficos --- */
    ap1Nome("Paciente A");
    examFlowEnterMonitoring();
    smPaciente(200.0f); smPasso(2);
    examFlowStartRecording();
    smPasso(1440);
    ap1Toca(calorimeterGasChart());
    ap1Toca(calChartsSpanButton());
    navCheck("AUD-002: gravando, o grafico afastado le o arquivo deste exame (o controle)",
             calChartsSpanMinutes() == 60u && ap1Perto(ap1UltimoGas(), 200));
    loadCalorimeterScreen();
    const uint32_t idA = examFlowFinish();

    examFlowStartSetup();
    ap1Nome("Paciente B");
    examFlowEnterMonitoring();
    smPaciente(300.0f); smPasso(2);
    examFlowStartRecording();
    smPasso(1440);
    ap1Toca(calorimeterGasChart());
    navLog << QString("      AUD-002: exame seguinte aberto pelo toque, janela %1 min, ultimo ponto %2")
                  .arg(calChartsSpanMinutes()).arg(ap1UltimoGas());
    navCheck("AUD-002: o exame seguinte, aberto pelo toque, abre em 10 min, no agora e nele",
             calChartsSpanMinutes() == 10u && calChartsViewBack() == 0u &&
             ap1Perto(ap1UltimoGas(), 300));
    calChartsPanForTest(300);
    navCheck("AUD-002: arrastado no tempo, le o arquivo deste exame, e nao o do anterior",
             calChartsViewBack() > 0u && ap1Perto(ap1UltimoGas(), 300));
    ap1Toca(calChartsSpanButton());
    navCheck("AUD-002: afastado tambem",
             calChartsSpanMinutes() == 60u && ap1Perto(ap1UltimoGas(), 300));

    /* --- AUD-003: o exame salvo, com outro exame ao vivo --- */
    loadCalResultsScreenFor(idA);
    ap1Toca(calResultsTrendsButton());
    navCheck("AUD-003: o exame salvo abre inteiro, com a curva dele (o controle)",
             calChartsSpanMinutes() == 0u && ap1Perto(ap1UltimoGas(), 200));
    ap1Toca(calChartsSpanButton());
    navLog << QString("      AUD-003: um toque na janela, %1 min, ultimo ponto %2")
                  .arg(calChartsSpanMinutes()).arg(ap1UltimoGas());
    navCheck("AUD-003: um toque na janela continua no exame salvo, e nao passa ao buffer ao vivo",
             calChartsSpanMinutes() == 10u && ap1Perto(ap1UltimoGas(), 200));
    navCheck("AUD-003: o tile de energia de um exame salvo nao mostra o total de outro",
             acTexto(calChartsEnergyLabel()) == "--");

    loadCalorimeterScreen();
    ap1Toca(calorimeterGasChart());
    navCheck("AUD-002: saindo de um exame salvo, o toque no grafico volta ao exame da monitoracao",
             calChartsSpanMinutes() == 10u && ap1Perto(ap1UltimoGas(), 300));
    navCheck("AUD-003: e o tile de energia volta ao total dele",
             acTexto(calChartsEnergyLabel()).contains("kcal"));
    ap1Toca(calChartsSpanButton());
    ap1UltimoGas();
    const QString energiaAntes = acTexto(calChartsEnergyLabel());
    smPasso(480);
    ap1UltimoGas();
    navLog << QString("      AUD-003: afastado, energia '%1' e depois '%2'")
                  .arg(energiaAntes, acTexto(calChartsEnergyLabel()));
    navCheck("AUD-003: afastado, o total do exame em curso continua andando",
             acTexto(calChartsEnergyLabel()) != energiaAntes);

    /* O encerrado pela monitoracao: o buffer dela segue recebendo o ar. */
    loadCalorimeterScreen();
    examFlowFinish();
    smPaciente(100.0f);
    smPasso(1440);
    ap1Toca(calorimeterGasChart());
    navCheck("AUD-002: exame encerrado, o grafico aberto pela monitoracao mostra o exame, e nao o ar",
             ap1Perto(ap1UltimoGas(), 300));
    navCheck("AUD-003: e o total de energia e o dele",
             acTexto(calChartsEnergyLabel()).contains("kcal"));
    smPaciente(250.0f);

    /* --- AUD-005: o painel do nitrogenio nao atravessa paciente --- */
    loadCalorimeterScreen();
    ap1Toca(calorimeterProtCell());
    d20Aperta("12", nitroPanelSaveButton());
    ap1Toca(calorimeterProtCell());
    navCheck("AUD-005: o painel abre com o nitrogenio do exame (o controle)",
             nitroPanelIsOpen() && d20Campo() == "12,0");
    ap1Toca(calorimeterHomeButton());
    lv_timer_handler();
    navCheck("AUD-005: sair pelo botao de inicio fecha o painel", !nitroPanelIsOpen());
    examFlowStartSetup();
    ap1Nome("Paciente C");
    examFlowEnterMonitoring();
    smPasso(2);
    navCheck("AUD-005: o paciente seguinte, em Pronto, nao reencontra o painel nem o valor",
             !nitroPanelIsOpen() && hmbl.monitor.urineN_dg == 0u);

    ap1Toca(calorimeterProtCell());
    loadCalHomeScreen();
    loadCalorimeterScreen();
    navCheck("AUD-005: voltar a monitoracao por qualquer caminho fecha o painel", !nitroPanelIsOpen());

    examFlowStartRecording();
    smPasso(40);
    ap1Toca(calorimeterProtCell());
    ap1Toca(calorimeterHomeButton());
    navCheck("AUD-005: gravando, a pergunta de abortar fecha o painel",
             !nitroPanelIsOpen() && examFlowState() == EXAM_RECORDING);
    /* A falha fica no registro: sem isto, o painel que sobra soma ao que esta
     * na fila de apagar, o heap esgota no roteiro e a bateria cai sem gravar
     * nada (sabotagem P8, 31/10/2026). */
    nitroPanelClose();
    ap1Toca(calorimeterAbortKeep());
    const uint32_t idC = examFlowFinish();

    loadCalResultsScreenFor(idC);
    ap1Toca(calResultsNitroButton());
    navCheck("AUD-005: o painel abre no resultado (o controle)", nitroPanelIsOpen());
    loadCalResultsScreenFor(idA);
    navCheck("AUD-005: abrir outro exame fecha o painel do anterior", !nitroPanelIsOpen());
    /* Esvazia a fila do lv_obj_delete_async: esta funcao nao roda o laco do
     * LVGL, e os paineis apagados seguravam 23 KB ate o roteiro. */
    lv_timer_handler();

    /* --- AUD-006: marca e nota pendentes ao finalizar --- */
    loadCalorimeterScreen();
    examFlowStartRecording();
    smPasso(40);
    examFlowMarker();
    const bool notaOk = examFlowMarkerNote("NOTA-AUD-006");
    const uint32_t idN = examFlowFinish();
    const QString csvN = lauCsv(idN);
    navCheck("AUD-006: marca e nota de antes da amostra seguinte vao ao arquivo, ao finalizar",
             notaOk && examFlowMarkerCount() == 1u && csvN.contains(";sim;NOTA-AUD-006;"));

    examFlowStartRecording();
    smPasso(40);
    examFlowMarker();
    const uint32_t idM = examFlowFinish();
    navCheck("AUD-006: a marca sem nota tambem", examFlowMarkerCount() == 1u &&
             lauCsv(idM).contains(";sim;;"));

    examFlowStartRecording();
    smPasso(40);
    {
        const QByteArray cheia(EXAM_NOTE_LEN - 1, 'x');
        examFlowMarker();
        const bool primeira = examFlowMarkerNote(cheia.constData());
        const bool segunda  = examFlowMarkerNote("nao cabe");
        navCheck("AUD-006: a segunda nota que nao cabe nao se diz gravada", primeira && !segunda);
        for(int k = 0; k < EXAM_NOTE_MAX; k++) examStoreNote(1u, "n");
        smPasso(24);
        navCheck("AUD-006: nota pendente que o arquivo recusou vira alarme de gravacao",
                 alarmsTechActive(ALARM_TECH_STORAGE_FAIL));
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    }
    const uint32_t idL = examFlowFinish();

    /* --- AUD-007: exame sem amostras --- */
    ap1Nome("Paciente Z");
    examFlowStartRecording();
    const uint32_t idZ = examFlowFinish();
    loadCalResultsScreenFor(idA);
    const QString reeA = acTexto(calResultsReeLabel());
    navCheck("AUD-007: o exame A mostra o REE dele (o controle)",
             reeA != "--" && acTexto(calResultsWhoLabel()).contains("Paciente A"));
    loadCalResultsScreenFor(idZ);
    navLog << QString("      AUD-007: exame sem amostras, '%1' / REE %2 / '%3'")
                  .arg(acTexto(calResultsWhoLabel()), acTexto(calResultsReeLabel()),
                       acTexto(calResultsWindowLabel()));
    navCheck("AUD-007: exame sem amostras nao mostra o numero nem o nome do anterior",
             idZ != 0u && examStoreSampleCount(idZ) == 0u &&
             acTexto(calResultsReeLabel()) == "--" &&
             acTexto(calResultsWhoLabel()).contains("Paciente Z"));
    navCheck("AUD-007: e diz que nao ha amostras, sem a janela do anterior",
             acTexto(calResultsWindowLabel()).startsWith("00:00 - 00:00") &&
             acTexto(calResultsWindowLabel()).contains(QString("(0 %1)").arg(QString::fromUtf8(TXT(STR_SAMPLES)))));
    navCheck("AUD-007: a curva do anterior sai da tela", calResultsChartEmpty());
    navCheck("AUD-007: e Tendencias e Nitrogenio somem, que nao ha o que abrir",
             lv_obj_has_flag(calResultsTrendsButton(), LV_OBJ_FLAG_HIDDEN) &&
             lv_obj_has_flag(calResultsNitroButton(), LV_OBJ_FLAG_HIDDEN));
    /* Com curva no buffer ao vivo. Vazio, ele deixava este caso verde sem a
     * regra: a sabotagem P4 cai no buffer e nao havia o que mostrar. */
    loadCalorimeterScreen();
    smPasso(40);
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    navCheck("AUD-003: o buffer ao vivo tem curva (o controle)", ap1UltimoGas() != -1);
    calChartsSetSource(idZ);
    loadCalChartsScreen(CAL_CHART_GASES);
    navCheck("AUD-003: exame salvo sem amostras sai vazio, e nao cai no buffer ao vivo",
             ap1UltimoGas() == -1);
    calChartsSetSource(0);
    loadCalResultsScreenFor(idA);
    navCheck("AUD-007: abrir um exame com amostras devolve tudo (o controle)",
             acTexto(calResultsReeLabel()) == reeA && !calResultsChartEmpty() &&
             !lv_obj_has_flag(calResultsTrendsButton(), LV_OBJ_FLAG_HIDDEN));

    /* --- AUD-013: amostra estragada no meio do arquivo, nos tres leitores --- */
    examFlowStartRecording();
    smPasso(100);
    const uint32_t idF = examFlowFinish();
    bool estragou = false;
    {
        QFile f(examStoreSimPath(idF));
        const qint64 base = (qint64)sizeof(examHeader_t)
                          + (qint64)EXAM_NOTE_MAX * (qint64)sizeof(examNote_t)
                          + 2 * (qint64)sizeof(examSample_t);
        const float nan = NAN, inf = INFINITY, enorme = 3e9f;
        if(f.open(QIODevice::ReadWrite)) {
            estragou = f.seek(base + (qint64)offsetof(examSample_t, VO2)) &&
                       f.write((const char *)&nan, sizeof(nan)) == (qint64)sizeof(nan) &&
                       f.seek(base + (qint64)offsetof(examSample_t, RQ)) &&
                       f.write((const char *)&inf, sizeof(inf)) == (qint64)sizeof(inf) &&
                       f.seek(base + (qint64)offsetof(examSample_t, REE)) &&
                       f.write((const char *)&enorme, sizeof(enorme)) == (qint64)sizeof(enorme);
            f.close();
        }
    }
    calChartsSetSource(idF);
    loadCalChartsScreen(CAL_CHART_GASES);
    calChartsMirrorTickForTest();
    {
        const int32_t * y = calChartsGasesArray();
        const uint8_t * bad = calChartsViewBadForTest();
        const int n = (int)calorimeterTrendPoints();
        bool limpo = true, marcou = false;
        for(int i = 0; i < n; i++) {
            if(y[i] != LV_CHART_POINT_NONE && (y[i] < 0 || y[i] > 1000)) limpo = false;
            if(bad[i]) marcou = true;
        }
        navCheck("AUD-013: no grafico ampliado, a amostra estragada fica de fora, e o trecho sai marcado",
                 estragou && limpo && marcou);
    }
    const QString csvF = lauCsv(idF);
    const QStringList boa = ap1Linha(csvF, 1), ruim = ap1Linha(csvF, 2);
    navLog << QString("      AUD-013: linha estragada do CSV: %1").arg(ruim.join(';'));
    navCheck("AUD-013: no CSV, o que nao e medida sai vazio, com o motivo, e a linha vizinha nao muda",
             ruim.size() == 15 && ruim[1].isEmpty() && ruim[2].isEmpty() && ruim[3].isEmpty() &&
             ruim[14].contains("ilegivel") &&
             boa.size() == 15 && !boa[1].isEmpty() && !boa[3].isEmpty() && boa[14].isEmpty());

    /* --- AUD-019: o alarme com o tique do produto --- */
    {
        examFlowAbort();
        alarmsInit();
        hmbl.settings.general.volume = 60;
        audioResetStats();
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
        bool antes = alarmsFlashOn();
        uint32_t primeira = 0, ultima = 0, trocas = 0, mx = 0, pulsos3s = 0;
        for(uint32_t t = ALARM_TICK_MS; t <= 20000u; t += ALARM_TICK_MS) {
            alarmsTick(ALARM_TICK_MS);
            if(t == 3000u) pulsos3s = audioPulseCount();
            const bool agora = alarmsFlashOn();
            if(agora == antes) continue;
            if(ultima != 0u && t - ultima > mx) mx = t - ultima;
            if(primeira == 0u) primeira = t;
            ultima = t;
            trocas++;
            antes = agora;
        }
        const uint32_t media = trocas > 1u ? (ultima - primeira) / (trocas - 1u) : 0u;
        navLog << QString("      AUD-019: tique de %1 ms: meio periodo medio %2 ms, maior %3 ms; %4 pulsos em 3 s")
                      .arg(ALARM_TICK_MS).arg(media).arg(mx).arg(pulsos3s);
        navCheck("AUD-019: com o tique do produto, alta pisca com meio periodo medio de 250 ms",
                 media >= 245u && media <= 255u && mx <= 300u);
        navCheck("AUD-019: e a rajada alta de 10 pulsos cabe nos 3 s, como o projeto pede",
                 pulsos3s == 10u);
        alarmsInit();
    }

    const uint32_t apaga[] = { idA, idC, idN, idM, idL, idZ, idF };
    for(uint32_t id : apaga) if(id) examStoreDelete(id);
    examInfo_t resto[8];
    const uint32_t nResto = examStoreList(resto, 8, 0);
    for(uint32_t i = 0; i < nResto; i++) examStoreDelete(resto[i].id);
    calChartsSetSource(0);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    hmbl.monitor.examType = tipoAntes;
    hmbl.monitor.urineN_dg = 0;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
}

/*
 * Achados de severidade media da auditoria de 30/10/2026 que nao dependem de
 * decisao do RT, de bancada nem de arquivo protegido: de quem e a curva (o
 * resto do AUD-002), a nota no teto (o resto do AUD-006), o exame que comeca
 * inteiro ou nao muda nada (AUD-017 e N-3), a volta da busca de pacientes
 * (AUD-018) e a equacao do predito depois de reiniciar (AUD-012).
 */
extern "C" lv_obj_t * calorimeterDailyPatientLabel(void);

static int nlLargura(const char * s, const lv_font_t * f)
{
    lv_point_t p;
    lv_text_get_size(&p, s, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return p.x;
}

static void runAuditoriaMediosTests()
{
    const auto modeloAntes     = hmbl.settings;
    const auto pacienteAntes   = hmbl.patient;
    const examType_t tipoAntes = hmbl.monitor.examType;
    const predictedEq_t eqAntes = predictedSelected();
    b1Prepara();
    hmbl.monitor.urineN_dg = 0;

    /* --- AUD-002: de quem e a curva --- */
    ap1Nome("Paciente A");
    examFlowEnterMonitoring();
    smPaciente(200.0f); smPasso(2);
    examFlowStartRecording();
    smPasso(40);
    const uint32_t idA = examFlowFinish();

    examFlowStartSetup();
    ap1Nome("Paciente B");
    examFlowEnterMonitoring();
    smPaciente(300.0f); smPasso(2);
    ap1Toca(calorimeterGasChart());
    navCheck("AUD-002: monitorando sem gravar, o grafico diz o paciente da monitoracao",
             acTexto(calChartsWhoLabel()).contains("Paciente B"));
    loadCalorimeterScreen();
    examFlowStartRecording();
    smPasso(40);
    ap1Toca(calorimeterGasChart());
    navCheck("AUD-002: gravando, o grafico diz o paciente do exame",
             acTexto(calChartsWhoLabel()).contains("Paciente B"));
    calChartsSetSource(idA);
    loadCalChartsScreen(CAL_CHART_GASES);
    navLog << QString("      AUD-002: exame salvo, com outro gravando: '%1'").arg(acTexto(calChartsWhoLabel()));
    navCheck("AUD-002: exame salvo de outro paciente, o grafico diz de quem e a curva",
             acTexto(calChartsWhoLabel()).contains("Paciente A") &&
             !acTexto(calChartsWhoLabel()).contains("Paciente B"));

    /* --- Nome longo e nome uma vez por tela (kit, 08/12/2026) ---
     * 49 letras, o maximo do campo. Com LONG_DOT e altura automatica a barra
     * QUEBRAVA a linha e o "gravando" sumia; e o nome aparecia 3 vezes. */
    {
        static const char LONGO[] = "maria aparecida dw conceicao dos santos alburqueq";
        const QString rec = QString::fromUtf8(TXT(STR_RECORDING));
        lv_obj_t * const barra = appStatusPatientLabel();
        ap1Nome(LONGO);

        /* Gravando B, com o grafico do exame A (salvo) na frente: o nome fica. */
        appStatusPatientRefreshForTest();
        const QString salvo = acTexto(barra);
        navLog << QString("      NOME-LONGO: barra com exame salvo na frente: '%1'").arg(salvo);
        navCheck("NOME-LONGO: gravando, com outro exame na frente, a barra diz o nome encurtado e 'gravando' inteiro",
                 salvo.startsWith("maria") && salvo.contains("...") && salvo.endsWith("  -  " + rec) &&
                 nlLargura(lv_label_get_text(barra), &lv_font_tt_20) <= lv_obj_get_width(barra));
        /* A altura com um texto que NAO cabe: com o texto ja encurtado, a altura
         * automatica tambem daria uma linha e o caso nao distinguiria (o
         * controle L4 passou verde assim, 09/12/2026). */
        {
            lv_label_set_text(barra, "maria aparecida dw conceicao dos santos alburqueq maria aparecida dw conceicao");
            lv_obj_update_layout(barra);
            const int32_t alt = lv_obj_get_height(barra);
            ap1Nome("x");                       /* muda a entrada: o cache reescreve */
            appStatusPatientRefreshForTest();
            ap1Nome(LONGO);
            appStatusPatientRefreshForTest();
            navCheck("NOME-LONGO: a barra tem altura de uma linha, mesmo com texto que nao cabe",
                     alt == lv_font_get_line_height(&lv_font_tt_20));
        }

        /* O grafico do exame que esta gravando: o rodape ja diz quem e. */
        calChartsSetSource(0);
        loadCalChartsScreen(CAL_CHART_GASES);
        appStatusPatientRefreshForTest();
        navCheck("NOME-LONGO: gravando, com o grafico deste exame, a barra diz so 'gravando'",
                 acTexto(barra) == rec);

        /* Lista de exames: e onde o nome faz falta. */
        loadExamListScreen();
        appStatusPatientRefreshForTest();
        navCheck("NOME-LONGO: na lista de exames, gravando, a barra diz o nome e 'gravando'",
                 acTexto(barra).startsWith("maria") && acTexto(barra).endsWith("  -  " + rec));

        /* O corte preserva a cauda, em limite de caractere, sem espaco antes. */
        char buf[EXAM_NAME_LEN + 40];
        const char * cauda = " \xC2\xB7 08/12/2026 21:47";
        guiFitTail(buf, sizeof(buf), LONGO, cauda, &lv_font_tt_20, 440);
        const QString f = QString::fromUtf8(buf);
        /* Todas as larguras: o corte passa por cada ponto do nome, inclusive
         * logo depois de cada espaco (o controle L7 passou verde com uma
         * largura so, 09/12/2026). */
        bool todas = true;
        int cortes = 0;
        QString ruim;
        const int minimo = nlLargura("...", &lv_font_tt_20) + nlLargura(cauda, &lv_font_tt_20);
        for(int w = minimo; w <= 440; w++) {
            guiFitTail(buf, sizeof(buf), LONGO, cauda, &lv_font_tt_20, w);
            const QString g = QString::fromUtf8(buf);
            if(g.contains("...")) cortes++;
            if(!g.endsWith(QString::fromUtf8(cauda)) || g.contains(" ...") || nlLargura(buf, &lv_font_tt_20) > w) {
                if(todas) ruim = QString("%1 px: '%2'").arg(w).arg(g);
                todas = false;
            }
        }
        navLog << QString("      NOME-LONGO: %1 larguras com corte; primeira ruim: %2").arg(cortes).arg(ruim);
        navCheck("NOME-LONGO: guiFitTail encurta o nome e deixa a data inteira, dentro da largura",
                 f.startsWith("maria") && f.endsWith(QString::fromUtf8(cauda)) && f.contains("...") &&
                 nlLargura(buf, &lv_font_tt_20) <= 440);
        navCheck("NOME-LONGO: em toda largura, a data inteira, sem espaco antes das reticencias e dentro da largura",
                 todas && cortes > 100);
        guiFitTail(buf, sizeof(buf), "Ana", cauda, &lv_font_tt_20, 440);
        navCheck("NOME-LONGO: nome que cabe sai inteiro, sem reticencias (o controle)",
                 QString::fromUtf8(buf) == QString("Ana") + QString::fromUtf8(cauda));
        guiFitTail(buf, sizeof(buf), "\xC3\x89\xC3\x89\xC3\x89\xC3\x89\xC3\x89\xC3\x89\xC3\x89\xC3\x89\xC3\x89\xC3\x89", "", &lv_font_tt_20, 60);
        navCheck("NOME-LONGO: o corte cai entre letras acentuadas, nunca no meio de uma",
                 QString::fromUtf8(buf).endsWith("...") && !QString::fromUtf8(buf).contains(QChar(0xFFFD)));

        /* Resumo diario: o peso e a altura ficam inteiros, numa linha. */
        loadCalorimeterScreen();
        lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_t * const dp = calorimeterDailyPatientLabel();
        const QString d = acTexto(dp);
        navLog << QString("      NOME-LONGO: resumo diario: '%1'").arg(d);
        navCheck("NOME-LONGO: o resumo diario encurta o nome e deixa peso e altura inteiros, numa linha",
                 d.startsWith("maria") && d.contains("...") && d.endsWith(" cm") && d.contains(" kg") &&
                 nlLargura(lv_label_get_text(dp), &lv_font_tt_16) <= lv_obj_get_width(dp) &&
                 lv_obj_get_height(dp) == lv_font_get_line_height(&lv_font_tt_16));
        loadCalorimeterScreen();
        ap1Nome("Paciente B");
    }
    calChartsSetSource(0);

    /* --- AUD-006: o teto de 24 h --- */
    loadCalorimeterScreen();
    examFlowMarker();
    examFlowMarkerNote("NOTA-TETO");
    examFlowTick(EXAM_MAX_DURATION_MS);
    const uint32_t idB = examFlowMonitorExamId();
    navCheck("AUD-006: no teto de 24 h, a marca e a nota pendentes vao ao arquivo",
             examFlowState() == EXAM_FINISHED && idB != 0u && lauCsv(idB).contains(";sim;NOTA-TETO;"));

    examFlowStartRecording();
    smPasso(40);
    ap1Toca(calorimeterMarkerButton());
    navCheck("AUD-006: o painel da nota abre (o controle)",
             !lv_obj_has_flag(calorimeterNotePanel(), LV_OBJ_FLAG_HIDDEN));
    lv_textarea_set_text(calorimeterNoteTextarea(), "digitando");
    examFlowTick(EXAM_MAX_DURATION_MS);
    calorimeterTaskForTest();
    navCheck("AUD-006: o exame acabou com a nota aberta, e o painel fecha",
             examFlowState() == EXAM_FINISHED &&
             lv_obj_has_flag(calorimeterNotePanel(), LV_OBJ_FLAG_HIDDEN));
    navCheck("AUD-006: e diz que o texto digitado nao foi gravado",
             acTexto(calorimeterElapsedLabel()) == QString::fromUtf8(TXT(STR_NOTE_FAILED)));
    const uint32_t idT = examFlowMonitorExamId();

    /* --- AUD-017: o exame comeca inteiro, ou nada muda --- */
    magReset();
    magAutoCal();
    magTick(MAG_AUTOCAL_MS);
    navCheck("AUD-017: o MAG esta pronto (o controle)", magEstado() == MAG_PRONTO);
    hmbl.monitor.urineN_dg = 120;
    examStoreSimFailWrites(true);
    const bool recusou = !examFlowStartRecording();
    examStoreSimFailWrites(false);
    navCheck("AUD-017: o arquivo recusou, e o MAG nao entra em exame",
             recusou && examFlowState() == EXAM_FINISHED && magEstado() == MAG_PRONTO);
    navCheck("AUD-017: e o nitrogenio do exame encerrado continua na tela",
             hmbl.monitor.urineN_dg == 120u);
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    const bool comecou = examFlowStartRecording();
    navCheck("AUD-017: aceito, o MAG entra em exame e o exame novo nasce sem o nitrogenio",
             comecou && magEstado() == MAG_EM_EXAME && hmbl.monitor.urineN_dg == 0u);

    /* --- N-3: cadastro novo com gravacao em curso --- */
    examFlowStartSetup();
    navCheck("N-3: cadastro novo com gravacao em curso encerra o MAG", magEstado() == MAG_PRONTO);
    magReset();

    /* --- AUD-018: voltar da busca de pacientes --- */
    examFlowAbort();
    loadCalHomeScreen();
    examFlowStartSetup();
    lv_textarea_set_text(patientNameField(), "Digitado Agora");
    lv_textarea_set_text(patientDobField(), "01/02/1980");
    lv_textarea_set_text(patientWeightField(), "71");
    lv_textarea_set_text(patientHeightField(), "172");
    ap1Toca(patientSearchButton());
    navCheck("AUD-018: buscar paciente abre a busca (o controle)", visiblePageIs("pacientes"));
    ap1Toca(calPatientsBackButton());
    navCheck("AUD-018: voltar da busca volta ao cadastro, e nao a tela inicial",
             visiblePageIs("paciente") && examFlowState() == EXAM_SETUP);
    navCheck("AUD-018: com tudo o que foi digitado",
             QString::fromUtf8(lv_textarea_get_text(patientNameField())) == "Digitado Agora" &&
             QString::fromUtf8(lv_textarea_get_text(patientDobField())) == "01/02/1980" &&
             QString::fromUtf8(lv_textarea_get_text(patientWeightField())) == "71" &&
             QString::fromUtf8(lv_textarea_get_text(patientHeightField())) == "172");
    ap1Toca(patientBackButton());
    navCheck("AUD-018: e o Voltar do cadastro segue indo a tela inicial",
             visiblePageIs("inicial") && examFlowState() == EXAM_IDLE);
    navCheck("AUD-018: sem levar o digitado para o modelo",
             strcmp(hmbl.patient.name, "Digitado Agora") != 0);

    /* --- AUD-012: a equacao do predito depois de reiniciar --- */
    persLen[0] = 0u;
    persFalha[0] = false;
    settingsStoreInstall(&persAjustes);
    predictedSelect(PRED_ESPEN);
    navCheck("AUD-012: escolhida nos ajustes, a equacao vai ao disco",
             settingsStoreSaveIfChanged() && persLen[0] > 0u);
    persReinicia();
    navCheck("AUD-012: a equacao escolhida volta depois de reiniciar",
             predictedSelected() == PRED_ESPEN);
    loadCalSettingsScreen();
    navCheck("AUD-012: e a tela de ajustes mostra a que vale",
             lv_dropdown_get_selected(calSettingsPredDropdown()) == (uint32_t)PRED_ESPEN);
    loadCalHomeScreen();
    resetSettings();
    navCheck("AUD-012: restaurar a fabrica volta a equacao ao padrao",
             predictedSelected() == PRED_HARRIS_BENEDICT);
    settingsStoreInstall(NULL);

    const uint32_t apaga[] = { idA, idB, idT };
    for(uint32_t id : apaga) if(id) examStoreDelete(id);
    examInfo_t resto[8];
    const uint32_t nResto = examStoreList(resto, 8, 0);
    for(uint32_t i = 0; i < nResto; i++) examStoreDelete(resto[i].id);
    calChartsSetSource(0);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    hmbl.monitor.examType = tipoAntes;
    hmbl.monitor.urineN_dg = 0;
    predictedSelect(eqAntes);
    lv_timer_handler();
}

/* ---- AUDITORIA DE 30/10/2026: BAIXOS SEM DECISAO, SEM PLACA E SEM ARQUIVO PROTEGIDO
 *
 * AUD-030 a AUD-034, AUD-037 a AUD-041 e AUD-043. Cada caso foi visto falhar no
 * codigo de antes da correcao (tools/controles/auditoria-baixos.py).
 * ------------------------------------------------------------------------ */
static bool ab043Enlace;       /* a condicao logo depois do main_app(), como no alvo */

static void abApagaTudo(void)
{
    examInfo_t resto[8];
    for(int volta = 0; volta < 8; volta++) {
        const uint32_t n = examStoreList(resto, 8, 0);
        if(n == 0u) return;
        for(uint32_t i = 0; i < n; i++) examStoreDelete(resto[i].id);
    }
}

/* Pelo toque, como o operador: a linha, Apagar e a confirmacao. */
static bool abApagaPelaLista(uint32_t id)
{
    loadExamListScreen();
    for(uint32_t i = 0; i < examListRowCount(); i++) {
        if(examListRowId(i) != id) continue;
        lv_obj_send_event(examListRow(i), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()), LV_EVENT_CLICKED, NULL);
        return true;
    }
    return false;
}

/* Um exame curto do paciente que estiver no modelo, ate o instante de finalizar. */
static void abGravando(void)
{
    examFlowEnterMonitoring();
    smPaciente(250.0f);
    smPasso(2);
    examFlowStartRecording();
    smPasso(40);
}

static void abCadastro(const char * dob, uint16_t kg, uint16_t cm)
{
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Baixos");
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "%s", dob);
    hmbl.patient.gender   = MALE;
    hmbl.patient.weightKg = kg;
    hmbl.patient.heightCm = cm;
}

static void runAuditoriaBaixosTests()
{
    const auto modeloAntes     = hmbl.settings;
    const auto pacienteAntes   = hmbl.patient;
    const examType_t tipoAntes = hmbl.monitor.examType;
    const predictedEq_t eqAntes = predictedSelected();
    b1Prepara();
    hmbl.monitor.urineN_dg = 0;
    abApagaTudo();

    /* --- AUD-043: a condicao inicial do enlace --- */
    navCheck("AUD-043: o enlace nasce declarado caido, e o alarmsInit nao apaga isso", ab043Enlace);

    /* --- AUD-030: a nota sem amostra, em arquivo que ja existe --- */
    const bool abriu = examStoreBegin(1790000000u, 10000u);
    const uint32_t idN = examStoreRecordingId();
    examSample_t sn;
    memset(&sn, 0, sizeof(sn));
    sn.REE = 1500.0f; sn.RQ = 0.85f; sn.VO2 = 220.0f; sn.VCO2 = 187.0f; sn.FiO2 = 21.0f;
    sn.t_s = 10u;
    examStoreAppend(&sn);
    examStoreNote(50u, "ORFA-030");
    sn.flags = EXAM_FLAG_MARKER;
    sn.t_s = 80u;
    examStoreAppend(&sn);
    examStoreNote(80u, "NOTA-80");
    sn.t_s = 110u;
    examStoreAppend(&sn);
    examStoreNote(110u, "NOTA-110");
    const bool fechou = examStoreEnd();
    bool exportou = false;
    QString csv = lauCsv(idN, &exportou);
    navLog << QString("      AUD-030: abriu %1, fechou %2, exportou %3, NOTA-80 %4x, NOTA-110 %5x")
                  .arg(abriu).arg(fechou).arg(exportou).arg(csv.count("NOTA-80")).arg(csv.count("NOTA-110"));
    navCheck("AUD-030: nota cuja amostra nao esta no arquivo nao cala as seguintes, na lista e na tabela",
             exportou && csv.count("NOTA-80") == 2 && csv.count("NOTA-110") == 2);

    /* --- AUD-031: setor ruim so na area de notas --- */
    examStoreSimFailReadsBetween(idN, (uint32_t)sizeof(examHeader_t),
                                 (uint32_t)(sizeof(examHeader_t) + sizeof(examNote_t)));
    lauCsv(idN, &exportou);
    const bool comSetorRuim = exportou;
    examStoreSimFailReadsBetween(0u, 0u, 0u);
    lauCsv(idN, &exportou);
    navCheck("AUD-031: leitura de nota que falha devolve falha, e nao 'Exportado' sem as notas",
             !comSetorRuim && exportou);

    /* --- AUD-030: a amostra recusada nao leva a marca --- */
    abGravando();
    examFlowMarker();
    examFlowMarkerNote("NOTA-RECUSADA");
    examStoreSimFailWrites(true);
    smPasso(24);
    examStoreSimFailWrites(false);
    smPasso(24);
    const uint32_t idR = examFlowFinish();
    csv = lauCsv(idR);
    navCheck("AUD-030: escrita recusada na amostra marcada: a marca e a nota vao na amostra seguinte",
             idR != 0u && csv.contains(";sim;NOTA-RECUSADA;"));
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);

    /* --- AUD-032: o id do exame fechado nao vem da lista --- */
    abApagaTudo();
    examFlowAbort();
    abGravando();
    const uint32_t idF = examStoreRecordingId();
    examStoreSimFailReadsFrom(idF, 0u);
    const uint32_t devolvido = examFlowFinish();
    examStoreSimFailReadsFrom(0u, 0u);
    navLog << QString("      AUD-032: gravando %1, devolvido %2").arg(idF).arg(devolvido);
    navCheck("AUD-032: exame salvo com a leitura falhando depois: a tela nao diz 'falha ao salvar'",
             idF != 0u && devolvido == idF && examFlowLastExamId() == idF &&
             examFlowState() == EXAM_FINISHED);
    abApagaTudo();
    examFlowAbort();
    abGravando();
    const uint32_t idT = examStoreRecordingId();
    examStoreSimFailReadsFrom(idT, 0u);
    examFlowTick(EXAM_MAX_DURATION_MS);
    examStoreSimFailReadsFrom(0u, 0u);
    navCheck("AUD-032: no teto, com a leitura falhando, a D-10 continua valendo",
             examFlowState() == EXAM_FINISHED && examFlowAutoFinished() && examFlowPatientConnected());

    /* --- AUD-033: apagar o exame que a monitoracao mostra --- */
    navCheck("AUD-033: o exame do teto esta na lista (o controle)",
             examFlowMonitorExamId() == idT);
    navCheck("AUD-033: apagado pela lista", abApagaPelaLista(idT));
    navCheck("AUD-033: encerrado pelo teto, apagar nao tira a D-10 do paciente ligado, e o exame some do estado",
             examFlowPatientConnected() && examFlowMonitorExamId() == 0u && examFlowLastExamId() == 0u);
    navCheck("AUD-033: e o nitrogenio nao finge gravar num exame que nao existe",
             !examFlowSetUrineN(100u));
    examFlowAbort();
    abGravando();
    const uint32_t idD = examFlowFinish();
    navCheck("AUD-033: apagado pela lista, de novo", abApagaPelaLista(idD));
    navCheck("AUD-033: encerrado pelo operador, apagar leva a sem exame, e nao a 'Teste finalizado'",
             examFlowState() == EXAM_IDLE && examFlowMonitorExamId() == 0u &&
             examFlowLastExamId() == 0u);
    ap1DeixaExameAberto();
    examFlowCheckInterrupted();
    const uint32_t idI = examFlowInterruptedId();
    navCheck("AUD-033: ha um exame interrompido (o controle)", idI != 0u);
    navCheck("AUD-033: apagado pela lista, o interrompido", abApagaPelaLista(idI));
    navCheck("AUD-033: apagado o exame interrompido, o aviso nao aponta mais para ele",
             examFlowInterruptedId() == 0u);

    /* --- AUD-034: o painel Info aberto, e o enlace cai --- */
    b1Prepara();
    examDailyReset(0u, 10000u);
    examFlowEnterMonitoring();
    calorimeterSetMode(MODE_SPONTANEOUS);
    smPasso(4);
    lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
    navCheck("AUD-034: com medida, o Info tem o numero de agora (o controle)",
             !acTexto(calorimeterDailyEnergy()).contains("--") &&
             !acTexto(calorimeterDailyStatus()).contains(QString::fromUtf8(TXT(STR_LINK_DOWN))));
    smMudo = true;
    for(int k = 0; k < 10 && sensorsLinkUp(); k++) sensorsTick(500);
    smPasso(1);
    navCheck("AUD-034: o enlace caiu com o Info aberto, e ele para de dizer 'agora' e diz 'Sem comunicacao'",
             acTexto(calorimeterDailyEnergy()).contains("--") &&
             acTexto(calorimeterDailyStatus()).contains(QString::fromUtf8(TXT(STR_LINK_DOWN))));
    smMudo = false;
    smPasso(2);
    navCheck("AUD-034: com o enlace de volta, o numero volta, sem fechar o painel",
             !lv_obj_has_flag(calorimeterInfoPanel(), LV_OBJ_FLAG_HIDDEN) &&
             !acTexto(calorimeterDailyEnergy()).contains("--"));
    loadCalorimeterScreen();

    /* --- AUD-038: quadro recusado com a tela inicial a frente --- */
    examFlowAbort();
    smRecusa = true;
    for(int k = 0; k < 4; k++) sensorsTick(500);
    loadCalHomeScreen();
    navCheck("AUD-038: o enlace esta de pe e o quadro foi recusado (o controle)",
             sensorsLinkUp() && sensorsFrameRejected());
    navCheck("AUD-038: a tela inicial nao mostra o ultimo aceito como leitura de agora",
             acTexto(calHomeMetricLabel(0)) == "--" && acTexto(calHomeMetricLabel(1)) == "--" &&
             acTexto(calHomeMetricLabel(2)) == "--");
    smRecusa = false;
    for(int k = 0; k < 4; k++) sensorsTick(500);
    loadCalHomeScreen();
    navCheck("AUD-038: e volta com o quadro bom", acTexto(calHomeMetricLabel(0)) != "--");

    /* --- AUD-037: idade conhecida e abaixo de um ano --- */
    struct tm hoje = {};
    appGetDateTime(&hoje);
    int mes = hoje.tm_mon - 6, ano = hoje.tm_year + 1900;
    if(mes < 0) { mes += 12; ano--; }
    char nasc[16];
    lv_snprintf(nasc, sizeof(nasc), "%02d/%02d/%04d", hoje.tm_mday > 28 ? 28 : hoje.tm_mday, mes + 1, ano);
    abCadastro(nasc, 8, 65);
    predictedSelect(PRED_ESPEN);
    const bool espen037 = predictedREE() == 0.0f;
    predictedSelect(PRED_OWEN);
    const bool owen037 = predictedREE() == 0.0f;
    predictedSelect(PRED_ESPEN);
    navCheck("AUD-037: nascido ha seis meses nao tem predito, tambem em ESPEN e Owen (D-18)",
             espen037 && owen037);
    abGravando();
    const uint32_t id037 = examFlowFinish();
    loadCalResultsScreenFor(id037);
    navLog << QString("      AUD-037: resultado '%1'").arg(acTexto(calResultsPredLabel()));
    navCheck("AUD-037: e o resultado do exame tambem nao",
             acTexto(calResultsPredLabel()) == QString::fromUtf8(TXT(STR_PRED_NA)));
    lv_snprintf(nasc, sizeof(nasc), "%02d/%02d/%04d", hoje.tm_mday > 28 ? 28 : hoje.tm_mday,
                hoje.tm_mon + 1, hoje.tm_year + 1900 + 1);
    abCadastro(nasc, 70, 170);
    navCheck("AUD-037: nascimento no futuro segue idade desconhecida: ESPEN calcula",
             predictedREE() > 0.0f);

    /* --- AUD-040: o % do predito no painel Info --- */
    examFlowAbort();
    lv_snprintf(nasc, sizeof(nasc), "%02d/%02d/%04d", hoje.tm_mday > 28 ? 28 : hoje.tm_mday,
                hoje.tm_mon + 1, hoje.tm_year + 1900 - 30);
    abCadastro(nasc, 1, 33);
    predictedSelect(PRED_MIFFLIN);
    examDailyReset(0u, 10000u);
    examFlowEnterMonitoring();
    smPasso(4);
    lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
    navLog << QString("      AUD-040: '%1'").arg(acTexto(calorimeterDailyEnergy()));
    navCheck("AUD-040: acima do teto, o Info nao escreve percentual, como as outras telas",
             predictedREE() > 0.0f && acTexto(calorimeterDailyEnergy()).contains("kcal/d") &&
             !acTexto(calorimeterDailyEnergy()).contains("%"));
    loadCalorimeterScreen();

    /* --- AUD-041: cada teclado com o seu mapa --- */
    ap1Toca(calorimeterProtCell());
    navCheck("AUD-041: o painel do nitrogenio abriu (o controle)", nitroPanelIsOpen());
    nitroPanelClose();
    lv_timer_handler();
    examFlowAbort();
    loadCalHomeScreen();
    examFlowStartSetup();
    lv_obj_t * kb = patientKeyboard();
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1);
    bool barra = false, virgula = false;
    for(uint32_t i = 0; i < 15u; i++) {
        const char * t = lv_buttonmatrix_get_button_text(kb, i);
        if(t != NULL && strcmp(t, "/") == 0) barra = true;
        if(t != NULL && strcmp(t, ",") == 0) virgula = true;
    }
    navCheck("AUD-041: depois do painel, o teclado da data segue com a barra, e nao a virgula",
             barra && !virgula);
    examFlowAbort();
    loadCalHomeScreen();

    /* --- AUD-039: restaurar padroes apaga a calibracao --- */
    calFactorsMarkDone(1000000000u);
    loadCalCalibScreen();
    lv_obj_send_event(calCalibDefaultsButton(), LV_EVENT_CLICKED, NULL);
    navCheck("AUD-039: um toque em Restaurar padroes nao apaga a calibracao",
             calFactorsLastEpoch() == 1000000000u);
    navCheck("AUD-039: e pergunta, nomeando o que se perde",
             !lv_obj_has_flag(calCalibConfirmPanel(), LV_OBJ_FLAG_HIDDEN) &&
             acTexto(calCalibConfirmText()) == QString::fromUtf8(TXT(STR_CAL_DEFAULTS_CONFIRM)));
    lv_obj_send_event(calCalibConfirmNo(), LV_EVENT_CLICKED, NULL);
    navCheck("AUD-039: Cancelar nao apaga",
             lv_obj_has_flag(calCalibConfirmPanel(), LV_OBJ_FLAG_HIDDEN) &&
             calFactorsLastEpoch() == 1000000000u);
    const auto idiomaAntes = hmbl.settings.general.idiom;
    bool cabe = true;
    const decltype(hmbl.settings.general.idiom) idiomas[3] = { PORTUGUESE, ENGLISH, SPANISH };
    lv_obj_remove_flag(calCalibConfirmPanel(), LV_OBJ_FLAG_HIDDEN);
    for(int k = 0; k < 3; k++) {
        hmbl.settings.general.idiom = idiomas[k];
        calCalibTranslateWidgets();
        lv_obj_update_layout(calCalibConfirmPanel());
        lv_area_t tx, bt;
        lv_obj_get_coords(calCalibConfirmText(), &tx);
        lv_obj_get_coords(calCalibConfirmYes(), &bt);
        navLog << QString("      AUD-039: idioma %1, texto %2 x %3 px, largura util %4")
                      .arg(k).arg(lv_area_get_width(&tx)).arg(lv_area_get_height(&tx))
                      .arg(lv_obj_get_content_width(calCalibConfirmPanel()));
        if(lv_area_get_width(&tx) > lv_obj_get_content_width(calCalibConfirmPanel()) || tx.y2 >= bt.y1)
            cabe = false;
    }
    hmbl.settings.general.idiom = idiomaAntes;
    calCalibTranslateWidgets();
    navCheck("AUD-039: o texto cabe no painel, acima dos botoes, nos tres idiomas", cabe);
    loadCalCalibScreen();
    lv_obj_send_event(calCalibDefaultsButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calCalibConfirmYes(), LV_EVENT_CLICKED, NULL);
    navCheck("AUD-039: confirmado, apaga, e o painel fecha",
             calFactorsLastEpoch() == 0u &&
             lv_obj_has_flag(calCalibConfirmPanel(), LV_OBJ_FLAG_HIDDEN));
    loadCalHomeScreen();

    abApagaTudo();
    calChartsSetSource(0);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    hmbl.monitor.examType = tipoAntes;
    hmbl.monitor.urineN_dg = 0;
    predictedSelect(eqAntes);
    lv_timer_handler();
}

/* Um ciclo de uso, pelas telas que criam e apagam objeto. */
static void heapCiclo(void)
{
    loadCalHomeScreen();
    examFlowStartSetup();
    ap1Nome("Ciclo");
    examFlowEnterMonitoring();
    smPaciente(250.0f);
    smPasso(2);
    ap1Toca(calorimeterProtCell());
    loadCalorimeterScreen();
    examFlowStartRecording();
    smPasso(40);
    ap1Toca(calorimeterGasChart());
    loadCalorimeterScreen();
    const uint32_t id = examFlowFinish();
    loadCalResultsScreenFor(id);
    ap1Toca(calResultsNitroButton());
    loadCalResultsScreenFor(id);
    calChartsSetSource(id);
    loadCalChartsScreen(CAL_CHART_GASES);
    calChartsSetSource(0);
    loadExamListScreen();
    loadCalPatientsScreen();
    loadCalSettingsScreen();
    loadCalHomeScreen();
    /* O painel se apaga por lv_obj_delete_async: sem o laco do LVGL, a fila
     * parada pareceria vazamento. */
    for(int i = 0; i < 4; i++) lv_timer_handler();
    if(id) examStoreDelete(id);
}

/*
 * O HEAP DO LVGL, por ultimo porque depende de todas as telas ja criadas.
 *
 * A sabotagem P8 da auditoria de 30/10/2026 derrubou a bateria sem registro: o
 * pool esgotou, o lv_malloc_zeroed do update_obj_state devolveu NULL, e o LVGL
 * escreve nele sem conferir. Medido por 20 ciclos: nao ha vazamento (6.857 a
 * 6.865 blocos), mas a folga e curta. Estes dois casos guardam as duas coisas.
 * O simulador tem ponteiro de 8 bytes e a placa, de 4: o numero aqui serve para
 * comparar rodadas, e nao e o do aparelho.
 */
/* CACHE DE GLIFO E DE METRICA (bancada de 10/11/2026, Fonts/tt_font.c).
 * A propriedade e uma so: com cache, a letra e a metrica saem IGUAIS as
 * rasterizadas de novo, em qualquer tamanho e depois de o cache esvaziar. */
extern "C" {
void ttFontCacheReset(void);
extern uint32_t g_ttCacheHits, g_ttCacheMisses, g_ttCacheFlushes;
LV_FONT_DECLARE(lv_font_tt_14)
LV_FONT_DECLARE(lv_font_tt_20)
LV_FONT_DECLARE(lv_font_tt_28)
LV_FONT_DECLARE(lv_font_tt_44)
}

struct cgLetra { QByteArray px; int w, h, ox, oy, adv; bool ok; };

static cgLetra cgPede(const lv_font_t * f, uint32_t cp)
{
    cgLetra r; r.w = r.h = r.ox = r.oy = r.adv = 0; r.ok = false;
    lv_font_glyph_dsc_t g;
    memset(&g, 0, sizeof(g));
    if(!lv_font_get_glyph_dsc(f, &g, cp, 0) || g.resolved_font != f) return r;
    r.w = g.box_w; r.h = g.box_h; r.ox = g.ofs_x; r.oy = g.ofs_y; r.adv = g.adv_w;
    if(g.box_w == 0 || g.box_h == 0) return r;
    lv_draw_buf_t * db = lv_draw_buf_create(g.box_w, g.box_h, LV_COLOR_FORMAT_A8, LV_STRIDE_AUTO);
    if(db == NULL) return r;
    if(f->get_glyph_bitmap(&g, db) != NULL) {
        r.px = QByteArray((const char *)db->data, (int)(db->header.stride * (uint32_t)g.box_h));
        r.ok = true;
    }
    lv_draw_buf_destroy(db);
    return r;
}

static bool cgIgual(const cgLetra & a, const cgLetra & b)
{
    return a.ok && b.ok && a.px == b.px && a.w == b.w && a.h == b.h &&
           a.ox == b.ox && a.oy == b.oy && a.adv == b.adv;
}

static void runCacheDeGlifoTests()
{
    navLog << "== cache de glifo da fonte TrueType ==";
    const lv_font_t * tam[4] = { &lv_font_tt_14, &lv_font_tt_20, &lv_font_tt_28, &lv_font_tt_44 };
    const uint32_t letras[] = { 'A', 'g', '8', '%', 0xE7u /* c cedilha */, 0xC3u /* A til */, 'W', 'i' };
    const int nLetras = (int)(sizeof(letras) / sizeof(letras[0]));

    /* A referencia: cada letra rasterizada com o cache vazio. */
    cgLetra ref[4][8];
    bool refOk = true, temTinta = true;
    for(int t = 0; t < 4; t++) for(int i = 0; i < nLetras; i++) {
        ttFontCacheReset();
        ref[t][i] = cgPede(tam[t], letras[i]);
        if(!ref[t][i].ok) refOk = false;
        else if(ref[t][i].px.count('\0') == ref[t][i].px.size()) temTinta = false;
    }
    navCheck("cache de glifo: a referencia existe e tem tinta, nos quatro corpos", refOk && temTinta);

    /* Repetida, a letra vem do cache (conta acerto) e sai igual. */
    ttFontCacheReset();
    bool igual = true;
    for(int t = 0; t < 4; t++) for(int i = 0; i < nLetras; i++) (void)cgPede(tam[t], letras[i]);
    const uint32_t acertosAntes = g_ttCacheHits, falhasAntes = g_ttCacheMisses;
    for(int t = 0; t < 4; t++) for(int i = 0; i < nLetras; i++)
        if(!cgIgual(cgPede(tam[t], letras[i]), ref[t][i])) igual = false;
    navLog << QString("      cache de glifo: %1 acertos e %2 rasterizacoes na segunda passada")
                  .arg(g_ttCacheHits - acertosAntes).arg(g_ttCacheMisses - falhasAntes);
    navCheck("cache de glifo: a letra repetida vem do cache, e nao e rasterizada de novo",
             g_ttCacheHits - acertosAntes == (uint32_t)(4 * nLetras) && g_ttCacheMisses == falhasAntes);
    navCheck("cache de glifo: a letra repetida sai igual a rasterizada de novo, pixel e metrica", igual);

    /* A mesma letra em outro corpo e outra letra: so o corpo 14 no cache, e
     * os outros tem de sair como a referencia deles, e diferentes do 14. */
    ttFontCacheReset();
    bool outroCorpo = true, difere = true;
    for(int i = 0; i < nLetras; i++) (void)cgPede(tam[0], letras[i]);
    for(int t = 1; t < 4; t++) for(int i = 0; i < nLetras; i++) {
        const cgLetra l = cgPede(tam[t], letras[i]);
        if(!cgIgual(l, ref[t][i])) outroCorpo = false;
        if(l.w == ref[0][i].w && l.h == ref[0][i].h && l.px == ref[0][i].px) difere = false;
    }
    navCheck("cache de glifo: a mesma letra em outro corpo nao recebe o bitmap nem a metrica do corpo 14",
             outroCorpo && difere);

    /* Enche ate esvaziar pelo menos uma vez, e confere as de referencia. */
    ttFontCacheReset();
    const uint32_t esvaziouAntes = g_ttCacheFlushes;
    for(int i = 0; i < nLetras; i++) (void)cgPede(tam[0], letras[i]);
    for(int volta = 0; volta < 6 && g_ttCacheFlushes == esvaziouAntes; volta++)
        for(int t = 0; t < 4; t++)
            for(uint32_t cp = 0x21u; cp < 0x180u; cp++) (void)cgPede(tam[t], cp);
    const bool esvaziou = g_ttCacheFlushes > esvaziouAntes;
    bool depois = true;
    for(int passada = 0; passada < 2; passada++)
        for(int t = 0; t < 4; t++) for(int i = 0; i < nLetras; i++)
            if(!cgIgual(cgPede(tam[t], letras[i]), ref[t][i])) depois = false;
    navLog << QString("      cache de glifo: esvaziou %1 vez(es)").arg(g_ttCacheFlushes - esvaziouAntes);
    navCheck("cache de glifo: cheio, ele esvazia (o controle)", esvaziou);
    navCheck("cache de glifo: depois de esvaziar, as letras seguem iguais a referencia", esvaziou && depois);

    /* Caixa que nao e a da letra: nada e desenhado. O buffer e o da caixa
     * CERTA, para a contra-prova nao escrever fora dele. */
    ttFontCacheReset();
    {
        lv_font_glyph_dsc_t g;
        memset(&g, 0, sizeof(g));
        bool recusou = false, aceitaCerta = false;
        if(lv_font_get_glyph_dsc(&lv_font_tt_44, &g, 'W', 0) && g.box_w > 4 && g.box_h > 4) {
            lv_draw_buf_t * db = lv_draw_buf_create(g.box_w, g.box_h, LV_COLOR_FORMAT_A8, LV_STRIDE_AUTO);
            if(db != NULL) {
                aceitaCerta = lv_font_tt_44.get_glyph_bitmap(&g, db) != NULL;
                g.box_w = (uint16_t)(g.box_w - 2);
                recusou = lv_font_tt_44.get_glyph_bitmap(&g, db) == NULL;
                lv_draw_buf_destroy(db);
            }
        }
        navCheck("cache de glifo: caixa diferente da pedida nao e desenhada, e a certa e", recusou && aceitaCerta);
    }

    ttFontCacheReset();
}

/* ---- BANCADA 2 (11/11/2026): O QUE A TELA PEDE PARA DESENHAR ---------------
 *
 * A bancada 1 (10/11) deixou a monitoracao e os graficos com quadros de 91 a
 * 93 ms. A leitura do codigo em 11/11 achou tres causas do lado do aplicativo:
 * o grafico ampliado era mandado redesenhar inteiro a cada 500 ms sem dado
 * novo; texto e cor iguais eram regravados a cada tique (o LVGL nao compara, e
 * regravar invalida); e mais areas que LV_INV_BUF_SIZE num quadro viram tela
 * inteira. Estes casos olham o que CHEGA AO DISPLAY: g_perf.inv_calls conta
 * cada invalidacao aceita, pelo mesmo evento que o firmware usa
 * (perfDisplayAttach, perf_measure.c). "Nao pede desenho" e contagem zero.
 * Nada aqui roda lv_timer_handler() entre a contagem e a conferencia: os
 * disparos sao os ganchos, um por vez.
 * Controles negativos em tools/controles/bancada-2.py.
 * ------------------------------------------------------------------------ */
static lv_point_t b2Alvo = { -1, -1 };
static uint32_t   b2NoAlvo;

static void b2InvalCb(lv_event_t * e)
{
    const lv_area_t * a = (const lv_area_t *)lv_event_get_param(e);
    if(a && b2Alvo.x >= a->x1 && b2Alvo.x <= a->x2 && b2Alvo.y >= a->y1 && b2Alvo.y <= a->y2)
        b2NoAlvo++;
}

/* Passa a contar as invalidacoes que cobrem o centro deste objeto. */
static void b2Mira(lv_obj_t * o)
{
    static bool ligado = false;
    if(!ligado) {
        lv_display_add_event_cb(lv_display_get_default(), b2InvalCb, LV_EVENT_INVALIDATE_AREA, NULL);
        ligado = true;
    }
    lv_area_t c;
    lv_obj_get_coords(o, &c);
    b2Alvo.x = (c.x1 + c.x2) / 2;
    b2Alvo.y = (c.y1 + c.y2) / 2;
    b2NoAlvo = 0;
}

/* n areas de 4x4 px, separadas: nao se juntam nem cabem uma na outra. */
static void b2Quadradinhos(uint32_t n)
{
    lv_obj_t * scr = lv_screen_active();
    for(uint32_t i = 0; i < n; i++) {
        lv_area_t a;
        a.x1 = 8 + (int32_t)(i % 16u) * 48;
        a.y1 = 8 + (int32_t)(i / 16u) * 40;
        a.x2 = a.x1 + 3;
        a.y2 = a.y1 + 3;
        lv_obj_invalidate_area(scr, &a);
    }
}

static void runContadoresTests()
{
    navLog << "== bancada 2: os contadores de quadro ==";
    const uint32_t SEM = 0xFFFFFFFFu;
    const uint32_t N = LV_INV_BUF_SIZE;
    loadCalHomeScreen();
    settleAnims();
    lv_refr_now(NULL);

    uint32_t est0 = g_perf.inv_overflow, int0 = g_perf.full_frames;
    const uint32_t px0 = g_perf.draw_px_sum, ped0 = g_perf.inv_calls;
    g_perf.pre_us = SEM;
    g_perf.layout_us = SEM;
    b2Quadradinhos(N);
    lv_refr_now(NULL);
    navLog << QString("      contadores: %1 areas pedidas, %2 pedidos contados, %3 areas no quadro, %4 px")
                  .arg(N).arg(g_perf.inv_calls - ped0).arg(g_perf.inv_areas).arg(g_perf.draw_px_sum - px0);
    navCheck("contadores: as areas separadas de um quadro sao contadas uma a uma, nos pedidos e no quadro",
             g_perf.inv_calls - ped0 == N && g_perf.inv_areas == N);
    navCheck("contadores: cabendo todas, nao ha estouro nem quadro de tela inteira",
             g_perf.inv_overflow == est0 && g_perf.full_frames == int0);
    navCheck("contadores: o quadro soma os pixels das areas desenhadas",
             g_perf.draw_px_sum - px0 == N * 16u);
    navCheck("contadores: o quadro desenhado anota o tempo ate o desenho comecar e o do leiaute",
             g_perf.pre_us != SEM && g_perf.layout_us != SEM);

    est0 = g_perf.inv_overflow;
    int0 = g_perf.full_frames;
    b2Quadradinhos(N + 1u);
    const uint32_t estDepois = g_perf.inv_overflow;
    lv_refr_now(NULL);
    navCheck("contadores: uma area alem das que cabem conta um estouro", estDepois == est0 + 1u);
    navCheck("contadores: e o quadro do estouro e de tela inteira, com uma area so",
             g_perf.full_frames == int0 + 1u && g_perf.inv_areas == 1u);

    est0 = g_perf.inv_overflow;
    b2Quadradinhos(N);
    b2Quadradinhos(1u);                 /* a primeira de novo: ja esta guardada */
    navCheck("contadores: com tudo ocupado, area que ja esta guardada nao conta como estouro",
             g_perf.inv_overflow == est0);
    lv_refr_now(NULL);

    g_perf.cal_us = SEM;
    calorimeterTaskForTest();
    navCheck("contadores: o tique da monitoracao anota a duracao", g_perf.cal_us != SEM);
    g_perf.best_us = SEM;
    (void)examResultsFindBestWindow(5);
    navCheck("contadores: a busca dos melhores minutos anota a duracao", g_perf.best_us != SEM);
    g_perf.charts_us = SEM;
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    calChartsMirrorTickForTest();
    navCheck("contadores: o espelho dos graficos ampliados anota a duracao", g_perf.charts_us != SEM);
    loadCalHomeScreen();
    settleAnims();
}

static QString b2Numeros(void)
{
    QString s;
    for(uint32_t i = 0; i < 7u; i++)
        if(calorimeterValueLabel(i)) s += QString::fromUtf8(lv_label_get_text(calorimeterValueLabel(i))) + "|";
    return s;
}

static QString b2Inicial(void)
{
    QString s;
    for(uint32_t i = 0; i < 4u; i++)
        if(calHomeMetricLabel(i)) s += QString::fromUtf8(lv_label_get_text(calHomeMetricLabel(i))) + "|";
    return s;
}

static void b2OutroPaciente(void)
{
    smPaciente(310.0f);
    smLeitura.FiO2 = 30.0f;  smLeitura.FeO2 = 25.5f;  smLeitura.FeCO2 = 4.1f;
    smLeitura.VE   = 9.5f;   smLeitura.VT   = 520;    smLeitura.FR    = 18;
}

static void runTelaParadaTests()
{
    navLog << "== bancada 2: tela parada nao pede desenho ==";
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.sampleIntervalS = 10;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    sensorsTick(500);
    sensorsTick(500);

    /* --- a tela inicial --- */
    loadCalHomeScreen();
    settleAnims();
    appAlarmTaskForTest();
    calHomeStateTaskForTest();
    calHomeStateTaskForTest();
    lv_refr_now(NULL);
    uint32_t c0 = g_perf.inv_calls;
    for(int i = 0; i < 4; i++) calHomeStateTaskForTest();
    navLog << QString("      tela inicial parada: %1 pedidos de desenho em 4 disparos de 500 ms")
                  .arg(g_perf.inv_calls - c0);
    navCheck("bancada 2: a tela inicial parada nao pede desenho a cada 500 ms", g_perf.inv_calls == c0);

    const QString iniAntes = b2Inicial();
    b2OutroPaciente();
    sensorsTick(500);
    c0 = g_perf.inv_calls;
    calHomeStateTaskForTest();
    navLog << QString("      tela inicial: '%1' -> '%2'").arg(iniAntes, b2Inicial());
    navCheck("bancada 2: e a leitura que muda pede desenho, e o numero da tela inicial muda",
             g_perf.inv_calls > c0 && b2Inicial() != iniAntes);
    smPaciente(250.0f);
    sensorsTick(500);
    calHomeStateTaskForTest();

    /* --- o sino da barra, a cada 100 ms --- */
    appAlarmTaskForTest();
    appAlarmTaskForTest();
    lv_refr_now(NULL);
    const bool semAlarme = (alarmsHighest() == ALARM_PRIO_NONE);
    c0 = g_perf.inv_calls;
    for(int i = 0; i < 10; i++) appAlarmTaskForTest();
    navLog << QString("      barra sem alarme: %1 pedidos de desenho em 10 tiques de 100 ms")
                  .arg(g_perf.inv_calls - c0);
    navCheck("bancada 2: sem alarme, o tique de 100 ms da barra nao pede desenho",
             semAlarme && g_perf.inv_calls == c0);
    const lv_color_t corAntes = lv_obj_get_style_text_color(calHomeStateIcon(), LV_PART_MAIN);
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
    for(int i = 0; i < 20 && alarmsHighest() == ALARM_PRIO_NONE; i++) appAlarmTaskForTest();
    appAlarmTaskForTest();
    navCheck("bancada 2: e o alarme que aparece pede desenho (a faixa entra)",
             alarmsHighest() != ALARM_PRIO_NONE && g_perf.inv_calls > c0);
    /* A cor que muda tem de ser gravada. O icone de estado da tela inicial
     * deixa o verde quando ha alarme tecnico. */
    calHomeStateTaskForTest();
    const lv_color_t corDepois = lv_obj_get_style_text_color(calHomeStateIcon(), LV_PART_MAIN);
    navCheck("bancada 2: e a cor que muda e gravada: o icone de estado da tela inicial muda com o alarme tecnico",
             lv_color_eq(corAntes, COL_OK) && !lv_color_eq(corDepois, corAntes));
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    alarmsInit();
    sensorsTick(500);
    sensorsTick(500);
    appAlarmTaskForTest();

    /* --- a monitoracao ---
     * Dois lotes de 4 leituras seguidas: a cada 10 s (20 leituras) entra um
     * ponto na tendencia, e esse redesenho e devido. So um dos lotes pode
     * pega-lo; o outro tem de sair zerado. */
    examFlowEnterMonitoring();
    loadCalorimeterScreen();
    settleAnims();
    smPasso(6);
    lv_refr_now(NULL);
    uint32_t lote[2];
    for(int b = 0; b < 2; b++) {
        c0 = g_perf.inv_calls;
        smPasso(4);
        lote[b] = g_perf.inv_calls - c0;
        lv_refr_now(NULL);
    }
    navLog << QString("      monitoracao, mesmos valores: %1 e %2 pedidos de desenho em dois lotes de 4 leituras")
                  .arg(lote[0]).arg(lote[1]);
    navCheck("bancada 2: na monitoracao, leitura nova com os mesmos valores nao pede desenho",
             qMin(lote[0], lote[1]) == 0u);

    const QString numAntes = b2Numeros();
    b2OutroPaciente();
    c0 = g_perf.inv_calls;
    const uint32_t est0 = g_perf.inv_overflow;
    smPasso(1);
    const uint32_t pedidos = g_perf.inv_calls - c0;
    lv_refr_now(NULL);
    navLog << QString("      monitoracao, todos os numeros mudando: %1 pedidos, %2 areas no quadro (cabem %3), estouros %4")
                  .arg(pedidos).arg(g_perf.inv_areas).arg(LV_INV_BUF_SIZE).arg(g_perf.inv_overflow - est0);
    navCheck("bancada 2: e a leitura com outros valores pede desenho, e os numeros mudam",
             pedidos > 0u && b2Numeros() != numAntes);
    navCheck("bancada 2: a leitura que muda todos os numeros da monitoracao nao estoura as areas do quadro",
             g_perf.inv_overflow == est0);

    /* --- os graficos ampliados, ao vivo --- */
    smPaciente(250.0f);
    smPasso(2);
    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    calChartsMirrorTickForTest();
    lv_refr_now(NULL);
    const uint32_t pts = calorimeterTrendPoints();
    c0 = g_perf.inv_calls;
    for(int i = 0; i < 4; i++) calChartsMirrorTickForTest();
    navLog << QString("      grafico ampliado parado: %1 pedidos de desenho em 4 disparos de 500 ms")
                  .arg(g_perf.inv_calls - c0);
    navCheck("bancada 2: com o grafico ampliado parado, o espelho de 500 ms nao pede desenho",
             calChartsMirrorRunning() && g_perf.inv_calls == c0);

    const int32_t ultimoAntes = calChartsGasesArray()[pts - 1u];
    smPaciente(310.0f);
    smPasso(22);                              /* mais de 10 s: entra ponto na tendencia */
    lv_refr_now(NULL);
    b2Mira(calChartsGasesChart());
    calChartsMirrorTickForTest();
    navLog << QString("      grafico ampliado, ponto novo: ultimo %1 -> %2, %3 pedidos sobre o grafico")
                  .arg(ultimoAntes).arg(calChartsGasesArray()[pts - 1u]).arg(b2NoAlvo);
    navCheck("bancada 2: com ponto novo na tendencia, o espelho manda redesenhar o grafico, e o ponto e o novo",
             b2NoAlvo > 0u && calChartsGasesArray()[pts - 1u] != ultimoAntes);

    /* --- os graficos ampliados, lendo do arquivo e arrastados no tempo --- */
    examFlowStartRecording();
    smPasso(1500, true);                      /* 12,5 min gravados, com o VO2 variando */
    const uint32_t gravando = examStoreRecordingId();
    calChartsSetSource(gravando);
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);   /* 1 h: do arquivo */
    calChartsMirrorTickForTest();
    lv_refr_now(NULL);
    c0 = g_perf.inv_calls;
    for(int i = 0; i < 4; i++) calChartsMirrorTickForTest();
    navLog << QString("      grafico afastado, do arquivo: %1 pedidos de desenho em 4 disparos (%2 amostras gravadas)")
                  .arg(g_perf.inv_calls - c0).arg(examStoreSampleCount(gravando));
    navCheck("bancada 2: afastado, lendo do arquivo e parado, o espelho nao pede desenho",
             examStoreSampleCount(gravando) > 70u && g_perf.inv_calls == c0);

    calChartsSetSource(gravando);             /* de volta aos 10 min, no agora */
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    calChartsMirrorTickForTest();
    lv_refr_now(NULL);
    const std::vector<int32_t> original(calChartsGasesArray(), calChartsGasesArray() + pts);
    const int32_t larg = lv_obj_get_content_width(calChartsGasesChart());
    b2Mira(calChartsGasesChart());
    calChartsPanForTest(larg / 4);
    const bool andou = calChartsViewBack() > 0u;
    const bool outra = !std::equal(original.begin(), original.end(), calChartsGasesArray());
    const uint32_t ida = b2NoAlvo;
    lv_refr_now(NULL);
    c0 = g_perf.inv_calls;
    for(int i = 0; i < 3; i++) calChartsMirrorTickForTest();
    const bool paradoNoPassado = (g_perf.inv_calls == c0);
    b2NoAlvo = 0;
    lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
    const uint32_t volta = b2NoAlvo;
    const bool igual = std::equal(original.begin(), original.end(), calChartsGasesArray());
    navLog << QString("      arrasto: andou %1 amostras, curva outra %2, pedidos sobre o grafico na ida %3 e na volta %4, igual a de antes %5")
                  .arg(andou ? "sim" : "nao").arg(outra).arg(ida).arg(volta).arg(igual);
    navCheck("bancada 2: arrastar no tempo manda redesenhar o grafico, com outra curva", andou && outra && ida > 0u);
    navCheck("bancada 2: parado no passado, o espelho nao pede desenho", andou && paradoNoPassado);
    navCheck("bancada 2: voltar ao agora manda redesenhar o grafico, e a curva e a de antes",
             volta > 0u && igual && calChartsViewBack() == 0u);

    b2Alvo.x = -1;
    loadCalorimeterScreen();
    calChartsMirrorTickForTest();
    const uint32_t id = examFlowFinish();
    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
    settleAnims();
}

/* ---- BANCADA 2: A MARCA DE EVENTO NA CURVA RETA (11/11/2026) ---------------
 *
 * O espelho so manda redesenhar o grafico ampliado quando o que ele mostra
 * mudou. Paciente estavel da curva reta: o ponto novo e igual aos outros, o
 * vetor depois de rolar e o mesmo, e de fato nao ha o que redesenhar. Mas a
 * marca de evento rola junto, e ai SO a marca muda. Se a comparacao olhasse so
 * as series, a barra verde da marca ficaria parada no lugar errado.
 * ------------------------------------------------------------------------ */
static void runEspelhoMarcaTests()
{
    navLog << "== bancada 2: a marca de evento na curva reta ==";
    const uint16_t intervaloAntes = hmbl.settings.general.sampleIntervalS;
    hmbl.settings.general.sampleIntervalS = 10;
    examFlowAbort();
    alarmsInit();
    calFactorsMarkDone(appNowEpoch());
    examStoreInstallSimBackend();
    smMudo = false;
    smRecusa = false;
    smPaciente(250.0f);
    sensorsSetBackend(&smBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    loadCalorimeterScreen();
    smPasso(2);
    examFlowStartRecording();
    smPasso(1300);                            /* 65 pontos: a tendencia inteira no mesmo valor */

    calChartsSetSource(0);
    loadCalChartsScreen(CAL_CHART_GASES);
    settleAnims();
    calChartsMirrorTickForTest();
    lv_refr_now(NULL);
    const uint32_t pts = calorimeterTrendPoints();
    const std::vector<int32_t> reta(calChartsGasesArray(), calChartsGasesArray() + pts);
    bool tudoIgual = (reta[0] != LV_CHART_POINT_NONE);
    for(uint32_t i = 1; i < pts; i++) if(reta[i] != reta[0]) tudoIgual = false;
    auto segueReta = [&]() { return std::equal(reta.begin(), reta.end(), calChartsGasesArray()); };

    b2Mira(calChartsGasesChart());
    smPasso(20);                              /* entra um ponto, igual aos outros */
    b2NoAlvo = 0;
    calChartsMirrorTickForTest();
    navLog << QString("      curva reta em %1: ponto novo igual, %2 pedidos sobre o grafico").arg(reta[0]).arg(b2NoAlvo);
    navCheck("bancada 2: curva reta, o ponto novo e igual aos outros: a tela ja mostra isso, e o espelho nao pede desenho",
             tudoIgual && segueReta() && b2NoAlvo == 0u);

    /* A marca entra na tendencia com o ponto seguinte ao da amostra que a
     * levou, e nao necessariamente no primeiro: anda de ponto em ponto ate ela
     * chegar ao fim da curva, e confere o disparo em que chegou. */
    examFlowMarker();
    uint32_t comMarca = 0;
    bool marcaNoFim = false;
    for(int k = 0; k < 3 && !marcaNoFim; k++) {
        smPasso(20);
        b2NoAlvo = 0;
        calChartsMirrorTickForTest();
        comMarca = b2NoAlvo;
        marcaNoFim = calorimeterTrendMarks()[pts - 1u] != 0u;
    }
    navCheck("bancada 2: entra a marca de evento na curva reta: so a marca mudou, e o espelho manda redesenhar",
             tudoIgual && segueReta() && marcaNoFim && comMarca > 0u);

    smPasso(20);                              /* a marca anda uma casa */
    b2NoAlvo = 0;
    calChartsMirrorTickForTest();
    const bool marcaAndou = calorimeterTrendMarks()[pts - 2u] != 0u && calorimeterTrendMarks()[pts - 1u] == 0u;
    navLog << QString("      marca: no fim %1 (%2 pedidos); andou %3 (%4 pedidos)")
                  .arg(marcaNoFim).arg(comMarca).arg(marcaAndou).arg(b2NoAlvo);
    navCheck("bancada 2: e quando a marca anda uma casa, tambem manda", segueReta() && marcaAndou && b2NoAlvo > 0u);

    /* A faixa cinza do trecho que nao vale, do mesmo jeito: FiO2 acima do
     * limite de confiabilidade marca a amostra, e o VO2 e o VCO2 seguem os
     * mesmos. No grafico dos gases, so a faixa muda.
     *
     * ANTES, A MARCA TEM DE SAIR DA TELA. Ela anda uma casa por ponto, e
     * enquanto anda e a comparacao das MARCAS que pede o desenho: em 11/11 a
     * sabotagem G4 (esquecer as faixas) passou verde por isso. Uma janela
     * inteira de pontos iguais a leva embora, e o disparo de controle tem de
     * dar zero pedidos antes de a faixa entrar. */
    smPasso(20u * pts);
    calChartsMirrorTickForTest();
    bool semMarca = true;
    for(uint32_t i = 0; i < pts; i++) if(calorimeterTrendMarks()[i] != 0u) semMarca = false;
    smPasso(20);
    b2NoAlvo = 0;
    calChartsMirrorTickForTest();
    const uint32_t semNada = b2NoAlvo;
    navLog << QString("      marca fora da tela %1; ponto igual sem marca nem faixa: %2 pedidos").arg(semMarca).arg(semNada);
    navCheck("bancada 2: com a marca fora da tela, a curva reta volta a nao pedir desenho",
             segueReta() && semMarca && semNada == 0u);

    smLeitura.FiO2 = 70.0f;
    uint32_t comFaixa = 0;
    bool faixaNoFim = false;
    for(int k = 0; k < 3 && !faixaNoFim; k++) {
        smPasso(20);
        b2NoAlvo = 0;
        calChartsMirrorTickForTest();
        comFaixa = b2NoAlvo;
        faixaNoFim = calorimeterTrendBad()[pts - 1u] != 0u;
    }
    navLog << QString("      faixa: no fim %1 (%2 pedidos), curva ainda reta %3").arg(faixaNoFim).arg(comFaixa).arg(segueReta());
    navCheck("bancada 2: entra a faixa do trecho invalido na curva reta: so a faixa mudou, e o espelho manda redesenhar",
             segueReta() && semMarca && semNada == 0u && faixaNoFim && comFaixa > 0u);
    smPaciente(250.0f);

    b2Alvo.x = -1;
    loadCalorimeterScreen();
    calChartsMirrorTickForTest();
    const uint32_t id = examFlowFinish();
    if(id) examStoreDelete(id);
    examFlowAbort();
    alarmsInit();
    hmbl.settings.general.sampleIntervalS = intervaloAntes;
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
    settleAnims();
}

/* ---- BANCADA 2: OS MELHORES MINUTOS, RAPIDO E IGUAL (11/11/2026) -----------
 *
 * A busca dos melhores minutos passou a ler cada amostra uma vez e guardar os
 * termos num anel (examResults.c, bestScan). Ela escolhe o trecho do laudo:
 * tem de dar a MESMA nota que a conta antiga em cada posicao, bit a bit, para
 * a escolha nao poder mudar nem num empate. Aqui as duas rodam sobre o mesmo
 * exame e as notas sao comparadas com memcmp, posicao por posicao.
 *
 * Os exames sao escritos direto no armazenamento, com valores fixos (gerador
 * congruente, mesma semente): com sorteio de verdade o caso mudaria de um dia
 * para o outro. tipo 0 = comum; 1 = com trecho suspeito, suspeitas soltas e
 * amostra que nao e medida (NaN); 2 = tudo igual (empate em toda posicao);
 * 3 = tudo suspeito.
 * ------------------------------------------------------------------------ */
static uint32_t mmExame(uint32_t n, uint32_t intervaloMs, int tipo)
{
    if(!examStoreBegin(1790000000u, intervaloMs)) return 0u;
    const uint32_t id = examStoreRecordingId();
    uint32_t r = 12345u + (uint32_t)tipo * 7919u;
    auto sorteio = [&]() { r = r * 1664525u + 1013904223u; return (float)((r >> 8) & 0xFFFFu) / 65535.0f; };
    for(uint32_t i = 0; i < n; i++) {
        examSample_t s;
        memset(&s, 0, sizeof(s));
        s.t_s  = (i + 1u) * (intervaloMs / 1000u);
        s.FiO2 = 21.0f;  s.FeO2 = 17.0f;  s.FeCO2 = 3.5f;
        s.VE   = 8.0f;   s.VT   = 500;    s.FR    = 16;
        float vo2  = 200.0f + 100.0f * sorteio();
        float vco2 = vo2 * (0.75f + 0.15f * sorteio());
        if(tipo == 2) { vo2 = 250.0f; vco2 = 200.0f; }
        s.VO2 = vo2;  s.VCO2 = vco2;  s.RQ = vco2 / vo2;  s.REE = vo2 * 6.9f;
        if(tipo == 1) {
            if((i >= 20u && i < 36u) || i % 17u == 3u) {
                s.flags |= EXAM_FLAG_SUSPECT;
                s.invalidWhy = EXAM_WHY_NO_FLOW;
            }
            if(i % 23u == 5u) s.VO2 = NAN;
        }
        if(tipo == 3) { s.flags |= EXAM_FLAG_SUSPECT; s.invalidWhy = EXAM_WHY_NO_FLOW; }
        examStoreAppend(&s);
    }
    examStoreEnd();
    return id;
}

struct mmResultado {
    bool     igual;        /* resultado, posicao escolhida e todas as notas */
    uint32_t comNota;      /* posicoes com amostra valida */
    uint32_t diferentes;
    uint32_t inicio;
    examBestResult_t res;
};

static mmResultado mmCompara(uint32_t id, uint32_t minutos, const char * rotulo)
{
    mmResultado m = { false, 0u, 0u, 0xFFFFFFFFu, EXAM_BEST_TOO_SHORT };
    if(id == 0u || !examResultsLoad(id)) return m;
    const uint32_t n = examResultsSampleCount();
    std::vector<double> lenta(n, -7.0), rapida(n, -7.0);
    uint32_t aL = 0xFFFFFFFFu, aR = 0xFFFFFFFFu;
    const examBestResult_t rL = examResultsBestScanForTest(minutos, true,  lenta.data(),  n, &aL);
    const examBestResult_t rR = examResultsBestScanForTest(minutos, false, rapida.data(), n, &aR);
    for(uint32_t i = 0; i < n; i++) {
        if(memcmp(&lenta[i], &rapida[i], sizeof(double)) != 0) m.diferentes++;
        if(lenta[i] >= 0.0) m.comNota++;
    }
    m.igual  = (rL == rR && aL == aR && m.diferentes == 0u);
    m.inicio = aL;
    m.res    = rL;
    navLog << QString("      melhores minutos, %1, %2 min: %3 amostras, %4 posicoes com nota, %5 notas diferentes, resultado %6/%7, inicio %8/%9")
                  .arg(rotulo).arg(minutos).arg(n).arg(m.comNota).arg(m.diferentes)
                  .arg((int)rL).arg((int)rR).arg((int)aL).arg((int)aR);
    return m;
}

static void runMelhoresMinutosTests()
{
    navLog << "== bancada 2: melhores minutos, rapido e igual ==";
    examFlowAbort();
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);

    const uint32_t comum   = mmExame(150u, 10000u, 0);
    const uint32_t ruim    = mmExame(150u, 10000u, 1);
    const uint32_t reto    = mmExame(150u, 10000u, 2);
    const uint32_t tudoSus = mmExame(150u, 10000u, 3);
    const uint32_t curto   = mmExame(20u,  10000u, 0);
    const uint32_t denso   = mmExame(700u, 1000u,  1);
    navCheck("melhores minutos: os seis exames de ensaio foram gravados (a preparacao)",
             comum && ruim && reto && tudoSus && curto && denso &&
             examStoreSampleCount(comum) == 150u && examStoreSampleCount(denso) == 700u);

    bool ok = true;
    uint32_t notas = 0;
    for(uint32_t min : { 1u, 5u, 10u }) {
        const mmResultado m = mmCompara(comum, min, "comum");
        ok = ok && m.igual && m.res == EXAM_BEST_OK;
        notas += m.comNota;
    }
    navCheck("melhores minutos: no exame comum, a nota de cada posicao e a da conta antiga, bit a bit, em 1, 5 e 10 min",
             ok && notas > 300u);

    ok = true;
    notas = 0;
    uint32_t inicioRuim5 = 0xFFFFFFFFu;
    for(uint32_t min : { 1u, 5u, 10u }) {
        const mmResultado m = mmCompara(ruim, min, "com suspeitas e NaN");
        ok = ok && m.igual && m.res == EXAM_BEST_OK;
        notas += m.comNota;
        if(min == 5u) inicioRuim5 = m.inicio;
    }
    navCheck("melhores minutos: com trecho suspeito, suspeitas soltas e amostra que nao e medida, tambem",
             ok && notas > 300u);

    {
        const mmResultado m = mmCompara(reto, 5u, "tudo igual");
        navCheck("melhores minutos: com empate em toda posicao, os dois ficam com a primeira",
                 m.igual && m.res == EXAM_BEST_OK && m.inicio == 0u && m.comNota == 121u);
    }
    {
        const mmResultado m = mmCompara(tudoSus, 5u, "tudo suspeito");
        navCheck("melhores minutos: com tudo suspeito, os dois dizem que nao ha trecho valido",
                 m.igual && m.res == EXAM_BEST_NO_VALID);
    }
    {
        const mmResultado m = mmCompara(curto, 5u, "curto");
        navCheck("melhores minutos: exame mais curto que a janela, os dois dizem curto",
                 m.igual && m.res == EXAM_BEST_TOO_SHORT && m.comNota == 0u);
    }
    {
        const mmResultado m = mmCompara(denso, 10u, "1 s por amostra");
        navCheck("melhores minutos: 10 min a 1 s por amostra, a janela do tamanho do anel (600), igual a conta antiga",
                 m.igual && m.res == EXAM_BEST_OK && m.comNota == 101u);
        const mmResultado g = mmCompara(denso, 11u, "1 s por amostra, janela maior que o anel");
        navCheck("melhores minutos: janela maior que o anel cai na conta antiga, e acha o trecho",
                 g.igual && g.res == EXAM_BEST_OK && g.comNota == 41u);
    }

    {
        /* A 60 s por amostra, 1 min era UMA amostra: sem CV, toda posicao
         * empatava em zero e a busca ficava com a primeira do exame. */
        const uint32_t lento60 = mmExame(40u, 60000u, 0);
        const bool abriu60 = lento60 != 0u && examResultsLoad(lento60);
        const examBestResult_t r60 = examResultsFindBestWindow(1u);
        navLog << QString("      melhores minutos, 60 s por amostra, 1 min: resultado %1, janela %2 a %3")
                      .arg((int)r60).arg(examResultsWindowStart()).arg(examResultsWindowEnd());
        navCheck("melhores minutos: a 60 s por amostra, 1 min sao duas amostras, e nao a primeira do exame",
                 abriu60 && r60 == EXAM_BEST_OK &&
                 examResultsWindowEnd() == examResultsWindowStart() + 1u &&
                 examResultsAverage()->samples == 2u);
        if(lento60) examStoreDelete(lento60);
    }
    {
        /* AMOSTRA QUE O ARMAZENAMENTO NAO DEVOLVE CONTA COMO DESCARTADA
         * (auditoria de 16/11/2026). Fora da media e fora da contagem, o laudo
         * dizia "0 descartadas" sobre um trecho com buraco de leitura, e a
         * janela que fecha (validas + descartadas = tamanho) deixava de fechar. */
        const uint32_t idL = mmExame(40u, 10000u, 2);
        /* A falha vem ANTES de abrir: o examResultsLoad ja le as amostras e as
         * guarda no cache dele, e uma falha ligada depois nao seria vista. E o
         * buraco fica nas 5 PRIMEIRAS: a falha do simulador olha o INICIO de
         * cada leitura, e o resultado le em blocos a partir da amostra pedida;
         * um buraco no meio seria lido de carona pelo bloco que comeca antes. */
        const uint32_t base = (uint32_t)sizeof(examHeader_t) + (uint32_t)EXAM_NOTE_MAX * (uint32_t)sizeof(examNote_t);
        examStoreSimFailReadsBetween(idL, base, base + 5u * (uint32_t)sizeof(examSample_t));
        const bool abriuL = idL != 0u && examResultsLoad(idL);
        examResultsSetWindow(0u, 39u);
        const examAverage_t * av = examResultsAverage();
        const uint32_t validas = av->samples, descartadas = av->suspect;
        examStoreSimFailReadsBetween(0u, 0u, 0u);
        navLog << QString("      melhores minutos, 5 amostras ilegiveis em 40: %1 validas, %2 descartadas")
                      .arg(validas).arg(descartadas);
        navCheck("resultado: amostra que nao foi lida conta como descartada, e a janela fecha (validas + descartadas = 40)",
                 abriuL && validas + descartadas == 40u && descartadas >= 5u && validas < 40u);
        if(idL) examStoreDelete(idL);
    }
    {
        /* O MESMO BURACO NO CAMINHO RAPIDO (revisao de 18/11/2026, A-M2). O
         * caso de cima so passa pelo computeRange; a busca dos melhores minutos
         * do produto (need <= 600) usa o anel, que tem a propria regra. Aqui o
         * buraco de leitura fica nas 5 primeiras amostras de um exame comum, e
         * as duas buscas tem de dar a mesma nota em toda posicao -- inclusive
         * nas janelas que contem o buraco. */
        const uint32_t idR = mmExame(150u, 10000u, 0);
        const uint32_t base = (uint32_t)sizeof(examHeader_t) + (uint32_t)EXAM_NOTE_MAX * (uint32_t)sizeof(examNote_t);
        examStoreSimFailReadsBetween(idR, base, base + 5u * (uint32_t)sizeof(examSample_t));
        const mmResultado m = mmCompara(idR, 5u, "5 ilegiveis no inicio");
        examResultsSetWindow(0u, 29u);
        const uint32_t susp = examResultsAverage()->suspect;
        examStoreSimFailReadsBetween(0u, 0u, 0u);
        navLog << QString("      melhores minutos, 5 ilegiveis no inicio: %1 descartadas nos 30 primeiros").arg(susp);
        navCheck("melhores minutos: amostra ilegivel pesa como suspeita tambem no caminho rapido (nota igual a conta antiga em toda posicao)",
                 idR != 0u && susp >= 5u && m.igual && m.res == EXAM_BEST_OK && m.comNota > 100u);
        if(idR) examStoreDelete(idR);
    }

    /* O caminho da tela: seleciona o trecho que a referencia escolheu. */
    const bool carregou = examResultsLoad(ruim);
    const examBestResult_t rt = examResultsFindBestWindow(5u);
    navLog << QString("      melhores minutos, pela tela: resultado %1, janela %2 a %3 (referencia: inicio %4)")
                  .arg((int)rt).arg(examResultsWindowStart()).arg(examResultsWindowEnd()).arg((int)inicioRuim5);
    navCheck("melhores minutos: a busca da tela seleciona o trecho que a conta antiga escolhe",
             carregou && rt == EXAM_BEST_OK && inicioRuim5 != 0xFFFFFFFFu &&
             examResultsWindowStart() == inicioRuim5 && examResultsWindowEnd() == inicioRuim5 + 29u);

    for(uint32_t id : { comum, ruim, reto, tudoSus, curto, denso }) if(id) examStoreDelete(id);
    examFlowAbort();
    loadCalHomeScreen();
}

static void runHeapTests()
{
    const auto modeloAntes   = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    const examType_t tipoAntes = hmbl.monitor.examType;
    b1Prepara();

    lv_mem_monitor_t a, b;
    lv_memzero(&a, sizeof(a));
    /* AS ANIMACOES DA ULTIMA TROCA DE TELA TERMINAM ANTES DE MEDIR (14/11/2026).
     * A bateria roda no relogio real, e a medida podia cair com o esmaecimento
     * da pagina ainda andando: 6 animacoes a mais, 18 blocos, e o caso falhava
     * por memoria que o ciclo seguinte devolve -- sem vazamento nenhum. Achado
     * com uma sonda (D:\arquivo-capnografo\bancada-4\sonda6-bateria-*.log): em
     * toda rodada com 6987 blocos no ciclo 3 havia 16 animacoes contra 10, e a
     * arvore de objetos era a mesma. Esperar ate 1 s (as que nunca acabam, como
     * as de espera, fazem o laco ir ate o teto). */
    /* PEN-135 (03/12/2026): a comparacao era de DOIS pontos (ciclo 3 contra
     * ciclo 10) com +-16 blocos. Um lv_obj perdido por ciclo (2 a 3 blocos)
     * somava 14 a 21 blocos em sete ciclos e podia passar. Agora cada ciclo
     * do 3 ao 10 e medido depois de as animacoes acabarem, a serie vai para o
     * registro, e o criterio e de um lado so (vazamento cresce; memoria que
     * volta nao e defeito): o MENOR numero de blocos dos ciclos 8 a 10 contra
     * o menor dos ciclos 3 a 5, ate 8 blocos; e o MAIOR livre dos ultimos
     * contra o maior dos primeiros, ate 1500 B. Menor e maior, e nao media,
     * porque uma animacao atrasada so SOMA blocos num ciclo: o minimo e o
     * ciclo limpo. */
    uint32_t blocos[10] = {0}, livre[10] = {0};
    QStringList serie;
    for(int c = 0; c < 10; c++) {
        heapCiclo();
        if(c >= 2) {                           /* depois de as telas nascerem */
            settleAnims(1000);
            lv_mem_monitor(&b);
            blocos[c] = b.used_cnt;
            livre[c]  = b.free_size;
            serie << QString("%1:%2/%3").arg(c + 1).arg(b.used_cnt).arg(b.free_size);
            if(c == 2) a = b;
        }
    }
    navLog << QString("      heap: ciclo:blocos/B livres %1").arg(serie.join(" "));
    navLog << QString("      heap: ciclo 3 com %1 blocos e %2 B livres; ciclo 10 com %3 blocos e %4 B livres; "
                      "maior bloco %5 B; pico %6 de %7 B")
                  .arg(a.used_cnt).arg(a.free_size).arg(b.used_cnt).arg(b.free_size)
                  .arg(b.free_biggest_size).arg(b.max_used).arg(b.total_size);
    const uint32_t minIni = std::min({blocos[2], blocos[3], blocos[4]});
    const uint32_t minFim = std::min({blocos[7], blocos[8], blocos[9]});
    const uint32_t maxLivreIni = std::max({livre[2], livre[3], livre[4]});
    const uint32_t maxLivreFim = std::max({livre[7], livre[8], livre[9]});
    const int difBlocos = (int)minFim - (int)minIni;
    const int difLivre  = (int)maxLivreIni - (int)maxLivreFim;
    navLog << QString("      heap: menor dos ciclos 8 a 10 menos o menor dos 3 a 5: %1 blocos; "
                      "maior livre dos 3 a 5 menos o dos 8 a 10: %2 B").arg(difBlocos).arg(difLivre);
    navCheck("heap: sete ciclos de uso nao perdem memoria",
             blocos[2] != 0u && difBlocos <= 8 && difLivre <= 1500);
    /* Piso de regressao, e nao especificacao: eram 43 KB e 15 KB; em 03/12/2026
     * sao ~96 KB livres e ~68 KB contiguos no simulador (desde a rodada 1547). */
    navCheck("heap: com todas as telas criadas, sobra folga (32 KB livres, 12 KB contiguos)",
             b.free_size >= 32u * 1024u && b.free_biggest_size >= 12u * 1024u);

    calChartsSetSource(0);
    examFlowAbort();
    alarmsInit();
    hmbl.settings = modeloAntes;
    hmbl.patient  = pacienteAntes;
    hmbl.monitor.examType = tipoAntes;
    hmbl.monitor.urineN_dg = 0;
}

/* ---- DECISOES 1 A 7 DO DOC-SW-15, ACEITAS PELO RT EM 18/11/2026 ----------
 *
 * As decisoes pedidas pela auditoria de 30/10 (AUD-CORE-APP-008, 011, 009,
 * 010, 012, 016 e 029). Cada uma com o caso que a regra pede e um vizinho que
 * nao pode mudar junto. Cada caso visto falhar com a regra desfeita
 * (tools/controles/decisoes-rt.py).
 * ------------------------------------------------------------------------ */
static sensorReading_t drLeitura;
static uint32_t        drSeq;
static bool            drFault;
static void drInit(void) {}
static bool drPoll(sensorReading_t * o)
{
    *o = drLeitura;
    o->seq = ++drSeq;
    o->fault = drFault;
    return true;
}
static const sensorBackend_t drBackend = { drInit, drPoll, nullptr };

static void drPaciente(void)
{
    drLeitura = sensorReading_t{};
    drLeitura.VO2  = 250.0f; drLeitura.VCO2 = 200.0f;
    drLeitura.FiO2 = 21.0f;  drLeitura.FeO2 = 17.0f;  drLeitura.FeCO2 = 3.5f;
    drLeitura.VE   = 8.0f;   drLeitura.VT   = 500;    drLeitura.FR    = 16;
    drFault = false;
}

static void runDecisoesRtTests()
{
    const auto ajustesAntes  = hmbl.settings;
    const auto pacienteAntes = hmbl.patient;
    const predictedEq_t equacaoAntes = predictedSelected();
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;
    examFlowAbort();
    examStoreInstallSimBackend();
    examStoreSimFailWrites(false);
    /* Os limites gravam num armazenamento em memoria, o do caso de
     * persistencia: a bateria roda sem o backend do simulador, e sem ele a
     * gravacao do cadastro nao teria onde chegar. */
    persLen[0] = persLen[1] = 0u;
    persFalha[0] = persFalha[1] = false;
    alarmStoreInstall(&persLimites);

    /* Os limites de fabrica, pelo caminho do arranque, para comparar. */
    resetSettings();
    decltype(hmbl.settings.Alarms) fabrica;    /* struct anonima em app.h */
    memcpy(fabrica, hmbl.settings.Alarms, sizeof(fabrica));
    hmbl.settings = ajustesAntes;
    hmbl.settings.general.idiom = PORTUGUESE;
    hmbl.settings.general.sampleIntervalS = 10;
    predictedSelect(equacaoAntes);

    /* --- 1. "Novo exame" abre o cadastro vazio --- */
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "Paciente Anterior");
    setPatientModel("02/03/1955", 88, 181, MALE);
    /* os limites do anterior, abertos de proposito */
    hmbl.settings.Alarms[FiO2].minEnable = true;
    hmbl.settings.Alarms[FiO2].min = 33;
    hmbl.settings.Alarms[VO2].maxEnable = true;
    hmbl.settings.Alarms[VO2].max = 777;
    alarmStoreSaveIfChanged();
    loadCalHomeScreen();
    examFlowStartSetup();                       /* o que o cartao "Novo exame" chama */
    navCheck("decisao 1: 'Novo exame' abre o cadastro sem o nome, o nascimento, o sexo, o peso e a altura do paciente anterior",
             visiblePageIs("paciente") && hmbl.patient.name[0] == '\0' &&
             hmbl.patient.dateOfBirth[0] == '\0' && hmbl.patient.gender == UNKNOW &&
             hmbl.patient.weightKg == 0 && hmbl.patient.heightCm == 0 &&
             QString(lv_textarea_get_text(patientWeightField())).isEmpty() &&
             QString(lv_textarea_get_text(patientHeightField())).isEmpty());

    /* --- 2. e os limites voltam ao padrao --- */
    navCheck("decisao 2: o cadastro novo volta os limites de alarme ao padrao de fabrica",
             memcmp(hmbl.settings.Alarms, fabrica, sizeof(fabrica)) == 0);
    hmbl.settings.Alarms[FiO2].min = 44;        /* so na RAM: o reinicio le o gravado */
    alarmStoreLoad();
    navCheck("decisao 2: e ja gravados: o reinicio no meio do cadastro nao traz de volta os do anterior",
             hmbl.settings.Alarms[FiO2].min == fabrica[FiO2].min &&
             hmbl.settings.Alarms[VO2].max == fabrica[VO2].max);

    /* O vizinho: voltar ao cadastro do MESMO exame (EnterSetup) nao apaga nada. */
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "Paciente R");
    setPatientModel("10/05/1970", 70, 172, FEMALE);
    hmbl.settings.Alarms[FiO2].min = 35;
    examFlowEnterSetup();
    navCheck("decisao 1 e 2: reabrir o cadastro do mesmo exame nao apaga o paciente nem os limites",
             QString(hmbl.patient.name) == "Paciente R" && hmbl.patient.weightKg == 70 &&
             hmbl.settings.Alarms[FiO2].min == 35);

    /* E o limite ajustado depois do cadastro vale para o exame: gravar nao o volta. */
    calFactorsMarkDone(appNowEpoch());
    drPaciente();
    sensorsSetBackend(&drBackend);
    sensorsInit();
    examFlowEnterMonitoring();
    sensorsTick(500);
    examFlowStartRecording();
    navCheck("decisao 2: o limite ajustado depois do cadastro continua valendo ao gravar",
             examFlowState() == EXAM_RECORDING && hmbl.settings.Alarms[FiO2].min == 35);

    /* --- 4. gravando, os limites a partir da monitoracao --- */
    loadCalorimeterScreen();
    settleAnims();
    const uint32_t idRec = examStoreRecordingId();
    lv_obj_send_event(calorimeterLimitsButton(), LV_EVENT_CLICKED, NULL);
    navCheck("decisao 4: gravando, 'Limites' na monitoracao abre a tela de limites",
             visiblePageIs("limites") && examFlowState() == EXAM_RECORDING);
    for(int i = 0; i < 3; i++) { sensorsTick(500); examFlowTick(10000); }
    lv_obj_send_event(calAlarmsBackButton(), LV_EVENT_CLICKED, NULL);
    navCheck("decisao 4: e o Voltar devolve a monitoracao, com o mesmo exame gravando",
             visiblePageIs("calorimetro") && examFlowState() == EXAM_RECORDING &&
             examStoreRecordingId() == idRec && idRec != 0u);

    /* --- 3. do encerrado, "Repetir exame" pergunta com o nome --- */
    const uint32_t idA = examFlowFinish();
    loadCalorimeterScreen();                    /* abrir a tela nao trava o botao (D-17) */
    navCheck("decisao 3: no exame encerrado o botao diz 'Repetir exame'",
             QString::fromUtf8(lv_label_get_text(calorimeterRecordLabel())) == "Repetir exame");
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("decisao 3: o primeiro toque so pergunta, com o nome do paciente, e nao grava",
             idA != 0u && examFlowState() == EXAM_FINISHED && r8Aberto() &&
             QString::fromUtf8(lv_label_get_text(calorimeterAbortAsk())).contains("Paciente R") &&
             r8Rotulo(calorimeterAbortDiscard()) == "Repetir exame");
    /* E A PERGUNTA FICA ABERTA com o tempo passando (18/11/2026, achado ao
     * capturar o E-M2): o temporizador da monitoracao fechava toda pergunta
     * fora de GRAVANDO, e esta so existe ENCERRADO -- sumia no tique seguinte,
     * antes de o operador ler. O caso de cima confere logo depois do toque. */
    passaTempoDaTela(1500);
    navCheck("decisao 3: a pergunta do Repetir continua aberta com o temporizador da tela rodando",
             r8Aberto() && examFlowState() == EXAM_FINISHED &&
             r8Rotulo(calorimeterAbortDiscard()) == "Repetir exame");
    lv_obj_send_event(calorimeterAbortKeep(), LV_EVENT_CLICKED, NULL);
    navCheck("decisao 3: Cancelar fecha a pergunta e o exame continua encerrado",
             !r8Aberto() && examFlowState() == EXAM_FINISHED);
    {
        /* NOME LONGO (revisao de 18/11/2026, E-M2): a pergunta quebrava em duas
         * linhas, e a segunda ficava sob a faixa ambar (y = 76 no painel). A
         * conta e nas coordenadas do pai, as mesmas do lv_obj_set_pos. */
        char guarda[sizeof(hmbl.patient.name)];
        memcpy(guarda, hmbl.patient.name, sizeof(guarda));
        snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s",
                 "Maria Aparecida dos Santos Oliveira Albuquerque");
        lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_update_layout(calorimeterAbortPanel());
        lv_obj_t * ask = calorimeterAbortAsk();
        const int32_t fundo = lv_obj_get_y(ask) + lv_obj_get_height(ask);
        navLog << QString("      decisao 3, nome longo: a pergunta vai de y %1 a %2 (faixa em 76)")
                      .arg(lv_obj_get_y(ask)).arg(fundo);
        navCheck("decisao 3: com nome longo, a pergunta fica numa linha e nao entra na faixa ambar",
                 r8Aberto() && fundo <= 76 &&
                 lv_obj_get_height(ask) == lv_font_get_line_height(&lv_font_tt_20));
        lv_obj_send_event(calorimeterAbortKeep(), LV_EVENT_CLICKED, NULL);
        memcpy(hmbl.patient.name, guarda, sizeof(guarda));
    }
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calorimeterAbortDiscard(), LV_EVENT_CLICKED, NULL);
    const uint32_t idB = examStoreRecordingId();
    navCheck("decisao 3: confirmado, grava um exame novo",
             examFlowState() == EXAM_RECORDING && idB != 0u && idB != idA);
    /* O vizinho: a pergunta de descartar a gravacao continua a dela. */
    lv_obj_send_event(calorimeterHomeButton(), LV_EVENT_CLICKED, NULL);
    navCheck("decisao 3: gravando, o abortar continua perguntando 'cancelar este exame', com 'Descartar Exame'",
             r8Aberto() &&
             QString::fromUtf8(lv_label_get_text(calorimeterAbortAsk())) == QString::fromUtf8(TXT(STR_ABORT_ASK)) &&
             r8Rotulo(calorimeterAbortDiscard()) == "Descartar Exame");
    lv_obj_send_event(calorimeterAbortKeep(), LV_EVENT_CLICKED, NULL);

    /* --- 5. o resultado diz a equacao --- */
    for(int i = 0; i < 4; i++) { sensorsTick(500); examFlowTick(10000); }
    const uint32_t idC = examFlowFinish();
    predictedSelect(PRED_MIFFLIN);
    loadCalResultsScreenFor(idC);
    const QString comMifflin = QString::fromUtf8(lv_label_get_text(calResultsPredLabel()));
    predictedSelect(PRED_HARRIS_BENEDICT);
    loadCalResultsScreenFor(idC);
    const QString comHB = QString::fromUtf8(lv_label_get_text(calResultsPredLabel()));
    navLog << QString("      decisao 5: '%1' e '%2'").arg(comMifflin, comHB);
    navCheck("decisao 5: o '% do predito' do resultado diz qual equacao usou",
             idC != 0u && comMifflin.contains(TXT(STR_PRED_PCT_RES)) && comMifflin.endsWith("(Mifflin)") &&
             comHB.endsWith("(HB)"));
    /* A linha do predito divide a altura com a composicao do RQ (x = 214):
     * a sigla mais longa, nos tres idiomas, tem de acabar antes dela. */
    {
        const auto idiomaAntes = hmbl.settings.general.idiom;
        predictedSelect(PRED_SCHOFIELD);
        QStringList largos;
        for(auto idi : {PORTUGUESE, ENGLISH, SPANISH}) {
            hmbl.settings.general.idiom = idi;
            loadCalResultsScreenFor(idC);
            lv_obj_update_layout(lv_screen_active());
            const int32_t fim = lv_obj_get_x2(calResultsPredLabel());
            const int32_t comp = lv_obj_get_x(calResultsCompLabel());
            navLog << QString("      decisao 5: '%1' vai ate x=%2; a composicao comeca em x=%3")
                          .arg(QString::fromUtf8(lv_label_get_text(calResultsPredLabel()))).arg(fim).arg(comp);
            if(fim >= comp - 4) largos << QString::fromUtf8(lv_label_get_text(calResultsPredLabel()));
        }
        hmbl.settings.general.idiom = idiomaAntes;
        i18nRetranslateAll();
        predictedSelect(PRED_HARRIS_BENEDICT);
        navCheck("decisao 5: a linha do predito com a sigla mais longa nao invade a composicao do RQ (pt, en, es)",
                 largos.isEmpty());
    }

    /* --- 6. quadro com fault nao e medida --- */
    examFlowAbort();
    alarmsInit();
    drPaciente();
    sensorsInit();
    examFlowEnterMonitoring();
    sensorsTick(500);
    const bool antesMedia = sensorsReadingCurrent() && hmbl.sensorData.VO2 == 250.0f;
    drLeitura.VO2 = 300.0f;
    drFault = true;
    sensorsTick(500);
    /* O caminho inteiro, e nao so o sensors.c: a monitoracao julga o sinal
     * (calorimeterModelTick) e o quadro seguinte acende ou nao o sinal ruim a
     * partir desse julgamento. Sem estas duas chamadas o caso passava verde
     * com o fault virando "sinal comprometido" (revisao de 18/11/2026, M1). */
    calorimeterModelTick(500);
    sensorsTick(500);
    calorimeterModelTick(500);
    alarmsTick(100);
    navCheck("decisao 6: quadro com fault nao e aplicado nem conta como medida de agora",
             antesMedia && !sensorsReadingCurrent() && hmbl.sensorData.VO2 == 250.0f);
    navCheck("decisao 6: e o alarme e o de falha do sensor, e nao o de sinal ruim",
             alarmsTechActive(ALARM_TECH_SENSOR_FAIL) && !alarmsTechActive(ALARM_TECH_SIGNAL_BAD) &&
             calorimeterSignalOk());
    drFault = false;
    sensorsTick(500);
    navCheck("decisao 6: o quadro seguinte sem fault volta a ser medida",
             sensorsReadingCurrent() && hmbl.sensorData.VO2 == 300.0f);

    /* --- 7. sem medida de agora, a tecnica vai a frente da faixa --- */
    alarmsInit();
    hmbl.settings.Alarms[FiO2].maxEnable = true;
    hmbl.settings.Alarms[FiO2].max = 15;          /* 21 % passa do maximo: alarme de FiO2 */
    sensorsTick(500);
    alarmsTick(100);
    const QString comMedida = QString::fromUtf8(alarmsTopMessage());
    const alarmPriority_t prioFiO2 = alarmsHighest();
    drLeitura.VO2 = NAN;                          /* o quadro chega, e e recusado */
    sensorsTick(500);
    alarmsTick(100);
    const QString semMedida = QString::fromUtf8(alarmsTopMessage());
    navLog << QString("      decisao 7: com medida '%1'; sem medida '%2'").arg(comMedida, semMedida);
    navCheck("decisao 7: com medida, a faixa e a do fisiologico (FiO2)",
             !comMedida.isEmpty() && comMedida != QString::fromUtf8(TXT(STR_AL_SIGNAL_BAD)));
    navCheck("decisao 7: sem medida, a faixa diz o sinal ruim, com a prioridade do alarme de FiO2 mantida",
             semMedida == QString::fromUtf8(TXT(STR_AL_SIGNAL_BAD)) && alarmsHighest() == prioFiO2 &&
             prioFiO2 != ALARM_PRIO_NONE);
    drLeitura.VO2 = 250.0f;
    drFault = true;
    sensorsTick(500);
    alarmsTick(100);
    navCheck("decisao 7: com fault, a faixa diz a falha do sensor",
             QString::fromUtf8(alarmsTopMessage()) == QString::fromUtf8(TXT(STR_AL_SENSOR_FAIL)));

    /* de volta como estava */
    examFlowAbort();
    hmbl.settings = ajustesAntes;
    hmbl.patient  = pacienteAntes;
    predictedSelect(equacaoAntes);
    settingsStoreSaveIfChanged();
    alarmStoreSaveIfChanged();
    alarmStoreInstall(NULL);
    alarmsInit();
    simSensorsSetMute(false);
    simSensorsUseLoop();
    loadCalHomeScreen();
    settleAnims();
}

static void runNavTest()
{
    qDebug().noquote() << "== teste de navegacao ==";

    /* Decisoes de 22/09/2026, conferidas ANTES de qualquer caso mexer no modo
     * ou no paciente: o simulador abre em Espontaneo, e o paciente de
     * demonstracao tem 42 anos com o predito valido. */
    navCheck("o simulador abre em modo Espontaneo",
             hmbl.monitor.testMode == MODE_SPONTANEOUS);
    navCheck("o paciente de demonstracao tem 42 anos, 170 cm e 80 kg, masculino",
             patientAgeYears() == 42 && hmbl.patient.heightCm == 170 &&
             hmbl.patient.weightKg == 80 && hmbl.patient.gender == MALE);
    {
        QByteArray pr = QString("e o predito dele e valido (%1 kcal/d)")
                            .arg(predictedREE(), 0, 'f', 0).toLatin1();
        navCheck(pr.constData(), predictedMissingFields() == 0 && predictedREE() > 1000.0f);
    }

    runArranqueRealTests();

    loadCalHomeScreen();               navExpect("inicial", "inicial");

    /* --- o cartao da tela inicial contra alarme tecnico ---
     *
     * Ate 14/08 o cartao afirmava "Equipamento pronto", com visto verde, sem
     * nunca ter consultado o sistema de alarmes. Lia so examFlowState(). O
     * defeito aparecia com qualquer condicao tecnica ativa, e ficou visivel
     * quando ALARM_TECH_LIMITS_LOST passou a poder estar ligada ja no arranque.
     *
     * Os textos sao lidos do rotulo de verdade, e nao de um enum interno: o que
     * se quer provar e que a TELA parou de afirmar aptidao que ninguem
     * conferiu. */
    examFlowAbort();                       /* em repouso, sem exame vivo */
    loadCalHomeScreen();
    navCheck("sem alarme, o cartao segue dizendo pronto",
             QString(lv_label_get_text(calHomeStateLabel())) == TXT(STR_READY));

    /* BAIXA: calibracao vencida nao impede exame. O cartao perde o visto verde
     * e NAO diz "nao pronto" — dizer seria mentira, e mentira que ensina a
     * ignorar o cartao. */
    calFactorsMarkDone(appNowEpoch() - (CAL_VALIDITY_H + 1u) * 3600u);   /* calibracao de 25 h atras: vencida */
    alarmsTick(100);
    loadCalHomeScreen();
    navCheck("alarme baixo tira o visto verde",
             QString(lv_label_get_text(calHomeStateLabel())) == TXT(STR_READY_CHECK));
    navCheck("alarme baixo NAO diz 'nao pronto'",
             QString(lv_label_get_text(calHomeStateLabel())) != TXT(STR_NOT_READY));

    /* ALTA: sem comunicacao com os sensores nao ha o que medir. */
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
    alarmsTick(100);
    loadCalHomeScreen();
    navCheck("alarme alto diz 'nao pronto'",
             QString(lv_label_get_text(calHomeStateLabel())) == TXT(STR_NOT_READY));

    /* Fisiologico NAO toca o cartao. Este e o caso que a analise pediu: um
     * minimo de VO2 habilitado com o aparelho em repouso nao pode fazer a tela
     * dizer "nao pronto" porque ninguem esta respirando nela. */
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
    calFactorsMarkDone(appNowEpoch());   /* calibrada agora: vale */
    hmbl.settings.Alarms[VO2].min = 900;
    hmbl.settings.Alarms[VO2].minEnable = true;
    alarmsTick(100);
    loadCalHomeScreen();
    navCheck("limite fisiologico em repouso nao mexe no cartao",
             QString(lv_label_get_text(calHomeStateLabel())) == TXT(STR_READY));
    resetSettings();

    /* O cartao acompanha alarme que aparece com a tela JA na frente: ate 14/08
     * o estado so era lido na entrada, e um alarme surgido depois nao mudava
     * nada ate alguem sair e voltar. */
    loadCalHomeScreen();

    /* SILENCIA OS SENSORES em vez de acender a condicao a mao.
     *
     * Ate 19/08/2026 este caso fazia alarmsSetCondition(SENSOR_FAIL, true) — e
     * SENSOR_FAIL e DERIVADO: sensors.c o reescreve a cada quadro lido, a partir
     * do campo `fault` do sensor. O laco de espera abaixo chama
     * lv_timer_handler(), que roda a tarefa dos sensores, que apagava a condicao
     * posta a mao. Se o cartao chegasse a se redesenhar antes disso, o caso
     * passava; senao, falhava — e ele falhava UMA VEZ A CADA DUAS.
     *
     * Silenciar produz a causa de verdade: sem quadros, o enlace cai e o alarme
     * sobe pelo caminho que o aparelho percorre, e FICA em pe enquanto a causa
     * durar. E o mesmo caminho da captura "nao pronto".
     *
     * Mesma licao da calibracao vencida, que virou condicao derivada no mesmo
     * dia: teste que fabrica o efeito em vez de criar a causa mede a si mesmo. */
    simSensorsSetMute(true);
    alarmsTick(100);

    /* Espera de verdade, e nao rajada de lv_timer_handler(): o tick do
     * simulador vem de QElapsedTimer, entao lv_tick_inc() nao move nada e
     * quarenta chamadas seguidas levam microssegundos. Mesmo motivo, e mesma
     * armadilha, do teste da calibracao mais abaixo.
     *
     * O teto e 8 s para um temporizador de 500 ms — folga de 16x de proposito.
     * Com 3 s este caso falhou uma vez com a maquina compilando em paralelo, e
     * caso instavel e pior que caso ausente: ensina a repetir a rodada em vez
     * de olhar. O laco sai assim que a condicao vale, entao a folga nao custa
     * tempo nenhum quando esta tudo bem. */
    {
        QElapsedTimer w; w.start();
        while(QString(lv_label_get_text(calHomeStateLabel())) != TXT(STR_NOT_READY)
              && w.elapsed() < 8000) { lv_timer_handler(); QThread::msleep(20); }
    }
    navCheck("alarme surgido com a tela aberta atualiza o cartao",
             QString(lv_label_get_text(calHomeStateLabel())) == TXT(STR_NOT_READY));

    simSensorsSetMute(false);
    alarmsTick(100);
    {
        QElapsedTimer w; w.start();
        while(QString(lv_label_get_text(calHomeStateLabel())) != TXT(STR_READY)
              && w.elapsed() < 8000) { lv_timer_handler(); QThread::msleep(20); }
    }
    navCheck("alarme resolvido devolve o visto verde",
             QString(lv_label_get_text(calHomeStateLabel())) == TXT(STR_READY));

    loadExamListScreen();              navExpect("inicial > exames", "exames");
    guiBack();                         navExpect("exames > voltar", "inicial");

    loadCalSettingsScreen();           navExpect("inicial > ajustes", "ajustes");
    guiBack();                         navExpect("ajustes > voltar", "inicial");

    loadCalSettingsScreen();
    guiShowPage(NULL); loadGeneralScreen();
                                       navExpect("ajustes > gerais", "gerais");
    lv_obj_add_flag(wd_general, LV_OBJ_FLAG_HIDDEN); guiBack();
                                       navExpect("gerais > voltar", "ajustes");
    guiBack();                         navExpect("ajustes > voltar", "inicial");

    /* Vindo da monitoracao, voltar tem de devolver a monitoracao e nao a
     * tela inicial: e o mesmo botao com destino diferente. */
    examFlowEnterMonitoring();         navExpect("inicial > monitoracao", "calorimetro");
    loadExamListScreen();              navExpect("monitoracao > exames", "exames");
    guiBack();                         navExpect("exames > voltar", "calorimetro");

    /* Exame finalizado: passa pelo RESULTADO antes da listagem.
     *
     * Este caso esperava "exames" e passou a falhar quando o resultado entrou
     * no caminho. A expectativa e que estava velha, nao o codigo: ir da
     * monitoracao direto para a listagem era justamente o defeito — o operador
     * levava o REE do ultimo segundo em vez da media de um trecho estavel.
     *
     * De la, a listagem tem de devolver a tela inicial e nao os graficos do
     * exame que acabou de encerrar. */
    examFlowEnterMonitoring();
    examFlowStartRecording();
    /* Dispara o botao de verdade: cobre o destino e, de quebra, o callback
     * estar registrado. */
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
                                       navExpect("finalizado > resultado", "resultado");
    loadExamListScreen();              navExpect("resultado > exames", "exames");
    /* Voltar da listagem devolve ao RESULTADO, e dai a inicial.
     *
     * Antes a listagem voltava direto para a inicial, porque o passo anterior
     * era a monitoracao de um exame ja encerrado — beco sem saida. Com o
     * resultado no meio isso deixou de valer: voltar para ele e util, porque e
     * onde se reajusta o intervalo de media. E ele tem saida. */
    guiBack();                         navExpect("exames > voltar > resultado", "resultado");
    guiBack();                         navExpect("resultado > voltar > inicial", "inicial");

    /* Graficos ampliados: abrem no tile pedido e o "Voltar" devolve a
     * monitoracao, nao a tela inicial. */
    examFlowEnterMonitoring();
    loadCalChartsGases();              navExpect("monitoracao > grafico", "graficos");
    guiBack();                         navExpect("grafico > voltar", "calorimetro");
    loadCalChartsMetab();              navExpect("monitoracao > grafico 2", "graficos");
    guiBack();                         navExpect("grafico 2 > voltar", "calorimetro");

    /* Segunda calibracao. O contador da cenografia era static local e nao
     * zerava: na segunda entrada ja estava no fim, o timer pausava no primeiro
     * tick e os sensores ficavam em "Aguardando" para sempre. */
    examFlowEnterCalibration();
    navCheck("1a calibracao comeca do zero", calibrationDebugStep() == 0);

    /* Com sleep de verdade, e nao chamando lv_timer_handler() em rajada: o
     * timer da calibracao tem periodo de 900 ms e so dispara quando o tempo
     * passa no relogio. Sem o sleep, quarenta chamadas seguidas levam
     * microssegundos, o timer nunca corre e calStep fica em zero — a
     * verificacao seguinte passava sozinha e nao provava nada. */
    /* Adianta o relogio de periodo em periodo, em vez de dormir 40 s.
     *
     * O limite de voltas e o dobro dos passos: se a tela precisar de mais que
     * isso, alguma coisa mudou e o caso tem de FALHAR em vez de rodar para
     * sempre. E o salto por passo sai de testFlowCalDuracaoMs(), nao de um
     * numero escrito aqui -- senao mudar a duracao quebraria o teste por um
     * motivo que nada tem a ver com o defeito que ele guarda. */
    const qint64 porPasso = (qint64)(testFlowCalDuracaoMs() / 6u) + 1;
    for(int volta = 0; volta < 12 && calibrationDebugStep() < 6; volta++) {
        s_tickSalto += porPasso;
        lv_timer_handler();
    }
    navCheck("1a calibracao progride ate o fim", calibrationDebugStep() == 6);

    examFlowEnterCalibration();
    navCheck("2a calibracao comeca do zero", calibrationDebugStep() == 0);

    /* --- alarmes (FW03) ---
     *
     * Cobre o mecanismo, que e o que a norma exige e o que existe hoje. Os
     * limiares fisiologicos vem da planilha de ERU e ainda nao existem, entao
     * nao ha o que testar deles. */
    alarmsInit();
    alarmsTick(100);
    navCheck("sem condicao, sem alarme", alarmsHighest() == ALARM_PRIO_NONE);

    /* Silenciar no silencio nao pode armar nada: daria ao operador a impressao
     * de ter blindado os proximos dois minutos. */
    alarmsSilence();
    navCheck("silenciar sem alarme nao arma", !alarmsAudioPaused());

    alarmsSetCondition(ALARM_TECH_SIGNAL_BAD, true);
    alarmsTick(100);
    navCheck("condicao media eleva prioridade", alarmsHighest() == ALARM_PRIO_MEDIUM);
    navCheck("alarme tem mensagem", alarmsTopMessage() != nullptr);

    alarmsSilence();
    navCheck("silencio arma com alarme", alarmsAudioPaused());

    /* Subir de prioridade tem de rearmar o audio: senao, silenciar um medio
     * calaria tambem o alto que surgisse nos dois minutos seguintes. */
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
    alarmsTick(100);
    navCheck("prioridade sobe para alta", alarmsHighest() == ALARM_PRIO_HIGH);
    navCheck("subida de prioridade rearma o audio", !alarmsAudioPaused());

    /* O silencio volta sozinho no tempo da norma, sem depender de o operador
     * lembrar. */
    alarmsSilence();
    /* Em numero, e nao pela macro (revisao de 01/12/2026): conferido contra
     * ALARM_SILENCE_MS, 300 s passavam verdes. A norma do RS-ALM-03 e 120 s. */
    alarmsTick(119900u);
    navCheck("RS-ALM-03: a pausa ainda vale aos 119,9 s", alarmsAudioPaused());
    alarmsTick(200u);
    navCheck("RS-ALM-03: e acaba sozinha aos 120 s", !alarmsAudioPaused());

    /* Sequencia sonora. Sem placa nao ha som, entao o que se confere e o
     * PADRAO: que pulso saiu, em que altura e com que volume. Sem estes
     * contadores o padrao seria escrito e nunca conferido. */
    hmbl.settings.general.volume = 60;
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
    audioResetStats();
    for(int i = 0; i < 40; i++) alarmsTick(100);   /* 4 s de rajada alta */
    navCheck("alta emite pulsos", audioPulseCount() > 0);
    navCheck("volume do ajuste chega no audio", audioLastVolume() == 60);
    navCheck("frequencia dentro da faixa da norma",
             audioLastFreq() >= 150 && audioLastFreq() <= 1000);

    /* AL-1: O PISO DE 10%, que e coisa diferente de "o volume configurado
     * chega ao audio".
     *
     * A IEC 60601-1-8 proibe desligar alarme por configuracao, e o slider vai a
     * zero. Quem segura e effectiveVolume(). Sem este caso, alguem "simplifica"
     * a funcao devolvendo hmbl.settings.general.volume direto, o aparelho passa
     * a poder ficar mudo por ajuste, e NADA acusa: o alarme continua piscando e
     * alarmsHighest() continua respondendo.
     *
     * 70 tiques porque a rajada alta tem 10 pulsos (2700 ms) e intervalo de
     * 4000 ms: audioResetStats() zera a sonda, nao a maquina de tom, entao um
     * laco curto podia cair inteiro dentro do intervalo e falhar por fase. */
    hmbl.settings.general.volume = 0;
    audioResetStats();
    for(int i = 0; i < 70; i++) alarmsTick(100);
    navCheck("volume zero ainda emite pulso", audioPulseCount() > 0);
    navCheck("e o piso de 10% da norma e aplicado", audioLastVolume() == 10);
    hmbl.settings.general.volume = 60;

    /* Audio pausado nao pode emitir; o alarme continua visivel. */
    alarmsSilence();
    audioResetStats();
    for(int i = 0; i < 20; i++) alarmsTick(100);
    navCheck("pausa de audio cala os pulsos", audioPulseCount() == 0);
    navCheck("pausa nao apaga o alarme", alarmsHighest() == ALARM_PRIO_HIGH);

    alarmsSetCondition(ALARM_TECH_SIGNAL_BAD, false);
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
    alarmsTick(100);
    navCheck("condicao resolvida limpa o alarme", alarmsHighest() == ALARM_PRIO_NONE);

    /* D5 (17/11/2026): a alta que sobe de uma baixa da a rajada inteira. A
     * baixa da um pulso e cala; sem zerar o contador na subida, a alta saia
     * com 9. 40 tiques = 4 s: a rajada (~2,7 s) cabe e a seguinte (4 s de
     * intervalo) nao. */
    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);
    for(int i = 0; i < 10; i++) alarmsTick(100);
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
    audioResetStats();
    for(int i = 0; i < 40; i++) alarmsTick(100);
    navCheck("D5: alta que sobe de uma baixa da os 10 pulsos da rajada",
             alarmsHighest() == ALARM_PRIO_HIGH && audioPulseCount() == 10u);
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);
    alarmsTick(100);

    /* A-M1 (revisao de 18/11/2026): a DESCIDA tambem recomeca a rajada. A alta
     * e apagada no meio da rajada, com o pulso aceso; antes, restando uma
     * baixa, o pulso ficava aceso para sempre (tom continuo num buzzer de
     * verdade), e restando uma media, a primeira rajada dela era pulada. */
    {
        auto altaNoMeio = []() {
            alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
            bool aceso = false;
            for(int i = 0; i < 30 && !aceso; i++) {
                alarmsTick(100);
                aceso = audioPulseIsOn() && audioPulseCount() >= 3u;
            }
            alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
            return aceso;
        };
        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);
        for(int i = 0; i < 10; i++) alarmsTick(100);
        audioResetStats();
        const bool meioB = altaNoMeio();
        audioResetStats();
        for(int i = 0; i < 20; i++) alarmsTick(100);
        navLog << QString("      A-M1: baixa restante: %1 pulso(s), pulso aceso no fim %2")
                      .arg(audioPulseCount()).arg(audioPulseIsOn());
        navCheck("A-M1: alta apagada no meio da rajada, restando uma baixa: um pulso, e o tom nao fica aceso",
                 meioB && alarmsHighest() == ALARM_PRIO_LOW && audioPulseCount() == 1u && !audioPulseIsOn());
        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);
        alarmsTick(100);

        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        for(int i = 0; i < 10; i++) alarmsTick(100);
        audioResetStats();
        const bool meioM = altaNoMeio();
        audioResetStats();
        for(int i = 0; i < 20; i++) alarmsTick(100);
        navLog << QString("      A-M1: media restante: %1 pulso(s) em 2 s").arg(audioPulseCount());
        navCheck("A-M1: alta apagada no meio da rajada, restando uma media: a rajada dela vem logo, com 3 pulsos",
                 meioM && alarmsHighest() == ALARM_PRIO_MEDIUM && audioPulseCount() == 3u && !audioPulseIsOn());
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
        alarmsTick(100);
    }

    /* --- os dados do simulador: o exame real em loop ---
     *
     * Os valores abaixo estao escritos A MAO, copiados do CSV, e nao lidos
     * dele: um caso que le o mesmo arquivo que confere nao confere nada.
     *
     * O que se prova: (1) o arquivo inteiro entrou; (2) cada linha chega ao
     * hmbl.sensorData pela camada de sensores de verdade; (3) uma linha dura
     * 20 quadros de 500 ms, ou seja 10 s -- nem 19, nem 21; (4) depois da
     * ultima vem a primeira, sem linha perdida nem repetida; e (5) o REE e o
     * RQ que a APLICACAO calcula a partir das entradas batem com os que a
     * planilha de origem calculou. Os substratos NAO batem, e de proposito nao
     * ha caso afirmando que batem -- ver o ESTADO de 17/09/2026. */
    {
        auto perto = [](float a, float b, float tol) { return fabsf(a - b) <= tol; };
        simSensorsSetMute(false);
        /* O arquivo, sem montar um exame: o paciente fica ligado a forca aqui,
         * e a regra de verdade (sem exame, o ar) tem o caso dela logo abaixo. */
        simLoopPacienteSempre(true);
        simSensorsUseLoop();

        /* Exame de 19-20/09/2026, desde 22/09 (era o de 106 linhas). */
        navCheck("loop: o arquivo tem as 56 linhas do exame", simLoopRowCount() == 56);

        sensorsTick(500);                                   /* quadro 1 = linha 1 */
        const auto & d = hmbl.sensorData;
        navCheck("loop: linha 1 chega inteira (VO2 340, VCO2 270, VE 11,39)",
                 perto(d.VO2, 340.0f, 0.05f) && perto(d.VCO2, 270.0f, 0.05f) &&
                 perto(d.VE, 11.39f, 0.005f));
        navCheck("loop: e as fracoes de gas (FiO2 20,93, FeO2 18,07, FeCO2 2,41)",
                 perto(d.FiO2, 20.93f, 0.005f) && perto(d.FeO2, 18.07f, 0.005f) &&
                 perto(d.FeCO2, 2.41f, 0.005f));
        /* Este arquivo nao traz FR (a coluna vem em zero): VT, que sai de
         * VE/FR, fica zero em vez de dividir por zero. */
        navCheck("loop: sem FR no arquivo, FR e VT saem zero (sem dividir por zero)",
                 d.FR == 0 && d.VT == 0);
        navCheck("loop: o REE da aplicacao bate com o da planilha (2360 kcal/d)",
                 perto(d.REE, 2360.0f, 1.0f));
        navCheck("loop: o RQ da aplicacao bate com o da planilha (0,794)",
                 perto(d.RQ, 0.794f, 0.001f));
        navCheck("loop: o enlace esta de pe", sensorsLinkUp());

        for(int i = 1; i < 20; i++) sensorsTick(500);      /* quadro 20 */
        navCheck("loop: no 20o quadro (10 s) ainda e a linha 1",
                 perto(d.VO2, 340.0f, 0.05f) && perto(d.VCO2, 270.0f, 0.05f));

        sensorsTick(500);                                   /* quadro 21 = linha 2 */
        navCheck("loop: no 21o quadro chega a linha 2 (VO2 362,5, VCO2 285)",
                 perto(d.VO2, 362.5f, 0.05f) && perto(d.VCO2, 285.0f, 0.05f));

        for(int i = 21; i < 56 * 20; i++) sensorsTick(500);    /* quadro 1120 */
        navCheck("loop: o quadro 1120 e a ultima linha (VO2 348,7, VCO2 281)",
                 perto(d.VO2, 348.7f, 0.05f) && perto(d.VCO2, 281.0f, 0.05f));

        sensorsTick(500);                                   /* quadro 1121 */
        navCheck("loop: depois da ultima vem a primeira, sem buraco",
                 perto(d.VO2, 340.0f, 0.05f) && perto(d.VCO2, 270.0f, 0.05f));
        navCheck("loop: 1121 quadros sem nenhum perdido",
                 sensorsLostCount() == 0 && sensorsLinkUp());
    }

    /* --- sem exame, o sensor le o AR (22/09/2026) ---
     *
     * Pedido: a tela inicial, com "nenhum exame em andamento", mostrava CO2 3,9
     * e fluxo 6,2 — o gas expirado do paciente do loop. Sem paciente o sensor
     * le o ar: CO2 0,03 % e fluxo de repouso 0,5 L/min. Pelo caminho de
     * verdade: o ESTADO do exame, e o rotulo da tela inicial lido do objeto. */
    {
        auto perto = [](float a, float b, float tol) { return fabsf(a - b) <= tol; };
        const auto & d = hmbl.sensorData;
        simLoopPacienteSempre(false);
        simSensorsSetMute(false);
        simSensorsUseLoop();
        examFlowInit();                                     /* nenhum exame */
        sensorsTick(500);
        navCheck("ar: sem exame, CO2 0,03 % e fluxo 0,5 L/min",
                 perto(d.FeCO2, 0.03f, 0.001f) && perto(d.VE, 0.5f, 0.001f));
        navCheck("ar: e O2 do ar, sem consumo (FeO2 = FiO2, VO2 e VCO2 zero)",
                 perto(d.FeO2, d.FiO2, 0.001f) && d.VO2 == 0.0f && d.VCO2 == 0.0f);
        /* A tarefa da monitoracao, que julga a plausibilidade, nao para depois
         * da primeira visita: roda aqui tambem, como na tela inicial de verdade. */
        for(int i = 0; i < 4; i++) { calorimeterTaskForTest(); sensorsTick(500); }
        alarmsTick(100);
        /* E o historico da monitoracao nao recebe o ar: 22 s sem exame, com a
         * tarefa rodando, e nenhum ponto novo na tendencia. */
        const uint32_t inicioSemExame = calorimeterTrendStart(CAL_TREND_VO2);
        for(int i = 0; i < 44; i++) { sensorsTick(500); calorimeterTaskForTest(); }
        navCheck("ar: sem exame, a tendencia nao anda (22 s de ar e nenhum ponto novo)",
                 calorimeterTrendStart(CAL_TREND_VO2) == inicioSemExame);
        loadCalHomeScreen();
        navCheck("ar: a tela inicial escreve 0,03 no CO2 (duas casas)",
                 QString(lv_label_get_text(calHomeMetricLabel(1))) == QLatin1String("0,03"));
        navCheck("ar: e 0,5 no fluxo",
                 QString(lv_label_get_text(calHomeMetricLabel(2))) == QLatin1String("0,5"));
        /* So os tres que a LEITURA pode acender: enlace, falha e sinal
         * implausivel. Calibracao vencida, gravacao e limites nao dependem do
         * que o sensor le, e o estado deles aqui vem de casos anteriores. */
        {
            static const char * nomes[] = { "enlace", "falha", "sinal", "calibracao",
                                            "gravacao", "limites" };
            QString ativos;
            for(int t = 0; t < ALARM_TECH_COUNT && t < 6; t++)
                if(alarmsTechActive((alarmTech_t)t)) ativos += QString(" ") + nomes[t];
            QByteArray q = QString("ar: a leitura do ar nao acende enlace, falha nem sinal implausivel (ativos:%1)")
                               .arg(ativos.isEmpty() ? QString(" nenhum") : ativos).toLatin1();
            navCheck(q.constData(), !alarmsTechActive(ALARM_TECH_SENSOR_LINK) &&
                                    !alarmsTechActive(ALARM_TECH_SENSOR_FAIL) &&
                                    !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        }
        navCheck("ar: e a tela diz Equipamento pronto",
                 QString(lv_label_get_text(calHomeStateLabel())) == QString(TXT(STR_READY)));
        examFlowEnterMonitoring();                          /* pronto: paciente ligado */
        sensorsTick(500);
        navCheck("ar: com o exame ao vivo, volta o paciente (VO2 > 0, CO2 > 1 %)",
                 d.VO2 > 30.0f && d.FeCO2 > 1.0f);
        {
            const uint32_t inicioAoVivo = calorimeterTrendStart(CAL_TREND_VO2);
            for(int i = 0; i < 44; i++) { sensorsTick(500); calorimeterTaskForTest(); }
            navCheck("ar: e com exame a tendencia anda (o controle do caso acima)",
                     calorimeterTrendStart(CAL_TREND_VO2) != inicioAoVivo);
        }

        /* O outro lado: COM exame ao vivo, ler o ar continua sendo o alarme de
         * circuito desconectado. Um exame so de ar, pelo mesmo leitor. */
        ExameCsv ar = exameCsvLer(QByteArray(
            "FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin;FiO2_pct;FeO2_pct;FeCO2_pct\n"
            "0;0.5;0;0;20.93;20.93;0.03\n0;0.5;0;0;20.93;20.93;0.03\n"), "ar.csv");
        const bool usouAr = simLoopUsar(ar);
        for(int i = 0; i < 4; i++) { sensorsTick(500); calorimeterTaskForTest(); }
        sensorsTick(500); alarmsTick(100);
        navCheck("ar: com exame ao vivo, ler o ar ACENDE sinal implausivel",
                 usouAr && alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        simLoopUsarEmbutido();
        examFlowInit();
        for(int i = 0; i < 2; i++) { calorimeterTaskForTest(); sensorsTick(500); }
        alarmsTick(100);
        navCheck("ar: e sem exame ele apaga de novo",
                 !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        loadCalHomeScreen();
    }

    /* --- exames do pendrive (so do simulador; ver exames_usb.h) ---
     *
     * O que se prova: os dois formatos sao lidos (o do loop e o que o proprio
     * aparelho exporta), arquivo ruim volta com o motivo e a LINHA em vez de
     * derrubar o simulador, trocar de exame recomeca da amostra 1 na cadencia
     * do passo DELE, a lista pega raiz e METABOLIX e nada mais, e o seletor
     * recebe o toque sem deixa-lo atravessar -- e nao troca com gravacao em
     * curso. Valores escritos a mao. */
    {
        auto perto = [](float a, float b, float tol) { return fabsf(a - b) <= tol; };
        auto escreve = [](const QString & caminho, const QByteArray & conteudo) {
            QFile f(caminho);
            if(f.open(QIODevice::WriteOnly)) f.write(conteudo);
        };
        const auto & d = hmbl.sensorData;

        /* 1. o minimo: quatro colunas, frações por Haldane. Sao as duas
         *    primeiras linhas do exame embutido, cuja planilha diz FeO2 16,63
         *    e FeCO2 4,25 na primeira. */
        ExameCsv m = exameCsvLer(QByteArray(
            "FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n11;8.32;360;350\n10;7.98;370;330\n"), "min.csv");
        navCheck("usb: CSV so com FR, VE, VO2 e VCO2 e aceito",
                 m.ok && m.linhas.size() == 2 && m.calculouFe);
        navCheck("usb: FeO2/FeCO2 por Haldane batem com a planilha (16,63 e 4,25)",
                 m.ok && perto(m.linhas[0].FeO2, 16.63f, 0.01f) &&
                 perto(m.linhas[0].FeCO2, 4.25f, 0.01f) && perto(m.linhas[0].FiO2, 20.93f, 0.001f));
        navCheck("usb: sem coluna de tempo o passo e 10 s", m.passoMs == 10000u);

        /* 2. o CSV que o aparelho exporta: bloco de cabecalho, lista de eventos
         *    com "Tempo (s)" no MEIO da linha, virgula decimal, nota com
         *    virgula, e o passo em "Intervalo (s)". */
        ExameCsv x = exameCsvLer(QByteArray(
            "Paciente;Teste\r\nModo;Espontaneo\r\nIntervalo (s);30\r\n\r\n"
            "EVENTOS MARCADOS\r\nNumero;Tempo (s);Tempo (h:mm:ss);Nota\r\n1;60;0:01:00;\r\n\r\n"
            "Tempo (s);REE (kcal/dia);RQ;VO2 (mL/min);VCO2 (mL/min);FiO2 (%);FeO2 (%);"
            "FeCO2 (%);VT (mL);VE (L/min);FR (irpm);Estavel;Marcador;Nota;Motivo\r\n"
            "0;2090;0,83;300;250;20,9;16,7;3,9;542;6,5;12;nao;;;\r\n"
            "30;2955;0,93;410;380;20,9;16,4;4,2;643;9,0;14;nao;;;\r\n"
            "60;1942;0,86;280;240;20,9;16,5;4,0;469;6,1;13;nao;sim;extubado, sem queixa;\r\n"),
            "exportado.csv");
        navCheck("usb: o CSV exportado pelo aparelho e reconhecido",
                 x.ok && x.formato == QLatin1String("exportacao") && x.linhas.size() == 3);
        navCheck("usb: o passo do exportado vem de Intervalo (s): 30 s", x.passoMs == 30000u);
        navCheck("usb: virgula decimal lida (amostra 2: VE 9,0, FeO2 16,4) e fracoes nao recalculadas",
                 x.ok && perto(x.linhas[1].VE, 9.0f, 0.001f) &&
                 perto(x.linhas[1].FeO2, 16.4f, 0.001f) && !x.calculouFe);

        /* 3. separador virgula com ponto decimal, e o passo pela MEDIANA */
        ExameCsv v = exameCsvLer(QByteArray(
            "t_s,FR_rpm,VE_Lmin,VO2_mLmin,VCO2_mLmin\n0,11,8.32,360,350\n5,10,7.98,370,330\n"
            "10,10,7.98,370,330\n60,12,8.10,365,340\n"), "virg.csv");
        navCheck("usb: separador virgula com ponto decimal", v.ok && perto(v.linhas[0].VE, 8.32f, 0.001f));
        navCheck("usb: passo pela mediana de t_s (5 s; o salto de 50 s nao estica)", v.passoMs == 5000u);

        /* 4. o que o Excel produz: BOM, CRLF, virgula decimal, colunas em outra ordem */
        ExameCsv b = exameCsvLer(QByteArray(
            "\xEF\xBB\xBF" "VCO2_mLmin;VO2_mLmin;VE_Lmin;FR_rpm\r\n350;360;8,32;11\r\n330;370;7,98;10\r\n"),
            "bom.csv");
        navCheck("usb: BOM do Excel, CRLF, virgula decimal e colunas fora de ordem",
                 b.ok && perto(b.linhas[0].VO2, 360.0f, 0.01f) &&
                 perto(b.linhas[0].VCO2, 350.0f, 0.01f) && perto(b.linhas[1].VE, 7.98f, 0.001f));

        /* 5. arquivo ruim: recusado com o motivo e a linha DO ARQUIVO */
        const QByteArray ruim("FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n11;8.32;360;350\n10;7.98;abc;330\n");
        ExameCsv r1 = exameCsvLer(ruim, "ruim.csv");
        navCheck("usb: valor invalido e recusado apontando a linha 3 e a coluna",
                 !r1.ok && r1.erro.contains(QLatin1String("linha 3")) &&
                 r1.erro.contains(QLatin1String("VO2_mLmin")) && r1.linhas.isEmpty());
        ExameCsv r2 = exameCsvLer(QByteArray("FR_rpm;VE_Lmin;VO2_mLmin\n11;8.32;360\n10;7.98;370\n"), "x.csv");
        navCheck("usb: coluna obrigatoria faltando e dita pelo nome",
                 !r2.ok && r2.erro.contains(QLatin1String("VCO2_mLmin")));
        ExameCsv r3 = exameCsvLer(QByteArray(
            "FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin;FeO2_pct\n11;8.32;360;350;16.6\n10;7.98;370;330;16.4\n"), "x.csv");
        navCheck("usb: FeO2 sem FeCO2 e recusado, em vez de misturar medido e calculado", !r3.ok);
        ExameCsv r4 = exameCsvLer(QByteArray("nome;idade;peso\nJoao;30;97\nMaria;40;60\n"), "x.csv");
        navCheck("usb: CSV de outra coisa e recusado", !r4.ok);
        ExameCsv r5 = exameCsvLer(QByteArray("FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n11;8.32;360;350\n"), "x.csv");
        navCheck("usb: uma amostra so e recusada", !r5.ok);
        ExameCsv r6 = exameCsvLer(QByteArray(
            "FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n11;0;360;350\n10;7.98;370;330\n"), "x.csv");
        navCheck("usb: VE zero sem fracoes e recusado na linha 2 (Haldane dividiria por zero)",
                 !r6.ok && r6.erro.contains(QLatin1String("linha 2")));

        /* 6. trocar a fonte */
        simSensorsSetMute(false);
        simLoopPacienteSempre(true);
        simSensorsUseLoop();
        sensorsTick(500);
        navCheck("usb: antes de trocar, o embutido", simLoopEhEmbutido() && perto(d.VO2, 340.0f, 0.05f));
        navCheck("usb: trocar recusa exame invalido e fica onde estava",
                 !simLoopUsar(r1) && simLoopEhEmbutido());
        navCheck("usb: trocar aceita o exportado",
                 simLoopUsar(x) && !simLoopEhEmbutido() && simLoopNome() == QLatin1String("exportado.csv"));
        sensorsTick(500);
        navCheck("usb: o quadro seguinte ja e a amostra 1 do novo (VO2 300, FR 12, VE 6,5)",
                 perto(d.VO2, 300.0f, 0.05f) && d.FR == 12 && perto(d.VE, 6.5f, 0.01f));
        for(int i = 1; i < 60; i++) sensorsTick(500);
        navCheck("usb: com passo de 30 s, o 60o quadro ainda e a amostra 1", perto(d.VO2, 300.0f, 0.05f));
        sensorsTick(500);
        navCheck("usb: o 61o quadro e a amostra 2 (VO2 410)", perto(d.VO2, 410.0f, 0.05f));
        navCheck("usb: trocar de exame nao conta quadro perdido nem derruba o enlace",
                 sensorsLostCount() == 0 && sensorsLinkUp());
        simLoopUsarEmbutido();
        sensorsTick(500);
        navCheck("usb: voltar ao embutido recomeca da amostra 1 dele (VO2 340)",
                 simLoopEhEmbutido() && perto(d.VO2, 340.0f, 0.05f));

        /* 7. onde procurar: raiz e METABOLIX, so .csv, sem descer mais */
        QTemporaryDir tmpLista;
        {
            QDir dl(tmpLista.path());
            dl.mkpath(QStringLiteral("metabolix"));          /* caixa trocada de proposito */
            dl.mkpath(QStringLiteral("outra/funda"));
            escreve(tmpLista.path() + "/b.csv", "x");
            escreve(tmpLista.path() + "/metabolix/a.CSV", "x");
            escreve(tmpLista.path() + "/outra/funda/c.csv", "x");
            escreve(tmpLista.path() + "/notas.txt", "x");
        }
        const QStringList lst = exameUsbListar(tmpLista.path());
        navCheck("usb: lista os CSV da raiz e da pasta METABOLIX (qualquer caixa), e so eles",
                 lst.size() == 2 && lst[0].endsWith(QLatin1String("/b.csv")) &&
                 lst[1].endsWith(QLatin1String("/a.CSV")));

        qputenv("HM_BL_USB", (tmpLista.path() + ";C:/nao/existe/mesmo").toLocal8Bit());
        const QStringList rz = exameUsbRaizes();
        qunsetenv("HM_BL_USB");
        navCheck("usb: HM_BL_USB entra como pendrive, e pasta que nao existe fica de fora",
                 rz.contains(QDir::cleanPath(tmpLista.path())) &&
                 !rz.contains(QStringLiteral("C:/nao/existe/mesmo")));

        /* 8. o seletor */
        QTemporaryDir tmpSel;
        escreve(tmpSel.path() + "/ruim.csv", ruim);
        escreve(tmpSel.path() + "/valido.csv",
                "FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n14;9.10;415;372\n13;8.80;402;360\n");

        exameUsbSeletorAbrir(tmpSel.path());
        lv_obj_update_layout(exameUsbSeletorFundo());
        navCheck("usb seletor: abre com o embutido e os dois arquivos",
                 exameUsbSeletorAberto() && exameUsbSeletorLinhas() == 3);

        lv_obj_t * lRuim = exameUsbSeletorLinha(1);      /* ordem alfabetica */
        lv_obj_t * lBom  = exameUsbSeletorLinha(2);
        navCheck("usb seletor: arquivo ruim aparece, mas sem clique",
                 lRuim && !lv_obj_has_flag(lRuim, LV_OBJ_FLAG_CLICKABLE));
        navCheck("usb seletor: arquivo bom e clicavel", lBom && lv_obj_has_flag(lBom, LV_OBJ_FLAG_CLICKABLE));

        /* Pelo caminho de verdade do toque (lv_indev_search_obj), e nao pelo
         * modelo: a linha recebe o dedo, e fora do painel quem recebe e o
         * FUNDO -- se fosse ninguem, o toque atravessaria para o botao da tela
         * de baixo. */
        if(lBom) {
            lv_area_t a;
            lv_obj_get_coords(lBom, &a);
            lv_point_t pBom = { (a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2 };
            navCheck("usb seletor: o toque no meio da linha chega nela",
                     lv_indev_search_obj(lv_layer_top(), &pBom) == lBom);
        }
        lv_point_t pFora = { 20, 240 };
        navCheck("usb seletor: o toque fora do painel fica no fundo e nao atravessa",
                 lv_indev_search_obj(lv_layer_top(), &pFora) == exameUsbSeletorFundo());

        /* Com gravacao em curso NAO troca: dois pacientes no mesmo exame. */
        examFlowEnterMonitoring();
        const bool gravando = examFlowStartRecording();
        if(lBom) lv_obj_send_event(lBom, LV_EVENT_CLICKED, NULL);
        navCheck("usb seletor: com gravacao em curso nao troca, fica aberto e diz por que",
                 gravando && exameUsbSeletorAberto() && simLoopEhEmbutido() &&
                 exameUsbSeletorMensagem() &&
                 !lv_obj_has_flag(exameUsbSeletorMensagem(), LV_OBJ_FLAG_HIDDEN));
        examFlowAbort();

        /* Sem gravacao troca -- e zera a historia da monitoracao.
         *
         * A linha e buscada DE NOVO: se o bloqueio acima falhasse, o seletor
         * teria fechado e apagado a linha, e reusar o ponteiro derrubaria a
         * bateria inteira em vez de reprovar um caso. */
        lBom = exameUsbSeletorAberto() ? exameUsbSeletorLinha(2) : nullptr;
        if(!lBom) { simLoopUsarEmbutido(); exameUsbSeletorAbrir(tmpSel.path()); lBom = exameUsbSeletorLinha(2); }
        /* Em monitoracao, e nao sem exame: desde 25/09/2026 (R-3) a historia
         * zera ao comecar a gravar, e sem exame a janela nao acumula. Antes este
         * caso contava com a historia que vazava dos exames anteriores. */
        examFlowEnterMonitoring();
        for(int i = 0; i < 10; i++) { sensorsTick(500); calorimeterTaskForTest(); }
        const bool tinhaHistoria = calorimeterVarCount() > 0;
        if(lBom) lv_obj_send_event(lBom, LV_EVENT_CLICKED, NULL);
        lBom = lRuim = nullptr;                           /* o seletor fechou: apagados */
        navCheck("usb seletor: sem gravacao, tocar troca o exame e fecha o seletor",
                 !exameUsbSeletorAberto() && !simLoopEhEmbutido() &&
                 simLoopNome() == QLatin1String("valido.csv"));
        navCheck("usb seletor: e a janela de variabilidade recomeca do zero",
                 tinhaHistoria && calorimeterVarCount() == 0);
        sensorsTick(500);
        navCheck("usb seletor: o exame escolhido e o que chega (VO2 415)", perto(d.VO2, 415.0f, 0.05f));

        /* 9. sem pendrive, o seletor abre so com o embutido: o caminho de volta */
        exameUsbSeletorAbrir(QString());
        navCheck("usb seletor: sem pendrive abre so com o embutido",
                 exameUsbSeletorAberto() && exameUsbSeletorLinhas() == 1);
        /* A linha do embutido diz a duracao DELE (25/11/2026): escrita a mao,
         * dizia "106 amostras, 17 min 40 s" de um exame com 56. A conta do
         * esperado e independente da do seletor: linhas do arquivo e passo. */
        {
            QFile fe(QStringLiteral(":/dados/simulador_loop.csv"));
            const ExameCsv emb = fe.open(QIODevice::ReadOnly)
                ? exameCsvLer(fe.readAll(), QStringLiteral("simulador_loop.csv")) : ExameCsv();
            const quint64 seg = emb.ok ? (quint64)emb.linhas.size() * emb.passoMs / 1000u : 0u;
            const QString espera = QStringLiteral("%1 amostras de 10 s, %2 min %3 s")
                                       .arg(emb.linhas.size()).arg(seg / 60u)
                                       .arg(seg % 60u, 2, 10, QLatin1Char('0'));
            bool achou = false;
            lv_obj_t * l0 = exameUsbSeletorLinha(0);
            for(uint32_t k = 0; l0 && k < lv_obj_get_child_count(l0); k++) {
                lv_obj_t * f = lv_obj_get_child(l0, (int32_t)k);
                if(lv_obj_check_type(f, &lv_label_class) &&
                   QString::fromUtf8(lv_label_get_text(f)).contains(espera)) achou = true;
            }
            navLog << QString("      embutido: %1").arg(espera);
            navCheck("usb seletor: a linha do embutido diz a duracao do arquivo embutido",
                     emb.ok && emb.passoMs == 10000u && emb.linhas.size() > 0 && achou);
        }
        if(exameUsbSeletorLinha(0)) lv_obj_send_event(exameUsbSeletorLinha(0), LV_EVENT_CLICKED, NULL);
        navCheck("usb seletor: e tocar nele volta ao embutido", !exameUsbSeletorAberto() && simLoopEhEmbutido());

        exameUsbLimpa();
        simLoopPacienteSempre(false);
        simSensorsUseLoop();
    }

    /* --- camada de sensores (FW06) ---
     *
     * Backend de mentira controlado pelo teste: e a unica forma de exercitar
     * enlace caido e falha de sensor, que sao justamente os casos que nao dao
     * para provocar com o MAG4 na bancada sem arrancar o cabo. */
    static bool  fakeDeliver = true;
    static bool  fakeFault   = false;
    static uint32_t fakeSeq  = 0;
    /* REV-35: injeta valor nao-finito num campo escolhido da leitura.
     * 0 = nenhum, 1 = VO2, 2 = VCO2, 3 = FiO2, 4 = VE. */
    static int   fakeNaoFinito = 0;

    struct Fake {
        static void init(void) {}
        static bool poll(sensorReading_t * o) {
            if(!fakeDeliver) return false;
            *o = sensorReading_t{};
            o->VO2 = 250.0f; o->VCO2 = 212.0f;
            o->FiO2 = 40.0f; o->FeO2 = 34.5f; o->FeCO2 = 4.2f;
            o->VE = 7.8f; o->VT = 480; o->FR = 16;
            switch(fakeNaoFinito) {
                case 1: o->VO2  = NAN;       break;
                case 2: o->VCO2 = NAN;       break;
                case 3: o->FiO2 = INFINITY;  break;
                case 4: o->VE   = -INFINITY; break;
                default: break;
            }
            o->seq = ++fakeSeq;
            o->fault = fakeFault;
            return true;
        }
    };
    static const sensorBackend_t fakeBackend = { Fake::init, Fake::poll, nullptr };

    sensorsSetBackend(&fakeBackend);
    sensorsInit();

    /* Antes do primeiro quadro o enlace nao pode ser dado como bom: nao ha
     * nada que sustente dizer que o sensor responde. */
    navCheck("enlace nasce caido", !sensorsLinkUp());
    /* alarmsTick e o que avalia; no aparelho ele roda a cada 100 ms por conta
     * propria, entao o teste precisa faze-lo rodar tambem. */
    alarmsTick(100);
    navCheck("enlace caido vira alarme", alarmsHighest() == ALARM_PRIO_HIGH);

    sensorsTick(100);
    alarmsTick(100);
    navCheck("primeiro quadro levanta o enlace", sensorsLinkUp());
    navCheck("enlace ok limpa o alarme", alarmsHighest() == ALARM_PRIO_NONE);

    /* RQ e REE nao vem do sensor: sao derivados aqui, para que tela, arquivo e
     * CSV concordem sobre qual REE foi medido. */
    navCheck("RQ derivado do par medido",
             hmbl.sensorData.RQ > 0.83f && hmbl.sensorData.RQ < 0.87f);
    navCheck("REE derivado por Weir",
             hmbl.sensorData.REE > 1600.0f && hmbl.sensorData.REE < 1900.0f);

    /* Quadro perdido conta, mas nao derruba: perder um entre dezenas e normal
     * em serial. O que a tela de servico mostra e a contagem subindo. */
    sensorsResetStats();
    fakeSeq += 3;                 /* buraco de 3 no sequencial */
    sensorsTick(100);
    navCheck("buraco no sequencial conta como perda", sensorsLostCount() == 3);
    navCheck("perda nao derruba o enlace", sensorsLinkUp());

    /* Silencio abaixo do limite nao alarma; alarme que dispara a toa e alarme
     * que se aprende a ignorar. */
    fakeDeliver = false;
    sensorsTick(SENSOR_TIMEOUT_MS - 200);
    navCheck("silencio curto nao derruba", sensorsLinkUp());
    sensorsTick(400);
    alarmsTick(100);
    navCheck("silencio longo derruba o enlace", !sensorsLinkUp());
    navCheck("queda vira alarme alto", alarmsHighest() == ALARM_PRIO_HIGH);

    fakeDeliver = true;
    sensorsTick(100);
    navCheck("enlace se recupera sozinho", sensorsLinkUp());

    /* Sensor dizendo que nao confia no que mediu e diferente de valor
     * implausivel: aqui e ele acusando falha propria. */
    fakeFault = true;
    sensorsTick(100);
    alarmsTick(100);
    navCheck("falha do sensor vira alarme", alarmsHighest() == ALARM_PRIO_HIGH);
    fakeFault = false;
    sensorsTick(100);
    alarmsTick(100);
    navCheck("falha resolvida limpa o alarme", alarmsHighest() == ALARM_PRIO_NONE);

    /* --- PEN-109 (03/12/2026): sequencial repetido e salto absurdo ---------
     *
     * Sensor vivo mas congelado devolve o MESMO quadro: ele nao pode renovar o
     * enlace. E um sequencial corrompido nao pode somar ~4e9 perdidos. */
    {
        sensorsResetStats();
        const uint32_t quadros0 = sensorsFrameCount();
        fakeSeq -= 1u;                       /* o proximo repete o anterior */
        sensorsTick(500);
        navCheck("PEN-109: sequencial repetido conta como repetido, nao como quadro",
                 sensorsRepeatCount() == 1u && sensorsFrameCount() == quadros0 &&
                 sensorsLostCount() == 0u && sensorsResyncCount() == 0u);
        navCheck("PEN-109: o repetido nao zera o tempo sem quadro",
                 sensorsMsSinceFrame() >= 500u);

        /* So repetidos: a validade (3 s, sem validoMs) vence e o enlace cai. */
        for(int i = 0; i < 8; i++) { fakeSeq -= 1u; sensorsTick(500); }
        alarmsTick(100);
        navCheck("PEN-109: so repetidos por mais que a validade derrubam o enlace",
                 !sensorsLinkUp() && alarmsHighest() == ALARM_PRIO_HIGH &&
                 sensorsRepeatCount() == 9u);

        sensorsTick(100);                    /* quadro novo de verdade */
        alarmsTick(100);
        navCheck("PEN-109: quadro novo depois dos repetidos levanta o enlace",
                 sensorsLinkUp() && sensorsMsSinceFrame() == 0u &&
                 alarmsHighest() == ALARM_PRIO_NONE);

        sensorsResetStats();
        fakeSeq += SENSOR_SALTO_MAX;         /* buraco de exatamente o teto */
        sensorsTick(100);
        navCheck("PEN-109: buraco igual ao teto ainda conta como perdidos",
                 sensorsLostCount() == SENSOR_SALTO_MAX && sensorsResyncCount() == 0u);

        sensorsResetStats();
        fakeSeq += SENSOR_SALTO_MAX + 1u;    /* um acima do teto */
        sensorsTick(100);
        navCheck("PEN-109: buraco acima do teto ressincroniza sem somar perdidos",
                 sensorsLostCount() == 0u && sensorsResyncCount() == 1u && sensorsLinkUp());

        fakeSeq += 0x80000000u;              /* sequencial corrompido */
        sensorsTick(100);
        fakeSeq = 4u;                        /* o sensor recomecou */
        sensorsTick(100);
        sensorsTick(100);
        navCheck("PEN-109: sequencial corrompido e recomeco nao somam perdidos",
                 sensorsLostCount() == 0u && sensorsResyncCount() == 3u &&
                 sensorsRepeatCount() == 0u && sensorsLinkUp());

        /* Revisao de 03/12/2026: o caminho do repetido saia antes de
         * reavaliar o sinal ruim. Um quadro nao finito e depois so repetidos:
         * o enlace cai e o sinal ruim tem de apagar (um alarme, uma causa). */
        fakeNaoFinito = 1;
        sensorsTick(100);
        alarmsTick(100);
        const bool ruimAntes = alarmsTechActive(ALARM_TECH_SIGNAL_BAD);
        fakeNaoFinito = 0;
        for(int i = 0; i < 8; i++) { fakeSeq -= 1u; sensorsTick(500); }
        alarmsTick(100);
        navCheck("PEN-109: so repetidos depois de um quadro nao finito: o enlace cai e o sinal ruim apaga",
                 ruimAntes && !sensorsLinkUp() &&
                 alarmsTechActive(ALARM_TECH_SENSOR_LINK) &&
                 !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        sensorsTick(100);                    /* quadro novo e bom */
        alarmsTick(100);
        navCheck("PEN-109: e o quadro bom seguinte deixa os dois apagados",
                 sensorsLinkUp() && !alarmsTechActive(ALARM_TECH_SENSOR_LINK) &&
                 !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
    }

    /* --- REV-35: leitura NAO-FINITA vinda do sensor (06/09/2026) -------------
     *
     * Este caminho tinha cobertura ZERO ate hoje, e o defeito que ele cobre nao
     * era "numero feio na tela": era ALARME QUE NAO TOCA.
     *
     * Com NaN, `v < min` e `v > max` sao AMBAS falsas. O valuesPlausible()
     * aprovava, o signalOk ficava true, o ALARM_TECH_SIGNAL_BAD nao subia, e
     * nenhum alarme fisiologico disparava -- com REE=nan indo para o exame.
     *
     * Controle negativo obrigatorio: tirar a guarda de calorimeter.c OU a de
     * sensors.c tem de deixar asserção vermelha aqui.
     */
    {
        const float vo2Bom = hmbl.sensorData.VO2;

        fakeNaoFinito = 1;                 /* VO2 = NaN */
        sensorsTick(100);
        alarmsTick(100);

        navCheck("leitura com VO2 NaN NAO e aplicada (fica o ultimo valor bom)",
                 hmbl.sensorData.VO2 == vo2Bom);
        navCheck("VO2 guardado nao virou NaN",
                 hmbl.sensorData.VO2 == hmbl.sensorData.VO2);
        navCheck("REE derivado nao virou NaN",
                 hmbl.sensorData.REE == hmbl.sensorData.REE);
        navCheck("leitura nao-finita acende o sinal ruim",
                 alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        navCheck("e o sinal ruim vira alarme audivel",
                 alarmsHighest() != ALARM_PRIO_NONE);

        fakeNaoFinito = 2;                 /* VCO2 = NaN -- contamina RQ e REE */
        sensorsTick(100); alarmsTick(100);
        navCheck("VCO2 NaN tambem e barrado",
                 alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        navCheck("RQ nao virou NaN com VCO2 ruim",
                 hmbl.sensorData.RQ == hmbl.sensorData.RQ);

        fakeNaoFinito = 3;                 /* FiO2 = +infinito */
        sensorsTick(100); alarmsTick(100);
        navCheck("FiO2 infinito e barrado",
                 alarmsTechActive(ALARM_TECH_SIGNAL_BAD));

        fakeNaoFinito = 4;                 /* VE = -infinito */
        sensorsTick(100); alarmsTick(100);
        navCheck("VE infinito negativo e barrado",
                 alarmsTechActive(ALARM_TECH_SIGNAL_BAD));

        /* E o caminho de volta: leitura boa limpa o sinal ruim. Sem isto, uma
         * guarda que travasse ligada passaria despercebida. */
        fakeNaoFinito = 0;
        sensorsTick(100); alarmsTick(100);
        navCheck("leitura boa de novo limpa o sinal ruim",
                 !alarmsTechActive(ALARM_TECH_SIGNAL_BAD));
        navCheck("e o alarme se cala", alarmsHighest() == ALARM_PRIO_NONE);
    }

    /* --- tela de servico (SW06) --- */
    loadCalSettingsScreen();
    loadCalServiceScreen();            navExpect("ajustes > servico", "servico");
    guiBack();                         navExpect("servico > voltar", "ajustes");

    /* Restaurar padrao de fabrica tem de repor os defaults, e em especial o
     * intervalo de amostragem: se ele voltasse zerado, a gravacao pararia sem
     * dizer por que — foi o motivo de resetSettings ter saido de settings.c
     * antes de aquele arquivo ser apagado. */
    hmbl.settings.general.sampleIntervalS = 99;
    hmbl.settings.general.volume = 1;
    resetSettings();
    navCheck("reset repoe o intervalo de amostragem",
             hmbl.settings.general.sampleIntervalS == DEFAULT_SAMPLE_INTERVAL_S);
    navCheck("reset repoe o volume", hmbl.settings.general.volume == DEFAULT_VOLUME);

    /* Zerar contadores nao pode esquecer onde a sequencia estava. */
    sensorsResetStats();
    navCheck("zerar contadores zera os quadros", sensorsFrameCount() == 0);

    /* --- limites de alarme (FW03) --- */
    loadCalSettingsScreen();
    loadCalAlarmsScreen();             navExpect("ajustes > limites", "limites");
    guiBack();                         navExpect("limites > voltar", "ajustes");

    /* O padrao de fabrica nao pode deixar limiar do capnografo em variavel de
     * calorimetria: DEFAULT_MAX_THRESHOLD e 120, e um maximo de 120 mL/min
     * para VO2 dispararia alarme com qualquer paciente vivo. */
    resetSettings();
    navCheck("fabrica nao habilita alarme de calorimetria",
             !hmbl.settings.Alarms[VO2].maxEnable &&
             !hmbl.settings.Alarms[REE].maxEnable);
    navCheck("fabrica deixa VO2 com maximo plausivel",
             hmbl.settings.Alarms[VO2].max > 200);
    navCheck("fabrica deixa REE com maximo plausivel",
             hmbl.settings.Alarms[REE].max > 1000);

    /* Uma fonte so para os sugeridos: a tela e o resetSettings tem de
     * concordar, senao "Carregar sugeridos" mudaria o que a fabrica pos. */
    int16_t vo2maxFabrica = hmbl.settings.Alarms[VO2].max;
    calAlarmsLoadSuggested();
    navCheck("sugeridos batem com os de fabrica",
             hmbl.settings.Alarms[VO2].max == vo2maxFabrica);
    navCheck("carregar sugeridos habilita", hmbl.settings.Alarms[VO2].maxEnable);

    /* Limite habilitado e valor fora da faixa disparam de verdade — MEDINDO.
     *
     * O examFlowEnterMonitoring() nao e enfeite: desde 14/08/2026 o alarme
     * fisiologico so e avaliado enquanto o aparelho mede alguem, e sem ele
     * este caso passaria a testar o silencio em vez do disparo. */
    examFlowEnterMonitoring();
    hmbl.settings.Alarms[VO2].min = 900;
    hmbl.settings.Alarms[VO2].minEnable = true;
    hmbl.sensorData.VO2 = 250.0f;
    alarmsTick(100);
    navCheck("valor abaixo do minimo dispara", alarmsHighest() != ALARM_PRIO_NONE);

    hmbl.settings.Alarms[VO2].min = 100;
    alarmsTick(100);
    navCheck("valor dentro da faixa nao dispara", alarmsHighest() == ALARM_PRIO_NONE);

    /* --- a guarda de estado, nos dois sentidos ---
     *
     * O caso que importa e o primeiro: limite ligado, valor fora dele, e o
     * aparelho em repouso. Antes da guarda isto disparava alarme permanente num
     * equipamento sem paciente, e era o desfecho que a persistencia dos limites
     * tornou duradouro — o interruptor passou a sobreviver ao reinicio.
     *
     * Os dois sentidos, e nao so um: guarda que cala sempre passaria no
     * primeiro caso e deixaria o aparelho mudo com paciente. */
    hmbl.settings.Alarms[VO2].min = 900;
    examFlowAbort();                 /* volta a EXAM_IDLE */
    alarmsTick(100);
    navCheck("fora do exame o limite fisiologico nao dispara",
             alarmsHighest() == ALARM_PRIO_NONE);

    examFlowEnterMonitoring();       /* EXAM_READY */
    alarmsTick(100);
    navCheck("voltando a medir, o mesmo limite volta a disparar",
             alarmsHighest() != ALARM_PRIO_NONE);

    /* --- alarmsHighestTech() ignora o fisiologico ---
     *
     * Testado AQUI, medindo, e nao pela tela inicial: no cartao a substituicao
     * por alarmsHighest() nao e observavel hoje, porque a guarda de
     * measuringPatient() ja suprime fisiologico no ramo em repouso e as duas
     * devolvem o mesmo. Medindo elas divergem, e e onde o contrato do acessor
     * pode ser fixado.
     *
     * Ainda medindo, com o minimo de VO2 violado do bloco acima. */
    navCheck("alarmsHighest ve o fisiologico", alarmsHighest() != ALARM_PRIO_NONE);
    navCheck("alarmsHighestTech ignora o fisiologico",
             alarmsHighestTech() == ALARM_PRIO_NONE);

    /* Tecnico nao depende de exame: sensor mudo e sensor mudo em repouso. */
    examFlowAbort();
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
    alarmsTick(100);
    navCheck("alarme tecnico dispara mesmo fora do exame",
             alarmsHighest() == ALARM_PRIO_HIGH);
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
    alarmsTick(100);

    resetSettings();

    /* hmbl.sensorData.VO2 fica em 250 de proposito: o teste de estado
     * estacionario, mais abaixo, enche a janela de variancia com o que estiver
     * aqui, e o CV e desvio sobre MEDIA — zerar isto o fazia dividir por zero e
     * nunca chegar a estavel. */

    /* --- painel de informacoes ---
     *
     * Dispara o botao real e nao infoEvent por fora: este rodape ja teve tres
     * botoes desenhados sem callback registrado, e so o evento de verdade
     * cobre esse modo de falha. */
    examFlowEnterMonitoring();
    navCheck("painel de info comeca escondido",
             lv_obj_has_flag(calorimeterInfoPanel(), LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(calorimeterInfoButton(), LV_EVENT_CLICKED, NULL);
    navCheck("botao Info abre o painel",
             !lv_obj_has_flag(calorimeterInfoPanel(), LV_OBJ_FLAG_HIDDEN));

    /* --- os dois botoes que a monitoracao poe na BARRA DE STATUS ---
     *
     * Eles moram FORA da pagina, num objeto que guiShowPage nunca esconde.
     * Duas coisas podem dar errado e nenhuma aparece em captura:
     *
     * 1. o dedo nao chegar neles, por algo por cima;
     * 2. eles sobreviverem a saida da tela -- um "Abortar exame" clicavel de
     *    dentro dos ajustes.
     *
     * O ponto do toque sai das COORDENADAS DO PROPRIO BOTAO e nao de um numero
     * escrito aqui: numero escrito aqui envelhece com o layout, e o que se quer
     * saber e se o centro do botao chega nele -- ou seja, se ha algo por cima.
     * O x de verdade, para a ferramenta de toque real, e outro: o alinhamento
     * na barra e relativo a AREA DE CONTEUDO, e o recuo dela empurra os dois
     * botoes 22 px adiante do que o codigo pede. Foi assim que o primeiro
     * --barra bateu 4 px ao lado e acusou defeito que nao existia. */
    {
        lv_obj_update_layout(lv_screen_active());

        lv_area_t a;
        lv_obj_get_coords(calorimeterHomeButton(), &a);
        lv_point_t pCasa = { (a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2 };
        navCheck("barra: o dedo no botao de sair chega nele",
                 lv_indev_search_obj(lv_screen_active(), &pCasa) == calorimeterHomeButton());

        lv_obj_get_coords(calorimeterInfoButton(), &a);
        lv_point_t pInfo = { (a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2 };
        navCheck("barra: o dedo no botao de info chega nele",
                 lv_indev_search_obj(lv_screen_active(), &pInfo) == calorimeterInfoButton());

        navCheck("barra: na monitoracao, a identificacao do paciente sai da barra",
                 lv_obj_has_flag(appStatusPatientLabel(), LV_OBJ_FLAG_HIDDEN));

        /* Sai da tela: os dois tem de sumir e o paciente tem de voltar. */
        loadCalHomeScreen();
        lv_obj_update_layout(lv_screen_active());
        navCheck("barra: fora da monitoracao, os dois botoes somem",
                 lv_obj_has_flag(calorimeterHomeButton(), LV_OBJ_FLAG_HIDDEN) &&
                 lv_obj_has_flag(calorimeterInfoButton(), LV_OBJ_FLAG_HIDDEN));
        navCheck("barra: fora dela, o mesmo ponto nao chega em botao nenhum",
                 lv_indev_search_obj(lv_screen_active(), &pCasa) != calorimeterHomeButton() &&
                 lv_indev_search_obj(lv_screen_active(), &pInfo) != calorimeterInfoButton());
        navCheck("barra: fora dela, a identificacao do paciente volta",
                 !lv_obj_has_flag(appStatusPatientLabel(), LV_OBJ_FLAG_HIDDEN));
        examFlowEnterMonitoring();
    }

    /* --- a vista larga (desenho 01), pelo toque no bloco REE/RQ ---
     *
     * Mesma tela, mesmos graficos, outra largura. O que pode dar errado: a
     * troca nao voltar, os dois graficos ficarem com larguras diferentes (o
     * tempo cairia em x diferentes em cima e embaixo), e — o sutil — a faixa
     * de estado, que na larga mora DENTRO do grafico de cima, engolir o toque
     * que abre o grafico ampliado. */
    {
        calorimeterSetWide(false);
        lv_obj_update_layout(lv_screen_active());
        navCheck("larga: a monitoracao abre na vista de painel",
                 !calorimeterIsWide() &&
                 !lv_obj_has_flag(calorimeterPanelColumn(), LV_OBJ_FLAG_HIDDEN));

        /* Tinta BRANCA sobre o REE, pedido do William (22/09/2026) — medida
         * no objeto. No ardosia, que e o tema da placa e do pacote, a tinta tem
         * de ser clara E passar de 4,5; no alto contraste ela e preta, de
         * proposito, e ai so o contraste vale. */
        {
            bool claraC = false, claraP = false;
            const double cC = piorTintaNaCaixa(calorimeterREECard(), &claraC);
            const double cP = piorTintaNaCaixa(calorimeterPillREE(), &claraP);
            QByteArray a = QString("REE: a tinta do cartao e da pilula le a >= 4,5:1 NA TELA "
                                   "(pior %1 e %2)").arg(cC, 0, 'f', 2).arg(cP, 0, 'f', 2)
                               .toLatin1();
            navCheck(a.constData(), cC >= 4.5 && cP >= 4.5);
            if(themeActive() == THEME_ARDOSIA)
                navCheck("REE: no ardosia a tinta do cartao e da pilula e CLARA (William)",
                         claraC && claraP);
        }

        lv_obj_send_event(calorimeterREECard(), LV_EVENT_CLICKED, NULL);
        lv_obj_update_layout(lv_screen_active());
        const int32_t wTop = lv_obj_get_width(calorimeterTopChart());
        const int32_t wBot = lv_obj_get_width(calorimeterBottomChart());
        navCheck("larga: tocar no cartao de REE recolhe a coluna da direita",
                 calorimeterIsWide() &&
                 lv_obj_has_flag(calorimeterPanelColumn(), LV_OBJ_FLAG_HIDDEN) &&
                 !lv_obj_has_flag(calorimeterPillREE(), LV_OBJ_FLAG_HIDDEN));
        navCheck("larga: os dois graficos com a MESMA largura, e passando de 700",
                 wTop == wBot && wTop > 700);

        lv_area_t a;
        lv_obj_get_coords(calorimeterPillREE(), &a);
        lv_point_t pPill = { (a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2 };
        navCheck("larga: o dedo na pilula de REE chega nela",
                 lv_indev_search_obj(lv_screen_active(), &pPill) == calorimeterPillREE());

        /* O estado e o cronometro no canto de cima do grafico: tocar ali tem
         * de chegar NO GRAFICO, que e quem abre o ampliado. */
        lv_obj_get_coords(calorimeterTopChart(), &a);
        lv_point_t pEstado = { a.x2 - 60, a.y1 + 12 };
        navCheck("larga: o toque sobre o estado, dentro do grafico, chega no grafico",
                 lv_indev_search_obj(lv_screen_active(), &pEstado) == calorimeterTopChart());

        lv_obj_send_event(calorimeterPillREE(), LV_EVENT_CLICKED, NULL);
        lv_obj_update_layout(lv_screen_active());
        navCheck("larga: tocar na pilula volta ao painel",
                 !calorimeterIsWide() &&
                 !lv_obj_has_flag(calorimeterPanelColumn(), LV_OBJ_FLAG_HIDDEN) &&
                 lv_obj_has_flag(calorimeterPillREE(), LV_OBJ_FLAG_HIDDEN));
        /* Desde 22/09/2026 o de gases fica EMBAIXO, e e ele que nao tem
         * escala a direita na vista de painel. */
        navCheck("larga: e o grafico de gases recupera a largura da escala que nao tem",
                 lv_obj_get_width(calorimeterGasChart()) >
                 lv_obj_get_width(calorimeterMetabChart()));

        /* Pedidos de 22/09/2026: RQ/EE em cima, e mais espaco para as curvas. */
        lv_area_t am, ag;
        lv_obj_get_coords(calorimeterMetabChart(), &am);
        lv_obj_get_coords(calorimeterGasChart(), &ag);
        navCheck("graficos: RQ/EE em cima e VO2/VCO2 embaixo",
                 am.y2 < ag.y1 && calorimeterTopChart() == calorimeterMetabChart());
        QByteArray alt = QString("graficos: cada um com >= 190 px de altura (%1 e %2; eram 185)")
                             .arg(lv_area_get_height(&am)).arg(lv_area_get_height(&ag)).toLatin1();
        navCheck(alt.constData(), lv_area_get_height(&am) >= 190 && lv_area_get_height(&ag) >= 190);
    }

    /* Sair e voltar nao pode deixar o painel aberto por cima das curvas. */
    loadCalHomeScreen();
    examFlowEnterMonitoring();
    navCheck("reabrir a monitoracao fecha o painel",
             lv_obj_has_flag(calorimeterInfoPanel(), LV_OBJ_FLAG_HIDDEN));

    /* --- marcador de evento ---
     *
     * O caminho inteiro, do toque ate a flag na amostra. Ate aqui nao havia
     * caso nenhum cobrindo este botao, e ele e o unico do rodape cujo efeito
     * so aparece num arquivo, minutos depois. */
    examStoreInstallSimBackend();
    examFlowEnterMonitoring();
    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    navCheck("marcar fora da gravacao nao conta",
             examFlowMarkerCount() == 0);

    navCheck("gravacao inicia", examFlowStartRecording());
    navCheck("contador zera no exame novo", examFlowMarkerCount() == 0);

    /* Sem toque, nenhuma amostra sai marcada. */
    examFlowTick(10000);
    navCheck("amostra sem toque nao vira marcador", examFlowMarkerCount() == 0);

    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    navCheck("o toque ainda nao conta sozinho", examFlowMarkerCount() == 0);
    examFlowTick(10000);
    navCheck("a proxima amostra recebe o marcador", examFlowMarkerCount() == 1);

    /* Um toque marca uma amostra, nao todas as seguintes. */
    examFlowTick(10000);
    navCheck("marcador nao vaza para a amostra seguinte", examFlowMarkerCount() == 1);

    /* --- barra do marcador na tendencia ---
     *
     * O que o operador ve. Conferir so o contador nao diz nada sobre a barra:
     * o vetor da tendencia e outro caminho, alimentado por outro relogio. */
    {
        const uint8_t * marks = calorimeterTrendMarks();
        uint32_t n = 0;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++) if(marks[i]) n++;
        /* A tendencia so empilha nos ticks da TELA; os examFlowTick acima
         * andam com o exame, nao com o grafico. Roda a tarefa de tela o
         * bastante para um ponto entrar. */
        for(int k = 0; k < 24; k++) calorimeterTaskForTest();
        const uint8_t * m2 = calorimeterTrendMarks();
        uint32_t n2 = 0;
        for(uint32_t i = 0; i < calorimeterTrendPoints(); i++) if(m2[i]) n2++;
        navCheck("o marcador vira barra na tendencia", n2 > n);
    }

    examFlowAbort();

    /* --- nota do marcador ---
     *
     * O painel e a nota, do toque ate o CSV. Cada caso olha o WIDGET quando o
     * assunto e tela e o ARQUIVO quando o assunto e o que fica gravado. */
    examFlowEnterMonitoring();
    navCheck("o painel da nota nasce fechado",
             lv_obj_has_flag(calorimeterNotePanel(), LV_OBJ_FLAG_HIDDEN));

    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    navCheck("marcar fora da gravacao nao abre o painel da nota",
             lv_obj_has_flag(calorimeterNotePanel(), LV_OBJ_FLAG_HIDDEN));

    navCheck("gravacao inicia para a nota", examFlowStartRecording());
    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    navCheck("marcar abre o painel da nota",
             !lv_obj_has_flag(calorimeterNotePanel(), LV_OBJ_FLAG_HIDDEN));
    /* Desde 21/09/2026 o teclado NAO sobe junto: o desenho do William abre o
     * painel sozinho, e o teclado vem quando se toca no campo. */
    navCheck("e abre SEM o teclado, como no desenho",
             lv_obj_has_flag(calorimeterNoteKeyboard(), LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(calorimeterNoteTextarea(), LV_EVENT_FOCUSED, NULL);
    lv_obj_update_layout(lv_screen_active());
    navCheck("tocar no campo sobe o teclado",
             !lv_obj_has_flag(calorimeterNoteKeyboard(), LV_OBJ_FLAG_HIDDEN));
    {
        /* O teclado esta DESLIZANDO: a posicao dele agora e a do meio da
         * animacao. A conta e contra onde ele TERMINA, rente ao pe da tela. */
        lv_area_t pa;
        lv_obj_get_coords(calorimeterNotePanel(), &pa);
        const int32_t topoTeclado = 480 - lv_obj_get_height(calorimeterNoteKeyboard());
        navCheck("e o painel sobe para ficar inteiro acima dele",
                 pa.y2 < topoTeclado && pa.y1 >= 44);
    }
    navCheck("o campo abre vazio, nao com a nota anterior",
             QString::fromUtf8(lv_textarea_get_text(calorimeterNoteTextarea())).isEmpty());


    /* NOTA ANTES da amostra: o texto fica pendente e so se prende quando a
     * amostra marcada e gravada. */
    lv_textarea_set_text(calorimeterNoteTextarea(), "extubacao; paciente agitado");
    navCheck("anotar antes da amostra e aceito",
             examFlowMarkerNote(lv_textarea_get_text(calorimeterNoteTextarea())));
    navCheck("antes da amostra a nota ainda nao esta no arquivo",
             examStoreNoteCount() == 0);
    examFlowTick(10000);
    navCheck("a amostra marcada leva a nota junto", examStoreNoteCount() == 1);

    /* NOTA DEPOIS da amostra: o outro caminho, que se prende ao t_s guardado. */
    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    examFlowTick(10000);
    navCheck("segundo marcador entrou", examFlowMarkerCount() == 2);
    navCheck("anotar depois da amostra tambem e aceito",
             examFlowMarkerNote("aspiracao"));
    navCheck("e a segunda nota esta no arquivo", examStoreNoteCount() == 2);

    navCheck("nota vazia e recusada", !examFlowMarkerNote(""));
    navCheck("recusar nota vazia nao cria registro", examStoreNoteCount() == 2);

    /* Marcador sem nota: existe, e a coluna dele sai vazia. */
    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
    examFlowTick(10000);
    navCheck("terceiro marcador, sem nota", examFlowMarkerCount() == 3);
    navCheck("marcador sem nota nao inventa registro", examStoreNoteCount() == 2);

    /* O painel precisa estar aberto para o caso abaixo; o marcador acima ja
     * existe, entao aqui so se reabre a nota dele. */
    lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);

    /* --- O ✓ DO TECLADO TEM DE SALVAR ---
     *
     * Reportado em uso real na placa, em 29/08/2026: "ao adicionar o nome dado
     * a Nota do evento, o botao check nao funciona". Nao funcionava mesmo — o
     * teclado da nota nao tinha manipulador de evento NENHUM, entao o ✓
     * mandava LV_EVENT_READY para o vazio.
     *
     * Os casos acima nao pegavam porque chamam examFlowMarkerNote() DIRETO,
     * pulando a interface: testam a regra, nao o caminho do dedo. Este entra
     * pelo teclado, que e por onde o operador entra. */
    lv_textarea_set_text(calorimeterNoteTextarea(), "confirmado pelo teclado");
    {
        uint16_t antes = examStoreNoteCount();
        lv_obj_send_event(calorimeterNoteKeyboard(), LV_EVENT_READY, NULL);
        /* O tique e obrigatorio: o marcador recem-criado ainda esta PENDENTE, e
         * a nota so entra no arquivo quando a amostra marcada e gravada — e o
         * mesmo caminho que o caso "antes da amostra a nota ainda nao esta no
         * arquivo" documenta acima. Sem o tique, este caso reprovaria com a
         * correcao presente, culpando o codigo certo. */
        examFlowTick(10000);
        navCheck("o check do teclado salva a nota",
                 examStoreNoteCount() == antes + 1);
    }
    navCheck("e fecha o painel depois de salvar",
             lv_obj_has_flag(calorimeterNotePanel(), LV_OBJ_FLAG_HIDDEN));

    {
        uint32_t id = examFlowFinish();
        navCheck("exame com notas fecha", id != 0);

        QString csv = "C:/dev/nav_notas.csv";
        QFile::remove(csv);
        navCheck("exportar o exame com notas",
                 examResultsExportCsv(id, csv.toLocal8Bit().constData()));
        QFile f(csv);
        navCheck("o CSV com notas foi criado", f.open(QIODevice::ReadOnly));
        QString txt = QString::fromLocal8Bit(f.readAll());
        f.close();

        navCheck("o CSV traz a lista de eventos",
                 txt.contains("EVENTOS MARCADOS"));
        navCheck("a lista tem cabecalho proprio",
                 txt.contains("Numero;Tempo (s);Tempo (h:mm:ss);Nota"));
        navCheck("a tabela de amostras ganhou a coluna Nota",
                 txt.contains("Estavel;Marcador;Nota"));
        navCheck("a primeira nota saiu no arquivo",
                 txt.contains("extubacao"));
        navCheck("a segunda nota tambem", txt.contains("aspiracao"));
        /* O ponto e virgula da nota quebraria a coluna no Excel; vira virgula
         * na gravacao. Se este caso falhar, o CSV esta deslocado. */
        navCheck("ponto e virgula da nota virou virgula",
                 txt.contains("extubacao, paciente agitado"));
        navCheck("os tres marcadores aparecem numerados",
                 txt.contains("\r\n1;") && txt.contains("\r\n2;") &&
                 txt.contains("\r\n3;"));
        QFile::remove(csv);
    }

    /* --- o exame sobrevive a interrupcao ---
     *
     * O caso que motivou a versao 2 do formato. Ate 18/08/2026 a contagem de
     * amostras so ia para o disco no fechamento: um exame interrompido ficava
     * com sampleCount = 0 e ILEGIVEL, com todas as amostras dentro dele. Num
     * exame de 40 minutos era azar; numa internacao de quatro dias e o caso
     * esperado.
     *
     * Aqui nao se fecha o exame de proposito — le-se o cabecalho DO DISCO com
     * a gravacao ainda correndo, que e exatamente o que o firmware seguinte
     * encontraria depois de faltar energia. */
    examFlowEnterMonitoring();
    navCheck("gravacao para o teste de interrupcao", examFlowStartRecording());
    {
        uint32_t id = examStoreRecordingId();
        navCheck("o exame em curso tem id", id != 0);

        /* Menos que o intervalo de flush: o cabecalho em disco AINDA diz zero,
         * e so o tamanho do arquivo sabe a verdade. */
        for(int i = 0; i < 10; i++) examFlowTick(10000);
        examHeader_t h;
        navCheck("cabecalho do exame aberto e legivel",
                 examStoreReadHeader(id, &h));
        navCheck("antes do primeiro flush, a contagem vem do tamanho",
                 h.sampleCount == 10u);

        /* Passando do flush, o cabecalho em disco tambem esta certo. */
        for(int i = 0; i < 55; i++) examFlowTick(10000);
        navCheck("depois do flush a contagem continua exata",
                 examStoreReadHeader(id, &h) && h.sampleCount == 65u);

        /* Nota vai para o disco NA HORA, e nao no fechamento. */
        lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);
        examFlowTick(10000);
        navCheck("anotar durante a gravacao", examFlowMarkerNote("teste de queda"));
        examNote_t nd;
        navCheck("a nota ja esta no disco antes de fechar",
                 examStoreNoteAt(0, &nd));
        navCheck("e o texto dela e o que foi escrito",
                 QString::fromUtf8(nd.text) == "teste de queda");
        navCheck("e o cabecalho em disco ja a conta",
                 examStoreReadHeader(id, &h) && h.noteCount == 1u);

        uint32_t fim = examFlowFinish();
        navCheck("o exame interrompido fecha normalmente", fim == id);
        navCheck("e a contagem final bate",
                 examStoreReadHeader(id, &h) && h.sampleCount == 66u);

        /* B-3 (revisao de 24/11/2026): o ENCERRADO nao se recupera pelo
         * tamanho. Um backend com vaga pre-alocada devolve tamanho maior que
         * o gravado; aqui o arquivo cresce 40 registros de lixo depois do
         * fechamento, e a contagem do cabecalho tem de continuar 66. O
         * aberto continua se recuperando (o caso "antes do primeiro flush",
         * acima). Controle: tools/controles/recupera-tamanho.py. */
        bool cresceu = false;
        {
            QFile f(examStoreSimPath(id));
            if(f.open(QIODevice::Append)) {
                const QByteArray lixo((int)(40 * sizeof(examSample_t)), '\x5A');
                cresceu = f.write(lixo) == lixo.size();
                f.close();
            }
        }
        navCheck("B-3: o exame encerrado mantem a contagem do cabecalho com o arquivo maior que o gravado",
                 cresceu && examStoreReadHeader(id, &h) && h.sampleCount == 66u);

        /* PEN-111 (03/12/2026, AUD-CORE-APP-015): o arquivo MENOR que o
         * cabecalho diz. O cabecalho conta 66 e o arquivo e cortado depois da
         * amostra 30, com meia amostra no fim: a contagem desce a 30, a
         * leitura em bloco que passa do fim devolve as que existem, e o CSV
         * sai com as 30 e dizendo que 36 se perderam. Controle:
         * tools/controles/pendencias-0312b.py. */
        const qint64 tamGrande = QFileInfo(examStoreSimPath(id)).size();
        const qint64 inicio = tamGrande - (qint64)(106 * sizeof(examSample_t));
        bool cortou = false;
        {
            QFile f(examStoreSimPath(id));
            cortou = f.resize(inicio + (qint64)(30 * sizeof(examSample_t))
                              + (qint64)(sizeof(examSample_t) / 2));
        }
        navCheck("PEN-111: arquivo cortado depois da amostra 30 conta 30, e nao 66",
                 cortou && examStoreReadHeader(id, &h) && h.sampleCount == 30u &&
                 examStoreSampleCount(id) == 30u);
        navCheck("PEN-111: e diz que 36 amostras se perderam no fim",
                 examStoreSamplesCut(id) == 36u);
        {
            static examSample_t bloco[64];
            const uint32_t got = examStoreReadSamples(id, 20u, 64u, bloco);
            navCheck("PEN-111: a leitura em bloco que passa do fim devolve as 10 que existem",
                     got == 10u);
        }
        {
            const QString csv = QDir::tempPath() + "/hmbl_pen111.csv";
            QFile::remove(csv);
            const bool exportou = examStoreExportCsv(id, csv.toLocal8Bit().constData(), NULL);
            QString txt;
            QFile f(csv);
            if(f.open(QIODevice::ReadOnly)) { txt = QString::fromUtf8(f.readAll()); f.close(); }
            QFile::remove(csv);
            navCheck("PEN-111: o CSV do exame cortado sai, com as 30 amostras e o corte dito",
                     exportou && txt.contains("\r\nAmostras;30\r\n") &&
                     txt.contains("\r\nAmostras perdidas no fim do arquivo;36\r\n"));
        }
        {
            QFile f(examStoreSimPath(id));
            cortou = f.resize(inicio);       /* so cabecalho e notas */
        }
        navCheck("PEN-111: sem nenhuma amostra no arquivo, conta 0 e perdeu as 66",
                 cortou && examStoreReadHeader(id, &h) && h.sampleCount == 0u &&
                 examStoreSamplesCut(id) == 66u);
        {
            /* Vizinho: o exame inteiro nao acusa corte nem linha no CSV. */
            uint32_t inteiro = 0u;
            {
                static examInfo_t infos[8];
                const uint32_t n = examStoreList(infos, 8u, 0u);
                for(uint32_t j = 0; j < n; j++)
                    if(infos[j].id != id && !infos[j].unreadable &&
                       examStoreSampleCount(infos[j].id) > 0u) { inteiro = infos[j].id; break; }
            }
            const QString csv = QDir::tempPath() + "/hmbl_pen111b.csv";
            QFile::remove(csv);
            const bool exportou = inteiro &&
                examStoreExportCsv(inteiro, csv.toLocal8Bit().constData(), NULL);
            QString txt;
            QFile f(csv);
            if(f.open(QIODevice::ReadOnly)) { txt = QString::fromUtf8(f.readAll()); f.close(); }
            QFile::remove(csv);
            navCheck("PEN-111: exame inteiro nao acusa corte, nem no CSV",
                     exportou && examStoreSamplesCut(inteiro) == 0u &&
                     !txt.contains("perdidas no fim"));
        }
        /* Revisao de 03/12/2026: o exame cortado a zero amostras nao fica na
         * lista para os casos seguintes da mesma rodada. */
        navCheck("PEN-111: o exame cortado e apagado ao fim do caso",
                 examStoreDelete(id) && !QFileInfo::exists(examStoreSimPath(id)));
    }

    /* --- periodos invalidos ---
     *
     * Numa internacao de dias havera aspiracao, desconexao para transporte e
     * trechos de FiO2 alta. Ate 18/08/2026 essas amostras eram CONTADAS como
     * suspeitas e somadas na media assim mesmo: o total de 24 h saia puxado por
     * elas, e o total de 24 h vira prescricao.
     *
     * O caso central e o ultimo: a media com e sem trecho invalido tem de
     * DIFERIR. Conferir so o contador de descartadas passaria verde com a soma
     * ainda incluindo tudo.
     */
    {
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
        alarmsSetCondition(ALARM_TECH_SENSOR_FAIL, false);
        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);

        float veSalvo   = hmbl.sensorData.VE;
        float fio2Salvo = hmbl.sensorData.FiO2;

        /* Medida boa: nenhum motivo. */
        navCheck("medida normal nao tem motivo de invalidez",
                 examFlowWhyInvalid() == 0u);

        /* Desconexao: o ar para de passar. */
        hmbl.sensorData.VE = 0.2f;
        navCheck("sem ventilacao vira motivo",
                 (examFlowWhyInvalid() & EXAM_WHY_NO_FLOW) != 0u);
        hmbl.sensorData.VE = veSalvo;

        /* FiO2 alta: a medida existe, a confiabilidade dela e que nao. */
        /* Em numero, e nao pela macro (revisao de 01/12/2026): com
         * FIO2_RELIABLE_MAX_PCT + 5, um teto de 65 % passava verde. O
         * RS-MED-05 diz acima de 60 %. */
        hmbl.sensorData.FiO2 = 61.0f;
        navCheck("RS-MED-05: FiO2 de 61 % vira motivo",
                 (examFlowWhyInvalid() & EXAM_WHY_FIO2_HIGH) != 0u);
        hmbl.sensorData.FiO2 = 59.0f;
        navCheck("RS-MED-05: e FiO2 de 59 % nao",
                 (examFlowWhyInvalid() & EXAM_WHY_FIO2_HIGH) == 0u);
        hmbl.sensorData.FiO2 = fio2Salvo;

        /* Sensor mudo. */
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
        navCheck("sensor mudo vira motivo",
                 (examFlowWhyInvalid() & EXAM_WHY_SENSOR) != 0u);
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);

        /* Calibracao vencida: a medida vale, a validade dela nao. */
        calFactorsMarkDone(appNowEpoch() - (CAL_VALIDITY_H + 1u) * 3600u);
        alarmsTick(100);
        navCheck("calibracao vencida vira motivo",
                 (examFlowWhyInvalid() & EXAM_WHY_CALIB) != 0u);
        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);

        /* Dois ao mesmo tempo somam, e nao se escolhem: uma desconexao durante
         * FiO2 alta e as duas coisas, e guardar so uma esconderia a outra de
         * quem for auditar o exame. */
        hmbl.sensorData.VE   = 0.2f;
        hmbl.sensorData.FiO2 = (float)FIO2_RELIABLE_MAX_PCT + 5.0f;
        {
            uint16_t why = examFlowWhyInvalid();
            navCheck("dois motivos ao mesmo tempo convivem",
                     (why & EXAM_WHY_NO_FLOW) && (why & EXAM_WHY_FIO2_HIGH));
        }
        hmbl.sensorData.VE   = veSalvo;
        hmbl.sensorData.FiO2 = fio2Salvo;

        /* --- e agora o que muda no resultado --- */
        examFlowEnterMonitoring();
        navCheck("gravacao para o teste de invalidos", examFlowStartRecording());
        {
            uint32_t id = examStoreRecordingId();

            /* 20 boas, 10 desconectadas, 20 boas. */
            for(int i = 0; i < 20; i++) examFlowTick(10000);
            hmbl.sensorData.VE = 0.2f;
            for(int i = 0; i < 10; i++) examFlowTick(10000);
            hmbl.sensorData.VE = veSalvo;
            for(int i = 0; i < 20; i++) examFlowTick(10000);

            uint32_t fim = examFlowFinish();
            navCheck("exame com trecho invalido fecha", fim == id);
            navCheck("carrega para analise", examResultsLoad(id));

            /* A janela inteira. */
            examResultsSetWindow(0, examResultsSampleCount() - 1u);
            const examAverage_t * m = examResultsAverage();
            navCheck("as invalidas foram descartadas", m->suspect == 10u);
            navCheck("e nao entraram na contagem da media",
                     m->samples == examResultsSampleCount() - 10u);
            navCheck("validas mais descartadas fecham a janela",
                     m->samples + m->suspect == examResultsSampleCount());

            /* O motivo sai no arquivo, e nao so a contagem: sem ele o numero
             * descartado nao se defende diante de quem audita. */
            QString csv = "C:/dev/nav_invalido.csv";
            QFile::remove(csv);
            navCheck("exportar exame com trecho invalido",
                     examResultsExportCsv(id, csv.toLocal8Bit().constData()));
            QFile f(csv);
            f.open(QIODevice::ReadOnly);
            QString tx = QString::fromLocal8Bit(f.readAll());
            f.close();
            navCheck("a tabela ganhou a coluna Motivo",
                     tx.contains("Estavel;Marcador;Nota;Motivo"));
            navCheck("e o motivo da desconexao esta escrito nela",
                     tx.contains("sem ventilacao"));
            QFile::remove(csv);
        }
    }

    /* --- o relogio do exame conta dias ---
     *
     * Era sempre mm:ss, e em quatro dias viraria "5760:00". As FRONTEIRAS sao o
     * que se cobra aqui: um segundo antes e um segundo depois de cada troca de
     * formato, porque erro de faixa mora exatamente ali e um caso no meio de
     * cada faixa passaria verde com os limites trocados.
     *
     * Pela funcao de formato, e nao pelo rotulo, desde 24/09/2026: o rotulo
     * passou a mostrar o tempo do EXAME, e levar um exame a quatro dias e meio
     * so para ler o cabecalho custaria 800 mil tiques. O rotulo e cobrado logo
     * abaixo, no caso do R3-05, pelo caminho de verdade.
     */
    {
        char rel[24];
        calorimeterFormatElapsed(59u, rel, sizeof(rel));
        navCheck("abaixo de um minuto sai mm:ss", strcmp(rel, "00:59") == 0);
        calorimeterFormatElapsed(3599u, rel, sizeof(rel));
        navCheck("um segundo antes da hora ainda e mm:ss", strcmp(rel, "59:59") == 0);
        calorimeterFormatElapsed(3600u, rel, sizeof(rel));
        navCheck("na hora cheia passa a h:mm:ss", strcmp(rel, "1:00:00") == 0);
        calorimeterFormatElapsed(86399u, rel, sizeof(rel));
        navCheck("um segundo antes do dia ainda e h:mm:ss", strcmp(rel, "23:59:59") == 0);
        calorimeterFormatElapsed(86400u, rel, sizeof(rel));
        navCheck("no dia cheio passa a contar dias", strcmp(rel, "1d 0:00") == 0);
        /* Quatro dias e meio: o caso que motivou a mudanca. */
        calorimeterFormatElapsed(4u * 86400u + 14u * 3600u + 35u * 60u, rel, sizeof(rel));
        navCheck("quatro dias e meio saem legiveis", strcmp(rel, "4d 14:35") == 0);
    }

    /* --- afastar SEM exame em disco (21/08/2026, segunda leva de fotos) ---
     *
     * Monitorando sem gravar nao ha arquivo: viewExamId e zero. Ate aqui, o
     * afastamento lia do arquivo de qualquer jeito e devolvia tela vazia,
     * enquanto os 10 min mostravam a curva do buffer ao vivo. Dado na tela, e a
     * tela ao lado dizendo que nao ha dado.
     *
     * MESMO SINTOMA do defeito da calibracao vencida e CAUSA DIFERENTE: la
     * todas as amostras eram invalidas, aqui nao existe amostra em disco
     * nenhuma. Corrigir aquele nao tocava neste, e e por isso que os dois tem
     * caso proprio.
     */
    {
        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);
        examFlowAbort();
        examFlowEnterMonitoring();
        navCheck("monitorando sem gravar", examFlowState() != EXAM_RECORDING);
        navCheck("e sem exame em disco", examStoreRecordingId() == 0u);

        /* Enche a tendencia pela tarefa da tela, que e quem empilha ponto. */
        for(int p = 0; p < 60; p++) calorimeterTaskForTest();
        settleAnims();

        calChartsSetSource(0);
        loadCalChartsScreen(CAL_CHART_GASES);
        navCheck("sem exame, abre no detalhe", calChartsSpanMinutes() == 10u);

        uint32_t pts = calorimeterTrendPoints();
        const int32_t * yy = calChartsGasesArray();
        uint32_t noVivo = 0;
        for(uint32_t i = 0; i < pts; i++)
            if(yy[i] != LV_CHART_POINT_NONE) noVivo++;
        navCheck("os 10 min mostram a curva ao vivo", noVivo > 0u);

        /* Afasta para 1 h: e aqui que a tela ficava em branco. */
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("afastou para uma hora", calChartsSpanMinutes() == 60u);

        yy = calChartsGasesArray();
        uint32_t noAfastado = 0;
        for(uint32_t i = 0; i < pts; i++)
            if(yy[i] != LV_CHART_POINT_NONE) noAfastado++;
        navCheck("uma hora sem arquivo ainda mostra o que existe",
                 noAfastado > 0u);

        /* E mostra MENOS pontos que os 10 min: dez minutos de medida ocupam um
         * sexto de uma janela de uma hora. Se ocupassem a largura toda, o eixo
         * estaria mentindo — foi o defeito de 19/08, e o caso guarda os dois
         * lados. */
        navCheck("e ocupa so a fracao da janela que viveu",
                 noAfastado < noVivo);

        /* Os pontos ficam a DIREITA, que e onde mora o agora. */
        uint32_t ultimo = 0;
        for(uint32_t i = 0; i < pts; i++)
            if(yy[i] != LV_CHART_POINT_NONE) ultimo = i;
        navCheck("encostados na borda direita", ultimo == pts - 1u);

        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("e segue para vinte e quatro horas",
                 calChartsSpanMinutes() == 1440u);
        yy = calChartsGasesArray();
        uint32_t no24 = 0;
        for(uint32_t i = 0; i < pts; i++)
            if(yy[i] != LV_CHART_POINT_NONE) no24++;
        navCheck("vinte e quatro horas tambem nao fica em branco", no24 > 0u);

        examFlowAbort();
    }

    /* --- os dois defeitos vistos em uso, com foto, em 21/08/2026 ---
     *
     * Os dois so aparecem com a calibracao vencida E exame correndo ao mesmo
     * tempo, que e a combinacao da foto: nenhum dos dois se manifesta em
     * qualquer tela isolada.
     */
    {
        const float veSalvo2 = hmbl.sensorData.VE;
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
        alarmsSetCondition(ALARM_TECH_SENSOR_FAIL, false);

        /* A CAUSA de verdade, e nao a condicao fabricada: o relogio passou da
         * validade. Ver a armadilha 0 do ESTADO_DO_PROJETO.md. */
        calFactorsMarkDone(appNowEpoch() - (CAL_VALIDITY_H + 1u) * 3600u);
        alarmsTick(100);
        navCheck("calibracao vencida para o cenario da foto",
                 alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));

        examFlowEnterMonitoring();
        navCheck("gravacao com calibracao vencida", examFlowStartRecording());
        uint32_t idCal = examStoreRecordingId();
        for(int i = 0; i < 240; i++) examFlowTick(10000);

        /* 1) A BARRA DE STATUS: o nome do paciente nao pode invadir a faixa de
         *    alarme. Medida em pixel, porque o defeito e de posicao e nao existe
         *    em variavel nenhuma. */
        {
            setPatientModel("07/02/1990", 80, 180, MALE);
            strcpy(hmbl.patient.name, "Paciente De Nome Bem Comprido");
            loadCalHomeScreen();
            settleAnims();

            lv_obj_t * lp = appStatusPatientLabel();
            lv_obj_t * la = appStatusAlarmLabel();
            lv_obj_update_layout(StatusBar);

            navCheck("a faixa de alarme esta visivel",
                     !lv_obj_has_flag(la, LV_OBJ_FLAG_HIDDEN));

            const int32_t fimNome    = lv_obj_get_x(lp) + lv_obj_get_width(lp);
            const int32_t inicioFaixa = lv_obj_get_x(la);
            navCheck("o nome do paciente nao invade a faixa de alarme",
                     fimNome <= inicioFaixa);
        }

        examFlowFinish();

        /* 2) OS GRAFICOS AFASTADOS: calibracao vencida marca TODAS as amostras
         *    como invalidas, e ate 21/08 isso deixava 1 h, 6 h, 24 h e "tudo"
         *    sem curva nenhuma -- enquanto os 10 min, que leem o buffer ao vivo,
         *    mostravam a curva. A medida existe; o que nao vale e a validade
         *    dela, e a faixa cinza e quem diz isso. */
        {
            calChartsSetSource(idCal);
            loadCalChartsScreen(CAL_CHART_GASES);
            navCheck("exame vencido abre no exame inteiro",
                     calChartsSpanMinutes() == 0u);

            uint32_t pts = calorimeterTrendPoints();
            const uint8_t * bad = calChartsViewBadForTest();
            uint32_t marcados = 0;
            for(uint32_t i = 0; i < pts; i++) if(bad[i]) marcados++;
            navCheck("calibracao vencida marca o trecho inteiro",
                     marcados > 0u);

            const int32_t * yy = calChartsGasesArray();
            uint32_t comPonto = 0;
            for(uint32_t i = 0; i < pts; i++)
                if(yy[i] != LV_CHART_POINT_NONE) comPonto++;
            navCheck("e mesmo assim a curva aparece", comPonto > 0u);

            /* A mesma janela, agora em 1 h: foi assim que apareceu na foto. */
            lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
            navCheck("cicla para o detalhe", calChartsSpanMinutes() == 10u);
            lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
            navCheck("e dai para uma hora", calChartsSpanMinutes() == 60u);

            yy = calChartsGasesArray();
            comPonto = 0;
            for(uint32_t i = 0; i < pts; i++)
                if(yy[i] != LV_CHART_POINT_NONE) comPonto++;
            navCheck("em uma hora tambem aparece", comPonto > 0u);
        }

        hmbl.sensorData.VE = veSalvo2;
        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);
        hmbl.patient.name[0] = 0;
    }

    /* --- validade da calibracao ---
     *
     * O alarme existia na tabela desde sempre e NINGUEM o levantava: so o
     * simulador o acionava, nas telas de demonstracao. Estes casos cobram a
     * condicao derivada â€” o relogio andando alem da validade â€” e, principalmente,
     * os dois estados em que ela NAO pode disparar.
     */
    {
        alarmsSetCondition(ALARM_TECH_SENSOR_LINK, false);
        alarmsSetCondition(ALARM_TECH_SENSOR_FAIL, false);

        /* Recem-calibrado: dentro da validade. */
        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);
        navCheck("calibracao de agora nao vence",
                 !alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));

        /* Uma hora antes do limite ainda vale â€” o limite e o limite, e nao
         * "por volta de". */
        /* Em horas escritas, e nao pela macro (revisao de 01/12/2026): com
         * CAL_VALIDITY_H - 1 e + 1, uma validade de 72 h passava verde. O
         * RS-ALM-12 diz 24 h. */
        calFactorsMarkDone(appNowEpoch() - 23u * 3600u);
        alarmsTick(100);
        navCheck("RS-ALM-12: com 23 h a calibracao ainda vale",
                 !alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));

        /* Passando da validade, levanta sozinho, sem ninguem avisar. */
        calFactorsMarkDone(appNowEpoch() - 25u * 3600u);
        alarmsTick(100);
        navCheck("RS-ALM-12: com 25 h o alarme de calibracao vencida levanta sozinho",
                 alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));

        /* E abaixa sozinho ao calibrar de novo: alarme que so some por
         * intervencao vira alarme permanente, que ensina a ignorar o painel. */
        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);
        navCheck("calibrar de novo abaixa o alarme",
                 !alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));

        /* NUNCA CALIBRADO nao e "vencida". A frase afirma que houve calibracao
         * e que ela expirou; para quem nunca calibrou ela e falsa, e alarme com
         * texto errado ensina a desconfiar do painel. Quem segura o exame nesse
         * caso e o cartao da tela inicial, nao este alarme. */
        calFactorsRestoreDefaults();
        alarmsTick(100);
        navCheck("nunca calibrado nao diz vencida",
                 !alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));

        /* SEM RELOGIO nao da para julgar idade. Sem esta guarda, um RTC nao
         * acertado (epoch zero) faria toda calibracao parecer do futuro ou
         * vencida por decadas, e o aparelho acusaria algo que nao aconteceu. */
        calFactorsMarkDone(1700000000u);
        Rtc::failing() = true;
        alarmsTick(100);
        navCheck("sem relogio valido nao acusa calibracao vencida",
                 !alarmsTechActive(ALARM_TECH_CALIB_EXPIRED));
        Rtc::failing() = false;

        calFactorsMarkDone(appNowEpoch());
        alarmsTick(100);
    }

    /* --- arrastar o grafico para ver o passado ---
     *
     * O buffer da tela guarda 60 pontos e nao volta; o historico vem do ARQUIVO
     * do exame. Por isso os casos abaixo comparam o que o grafico esta
     * desenhando com o que o arquivo tem — conferir so o contador de deslocamento
     * passaria verde com a curva parada no lugar.
     */
    examFlowEnterMonitoring();
    navCheck("gravacao para o teste de arrasto", examFlowStartRecording());
    {
        uint32_t id = examStoreRecordingId();

        /* Um exame com o dobro da janela, e um marcador bem no comeco — que so
         * pode ser visto voltando. */
        for(int i = 0; i < 130; i++) {
            if(i == 8) examFlowMarker();
            examFlowTick(10000);
        }
        uint32_t total = examStoreSampleCount(id);
        navCheck("o exame tem mais que uma janela", total > 60u);

        calChartsSetSource(id);
        loadCalChartsScreen(CAL_CHART_GASES);
        navCheck("a tela de graficos abre no agora", calChartsViewBack() == 0u);
        navCheck("e o botao de ao vivo fica escondido no agora",
                 lv_obj_has_flag(calChartsLiveButton(), LV_OBJ_FLAG_HIDDEN));

        /* Arrasta para a direita: traz o passado. Meia largura ~ meia janela. */
        lv_obj_t * ch = calChartsGasesChart();
        int32_t w = lv_obj_get_content_width(ch);
        calChartsPanForTest(w / 2);
        navCheck("arrastar para a direita volta no tempo",
                 calChartsViewBack() > 0u);
        navCheck("e o botao de ao vivo aparece",
                 !lv_obj_has_flag(calChartsLiveButton(), LV_OBJ_FLAG_HIDDEN));

        /* O QUE ESTA DESENHADO tem de ser o que o arquivo diz naquele trecho. */
        {
            uint32_t back = calChartsViewBack();
            uint32_t pts  = calorimeterTrendPoints();
            uint32_t fim  = total - back;
            uint32_t ini  = (fim > pts) ? (fim - pts) : 0u;

            examSample_t esperado;
            navCheck("le do arquivo a ultima amostra da janela",
                     examStoreReadSample(id, fim - 1u, &esperado));

            const int32_t * y = lv_chart_get_y_array(ch,
                                    lv_chart_get_series_next(ch, NULL));
            navCheck("o ultimo ponto do grafico e a amostra do arquivo",
                     y[pts - 1u] == (int32_t)esperado.VO2);
            LV_UNUSED(ini);
        }

        /* Arrastar demais para no comeco do exame, e nao em tela vazia. */
        calChartsPanForTest(w * 20);
        navCheck("o arrasto para no comeco do exame",
                 calChartsViewBack() == total - calorimeterTrendPoints());

        /* O marcador do comeco do exame aparece na janela do passado. */
        {
            const uint8_t * m = calorimeterTrendMarks();
            LV_UNUSED(m);
            uint32_t pts = calorimeterTrendPoints();
            uint32_t achou = 0;
            examSample_t sb[64];
            uint32_t n = examStoreReadSamples(id, calChartsViewBack() ?
                             (total - calChartsViewBack() - pts) : 0u, pts, sb);
            for(uint32_t i = 0; i < n; i++)
                if(sb[i].flags & EXAM_FLAG_MARKER) achou++;
            navCheck("a janela do comeco contem o marcador gravado", achou == 1u);
        }

        /* Voltar ao agora pelo botao. */
        lv_obj_send_event(calChartsLiveButton(), LV_EVENT_CLICKED, NULL);
        navCheck("o botao ao vivo devolve ao agora", calChartsViewBack() == 0u);
        navCheck("e ele mesmo some de novo",
                 lv_obj_has_flag(calChartsLiveButton(), LV_OBJ_FLAG_HIDDEN));

        /* Arrastar para a esquerda no agora nao faz nada: nao ha futuro. */
        calChartsPanForTest(-w);
        navCheck("nao ha para onde ir depois do agora",
                 calChartsViewBack() == 0u);

        examFlowFinish();
        calChartsSetSource(0);
    }

    /* --- o passo do mais/menos acompanha o exame ---
     *
     * Era sempre UMA amostra. Num exame de quatro dias sao 34.560 delas: o toque
     * movia um trigesimo-milesimo do exame e atravessa-lo pediria trinta e
     * quatro mil toques — botao que existe e nao leva a lugar nenhum.
     *
     * Os casos afirmam PROPRIEDADES e nao a formula: repetir a conta aqui faria
     * o teste concordar com o codigo por construcao, inclusive quando os dois
     * estivessem errados.
     */
    {
        /* Exame curto: uma amostra continua sendo o ajuste certo. */
        examFlowEnterMonitoring();
        navCheck("gravacao curta para o passo", examFlowStartRecording());
        for(int i = 0; i < 40; i++) examFlowTick(10000);
        uint32_t idCurto = examFlowFinish();

        loadCalResultsScreenFor(idCurto);
        {
            uint32_t antes = examResultsWindowStart();
            lv_obj_send_event(calResultsStartPlus(), LV_EVENT_CLICKED, NULL);
            navCheck("exame curto anda de uma amostra",
                     examResultsWindowStart() == antes + 1u);
        }

        /* Exame longo: o passo cresce sozinho. */
        examFlowEnterMonitoring();
        navCheck("gravacao longa para o passo", examFlowStartRecording());
        for(int i = 0; i < 3000; i++) examFlowTick(10000);
        uint32_t idLongo = examFlowFinish();

        loadCalResultsScreenFor(idLongo);
        navCheck("o exame longo tem mais de 200 amostras",
                 examResultsSampleCount() > 200u);

        /* MEDE NO MEIO, com janela larga.
         *
         * Medir sobre a janela dos "melhores 5 min" nao mede o passo: o piso da
         * janela encosta no primeiro toque e o que se observa e o encosto, nao o
         * passo. Aqui a janela tem mil amostras e o passo cabe inteiro nela. */
        examResultsSetWindow(1000u, 2000u);
        refreshResultsForTest();

        uint32_t passo;
        {
            uint32_t antes = examResultsWindowStart();
            lv_obj_send_event(calResultsStartPlus(), LV_EVENT_CLICKED, NULL);
            passo = examResultsWindowStart() - antes;

            navCheck("exame longo anda mais que uma amostra", passo > 1u);

            /* Atravessar o exame tem de caber em algumas centenas de toques —
             * e o que separa "ajuste fino" de "botao inutil". */
            navCheck("atravessar o exame cabe em ~200 toques",
                     examResultsSampleCount() / passo <= 250u);

            /* Tempo REDONDO: o operador raciocina em minutos, nao em amostras.
             * Um passo de 347 amostras atravessaria o exame igual e nao diria
             * nada a quem aperta. */
            uint32_t seg = passo * examResultsIntervalSec();
            navCheck("e o passo e um tempo redondo", (seg % 60u) == 0u);

            /* O rotulo DIZ o passo, e diz o passo DE VERDADE. */
            QString cap = QString(lv_label_get_text(calResultsStartCaption()));
            QString esperado = (seg < 60u) ? QString("(%1 ").arg(seg)
                                           : QString("(%1 ").arg(seg / 60u);
            navCheck("o rotulo do inicio mostra o passo real",
                     cap.contains(esperado));

            /* E o menos devolve exatamente. Foi este caso que reprovou a
             * primeira versao do passo, limitada a um quarto da JANELA: a
             * janela muda a cada toque, entao o passo mudava junto e apertar
             * menos depois do mais nao voltava ao lugar. O passo passou a sair
             * do EXAME, que nao muda enquanto se aperta. */
            lv_obj_send_event(calResultsStartMinus(), LV_EVENT_CLICKED, NULL);
            navCheck("e o menos devolve exatamente",
                     examResultsWindowStart() == antes);
        }

        /* O PISO DA JANELA: com passo grande e janela pequena, o toque para em
         * vez de comer a selecao. */
        examResultsSetWindow(1000u, 1000u + 4u);
        refreshResultsForTest();
        lv_obj_send_event(calResultsStartPlus(), LV_EVENT_CLICKED, NULL);
        navCheck("um toque nao colapsa a janela pequena",
                 examResultsWindowEnd() > examResultsWindowStart());
    }

    /* --- tipo de exame: pontual ou continuo ---
     *
     * A escolha nao pode ser enfeite. O que se cobra aqui e que ela CHEGUE AO
     * ARQUIVO e MUDE O QUE A TELA FAZ — um seletor que so pinta um botao teria
     * passado por qualquer caso que olhasse apenas o modelo.
     */
    {
        examFlowEnterSetup();

        /* O padrao e pontual: e o que o aparelho sempre fez, e mudar o padrao
         * calado transformaria todo exame antigo de bancada em continuo. */
        navCheck("o cadastro abre em pontual",
                 hmbl.monitor.examType == EXAM_SPOT);

        lv_obj_send_event(patientTypeContButton(), LV_EVENT_CLICKED, NULL);
        navCheck("o botao continuo muda o modelo",
                 hmbl.monitor.examType == EXAM_CONTINUOUS);
        navCheck("e o botao de continuo recebe o proprio toque",
                 whoGetsTouchAt(patientTypeContButton()) == patientTypeContButton());
        navCheck("e o de pontual tambem",
                 whoGetsTouchAt(patientTypeSpotButton()) == patientTypeSpotButton());

        lv_obj_send_event(patientTypeSpotButton(), LV_EVENT_CLICKED, NULL);
        navCheck("e volta para pontual", hmbl.monitor.examType == EXAM_SPOT);

        /* --- chega ao arquivo --- */
        hmbl.monitor.examType = EXAM_CONTINUOUS;
        examFlowEnterMonitoring();
        navCheck("gravacao para o teste de tipo", examFlowStartRecording());
        for(int i = 0; i < 40; i++) examFlowTick(10000);
        uint32_t idc = examFlowFinish();

        examHeader_t hc;
        navCheck("o tipo foi gravado no cabecalho",
                 examStoreReadHeader(idc, &hc) &&
                 hc.examType == (uint16_t)EXAM_CONTINUOUS);

        /* --- e muda o que a tela de resultado faz ---
         *
         * Pontual procura os melhores cinco minutos; continuo abre o exame
         * inteiro. Num exame de quatro dias, cinco minutos nao resumem nada — e
         * a busca ainda varreria 34.560 amostras para chegar la. */
        loadCalResultsScreenFor(idc);
        navCheck("continuo abre com o exame inteiro",
                 examResultsWindowStart() == 0u &&
                 examResultsWindowEnd() == examResultsSampleCount() - 1u);

        /* O mesmo exame gravado como pontual escolhe um trecho, e nao tudo. */
        hmbl.monitor.examType = EXAM_SPOT;
        examFlowEnterMonitoring();
        navCheck("segunda gravacao, pontual", examFlowStartRecording());
        for(int i = 0; i < 60; i++) examFlowTick(10000);
        uint32_t idp = examFlowFinish();

        loadCalResultsScreenFor(idp);
        navCheck("pontual NAO abre com tudo selecionado",
                 examResultsWindowEnd() - examResultsWindowStart()
                     < examResultsSampleCount() - 1u);

        /* --- e o CSV diz qual era --- */
        QString csv = "C:/dev/nav_tipo.csv";
        QFile::remove(csv);
        navCheck("exportar o continuo",
                 examStoreExportCsv(idc, csv.toLocal8Bit().constData(), NULL));
        QFile f(csv);
        f.open(QIODevice::ReadOnly);
        QString tt = QString::fromLocal8Bit(f.readAll());
        f.close();
        navCheck("o CSV do continuo diz Continuo",
                 tt.contains("Tipo;Continuo"));
        QFile::remove(csv);

        QFile::remove(csv);
        examStoreExportCsv(idp, csv.toLocal8Bit().constData(), NULL);
        QFile g(csv);
        g.open(QIODevice::ReadOnly);
        QString tp = QString::fromLocal8Bit(g.readAll());
        g.close();
        navCheck("e o do pontual diz Pontual", tp.contains("Tipo;Pontual"));
        QFile::remove(csv);

        hmbl.monitor.examType = EXAM_SPOT;
    }

    /* --- janela de dias: afastar a lente ---
     *
     * A janela era sempre 60 amostras — dez minutos a 10 s, que numa internacao
     * de quatro dias e 0,17 % do exame. Afastando, cada ponto passa a ser a
     * MEDIA de um grupo.
     *
     * O caso que importa e o do grupo com trecho invalido: media e nao
     * amostragem, e invalida nao entra na media mas MARCA o grupo. Um caso que
     * so contasse pontos passaria verde com a media puxada pela desconexao.
     */
    examFlowEnterMonitoring();
    navCheck("gravacao para o teste de afastamento", examFlowStartRecording());
    {
        uint32_t id = examStoreRecordingId();
        float veSalvo = hmbl.sensorData.VE;

        /* 200 amostras a 10 s = 33 min: mais que a janela de 10 min e menos
         * que a de 1 h, para os dois niveis terem o que mostrar.
         *
         * Pela tarefa da tela, e nao por examFlowTick direto (25/09/2026): o
         * detalhe de um exame em gravacao espelha o buffer ao vivo, e esse buffer
         * so enche pelo tique da monitoracao. Com examFlowTick direto ele so tinha
         * pontos porque a historia dos exames anteriores vazava (R-3). */
        for(int i = 0; i < 4000; i++) calorimeterTaskForTest();

        calChartsSetSource(id);
        loadCalChartsScreen(CAL_CHART_GASES);
        navCheck("exame em gravacao abre no detalhe",
                 calChartsSpanMinutes() == 10u);

        lv_obj_t * ch = calChartsGasesChart();
        const int32_t * y = lv_chart_get_y_array(ch,
                                lv_chart_get_series_next(ch, NULL));

        /* No detalhe, cada ponto e UMA amostra: o ultimo ponto e a ultima
         * amostra do arquivo, sem media nenhuma pelo meio. */
        {
            examSample_t s;
            navCheck("le a ultima amostra",
                     examStoreReadSample(id, examStoreSampleCount(id) - 1u, &s));
            navCheck("no detalhe o ponto e o instante",
                     y[calorimeterTrendPoints() - 1u] == (int32_t)s.VO2);
        }

        /* --- EXAME CURTO NUMA JANELA LARGA ---
         *
         * O caso que faltava, e o defeito que ele teria pego: `grupo` saia das
         * amostras EXISTENTES em vez da largura da janela, entao um exame mais
         * curto que ela era esticado para ocupar a tela inteira. Vinte minutos
         * de exame preenchiam a largura toda com o rotulo dizendo "1 h", e o
         * eixo do tempo deixava de valer o que prometia.
         *
         * Chegou por uso, nao por teste: "tinha 20 min de teste e ja estava na
         * metade, entao a escala esta errada". Estava.
         *
         * O que se cobra e a FRACAO: com o exame ocupando um terco da janela, um
         * terco dos pontos tem dado e o resto e vazio. Conferir "a curva
         * aparece" passaria verde com ela esticada. */
        {
            uint32_t antesSpan = calChartsSpanMinutes();
            while(calChartsSpanMinutes() != 60u)
                lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);

            uint32_t pts = calorimeterTrendPoints();
            uint32_t ivl = examFlowSampleIntervalMs() / 1000u;
            if(ivl == 0u) ivl = 10u;

            /* Quanto do exame cabe na janela de uma hora, em pontos. */
            uint32_t janelaAmostras = (60u * 60u) / ivl;
            uint32_t esperado = (examStoreSampleCount(id) * pts) / janelaAmostras;

            const int32_t * y = lv_chart_get_y_array(ch,
                                    lv_chart_get_series_next(ch, NULL));
            uint32_t comDado = 0;
            for(uint32_t i = 0; i < pts; i++)
                if(y[i] != LV_CHART_POINT_NONE) comDado++;

            navCheck("o exame nao ocupa a janela inteira", comDado < pts);
            /* Uma unidade de folga para o arredondamento do grupo. */
            navCheck("e ocupa a fracao da janela que de fato viveu",
                     comDado <= esperado + 1u && comDado + 1u >= esperado);

            while(calChartsSpanMinutes() != antesSpan)
                lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        }

        /* Afasta um nivel. */
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("um toque afasta para uma hora",
                 calChartsSpanMinutes() == 60u);
        navCheck("afastar volta ao agora", calChartsViewBack() == 0u);

        /* Cicla ate o fim e volta ao comeco: cinco niveis. */
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("depois seis horas", calChartsSpanMinutes() == 360u);
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("depois vinte e quatro horas", calChartsSpanMinutes() == 1440u);
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("depois o exame inteiro", calChartsSpanMinutes() == 0u);
        lv_obj_send_event(calChartsSpanButton(), LV_EVENT_CLICKED, NULL);
        navCheck("e volta ao detalhe", calChartsSpanMinutes() == 10u);

        examFlowFinish();

        /* --- a media do grupo ignora o invalido, mas o grupo fica marcado --- */
        examFlowEnterMonitoring();
        navCheck("segunda gravacao para o grupo", examFlowStartRecording());
        uint32_t id2 = examStoreRecordingId();

        /* 120 boas e 120 com o circuito aberto: em "tudo", 240 amostras em 60
         * pontos dao 4 por grupo, entao a segunda metade tem grupos inteiros
         * invalidos e nao mistos. */
        for(int i = 0; i < 120; i++) examFlowTick(10000);
        hmbl.sensorData.VE = 0.2f;
        for(int i = 0; i < 120; i++) examFlowTick(10000);
        hmbl.sensorData.VE = veSalvo;
        examFlowFinish();

        calChartsSetSource(id2);
        loadCalChartsScreen(CAL_CHART_GASES);
        navCheck("exame encerrado abre no exame inteiro",
                 calChartsSpanMinutes() == 0u);

        {
            uint32_t pts = calorimeterTrendPoints();
            const uint8_t * bad = calChartsViewBadForTest();
            uint32_t marcados = 0;
            for(uint32_t i = 0; i < pts; i++) if(bad[i]) marcados++;
            navCheck("os grupos com desconexao ficam marcados", marcados > 0u);
            navCheck("e os bons nao", marcados < pts);

            /* Grupo inteiramente invalido nao desenha ponto: media de nada e
             * zero, e zero no grafico de VO2 e afirmacao clinica falsa. */
            const int32_t * yy = lv_chart_get_y_array(ch,
                                     lv_chart_get_series_next(ch, NULL));
            navCheck("grupo sem amostra valida fica sem ponto",
                     yy[pts - 1u] == LV_CHART_POINT_NONE);
        }

        calChartsSetSource(0);
    }

    /* --- exame gravado no formato ANTIGO continua legivel ---
     *
     * A versao 2 mudou o layout do arquivo: a area de notas passou para a
     * frente e as amostras deslocaram 16 KB. Exame e registro clinico com
     * retencao, entao o que ja esta gravado tem de continuar abrindo.
     *
     * O arquivo aqui e FORJADO byte a byte no layout v1 — [cabecalho]
     * [amostras][notas] —, porque nenhum codigo do projeto grava mais assim.
     * Ler um v2 e chama-lo de teste de compatibilidade nao provaria nada. */
    {
        const uint32_t idV1 = 999001u;
        QString caminho = examStoreSimPath(idV1);
        QFile::remove(caminho);

        examHeader_t h1;
        memset(&h1, 0, sizeof(h1));
        h1.magic            = EXAM_MAGIC;
        h1.formatVersion    = 1u;
        h1.headerSize       = (uint16_t)EXAM_HEADER_BYTES_V2;
        h1.startEpoch       = 1700000000u;
        h1.sampleIntervalMs = 10000u;
        h1.sampleCount      = 3u;
        h1.noteCount        = 1u;
        strncpy(h1.patientName, "paciente v1", EXAM_NAME_LEN - 1);
        /* O CABECALHO V1 TEM 104 BYTES, com o crc nos quatro ultimos (D-20,
         * 27/10/2026): os 100 primeiros sao os campos que continuam existindo,
         * na mesma ordem. Forjar com sizeof(examHeader_t), que desde a v3 tem
         * 108, gravaria um v1 que nunca existiu. */
        uint8_t cabV1[EXAM_HEADER_BYTES_V2];
        memcpy(cabV1, &h1, EXAM_HEADER_BYTES_V2 - 4u);
        const uint32_t crcV1 = crc32(cabV1, EXAM_HEADER_BYTES_V2 - 4u);
        memcpy(cabV1 + EXAM_HEADER_BYTES_V2 - 4u, &crcV1, sizeof(crcV1));

        examSample_t sv[3];
        memset(sv, 0, sizeof(sv));
        for(int i = 0; i < 3; i++) {
            sv[i].t_s   = (uint32_t)(10 * (i + 1));
            sv[i].REE   = 1500.0f;
            sv[i].RQ    = 0.85f;
            sv[i].flags = (i == 1) ? EXAM_FLAG_MARKER : 0u;
        }
        examNote_t nv;
        memset(&nv, 0, sizeof(nv));
        nv.t_s = 20u;
        strncpy(nv.text, "nota do formato antigo", EXAM_NOTE_LEN - 1);

        QFile fv(caminho);
        navCheck("arquivo v1 forjado", fv.open(QIODevice::WriteOnly));
        fv.write((const char *)cabV1, sizeof(cabV1));
        fv.write((const char *)sv,  sizeof(sv));
        fv.write((const char *)&nv, sizeof(nv));
        fv.close();

        examHeader_t lido;
        navCheck("cabecalho v1 continua validando",
                 examStoreReadHeader(idV1, &lido));
        /* O caso que prova a GUARDA: no layout v1 o tamanho do arquivo inclui
         * as notas, entao deduzir a contagem dali daria 4 em vez de 3. A
         * recuperacao vale so para a v2, e e isto que se cobra aqui. */
        navCheck("a contagem v1 nao e inflada pelas notas",
                 lido.sampleCount == 3u);

        examSample_t sl;
        navCheck("amostra v1 sai do deslocamento antigo",
                 examStoreReadSample(idV1, 1, &sl) && sl.t_s == 20u);

        QString csv = "C:/dev/nav_v1.csv";
        QFile::remove(csv);
        navCheck("exportar exame v1",
                 examStoreExportCsv(idV1, csv.toLocal8Bit().constData(), NULL));
        QFile g(csv);
        g.open(QIODevice::ReadOnly);
        QString tv = QString::fromLocal8Bit(g.readAll());
        g.close();
        navCheck("a nota v1 sai no CSV, do lugar antigo",
                 tv.contains("nota do formato antigo"));
        navCheck("e o marcador v1 tambem", tv.contains("EVENTOS MARCADOS"));
        QFile::remove(csv);
        QFile::remove(caminho);   /* nao deixa exame forjado na lista */
    }

    /* Exame SEM marcador nenhum: o bloco continua saindo, dizendo isso. Bloco
     * ausente nao distingue "ninguem marcou" de "versao antiga do formato". */
    examFlowEnterMonitoring();
    navCheck("gravacao sem marcador inicia", examFlowStartRecording());
    examFlowTick(10000);
    examFlowTick(10000);
    {
        uint32_t id = examFlowFinish();
        QString csv = "C:/dev/nav_semnota.csv";
        QFile::remove(csv);
        examResultsExportCsv(id, csv.toLocal8Bit().constData());
        QFile f(csv);
        f.open(QIODevice::ReadOnly);
        QString txt = QString::fromLocal8Bit(f.readAll());
        f.close();
        navCheck("exame sem marcador diz que nao teve",
                 txt.contains("Nenhum evento marcado neste exame"));
        QFile::remove(csv);
    }

    examFlowAbort();

    /* --- estado estacionario ---
     *
     * O CSV de um exame real saiu com "Estavel;sim" ja na amostra do segundo
     * zero, o que e fisiologicamente impossivel: o criterio e cinco minutos
     * consecutivos com CV abaixo de 10%. */
    navCheck("janela cobre 5 min a 500 ms", calorimeterVarWindow() == 600);

    examFlowEnterMonitoring();
    navCheck("estabilidade exige a janela cheia",
             calorimeterVarCount() < calorimeterVarWindow()
                 ? !calorimeterIsSteady() : true);

    /* Enche a janela com dado estavel e confere que so entao vira estavel. */
    for(uint32_t i = 0; i < calorimeterVarWindow() + 4; i++) {
        if(calorimeterVarCount() + 1 == calorimeterVarWindow())
            navCheck("um passo antes da janela cheia ainda nao e estavel",
                     !calorimeterIsSteady());
        calorimeterTaskForTest();
    }
    navCheck("janela cheia e dado estavel viram estado estacionario",
             calorimeterIsSteady());

    /* --- barra automatica na data ---
     *
     * Digita digito a digito, pelo teclado, como o dedo faz. Escrever direto
     * no textarea com set_text pularia justamente a mascara, que roda em
     * VALUE_CHANGED — o caso passaria verde com a barra nunca aparecendo. */
    examFlowEnterSetup();
    {
        lv_obj_t * ta = patientDobField();
        lv_textarea_set_text(ta, "");
        lv_obj_send_event(ta, LV_EVENT_FOCUSED, NULL);

        const char * digitos = "07022000";
        const char * esperado[] = {"0", "07", "07/0", "07/02",
                                   "07/02/2", "07/02/20", "07/02/200",
                                   "07/02/2000"};
        bool passo = true;
        for(int i = 0; i < 8; i++) {
            lv_textarea_add_char(ta, (uint32_t)digitos[i]);
            if(QString(lv_textarea_get_text(ta)) != QString(esperado[i])) {
                passo = false;
                navLog << QString("      passo %1: esperava %2, obteve %3")
                             .arg(i).arg(esperado[i])
                             .arg(lv_textarea_get_text(ta));
            }
        }
        navCheck("a barra entra sozinha, digito a digito", passo);

        /* Nono digito nao entra: a data tem oito. */
        lv_textarea_add_char(ta, (uint32_t)'9');
        navCheck("digito alem do oitavo e descartado",
                 QString(lv_textarea_get_text(ta)) == "07/02/2000");

        /* Apagar tem de ANDAR PARA TRAS, sempre. Se a mascara devolvesse a
         * barra sozinha, "07/" viraria "07/" de novo a cada toque e o campo
         * travaria ali.
         *
         * Note o passo 4: de "07/02/2" o retrocesso tira o digito E a barra
         * que ficou solta, chegando a "07/02". E o certo — parar em "07/02/"
         * obrigaria a apertar apagar duas vezes para passar de um separador
         * que o operador nunca digitou. */
        const char * apagando[] = {"07/02/200", "07/02/20", "07/02/2",
                                   "07/02", "07/0", "07", "0", ""};
        bool volta = true;
        for(int i = 0; i < 8; i++) {
            lv_textarea_delete_char(ta);
            if(QString(lv_textarea_get_text(ta)) != QString(apagando[i])) {
                volta = false;
                navLog << QString("      apagar %1: esperava '%2', obteve '%3'")
                             .arg(i).arg(apagando[i])
                             .arg(lv_textarea_get_text(ta));
            }
        }
        navCheck("apagar anda para tras e nao trava na barra", volta);

        /* A barra digitada a mao continua valendo, e nao duplica. */
        lv_textarea_set_text(ta, "");
        const char * comBarra = "07/02/2000";
        for(int i = 0; comBarra[i]; i++)
            lv_textarea_add_char(ta, (uint32_t)comBarra[i]);
        navCheck("barra digitada a mao nao duplica",
                 QString(lv_textarea_get_text(ta)) == "07/02/2000");

        lv_obj_send_event(ta, LV_EVENT_DEFOCUSED, NULL);
    }

    /* --- a tela sobe para o teclado nao cobrir o campo ---
     *
     * O teclado ocupa a largura toda: nenhum campo escapa dele mudando de
     * coluna, so mudando de altura. Estes casos olham a GEOMETRIA depois do
     * foco, que e o que o operador ve — conferir que o campo tem foco nao diz
     * nada sobre ele estar visivel. */
    {
        lv_obj_t * pg = wd_patientSetupPage;
        const int32_t topoDoTeclado = SCR_H - 232;

        lv_obj_send_event(patientNameField(), LV_EVENT_FOCUSED, NULL);
        settleAnims();
        lv_obj_update_layout(pg);
        navCheck("campo que ja aparece nao mexe a tela",
                 lv_obj_get_scroll_y(pg) == 0);

        lv_obj_t * pesado = patientWeightField();
        lv_obj_send_event(pesado, LV_EVENT_FOCUSED, NULL);
        settleAnims();
        lv_obj_update_layout(pg);
        int32_t sc = lv_obj_get_scroll_y(pg);
        navCheck("campo coberto faz a tela subir", sc > 0);
        navCheck("e sobe o bastante para o campo aparecer inteiro",
                 lv_obj_get_y(pesado) + lv_obj_get_height(pesado) - sc
                     <= topoDoTeclado);

        /* A data era o caso que a troca de coluna NAO resolveria: ela fica a
         * meia altura e mesmo assim encosta no teclado. */
        lv_obj_t * nasc = patientDobField();
        lv_obj_send_event(nasc, LV_EVENT_FOCUSED, NULL);
        settleAnims();
        lv_obj_update_layout(pg);
        int32_t sd = lv_obj_get_scroll_y(pg);
        navCheck("a data tambem sai de baixo do teclado",
                 lv_obj_get_y(nasc) + lv_obj_get_height(nasc) - sd
                     <= topoDoTeclado);

        lv_obj_send_event(nasc, LV_EVENT_DEFOCUSED, NULL);
        settleAnims();
        lv_obj_update_layout(pg);
        navCheck("fechar o teclado devolve a tela ao topo",
                 lv_obj_get_scroll_y(pg) == 0);

        /* --- o deslize do teclado existe ---
         *
         * Sem caso, animacao e a primeira coisa que some numa limpeza e a
         * ultima que alguem percebe. Mede o ESTADO INTERMEDIARIO, que e o unico
         * que distingue "desliza" de "aparece de uma vez": logo apos o foco o
         * teclado esta deslocado para baixo, e so depois de assentar chega ao
         * lugar. */
        lv_obj_t * teclado = patientKeyboard();

        lv_obj_send_event(nasc, LV_EVENT_FOCUSED, NULL);
        navCheck("o teclado comeca o deslize abaixo do lugar",
                 lv_obj_get_style_translate_y(teclado, LV_PART_MAIN) > 0);
        navCheck("e ja esta visivel enquanto sobe",
                 !lv_obj_has_flag(teclado, LV_OBJ_FLAG_HIDDEN));
        settleAnims();
        navCheck("ao assentar, o teclado esta no lugar",
                 lv_obj_get_style_translate_y(teclado, LV_PART_MAIN) == 0);

        /* Ao fechar ele DESCE antes de sumir: esconder na hora tiraria metade
         * da tela de uma vez, que e o que se estava corrigindo. */
        lv_obj_send_event(nasc, LV_EVENT_DEFOCUSED, NULL);
        navCheck("ao fechar, o teclado ainda esta na tela descendo",
                 !lv_obj_has_flag(teclado, LV_OBJ_FLAG_HIDDEN));
        settleAnims();
        navCheck("e so some depois de descer",
                 lv_obj_has_flag(teclado, LV_OBJ_FLAG_HIDDEN));
        /* E o deslocamento volta ao normal, senao a proxima abertura nasce
         * fora do lugar por um quadro. */
        navCheck("escondido, o deslocamento volta a zero",
                 lv_obj_get_style_translate_y(teclado, LV_PART_MAIN) == 0);

        /* --- TROCAR DE CAMPO NAO PODE FECHAR O TECLADO ---
         *
         * Defeito achado em USO REAL na placa, em 29/08/2026: o teclado sumia
         * no meio da digitacao ao pular de um campo para outro, e so nao sumia
         * se o operador apertasse "check" a cada campo.
         *
         * Os casos acima nao pegavam porque testam foco e desfoco ISOLADOS. O
         * defeito so aparece na SEQUENCIA que o LVGL usa de verdade — desfoca o
         * antigo, depois foca o novo:
         *
         *   DEFOCUSED  -> guiSlideOut comeca a animacao; o HIDDEN ainda nao
         *                 foi posto, quem o poe e o fim do deslize
         *   FOCUSED    -> `if(has_flag(HIDDEN))` da FALSO, e ninguem chamava
         *                 o guiSlideIn
         *   fim da anim-> o teclado some, com o campo novo em foco
         *
         * Por isso o settleAnims() depois da troca e a parte que importa: sem
         * ele o caso passaria mesmo com o defeito. */
        lv_obj_send_event(nasc, LV_EVENT_FOCUSED, NULL);
        settleAnims();
        navCheck("antes de trocar de campo o teclado esta aberto",
                 !lv_obj_has_flag(teclado, LV_OBJ_FLAG_HIDDEN));

        lv_obj_send_event(nasc, LV_EVENT_DEFOCUSED, NULL);
        lv_obj_send_event(patientWeightField(), LV_EVENT_FOCUSED, NULL);
        settleAnims();
        navCheck("trocar de campo NAO fecha o teclado",
                 !lv_obj_has_flag(teclado, LV_OBJ_FLAG_HIDDEN));
        navCheck("e ele fica assentado, nao a meio caminho",
                 lv_obj_get_style_translate_y(teclado, LV_PART_MAIN) == 0);

        /* Fecha para nao deixar estado para o proximo caso. */
        lv_obj_send_event(patientWeightField(), LV_EVENT_DEFOCUSED, NULL);
        settleAnims();

        /* Sair COM o teclado aberto e voltar. Nunca pode reabrir o cadastro
         * pelo meio, nem com o teclado ainda por cima — enquanto ele estiver
         * la, "Continuar", "Buscar paciente" e o seletor de sexo ficam sob
         * ele e nao recebem toque. */
        lv_obj_send_event(patientWeightField(), LV_EVENT_FOCUSED, NULL);
        loadCalHomeScreen();
        examFlowEnterSetup();
        settleAnims();
        lv_obj_update_layout(pg);
        navCheck("reentrar no cadastro volta ao topo",
                 lv_obj_get_scroll_y(pg) == 0);
        navCheck("e reentrar fecha o teclado",
                 lv_obj_has_flag(patientKeyboard(), LV_OBJ_FLAG_HIDDEN));
    }

    /* --- validacao do cadastro ---
     *
     * Um CSV real saiu com Nascimento=11111, Peso=0 e Altura=0, e o exame foi
     * gravado assim. Texto invalido no arquivo e pior que campo vazio: vazio
     * diz "nao informado", invalido parece informacao. */
    examFlowEnterSetup();
    patientSetFieldsForTest("teste", "11111", 0, 0, UNKNOW);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("data invalida nao vai para o modelo",
             hmbl.patient.dateOfBirth[0] == '\0');
    navCheck("pendencia segura o primeiro toque", visiblePageIs("paciente"));

    /* Segundo toque segue: avisar nao e bloquear — peso desconhecido e comum
     * a beira do leito e a medida de VO2/VCO2 nao depende dele. */
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("segundo toque prossegue mesmo incompleto",
             !visiblePageIs("paciente"));

    /* Cadastro completo passa de primeira. */
    examFlowEnterSetup();
    patientSetFieldsForTest("thiago", "07/02/2000", 80, 180, MALE);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("data valida chega ao modelo",
             hmbl.patient.dateOfBirth[0] == '0');
    navCheck("cadastro completo passa de primeira", !visiblePageIs("paciente"));

    /* --- idiomas ---
     *
     * O seletor mudava so a propria tela de ajustes gerais: a cascata de
     * traducao era uma lista escrita a mao e nenhuma tela criada depois foi
     * acrescentada a ela. */
    hmbl.settings.general.idiom = PORTUGUESE;
    i18nRetranslateAll();
    navCheck("portugues", strcmp(TXT(STR_NEW_EXAM), "Novo exame") == 0);

    hmbl.settings.general.idiom = ENGLISH;
    i18nRetranslateAll();
    navCheck("ingles muda o texto", strcmp(TXT(STR_NEW_EXAM), "New exam") == 0);

    hmbl.settings.general.idiom = SPANISH;
    i18nRetranslateAll();
    navCheck("espanhol muda o texto", strcmp(TXT(STR_NEW_EXAM), "Nuevo examen") == 0);

    /* Coluna vazia vira rotulo invisivel, que parece defeito de desenho em vez
     * de traducao faltando. */
    {
        int vazias = 0;
        for(int lang = 0; lang < __NUM_LANG__; lang++) {
            hmbl.settings.general.idiom = (systemLang_t)lang;
            for(int id = 0; id < STR_COUNT; id++) {
                if(id == STR_YES_NO_PLACEHOLDER) continue;
                const char * t = TXT((strId_t)id);
                if(!t || !t[0]) vazias++;
            }
        }
        navCheck("nenhuma entrada da tabela esta vazia", vazias == 0);
    }

    hmbl.settings.general.idiom = PORTUGUESE;
    i18nRetranslateAll();

    /* --- voltar do cadastro para a inicial ---
     *
     * A tela nao tinha saida: entrando pelo "Novo exame" so se saia
     * continuando. */
    examFlowEnterSetup();
    navCheck("cadastro esta aberto", visiblePageIs("paciente"));
    lv_obj_send_event(patientBackButton(), LV_EVENT_CLICKED, NULL);
    navCheck("voltar do cadastro vai para a inicial", visiblePageIs("inicial"));
    navCheck("voltar do cadastro solta o estado EXAM_SETUP",
             examFlowState() != EXAM_SETUP);

    /* e voltar nao pode descartar exame em gravacao */
    examFlowEnterMonitoring();
    examFlowStartRecording();
    navCheck("gravando antes do teste", examFlowState() == EXAM_RECORDING);
    lv_obj_send_event(patientBackButton(), LV_EVENT_CLICKED, NULL);
    navCheck("voltar do cadastro nao aborta exame em gravacao",
             examFlowState() == EXAM_RECORDING);
    examFlowAbort();

    /* --- voltar da calibracao para o cadastro ---
     *
     * O "Voltar" da calibracao carregava so a tela e deixava o estado em
     * EXAM_CALIBRATING. O "Continuar" seguinte caia na guarda de
     * examFlowSetupDone e desistia em silencio: o operador ficava preso no
     * cadastro apertando um botao que nao fazia nada. */
    examFlowEnterSetup();
    patientSetFieldsForTest("teste", "07/02/2000", 80, 180, MALE);
    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("cadastro leva a calibracao", visiblePageIs("calibracao"));

    lv_obj_send_event(calibrationBackButton(), LV_EVENT_CLICKED, NULL);
    navCheck("voltar devolve ao cadastro", visiblePageIs("paciente"));

    lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
    navCheck("continuar volta a funcionar depois de voltar",
             visiblePageIs("calibracao"));

    /* --- falha de armazenamento: os tres retornos que ninguem lia ---
     *
     * Cada caso aqui foi visto falhar antes de a correcao existir. Teste que
     * nunca se viu falhar nao e evidencia de nada. */
    examFlowAbort();
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    examFlowEnterMonitoring();

    examStoreSimFailWrites(true);

    /* 1. nem comeca: o botao nao pode ficar mudo */
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("gravacao que falha nao entra em RECORDING",
             examFlowState() != EXAM_RECORDING);
    navCheck("gravacao que falha avisa na tela",
             QString(lv_label_get_text(calorimeterHeaderMsg())) == QString(TXT(STR_REC_FAIL)));
    alarmsTick(100);
    navCheck("gravacao que falha levanta alarme tecnico",
             alarmsHighest() != ALARM_PRIO_NONE);

    /* 2. amostra perdida no meio do exame */
    examStoreSimFailWrites(false);
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("gravacao comeca quando a memoria aceita",
             examFlowState() == EXAM_RECORDING);
    alarmsTick(100);
    navCheck("sem falha, sem alarme de memoria", alarmsHighest() == ALARM_PRIO_NONE);

    examStoreSimFailWrites(true);
    examFlowTick(20000);      /* forca duas amostras */
    alarmsTick(100);
    navCheck("amostra perdida levanta alarme tecnico",
             alarmsHighest() != ALARM_PRIO_NONE);

    /* 3. salvar que falha nao pode navegar como se tivesse salvo
     *
     * Um segundo depois de comecar: o botao ignora o toque no primeiro segundo
     * depois de trocar de funcao (decisao D-17 de 16/10/2026). */
    s_tickSalto += 1100;
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("salvar que falha nao sai da monitoracao", visiblePageIs("calorimetro"));
    navCheck("salvar que falha avisa na tela",
             QString(lv_label_get_text(calorimeterHeaderMsg())) == QString(TXT(STR_SAVE_FAIL)));
    navCheck("salvar que falha mantem RECORDING para poder repetir",
             examFlowState() == EXAM_RECORDING);

    /* 4. e repetir funciona quando a causa passa */
    examStoreSimFailWrites(false);
    lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
    navCheck("repetir o salvar funciona depois que a memoria volta",
             examFlowState() == EXAM_FINISHED);

    examStoreSimFailWrites(false);
    examFlowAbort();

    /* --- a faixa de alarme traduz? ---
     *
     * As mensagens moravam como literais em portugues dentro de alarms.c,
     * enquanto as MESMAS frases ja estavam traduzidas em i18n.c sem ninguem
     * usar. Com a interface em ingles, a barra de status continuava em
     * portugues — e nenhuma captura pegava, porque captura nao troca idioma. */
    {
        systemLang_t before = IDIOM;

        IDIOM = ENGLISH;
        alarmsTick(100);
        navCheck("faixa de alarme traduz para ingles",
                 QString(alarmsTopMessage()) == QString("Write failure - exam data is being lost"));

        IDIOM = PORTUGUESE;
        alarmsTick(100);
        navCheck("faixa de alarme volta ao portugues",
                 QString(alarmsTopMessage()).startsWith("Falha ao gravar"));

        IDIOM = before;
    }

    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    alarmsTick(100);

    /* --- apagar exame ---
     *
     * Destrutivo e irreversivel: o caminho inteiro precisa de teste, inclusive
     * o cancelar. Um "Cancelar" que apaga do mesmo jeito e pior do que nao ter
     * confirmacao nenhuma, porque ensina o operador a confiar nela. */
    examFlowAbort();
    examStoreSimFailWrites(false);

    /* dois exames, para sobrar um depois de apagar */
    for(int k = 0; k < 2; k++) {
        examFlowEnterMonitoring();
        examFlowStartRecording();
        examFlowTick(20000);
        examFlowFinish();
    }
    loadExamListScreen();
    uint32_t antes = examListRowCount();
    navCheck("ha exames para apagar", antes >= 2);

    /* sem selecao o botao esta desabilitado de verdade */
    navCheck("apagar comeca desabilitado",
             lv_obj_has_state(examListDeleteButton(), LV_STATE_DISABLED));

    lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
    navCheck("selecionar libera o apagar",
             !lv_obj_has_state(examListDeleteButton(), LV_STATE_DISABLED));

    /* pedir abre a confirmacao e nao apaga nada ainda */
    lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
    navCheck("apagar pede confirmacao",
             !lv_obj_has_flag(examListConfirmPanel(), LV_OBJ_FLAG_HIDDEN));
    navCheck("pedir confirmacao ainda nao apaga", examListRowCount() == antes);
    {
        /* A faixa de irreversibilidade: tinta BRANCA sobre ambar escuro desde
         * 22/09/2026 (William). Medida no objeto, com o dialogo aberto. */
        bool clara = false;
        const double c = piorTintaNaCaixa(lv_obj_get_parent(examListConfirmWarn()), &clara);
        QByteArray a = QString("apagar: a faixa ambar le a >= 4,5:1 NA TELA (pior %1)")
                           .arg(c, 0, 'f', 2).toLatin1();
        navCheck(a.constData(), c >= 4.5);
        if(themeActive() == THEME_ARDOSIA)
            navCheck("apagar: no ardosia a tinta da faixa e CLARA (William)", clara);
    }

    /* cancelar fecha e nao apaga */
    lv_obj_send_event(lv_obj_get_parent(examListConfirmNo()), LV_EVENT_CLICKED, NULL);
    navCheck("cancelar fecha a confirmacao",
             lv_obj_has_flag(examListConfirmPanel(), LV_OBJ_FLAG_HIDDEN));
    navCheck("cancelar nao apaga", examListRowCount() == antes);

    /* confirmar apaga de verdade */
    lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
    uint32_t alvo = examListRowId(0);
    lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()), LV_EVENT_CLICKED, NULL);
    /* Confere pelo ID, nao pela contagem: examStoreList satura em MAX_ROWS, e
     * com mais exames guardados que isso a contagem nao muda ao apagar um.
     * A primeira versao deste caso comparava contagens e falhou por esse
     * motivo, apontando para um defeito que nao existia. */
    bool sumiu = true;
    for(uint32_t i = 0; i < examListRowCount(); i++)
        if(examListRowId(i) == alvo) sumiu = false;
    navCheck("confirmar apaga o exame", sumiu);
    navCheck("confirmar fecha a confirmacao",
             lv_obj_has_flag(examListConfirmPanel(), LV_OBJ_FLAG_HIDDEN));
    navCheck("apagar avisa que apagou",
             QString(lv_label_get_text(examListStatus())) == QString(TXT(STR_DELETED)));

    /* tocar noutra linha com a confirmacao aberta nao pode trocar o alvo */
    if(examListRowCount() >= 2) {
        lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
        uint32_t nomeado = examListRowId(0);
        uint32_t vizinho = examListRowId(1);
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
        /* o toque que o veu deveria engolir */
        lv_obj_send_event(examListRow(1), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()), LV_EVENT_CLICKED, NULL);

        bool nomeadoSumiu = true, vizinhoVivo = false;
        for(uint32_t i = 0; i < examListRowCount(); i++) {
            if(examListRowId(i) == nomeado) nomeadoSumiu = false;
            if(examListRowId(i) == vizinho) vizinhoVivo  = true;
        }
        navCheck("apaga o exame que a confirmacao nomeia", nomeadoSumiu);
        navCheck("nao apaga o vizinho tocado por tras do painel", vizinhoVivo);
    }

    /* ---------------------------------------------------------------------
     * A lista distingue continuo de pontual (item 10)
     *
     * Ate 26/08/2026 nao distinguia: o tipo era gravado no cabecalho desde
     * 19/08 e simplesmente nao chegava a tela. Um exame de quatro dias e um de
     * quarenta minutos apareciam com a MESMA cara, e a unica pista era a
     * duracao -- que saia sempre em minutos, entao o de quatro dias dizia
     * "5760 min". Certo, ilegivel, e o operador tinha de dividir de cabeca.
     * ------------------------------------------------------------------- */
    {
        examFlowAbort();

        hmbl.monitor.examType = EXAM_CONTINUOUS;
        strcpy(hmbl.patient.name, "Continuo Teste");
        examFlowEnterMonitoring();
        examFlowStartRecording();
        for(int i = 0; i < 12; i++) examFlowTick(10000);
        uint32_t idCont = examFlowFinish();

        hmbl.monitor.examType = EXAM_SPOT;
        strcpy(hmbl.patient.name, "Pontual Teste");
        examFlowEnterMonitoring();
        examFlowStartRecording();
        for(int i = 0; i < 12; i++) examFlowTick(10000);
        uint32_t idSpot = examFlowFinish();

        loadExamListScreen();

        int rCont = -1, rSpot = -1;
        for(uint32_t i = 0; i < examListRowCount(); i++) {
            if(examListRowId(i) == idCont) rCont = (int)i;
            if(examListRowId(i) == idSpot) rSpot = (int)i;
        }
        navCheck("os dois exames do teste estao na lista", rCont >= 0 && rSpot >= 0);

        if(rCont >= 0 && rSpot >= 0) {
            QString mCont = lv_label_get_text(examListRowMeta((uint32_t)rCont));
            QString mSpot = lv_label_get_text(examListRowMeta((uint32_t)rSpot));

            navCheck("a linha do continuo diz que e continuo",
                     mCont.contains(QString::fromUtf8(TXT(STR_TYPE_CONT))));
            navCheck("a linha do pontual diz que e pontual",
                     mSpot.contains(QString::fromUtf8(TXT(STR_TYPE_SPOT))));
            /* O caso que faltava: os dois textos tem de ser DIFERENTES. Sem
             * isto, um formatador que imprimisse sempre o mesmo rotulo passaria
             * nos dois casos acima -- se o rotulo escolhido contivesse ambos. */
            navCheck("continuo e pontual nao tem a mesma cara", mCont != mSpot);

            /* Geometria: o que nao pode sumir e o bloco da direita. A linha tem
             * 740 px e o nome do paciente vai a 49 caracteres -- antes ele
             * empurrava a duracao para fora da borda, e o botao cortava sem
             * reticencia nenhuma. */
            lv_obj_t * btn  = examListRow((uint32_t)rCont);
            lv_obj_t * meta = examListRowMeta((uint32_t)rCont);
            lv_obj_t * main_ = lv_obj_get_child(btn, 0);
            lv_obj_update_layout(btn);

            lv_area_t aB, aM, aP;
            lv_obj_get_coords(btn,   &aB);
            lv_obj_get_coords(meta,  &aM);
            lv_obj_get_coords(main_, &aP);

            navCheck("o bloco da direita cabe dentro da linha",
                     aM.x2 <= aB.x2 && aM.x1 >= aB.x1);
            /* Os numeros entram no rotulo SO quando falha. Passando, o texto
             * fica estavel e o log continua comparavel entre execucoes;
             * falhando, quem le ja sabe por quantos pixels -- da primeira vez
             * foram dois, e descobrir isso custou duas compilacoes. */
            bool geoOk = aP.x2 < aM.x1;
            static char geo[160];
            if(geoOk) {
                lv_snprintf(geo, sizeof(geo),
                            "data/nome nao invadem o bloco da direita");
            }
            else {
                lv_snprintf(geo, sizeof(geo),
                            "data/nome nao invadem o bloco da direita "
                            "[btn %d..%d  main %d..%d  meta %d..%d]",
                            (int)aB.x1, (int)aB.x2, (int)aP.x1, (int)aP.x2,
                            (int)aM.x1, (int)aM.x2);
            }
            navCheck(geo, geoOk);

            /* De novo com a linha SELECIONADA: e o estado em que a borda
             * engrossa e a largura util encolhe. Sem este caso, a geometria
             * ficaria garantida so no estado mais folgado dos dois. */
            lv_obj_send_event(btn, LV_EVENT_CLICKED, NULL);
            lv_obj_update_layout(btn);
            lv_obj_get_coords(meta,  &aM);
            lv_obj_get_coords(main_, &aP);
            lv_obj_get_coords(btn,   &aB);
            navCheck("a geometria continua valendo com a linha selecionada",
                     aP.x2 < aM.x1 && aM.x2 <= aB.x2);
        }

        /* Nome de 49 caracteres: o limite do campo. E o caso que quebrava. */
        hmbl.monitor.examType = EXAM_CONTINUOUS;
        strcpy(hmbl.patient.name, "Maria Aparecida Goncalves Da Silva Sauro Xavier");
        examFlowEnterMonitoring();
        examFlowStartRecording();
        for(int i = 0; i < 12; i++) examFlowTick(10000);
        uint32_t idLongo = examFlowFinish();

        loadExamListScreen();
        int rLongo = -1;
        for(uint32_t i = 0; i < examListRowCount(); i++)
            if(examListRowId(i) == idLongo) rLongo = (int)i;

        if(rLongo >= 0) {
            lv_obj_t * btn  = examListRow((uint32_t)rLongo);
            lv_obj_t * meta = examListRowMeta((uint32_t)rLongo);
            lv_obj_update_layout(btn);
            lv_area_t aB, aM;
            lv_obj_get_coords(btn,  &aB);
            lv_obj_get_coords(meta, &aM);

            navCheck("nome de 49 caracteres nao empurra a duracao para fora",
                     aM.x2 <= aB.x2);
            navCheck("com nome longo o tipo continua visivel",
                     QString(lv_label_get_text(meta))
                         .contains(QString::fromUtf8(TXT(STR_TYPE_CONT))));
        }

        hmbl.patient.name[0] = 0;
        hmbl.monitor.examType = EXAM_SPOT;
    }

    /* ---------------------------------------------------------------------
     * A duracao muda de unidade conforme a escala
     *
     * Testada direto, com os valores de FRONTEIRA. Chegar em "4 d 2 h" gravando
     * um exame de verdade custaria 5.760 amostras por caso -- e o que interessa
     * aqui e a funcao, nao o caminho ate ela.
     * ------------------------------------------------------------------- */
    {
        struct { uint32_t s; const char * esperado; } casos[] = {
            {        0u, "0 s"        },
            {       45u, "45 s"       },
            {       59u, "59 s"       },   /* ultimo segundo */
            {       60u, "1 min"      },   /* primeiro minuto */
            {     2400u, "40 min"     },
            {     3599u, "59 min"     },   /* ultimo minuto */
            {     3600u, "1 h"        },   /* hora exata NAO diz "1 h 0 min" */
            {    12000u, "3 h 20 min" },
            {    86399u, "23 h 59 min"},   /* ultima hora */
            {    86400u, "1 d"        },   /* dia exato NAO diz "1 d 0 h" */
            {   352800u, "4 d 2 h"    },   /* o exame de quatro dias do item 10 */
        };
        bool todosOk = true;
        for(size_t i = 0; i < sizeof(casos) / sizeof(casos[0]); i++) {
            char buf[32];
            examListFormatDuration(casos[i].s, buf, sizeof(buf));
            if(QString(buf) != QString(casos[i].esperado)) {
                todosOk = false;
                qWarning("duracao de %u s: esperado %s, veio %s",
                         (unsigned)casos[i].s, casos[i].esperado, buf);
            }
        }
        navCheck("duracao troca de unidade nas fronteiras certas", todosOk);

        /* O defeito que existia: minutos sempre. Um exame de quatro dias saia
         * como "5760 min" -- um numero certo que ninguem le. */
        char quatroDias[32];
        examListFormatDuration(352800u, quatroDias, sizeof(quatroDias));
        navCheck("exame de dias nao sai mais em minutos",
                 !QString(quatroDias).contains(QString::fromUtf8(TXT(STR_MIN_SHORT))));
    }

    /* --- paginacao ---
     *
     * A razao de existir: com mais exames guardados que MAX_ROWS, os mais
     * antigos eram invisiveis e, desde que ha botao de apagar, memoria que nao
     * havia como liberar. */
    /* CRIA os exames de que precisa, em vez de supor que existem.
     *
     * A primeira versao so conferia `count > 32` e falhava quando o
     * armazenamento tinha menos — e o proprio teste apaga exames mais adiante,
     * entao ele degradava o ambiente para a execucao seguinte. Pior: o NUMERO
     * de verificacoes mudava conforme a maquina, o que torna "206 ok" um
     * numero sem significado. Teste que depende de estado que nao criou nao e
     * teste, e sorteio.
     *
     * Sao 35 e nao 33 de proposito: com 33 a segunda pagina tem UM exame, e o
     * caso que apaga dali esvazia a pagina — a tela entao volta corretamente
     * para a primeira, e o caso "apagar nao joga de volta na primeira pagina"
     * falha por cenario estreito, nao por defeito. Com 35 sobram tres. */
    for(int guard = 0; examStoreCount() < 35 && guard < 80; guard++) {
        examFlowEnterMonitoring();
        if(!examFlowStartRecording()) break;
        examFlowTick(20000);
        examFlowFinish();
    }

    loadExamListScreen();
    uint32_t tudo = examStoreCount();
    navCheck("ha exames suficientes para paginar", tudo > 32);

    if(tudo > 32) {
        navCheck("comeca na primeira pagina", examListPageFirst() == 0);
        navCheck("primeira pagina nao tem 'anteriores'",
                 lv_obj_has_state(examListPrevButton(), LV_STATE_DISABLED));
        navCheck("havendo mais, 'proximos' esta ativo",
                 !lv_obj_has_state(examListNextButton(), LV_STATE_DISABLED));

        uint32_t primeiroDaUm = examListRowId(0);

        lv_obj_send_event(examListNextButton(), LV_EVENT_CLICKED, NULL);
        navCheck("avancar muda de pagina", examListPageFirst() == 32);
        navCheck("a pagina dois mostra outros exames",
                 examListRowId(0) != primeiroDaUm && examListRowId(0) != 0);
        navCheck("na pagina dois da para voltar",
                 !lv_obj_has_state(examListPrevButton(), LV_STATE_DISABLED));

        /* o que motivou tudo: alcancar e apagar um exame antigo */
        lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
        uint32_t antigo = examListRowId(0);
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()), LV_EVENT_CLICKED, NULL);
        navCheck("apagar exame de pagina alem da primeira",
                 examStoreCount() == tudo - 1);
        navCheck("apagar nao joga de volta na primeira pagina",
                 examListPageFirst() == 32);

        lv_obj_send_event(examListPrevButton(), LV_EVENT_CLICKED, NULL);
        navCheck("voltar volta para a primeira pagina", examListPageFirst() == 0);
        navCheck("de volta na um, o primeiro exame e o mesmo de antes",
                 examListRowId(0) == primeiroDaUm);

        /* ultima pagina: 'proximos' tem de morrer no fim */
        while(!lv_obj_has_state(examListNextButton(), LV_STATE_DISABLED))
            lv_obj_send_event(examListNextButton(), LV_EVENT_CLICKED, NULL);
        navCheck("a ultima pagina desabilita 'proximos'",
                 lv_obj_has_state(examListNextButton(), LV_STATE_DISABLED));
        navCheck("a ultima pagina alcanca o exame mais antigo",
                 examListPageFirst() + examListRowCount() == examStoreCount());

        /* Esvaziar a ultima pagina nao pode deixar a tela num beco: sem
         * correcao, pageFirst aponta para alem do que existe e a lista fica
         * vazia com as duas setas mortas. */
        while(!lv_obj_has_state(examListNextButton(), LV_STATE_DISABLED))
            lv_obj_send_event(examListNextButton(), LV_EVENT_CLICKED, NULL);

        for(int guard = 0; guard < 40 && examListRowCount() > 0
                           && examListPageFirst() > 0; guard++) {
            lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
            lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
            lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()),
                              LV_EVENT_CLICKED, NULL);
        }
        navCheck("esvaziar a ultima pagina nao deixa a tela vazia sem saida",
                 examStoreCount() == 0 || examListRowCount() > 0);
        navCheck("esvaziar a ultima pagina nao deixa pageFirst alem do total",
                 examListPageFirst() < examStoreCount() || examStoreCount() == 0);

        loadExamListScreen();
        navCheck("reabrir a tela volta a primeira pagina",
                 examListPageFirst() == 0);
    }

    /* falha de memoria nao pode ser calada */
    uint32_t sobrou = examListRowCount();
    if(sobrou > 0) {
        lv_obj_send_event(examListRow(0), LV_EVENT_CLICKED, NULL);
        uint32_t alvoFalha = examListRowId(0);
        examStoreSimFailRemove(true);
        lv_obj_send_event(examListDeleteButton(), LV_EVENT_CLICKED, NULL);
        lv_obj_send_event(lv_obj_get_parent(examListConfirmYes()), LV_EVENT_CLICKED, NULL);
        bool aindaLa = false;
        for(uint32_t i = 0; i < examListRowCount(); i++)
            if(examListRowId(i) == alvoFalha) aindaLa = true;
        navCheck("apagar que falha nao some com a linha", aindaLa);
        navCheck("apagar que falha avisa",
                 QString(lv_label_get_text(examListStatus())) == QString(TXT(STR_DELETE_FAIL)));
        examStoreSimFailRemove(false);
    }

    /* exame em gravacao nao pode ser apagado por baixo das escritas */
    examFlowEnterMonitoring();
    examFlowStartRecording();
    examFlowTick(20000);
    uint32_t emCurso = examStoreRecordingId();
    navCheck("ha exame em gravacao", emCurso != 0);
    navCheck("apagar o exame em gravacao e recusado", !examStoreDelete(emCurso));
    examFlowAbort();

    /* --- FiO2 e energia acumulada --- */
    examFlowAbort();
    examStoreSimFailWrites(false);
    examFlowEnterMonitoring();

    /* --- cadencia das series de tendencia ---
     *
     * 60 pontos a 10 s = 10 min de janela, que e o que a legenda diz e o
     * minimo para caber os 5 min do criterio de estado estacionario. Antes era
     * um ponto por tick de 500 ms: 30 s, e a legenda mentia. */
    {
        const int32_t * v = calorimeterTrendData(CAL_TREND_VO2);
        const int32_t * f = calorimeterTrendData(CAL_TREND_FIO2);
        uint32_t n = calorimeterTrendPoints();
        navCheck("series de VO2 e FiO2 existem", v != NULL && f != NULL);

        /* O mais recente NAO fica no fim do array: a serie do lv_chart e anel.
         * Foi tentando ler v[n-1] que o anel apareceu — e com ele o defeito de
         * espelhamento que rodava a curva das telas ampliadas. */
        #define VO2_NOW  (v[(calorimeterTrendStart(CAL_TREND_VO2) + n - 1) % n])
        #define FIO2_NOW (f[n - 1])   /* serie propria, linear */

        /* Marca o dado com valores distinguiveis antes de medir.
         *
         * A primeira versao deste caso perguntava "o ultimo ponto mudou?" — e
         * no navtest o VO2 e constante, entao empilhar de novo escreve o MESMO
         * numero e a serie parece parada mesmo andando. O teste acusou defeito
         * inexistente duas vezes seguidas por isso. Com valores diferentes a
         * cada fase, andar e observavel. */
        hmbl.sensorData.VO2  = 111.0f;
        hmbl.sensorData.FiO2 = 33.0f;

        /* Os numeros vem do intervalo CORRENTE, e nao de 10 s escritos aqui.
         * Antes eram 20 e 19 fixos: com o intervalo configuravel desde
         * 14/08/2026, um teste assim segue verde no padrao e deixa de
         * significar qualquer coisa se o padrao mudar. O 500 e o CAL_TASK_MS,
         * periodo de calorimeterTaskForTest(). */
        const int passoTicks = (int)(examFlowSampleIntervalMs() / 500u);

        int ticks = 0;
        while(VO2_NOW != 111 && ticks < passoTicks + 5) { calorimeterTaskForTest(); ticks++; }
        navCheck(qPrintable(QString("tendencia anda dentro de um passo (%1 ticks)")
                            .arg(passoTicks)),
                 VO2_NOW == 111 && ticks <= passoTicks);

        /* Da borda, um tick a menos que o passo nao pode empilhar o novo. */
        hmbl.sensorData.VO2  = 222.0f;
        hmbl.sensorData.FiO2 = 44.0f;
        for(int i = 0; i < passoTicks - 1; i++) calorimeterTaskForTest();
        navCheck("tendencia nao anda antes de fechar o passo", VO2_NOW == 111);
        navCheck("FiO2 nao anda antes de fechar o passo",      FIO2_NOW == 33);

        /* O vigesimo fecha os 10 s e empilha as duas JUNTAS: pontos de
         * instantes diferentes na mesma coluna invalidariam comparar um
         * grafico com o outro na vertical. */
        calorimeterTaskForTest();
        navCheck("tendencia anda ao completar o passo", VO2_NOW == 222);
        navCheck("FiO2 anda no mesmo passo",         FIO2_NOW == 44);
        #undef VO2_NOW
        #undef FIO2_NOW
    }

    /* Energia so corre com exame gravando: fora disso o numero seria tempo de
     * tela, nao energia de exame. */
    calorimeterResetEnergy();
    navCheck("energia comeca em zero", calorimeterEnergyKcal() == 0.0f);
    for(int i = 0; i < 20; i++) calorimeterTaskForTest();
    navCheck("energia nao corre fora da gravacao",
             calorimeterEnergyKcal() == 0.0f);

    examFlowStartRecording();
    for(int i = 0; i < 120; i++) calorimeterTaskForTest();   /* 60 s */
    float e60 = calorimeterEnergyKcal();
    navCheck("energia acumula durante a gravacao", e60 > 0.0f);

    /* 60 s de REE r kcal/dia valem r*60/86400 kcal. Confere a ordem de grandeza
     * em vez do valor exato: o gerador do simulador oscila. */
    {
        float esperado = hmbl.sensorData.REE * 60.0f / 86400.0f;
        navCheck("energia bate com REE x tempo",
                 e60 > esperado * 0.5f && e60 < esperado * 2.0f);
    }

    for(int i = 0; i < 120; i++) calorimeterTaskForTest();
    navCheck("energia so cresce", calorimeterEnergyKcal() > e60);

    /* Decimacao: passados 60 pontos a 10 s, a serie tem de continuar cobrindo
     * o exame inteiro em vez de perder o comeco. */
    for(int i = 0; i < 1400; i++) calorimeterTaskForTest();  /* ~700 s */
    {
        uint32_t n = calorimeterEnergyCount();
        const int32_t * g = calorimeterTrendData(CAL_TREND_ENERGY);
        navCheck("serie de energia nao estoura o buffer",
                 n <= calorimeterTrendPoints());
        navCheck("serie de energia decimou em vez de perder o comeco", n >= 30);
        /* Acumulado e monotonico: se a decimacao embaralhasse a ordem, isto
         * pegaria. */
        bool sobe = true;
        for(uint32_t i = 1; i < n; i++)
            if(g[i] < g[i - 1]) sobe = false;
        navCheck("serie de energia sobe do comeco ao fim", sobe);
        navCheck("o que falta da serie fica vazio, nao zero",
                 n == calorimeterTrendPoints() ||
                 g[n] == LV_CHART_POINT_NONE);
    }

    /* Gravacao nova zera: carregar o total do exame anterior seria pior que
     * nao ter o numero. */
    examFlowFinish();
    examFlowEnterMonitoring();
    examFlowStartRecording();
    calorimeterTaskForTest();
    navCheck("gravacao nova zera a energia acumulada",
             calorimeterEnergyKcal() < e60);
    examFlowAbort();

    /* --- o espelho nao pode rodar a serie ---
     *
     * Confere que o ultimo ponto do grafico ampliado e o mesmo ultimo ponto da
     * fonte. Com a copia crua do anel, batiam so quando start_point era zero. */
    {
        /* Com exame ao vivo: desde 22/09/2026 a tendencia nao anda sem exame, e
         * este caso vinha logo depois do examFlowAbort(). O grafico ampliado e
         * visto com exame em curso, que e o caminho de verdade. */
        examFlowEnterMonitoring();
        uint32_t n = calorimeterTrendPoints();

        /* Forca o anel a estar ROTACIONADO antes de comparar.
         *
         * Com start_point em zero a copia crua e a copia desenrolada dao o
         * mesmo resultado, e o teste passa sem testar nada — foi o que
         * aconteceu na primeira versao deste caso, que deu verde com o defeito
         * reposto de proposito. Um teste que so vale para um valor de fase nao
         * e teste. */
        int giros = 0;
        while(calorimeterTrendStart(CAL_TREND_VO2) == 0 && giros < 40) {
            for(int i = 0; i < 20; i++) calorimeterTaskForTest();
            giros++;
        }
        uint32_t st = calorimeterTrendStart(CAL_TREND_VO2);
        navCheck("anel rotacionado para o teste valer", st != 0);

        /* Valor marcado no fim, para o ultimo ponto ser reconhecivel. */
        hmbl.sensorData.VO2 = 177.0f;
        for(int i = 0; i < 20; i++) calorimeterTaskForTest();
        st = calorimeterTrendStart(CAL_TREND_VO2);

        loadCalChartsGases();
        const int32_t * src = calorimeterTrendData(CAL_TREND_VO2);
        const int32_t * dst = calChartsGasesArray();
        navCheck("espelho termina no ponto mais recente da fonte",
                 dst && dst[n - 1] == 177 && src[(st + n - 1) % n] == 177);
        navCheck("espelho comeca no ponto mais antigo da fonte",
                 dst && dst[0] == src[st % n]);
    }

    /* Os quatro graficos, e o titulo tem de acompanhar o tile. */
    navCheck("ha quatro graficos ampliados", CAL_CHART_COUNT == 4);
    loadCalChartsFiO2();
    navCheck("abrir por FiO2 mostra a tela de graficos", visiblePageIs("graficos"));
    navCheck("titulo acompanha o tile de FiO2",
             QString(lv_label_get_text(calChartsTitle())) == QString("FiO2"));
    loadCalChartsEnergy();
    navCheck("titulo acompanha o tile de energia",
             QString(lv_label_get_text(calChartsTitle())) == QString(TXT(STR_ENERGY_ACC)));
    loadCalChartsGases();
    navCheck("titulo volta para o tile de gases",
             QString(lv_label_get_text(calChartsTitle())) == QString("VO2 / VCO2"));

    /* --- a troca de idioma alcanca TODAS as telas ---
     *
     * Duas ficavam para tras. O cadastro e a calibracao tinham oito rotulos
     * literais em portugues — e tres deles ja existiam traduzidos na tabela,
     * sem ninguem chamar, como as mensagens de alarme. A tela de ajustes
     * gerais tinha tabela propria, herdada do capnografo, e por isso era a
     * unica que se retraduzia sozinha, fora de i18nRetranslateAll(). */
    {
        systemLang_t antes = IDIOM;

        examFlowEnterSetup();
        loadGeneralScreen();

        IDIOM = ENGLISH;
        i18nRetranslateAll();

        navCheck("cadastro: 'Continuar' traduz",
                 QString(lv_label_get_text(lv_obj_get_child(patientContinueButton(), 0)))
                     == QString("Continue"));
        navCheck("cadastro: modo de teste traduz",
                 QString(lv_label_get_text(patientModeTitle())) == QString("Test mode"));
        navCheck("calibracao: 'Iniciar teste' traduz",
                 QString(lv_label_get_text(lv_obj_get_child(calibrationStartButton(), 0)))
                     == QString("Start test"));
        navCheck("ajustes gerais: titulo traduz",
                 QString(lv_label_get_text(generalTitleLabel())) == QString("General"));

        /* Reescrever as opcoes do roller zera a selecao. O mes tem de
         * sobreviver a troca de idioma. */
        loadGeneralScreen();
        uint32_t mes = lv_roller_get_selected(generalRollerMonth());
        IDIOM = SPANISH;
        i18nRetranslateAll();
        navCheck("trocar de idioma nao zera o mes selecionado",
                 lv_roller_get_selected(generalRollerMonth()) == mes);
        navCheck("ajustes gerais: titulo em espanhol",
                 QString(lv_label_get_text(generalTitleLabel())) == QString("General"));

        IDIOM = antes;
        i18nRetranslateAll();
        navCheck("volta ao portugues",
                 QString(lv_label_get_text(generalTitleLabel())) == QString("Geral"));
    }

    /* --- ajustar o relogio muda o relogio ---
     *
     * Ate aqui nao mudava: updateDateTime() era um corpo vazio com // TODO, a
     * tela escrevia em hmbl.time que ninguem le, e os seletores nunca eram
     * postos na hora corrente. Tres defeitos que se somavam em silencio. */
    loadGeneralScreen();
    {
        struct tm now;
        appGetDateTime(&now);

        /* 1. Os seletores abrem na hora do RTC, e nao em 00:00 de 2024. */
        navCheck("seletor de hora abre na hora corrente",
                 (int)lv_roller_get_selected(generalRollerHour()) == now.tm_hour);
        navCheck("seletor de mes abre no mes corrente",
                 (int)lv_roller_get_selected(generalRollerMonth()) == now.tm_mon);
        navCheck("seletor de ano abre no ano corrente",
                 (int)lv_roller_get_selected(generalRollerYear()) + APP_CLOCK_YEAR_MIN
                     == now.tm_year + 1900);

        /* 2. Mexer numa roda grava, e grava o que a roda diz. */
        int alvo = (now.tm_hour + 3) % 24;
        lv_roller_set_selected(generalRollerHour(), (uint32_t)alvo, LV_ANIM_OFF);
        lv_obj_send_event(generalRollerHour(), LV_EVENT_VALUE_CHANGED, NULL);

        struct tm depois;
        appGetDateTime(&depois);
        navCheck("ajustar a hora chega ao relogio", depois.tm_hour == alvo);

        /* 3. E nao arrasta o resto junto: o mes tem de continuar o mesmo.
         *    Era aqui que o tm_mon+1 aparecia — janeiro virava fevereiro. */
        navCheck("ajustar a hora nao muda o mes", depois.tm_mon == now.tm_mon);
        navCheck("ajustar a hora nao muda o ano", depois.tm_year == now.tm_year);
        navCheck("ajustar a hora nao muda o dia", depois.tm_mday == now.tm_mday);

        /* 4. Mudar o mes muda so o mes, e para o mes CERTO. */
        int mesAlvo = (now.tm_mon + 1) % 12;
        loadGeneralScreen();
        lv_roller_set_selected(generalRollerMonth(), (uint32_t)mesAlvo, LV_ANIM_OFF);
        lv_obj_send_event(generalRollerMonth(), LV_EVENT_VALUE_CHANGED, NULL);
        appGetDateTime(&depois);
        navCheck("ajustar o mes chega ao relogio no mes certo",
                 depois.tm_mon == mesAlvo);

        /* 5. Data impossivel nao chega a existir na tela.
         *
         * O caso 4 acima so falha nos dias 29, 30 e 31: nos demais o dia
         * corrente cabe em qualquer mes e mktime nao tem o que normalizar —
         * ele ficava verde sozinho no dia seguinte, sem nada ter sido
         * corrigido. Este FORCA a data, entao vale em qualquer dia do ano.
         *
         * O defeito: os tres seletores iam a mktime(), que normaliza data
         * impossivel em silencio. 31 de janeiro + fevereiro virava 2 ou 3 de
         * marco no RTC enquanto o seletor continuava mostrando 31 — e o exame
         * herdava essa data errada no arquivo do paciente. */
        {
            struct tm jan31 = {};   /* {} e nao {0}: em C++ zera TODOS os campos */
            jan31.tm_mday  = 31;
            jan31.tm_mon   = 0;              /* janeiro */
            jan31.tm_year  = 2026 - 1900;
            jan31.tm_hour  = 12;
            jan31.tm_isdst = -1;
            updateDateTime(&jan31);

            loadGeneralScreen();
            navCheck("janeiro oferece 31 dias",
                     lv_roller_get_option_count(generalRollerDay()) == 31);
            navCheck("o seletor de dia abre em 31",
                     lv_roller_get_selected(generalRollerDay()) == 30);

            /* Trocar para fevereiro: a lista encolhe e o dia cai no ultimo. */
            lv_roller_set_selected(generalRollerMonth(), 1, LV_ANIM_OFF);
            lv_obj_send_event(generalRollerMonth(), LV_EVENT_VALUE_CHANGED, NULL);

            navCheck("fevereiro de 2026 oferece 28 dias",
                     lv_roller_get_option_count(generalRollerDay()) == 28);
            navCheck("o dia 31 cai em 28 na tela",
                     lv_roller_get_selected(generalRollerDay()) == 27);

            appGetDateTime(&depois);
            navCheck("31/jan -> fevereiro grava FEVEREIRO, e nao marco",
                     depois.tm_mon == 1);
            navCheck("31/jan -> fevereiro grava o dia 28",
                     depois.tm_mday == 28);
            navCheck("31/jan -> fevereiro nao mexe no ano",
                     depois.tm_year + 1900 == 2026);

            /* E cresce de volta: 2028 e bissexto, fevereiro tem 29. Sem
             * refazer a lista na troca de ANO, 29/02 seria inalcancavel. */
            lv_roller_set_selected(generalRollerYear(),
                                   (uint32_t)(2028 - APP_CLOCK_YEAR_MIN), LV_ANIM_OFF);
            lv_obj_send_event(generalRollerYear(), LV_EVENT_VALUE_CHANGED, NULL);
            navCheck("fevereiro de 2028 oferece 29 dias",
                     lv_roller_get_option_count(generalRollerDay()) == 29);

            /* 29/02/2028 e data real: tem de chegar ao relogio intacta. */
            lv_roller_set_selected(generalRollerDay(), 28, LV_ANIM_OFF);
            lv_obj_send_event(generalRollerDay(), LV_EVENT_VALUE_CHANGED, NULL);
            appGetDateTime(&depois);
            navCheck("29 de fevereiro de 2028 chega ao relogio",
                     depois.tm_mday == 29 && depois.tm_mon == 1
                     && depois.tm_year + 1900 == 2028);
        }

        /* Devolve o relogio ao host: o teste nao pode deixar o simulador com a
         * hora torta para as capturas seguintes. */
        struct tm volta = now;
        volta.tm_isdst = -1;
        updateDateTime(&volta);
    }

    /* --- arquivo de pacientes ---
     *
     * O paciente era so um nome dentro do exame: dois exames do mesmo paciente
     * nao se conheciam, e redigitar nome e nascimento a cada exame e como um
     * paciente vira dois. A lista e DERIVADA dos cabecalhos dos exames, entao
     * paciente sem exame nao existe — limitacao conhecida e anotada. */
    {
        examFlowAbort();
        examStoreSimFailWrites(false);

        /* Dois exames do mesmo paciente e um de outro. */
        for(int k = 0; k < 3; k++) {
            setPatientModel("07/02/1990", 80, 180, MALE);
            lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name),
                        "%s", (k < 2) ? "Paciente Um" : "Paciente Dois");
            examFlowEnterMonitoring();
            if(!examFlowStartRecording()) break;
            examFlowTick(20000);
            examFlowFinish();
        }

        uint32_t n = patientArchiveScan(NULL);
        navCheck("o arquivo encontra pacientes", n >= 2);

        /* Dois exames do mesmo nome viram UM paciente com dois exames, e nao
         * dois pacientes. E o ponto do agrupamento. */
        bool achouUm = false;
        for(uint32_t i = 0; i < n; i++) {
            const patientEntry_t * e = patientArchiveAt(i);
            if(QString(e->name) == QString("Paciente Um")) {
                achouUm = true;
                navCheck("exames do mesmo paciente sao agrupados", e->exams >= 2);
            }
        }
        navCheck("o paciente com dois exames esta na lista", achouUm);

        /* Filtro por nome, sem diferenciar maiuscula. */
        uint32_t nf = patientArchiveScan("paciente dois");
        navCheck("o filtro acha sem diferenciar maiuscula", nf >= 1);
        navCheck("e exclui os demais", nf < n);
        navCheck("filtro sem correspondencia devolve vazio",
                 patientArchiveScan("zzzzz") == 0);

        /* Escolher preenche o modelo — inclusive peso e altura, desde 21/09. */
        patientArchiveScan("Paciente Um");
        hmbl.patient.weightKg = 123;
        navCheck("selecionar um paciente do arquivo", patientArchiveSelect(0));
        navCheck("o nome vem do arquivo",
                 QString(hmbl.patient.name) == QString("Paciente Um"));

        /* NUNCA O DO PACIENTE ANTERIOR. Este caso conferia que o peso era
         * ZERADO, que era a regra ate 21/09/2026 — e era essa regra que fazia
         * peso e altura "nao persistirem" (ver runPatientPersistTests). O que
         * continua valendo dela e o segundo motivo: o 123 posto acima e do
         * paciente de antes, e nao pode sobreviver a escolha. */
        navCheck("o peso do paciente anterior nao sobrevive a escolha",
                 hmbl.patient.weightKg != 123);
        navCheck("indice invalido nao carrega paciente",
                 !patientArchiveSelect(999));

        /* O botao do cadastro tem de ser ALCANCAVEL, e nao so estar ligado.
         *
         * Ele foi posto em cima da explicacao dos modos na primeira versao: o
         * evento chegava, entao qualquer teste que so disparasse o callback
         * passaria. O que pega isso e a geometria. */
        examFlowEnterSetup();
        navCheck("botao de buscar paciente recebe o proprio toque",
                 whoGetsTouchAt(patientSearchButton()) == patientSearchButton());

        /* E nao pode estar POR CIMA do texto que explica os modos. A primeira
         * versao estava, e o toque funcionava — quem denunciou foi a captura,
         * porque a explicacao aparecia cortada ao meio pelo botao. */
        navCheck("botao de buscar paciente nao cobre a explicacao dos modos",
                 !overlaps(patientSearchButton(), patientModeHint()));
        navCheck("nem o aviso de cadastro incompleto",
                 !overlaps(patientSearchButton(), patientMissingLabel()));
        lv_obj_send_event(patientSearchButton(), LV_EVENT_CLICKED, NULL);
        navExpect("cadastro -> buscar paciente", "pacientes");

        /* A tela: escolher uma linha leva ao cadastro COM OS CAMPOS PREENCHIDOS.
         *
         * A versao anterior deste caso conferia hmbl.patient.name — o MODELO —
         * e por isso passou verde enquanto a tela abria em branco. O modelo
         * estava certo; faltava o sentido modelo -> campos. E como esta tela
         * rele os widgets ao tocar "Continuar", os campos vazios apagavam do
         * modelo o paciente recem-escolhido.
         *
         * Agora le o WIDGET. Mesma licao do botao coberto: o que importa e o
         * que chega ao operador, nao o que a variavel diz. */
        loadCalPatientsScreen();
        navCheck("cadastro leva a busca de paciente", visiblePageIs("pacientes"));
        lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "");
        lv_textarea_set_text(patientNameField(), "");
        lv_obj_send_event(calPatientsRow(0), LV_EVENT_CLICKED, NULL);
        navExpect("escolher paciente -> cadastro", "paciente");
        navCheck("o nome aparece NO CAMPO, nao so no modelo",
                 QString(lv_textarea_get_text(patientNameField())).length() > 0);
        navCheck("a data de nascimento tambem",
                 QString(lv_textarea_get_text(patientDobField())).length() > 0);

        /* Peso e altura vem DO EXAME MAIS RECENTE DO ESCOLHIDO (21/09/2026) —
         * nunca os do paciente anterior. Ate esta data este caso exigia o campo
         * VAZIO, que era a regra que fazia peso e altura "nao persistirem"
         * (runPatientPersistTests). A conferencia continua: agora e um aviso
         * com a data no primeiro Continuar, e nao um campo em branco. */
        {
            const patientEntry_t * pe = patientArchiveAt(0);
            const QString esperado = (pe && pe->weightKg) ? QString::number(pe->weightKg)
                                                          : QString();
            navCheck("peso vem do exame mais recente do escolhido",
                     QString(lv_textarea_get_text(patientWeightField())) == esperado);
        }

        /* E "Continuar" NAO pode apagar o que a busca acabou de carregar. Era
         * exatamente o que acontecia: campos vazios sobrescreviam o modelo no
         * primeiro toque. */
        {
            QString noCampo = lv_textarea_get_text(patientNameField());
            lv_obj_send_event(patientContinueButton(), LV_EVENT_CLICKED, NULL);
            navCheck("Continuar preserva o paciente escolhido",
                     QString(hmbl.patient.name) == noCampo && !noCampo.isEmpty());
        }
    }

    /* --- resultado do exame: janela de media e melhores 5 minutos ---
     *
     * O REE que vai para a prescricao nao e o do instante em que se apertou
     * "Finalizar": e a media de um trecho estavel. Ate aqui o aparelho ia da
     * monitoracao direto para a listagem e levava o instantaneo do fim. */
    {
        examFlowAbort();
        examStoreSimFailWrites(false);
        examFlowEnterMonitoring();
        navCheck("gravacao comeca para o teste de resultado",
                 examFlowStartRecording());

        /* 40 amostras a 10 s = 6:40 de exame. */
        for(int i = 0; i < 40; i++) examFlowTick(10000);
        uint32_t id = examFlowFinish();
        navCheck("exame do teste foi salvo", id != 0);

        navCheck("resultado carrega o exame", examResultsLoad(id));
        navCheck("com as amostras gravadas", examResultsSampleCount() == 40);
        navCheck("e com o intervalo do cabecalho",
                 examResultsIntervalSec() == 10);

        /* Melhores 5 minutos = 300 s divididos pelo intervalo DO EXAME, e nao
         * 30 amostras escritas a mao: a 30 s seriam 10. */
        const uint32_t naJanela = 300u / examResultsIntervalSec();
        navCheck("acha os melhores 5 minutos", examResultsBestWindow(5));
        navCheck(qPrintable(QString("a janela tem %1 amostras").arg(naJanela)),
                 examResultsWindowEnd() - examResultsWindowStart() + 1 == naJanela);

        /* Media de sinal constante e o proprio valor, e o CV e zero. Prova que
         * a conta esta certa antes de confiar na busca. */
        {
            const examAverage_t * m = examResultsAverage();
            navCheck("a media usa as 30 amostras da janela", m->samples == 30);
            navCheck("CV de sinal constante e zero",
                     m->cvVO2 < 0.01f && m->cvVCO2 < 0.01f);
            navCheck("a media do REE e plausivel", m->REE > 500.0f);
            navCheck("RQ vem da razao das medias e nao da media das razoes",
                     m->VO2 > 0.0f &&
                     m->RQ > (m->VCO2 / m->VO2) - 0.001f &&
                     m->RQ < (m->VCO2 / m->VO2) + 0.001f);
        }

        /* Mexer na janela muda a media. */
        examResultsSetWindow(0, 9);
        navCheck("janela menor usa menos amostras",
                 examResultsAverage()->samples == 10);

        /* Limites: nao passa do fim, nao inverte, nao fica vazia. */
        examResultsSetWindow(0, 9999);
        navCheck("fim alem do exame para na ultima amostra",
                 examResultsWindowEnd() == 39);
        examResultsSetWindow(30, 5);
        navCheck("limites invertidos nao produzem janela vazia",
                 examResultsAverage()->samples >= 1);
        navCheck("e o inicio nao passa do fim",
                 examResultsWindowStart() <= examResultsWindowEnd());

        /* Exame curto demais nao tem "melhores 5 minutos" — e diz isso, em vez
         * de devolver um trecho menor com o nome errado. */
        examResultsSetWindow(0, 39);
        navCheck("nao ha melhores 60 minutos num exame de 6:40",
                 !examResultsBestWindow(60));
        navCheck("e a janela nao foi mexida pela tentativa",
                 examResultsWindowEnd() == 39);

        /* A tela: os botoes mexem na janela e o numero muda. */
        loadCalResultsScreenFor(id);
        navCheck("finalizar leva ao resultado", visiblePageIs("resultado"));
        {
            uint32_t antes = examResultsWindowStart();
            lv_obj_send_event(calResultsStartPlus(), LV_EVENT_CLICKED, NULL);
            navCheck("o botao move o inicio da janela",
                     examResultsWindowStart() == antes + 1);
            lv_obj_send_event(calResultsStartMinus(), LV_EVENT_CLICKED, NULL);
            navCheck("e volta", examResultsWindowStart() == antes);

            QString ree1 = QString(lv_label_get_text(calResultsReeLabel()));
            lv_obj_send_event(calResultsBestButton(), LV_EVENT_CLICKED, NULL);
            navCheck("o botao de melhores 5 minutos seleciona 30 amostras",
                     examResultsWindowEnd() - examResultsWindowStart() + 1 == 30);
            navCheck("e o rotulo da janela acompanha",
                     QString(lv_label_get_text(calResultsWindowLabel()))
                         .contains("30"));
            LV_UNUSED(ree1);
        }

        /* --- o ajuste "Intervalo de media" chega ao resultado ---
         *
         * Ate 14/08/2026 as tres chamadas passavam 5 fixo e o dropdown de 1, 5
         * ou 10 min nao chegava a lugar nenhum. O numero afetado e a media que
         * vira prescricao, entao a cadeia e conferida inteira: o ajuste, a
         * janela escolhida, o rotulo do botao e o aviso de exame curto.
         *
         * Este exame tem 40 amostras a 10 s = 6:40. */
        {
            hmbl.settings.general.averageIntervalMin = 1;
            navCheck("janela de media segue o ajuste (1 min)",
                     examResultsWindowMinutes() == 1);
            loadCalResultsScreenFor(id);
            navCheck("a 1 min a janela tem 6 amostras",
                     examResultsWindowEnd() - examResultsWindowStart() + 1 == 6);
            navCheck("e o rotulo do botao diz 1",
                     QString(lv_label_get_text(calResultsBestLabel())).contains("1"));

            hmbl.settings.general.averageIntervalMin = 5;
            loadCalResultsScreenFor(id);
            navCheck("a 5 min a janela volta a 30 amostras",
                     examResultsWindowEnd() - examResultsWindowStart() + 1 == 30);

            /* 10 min > 6:40 de exame: nao ha "melhores 10 minutos" nele. O
             * botao tem de avisar COM O NUMERO PEDIDO — acusar 5 quando o
             * operador escolheu 10 seria trocar um erro por outro. */
            hmbl.settings.general.averageIntervalMin = 10;
            navCheck("exame curto demais para a janela pedida",
                     !examResultsBestWindow(examResultsWindowMinutes()));
            loadCalResultsScreenFor(id);
            lv_obj_send_event(calResultsBestButton(), LV_EVENT_CLICKED, NULL);
            navCheck("o aviso de exame curto traz o numero escolhido",
                     QString(lv_label_get_text(calResultsQualityLabel())).contains("10"));

            /* Valor fora das opcoes cai no padrao, e nao propaga lixo para a
             * conta que vira prescricao. */
            hmbl.settings.general.averageIntervalMin = 7;
            navCheck("valor fora das opcoes cai em 5",
                     examResultsWindowMinutes() == 5);

            resetSettings();
        }

        /* --- o numero escolhido tem de SAIR do aparelho ---
         *
         * A tela calculava a media dos melhores 5 minutos e o CSV exportava so
         * as amostras cruas: quem abrisse a planilha teria de refazer a media
         * na mao, sem saber qual trecho foi escolhido. O numero que vira
         * prescricao nao saia do equipamento. */
        {
            examResultsLoad(id);
            examResultsBestWindow(5);
            const examAverage_t * m = examResultsAverage();
            int reeEsperado = (int)(m->REE + 0.5f);

            QString csv = "C:/dev/nav_export.csv";
            QFile::remove(csv);
            navCheck("exportar com resumo funciona",
                     examResultsExportCsv(id, csv.toLocal8Bit().constData()));

            QFile f(csv);
            navCheck("o arquivo foi criado", f.open(QIODevice::ReadOnly));
            QString txt = QString::fromLocal8Bit(f.readAll());
            f.close();

            navCheck("o CSV traz o intervalo de media",
                     txt.contains("Intervalo de media"));
            navCheck("o CSV traz o REE medio", txt.contains("REE medio"));
            navCheck("o CSV traz os dois CV",
                     txt.contains("CV VO2") && txt.contains("CV VCO2"));
            /* "descartadas" e nao "suspeitas": desde 18/08/2026 elas saem da
             * media em vez de so serem contadas, e o rotulo tem de dizer isso.
             * Um CSV que continuasse dizendo "suspeitas" faria pensar que o
             * numero acima ainda as contem. */
            navCheck("o CSV diz quantas foram descartadas",
                     txt.contains("Amostras descartadas da media"));
            /* O valor, e nao so o rotulo: rotulo presente com numero errado e
             * pior que rotulo ausente. */
            navCheck("e o REE do arquivo e o da tela",
                     txt.contains(QString("REE medio (kcal/dia);%1").arg(reeEsperado)));
            navCheck("as amostras cruas continuam la",
                     txt.contains("Tempo (s);REE (kcal/dia)"));

            /* Janela diferente tem de produzir arquivo diferente. */
            examResultsSetWindow(0, 4);
            int reeCurto = (int)(examResultsAverage()->REE + 0.5f);
            QFile::remove(csv);
            examResultsExportCsv(id, csv.toLocal8Bit().constData());
            QFile g(csv);
            g.open(QIODevice::ReadOnly);
            QString txt2 = QString::fromLocal8Bit(g.readAll());
            g.close();
            navCheck("mudar a janela muda o que sai no CSV",
                     txt2.contains(QString("Amostras na media;5")));
            LV_UNUSED(reeCurto);

            /* --- exportar OUTRO exame nao pode levar a janela deste ---
             *
             * Com a janela de 5 amostras ainda escolhida aqui, exportar um
             * exame diferente tem de produzir a janela DELE. Carimbar a do
             * exame aberto seria um numero errado com cara de escolhido, e
             * ninguem que abrisse a planilha teria como perceber. */
            examFlowAbort();
            examFlowEnterMonitoring();
            uint32_t outroId = 0;
            if(examFlowStartRecording()) {
                for(int i = 0; i < 60; i++) examFlowTick(10000);
                outroId = examFlowFinish();
            }
            navCheck("segundo exame para o teste de exportacao", outroId != 0);

            /* Volta a janela curta no PRIMEIRO exame. */
            examResultsLoad(id);
            examResultsSetWindow(0, 4);
            navCheck("a janela curta esta escolhida no primeiro exame",
                     examResultsAverage()->samples == 5);

            QFile::remove(csv);
            navCheck("exportar o outro exame funciona",
                     examResultsExportCsv(outroId, csv.toLocal8Bit().constData()));
            QFile h2(csv);
            h2.open(QIODevice::ReadOnly);
            QString txt3 = QString::fromLocal8Bit(h2.readAll());
            h2.close();

            navCheck("o outro exame sai com a janela DELE, nao com a do aberto",
                     !txt3.contains("Amostras na media;5"));
            navCheck("e a janela dele e a dos melhores 5 minutos",
                     txt3.contains("Amostras na media;30"));

            /* E o exame que estava aberto na tela continua aberto, com a mesma
             * janela: exportar da lista nao pode trocar por baixo o que a tela
             * de resultado esta mostrando. */
            navCheck("exportar outro exame nao troca o exame aberto",
                     examResultsId() == id);
            navCheck("nem a janela escolhida nele",
                     examResultsAverage()->samples == 5);

            QFile::remove(csv);
        }

        /* O caminho real: finalizar um exame cai no resultado. */
        examFlowAbort();
        examFlowEnterMonitoring();
        if(examFlowStartRecording()) {
            for(int i = 0; i < 40; i++) examFlowTick(10000);
            lv_obj_send_event(calorimeterRecordButton(), LV_EVENT_CLICKED, NULL);
        }
        navExpect("finalizar exame -> resultado", "resultado");
    }

    /* --- avisos de licenca ---
     *
     * Nao e enfeite: MIT e BSD-3-Clause exigem que o aviso de copyright e o
     * texto da permissao acompanhem o software distribuido, e um firmware num
     * equipamento e uma copia. Sem esta tela ou o equivalente impresso, a
     * distribuicao esta em desacordo com as licencas. */
    loadCalServiceScreen();
    lv_obj_send_event(lv_obj_get_parent(calServiceLicensesLabel()),
                      LV_EVENT_CLICKED, NULL);
    navExpect("servico -> licencas", "licencas");
    navCheck("botao de licencas recebe o proprio toque",
             whoGetsTouchAt(lv_obj_get_parent(calServiceLicensesLabel()))
                 == lv_obj_get_parent(calServiceLicensesLabel()));
    {
        /* Desde 13/11/2026 o texto e dividido em blocos de paragrafos, um
         * rotulo por bloco. O que a tela MOSTRA e a soma dos rotulos; juntados
         * de volta pela linha em branco onde foram cortados, tem de dar a
         * constante caractere a caractere: nada perdido nem alterado (RS-IHM-10). */
        QByteArray junto;
        for(uint32_t i = 0; i < calLicensesParagraphCount(); i++) {
            if(i) junto += "\n\n";
            junto += lv_label_get_text(calLicensesParagraph(i));
        }
        navCheck("RS-IHM-10: os blocos das licencas, juntados, sao o texto legal inteiro, caractere a caractere",
                 calLicensesParagraphCount() > 1 && junto == QByteArray(calLicensesSource()));
        /* E o que faz o arraste ser leve: nenhum rotulo chega a 1024 px, a
         * faixa em que o LVGL refaz as quebras de linha a cada quadro. */
        lv_obj_update_layout(calLicensesBox());
        int32_t maior = 0;
        for(uint32_t i = 0; i < calLicensesParagraphCount(); i++)
            maior = LV_MAX(maior, lv_obj_get_height(calLicensesParagraph(i)));
        navLog << QString("      licencas: %1 blocos, o mais alto com %2 px").arg(calLicensesParagraphCount()).arg(maior);
        navCheck("licencas: o texto e dividido em blocos e nenhum chega a 1024 px de altura (arraste leve)",
                 calLicensesParagraphCount() > 1 && maior > 0 && maior < 1024);

        /* A TELA, e nao o modelo (revisao independente de 13/11/2026). O caso
         * acima junta o texto dos rotulos; esconder um bloco, achatar a altura
         * dele ou inverter a coluna passariam verdes ali. Aqui: cada bloco
         * visivel, com a altura do proprio texto (nada cortado), um embaixo do
         * outro, e entre dois blocos exatamente uma linha em branco -- a linha
         * em branco onde o texto foi cortado. */
        const int32_t linha = lv_font_get_line_height(&lv_font_tt_16);
        bool visiveis = true, inteiros = true, emOrdem = true, vaoCerto = true;
        int32_t fimAnterior = 0;
        for(uint32_t i = 0; i < calLicensesParagraphCount(); i++) {
            lv_obj_t * lb = calLicensesParagraph(i);
            if(lv_obj_has_flag(lb, LV_OBJ_FLAG_HIDDEN)) visiveis = false;
            lv_point_t sz;
            lv_text_get_size(&sz, lv_label_get_text(lb), &lv_font_tt_16,
                             lv_obj_get_style_text_letter_space(lb, LV_PART_MAIN),
                             lv_obj_get_style_text_line_space(lb, LV_PART_MAIN),
                             lv_obj_get_content_width(lb), LV_TEXT_FLAG_NONE);
            lv_area_t a;
            lv_obj_get_coords(lb, &a);
            if(lv_area_get_height(&a) != sz.y) inteiros = false;
            if(i > 0) {
                if(a.y1 <= fimAnterior) emOrdem = false;
                if(a.y1 - fimAnterior != linha) vaoCerto = false;
            }
            fimAnterior = a.y2 + 1;
        }
        navLog << QString("      licencas na tela: visiveis %1, inteiros %2, em ordem %3, vao de uma linha (%4 px) %5")
                      .arg(visiveis).arg(inteiros).arg(emOrdem).arg(linha).arg(vaoCerto);
        navCheck("RS-IHM-10: na tela, cada bloco das licencas aparece inteiro, na ordem, com uma linha em branco entre eles",
                 calLicensesParagraphCount() > 1 && visiveis && inteiros && emOrdem && vaoCerto);
        QString txt = QString::fromUtf8(junto);
        navCheck("o aviso do LVGL esta presente", txt.contains("LVGL Kft"));
        navCheck("o aviso do stb_truetype esta presente", txt.contains("Sean Barrett"));
        navCheck("o aviso da ST esta presente", txt.contains("STMicroelectronics"));
        /* O texto da permissao, e nao so o nome da licenca: e o que a licenca
         * manda reproduzir. */
        navCheck("o texto da permissao MIT esta presente",
                 txt.contains("Permission is hereby granted"));
        navCheck("o texto do BSD-3-Clause esta presente",
                 txt.contains("Redistribution and use in source and binary forms"));
        navCheck("a isencao de garantia esta presente",
                 txt.contains("WITHOUT WARRANTY OF ANY KIND"));
        /* A fonte vai EMBUTIDA no binario (gl_system_font.c e o proprio TTF,
         * byte a byte o Ubuntu-Regular), e a UFL manda a licenca acompanhar a
         * fonte em qualquer redistribuicao. Ficou de fora ate 21/08/2026. */
        navCheck("o aviso da fonte Ubuntu esta presente",
                 txt.contains("Canonical Ltd"));
        navCheck("o texto da UFL esta presente",
                 txt.contains("UBUNTU FONT LICENCE Version 1.0"));
        navCheck("a condicao que obriga a incluir a licenca esta presente",
                 txt.contains("must contain the above copyright"));
        /* A NemaGFX e um BINARIO PROPRIETARIO da Think Silicon linkado no
         * firmware do U5 desde 26/08/2026. O cabecalho dela pede que o aviso
         * acompanhe "all copies or substantial portions" -- e um firmware
         * gravado e uma copia, exatamente como vale para MIT e BSD-3. */
        navCheck("o aviso da NemaGFX esta presente",
                 txt.contains("Think Silicon"));
        navCheck("o texto da permissao da NemaGFX esta presente",
                 txt.contains("copies of the Materials"));
        /* As tres que ficaram de fora ate 14/10/2026 (DOC-SW-06 §1.1): estao
         * ligadas no firmware, mas nao compilam aqui, entao so a tela as cita. */
        navCheck("RS-IHM-10: o aviso da String, LGPL 2.1, esta presente",
                 txt.contains("Copyright 2011, Paul Stoffregen")
                 && txt.contains("version 2.1 of the License")
                 && txt.contains("but WITHOUT ANY WARRANTY"));
        navCheck("RS-IHM-10: o aviso do BQ24295, LGPL, esta presente",
                 txt.contains("VIDI-X_BQ24295")
                 && txt.contains("This project continues to be licensed under the GNU Lesser General Public"));
        navCheck("RS-IHM-10: o aviso do BQ27441, SparkFun e MIT, esta presente",
                 txt.contains("Copyright (c) 2016 SparkFun Electronics, Inc.")
                 && txt.contains("SparkFun_BQ27441_Arduino_Library"));
    }
    /* Estar na string nao e estar na tela: o texto cresceu um terco e os
     * avisos novos sao os ultimos. Rolada a caixa ate o fim, a ultima letra
     * tem de cair dentro da area visivel dela. */
    {
        loadCalLicensesEndDemo();
        lv_obj_t * caixa = calLicensesBox();
        lv_obj_update_layout(caixa);
        lv_obj_t * ultimo = calLicensesParagraph(calLicensesParagraphCount() - 1u);
        const char * t = lv_label_get_text(ultimo);
        const uint32_t n = (uint32_t)lv_strlen(t);
        lv_point_t p = {0, 0};
        lv_label_get_letter_pos(ultimo, n >= 2 ? n - 2 : 0, &p);
        lv_area_t lb, cx;
        lv_obj_get_content_coords(ultimo, &lb);
        lv_obj_get_content_coords(caixa, &cx);
        const int32_t topo = lb.y1 + p.y;
        const int32_t pe   = topo + lv_font_get_line_height(
                                 lv_obj_get_style_text_font(ultimo, LV_PART_MAIN));
        navCheck("RS-IHM-10: rolada ate o fim, a ultima linha das licencas aparece dentro da caixa",
                 n > 2 && topo >= cx.y1 && pe <= cx.y2 + 1);
    }

    /* --- equacoes de predito ---
     *
     * Ate aqui Harris-Benedict estava fixa no codigo: uma decisao clinica
     * escondida no firmware. Sao seis, e a escolha muda a referencia contra a
     * qual o REE medido e julgado. */
    {
        predictedSelect(PRED_HARRIS_BENEDICT);
        setPatientModel("07/02/1990", 80, 180, MALE);

        navCheck("padrao e Harris-Benedict",
                 predictedSelected() == PRED_HARRIS_BENEDICT);
        navCheck("nao falta campo para Harris-Benedict com cadastro completo",
                 predictedMissingFields() == 0);

        float hb = predictedREE();
        navCheck("Harris-Benedict devolve valor plausivel",
                 hb > 1200.0f && hb < 2600.0f);

        /* ESPEN e 25 kcal/kg: com 80 kg, 2000 exatos. Vale como prova de que a
         * selecao chega ao calculo, e nao so ao dropdown. */
        predictedSelect(PRED_ESPEN);
        float espen = predictedREE();
        navCheck("trocar a equacao muda o predito", espen != hb);
        navCheck("ESPEN e 25 kcal/kg", espen > 1999.0f && espen < 2001.0f);

        /* Cada equacao pede dados diferentes, e isso e visivel: sem altura nem
         * data de nascimento, Harris-Benedict nao tem predito e ESPEN tem. */
        setPatientModel("", 80, 0, MALE);
        predictedSelect(PRED_HARRIS_BENEDICT);
        navCheck("sem altura e idade, Harris-Benedict nao tem predito",
                 predictedREE() == 0.0f);
        navCheck("e a tela sabe o que falta",
                 (predictedMissingFields() & PRED_NEED_HEIGHT) != 0 &&
                 (predictedMissingFields() & PRED_NEED_AGE) != 0);

        predictedSelect(PRED_ESPEN);
        navCheck("ESPEN da predito so com o peso", predictedREE() > 1999.0f);
        navCheck("e nao acusa campo faltando", predictedMissingFields() == 0);

        /* Sexo nao informado barra as que dependem dele. */
        setPatientModel("07/02/1990", 80, 180, UNKNOW);
        predictedSelect(PRED_MIFFLIN);
        navCheck("sexo nao informado barra Mifflin", predictedREE() == 0.0f);
        predictedSelect(PRED_ESPEN);
        navCheck("mas nao barra ESPEN, que nao usa sexo", predictedREE() > 0.0f);

        /* As seis existem e nenhuma devolve absurdo com cadastro completo. */
        setPatientModel("07/02/1990", 80, 180, MALE);
        bool todasPlausiveis = true;
        for(uint32_t i = 0; i < PRED_COUNT; i++) {
            predictedSelect((predictedEq_t)i);
            float v = predictedREE();
            if(v < 1000.0f || v > 3500.0f) todasPlausiveis = false;
        }
        navCheck("as seis equacoes dao valor plausivel para adulto de 80 kg",
                 todasPlausiveis);

        /* O dropdown dos ajustes chega ao modulo. */
        predictedSelect(PRED_HARRIS_BENEDICT);
        loadCalSettingsScreen();
        lv_dropdown_set_selected(calSettingsPredDropdown(), (uint32_t)PRED_OWEN);
        lv_obj_send_event(calSettingsPredDropdown(), LV_EVENT_VALUE_CHANGED, NULL);
        navCheck("o dropdown dos ajustes troca a equacao",
                 predictedSelected() == PRED_OWEN);

        /* E a selecao sobrevive a troca de idioma, como o mes do relogio. */
        {
            systemLang_t antes = IDIOM;
            IDIOM = ENGLISH;
            i18nRetranslateAll();
            navCheck("trocar de idioma nao zera a equacao escolhida",
                     lv_dropdown_get_selected(calSettingsPredDropdown())
                         == (uint32_t)PRED_OWEN);
            IDIOM = antes;
            i18nRetranslateAll();
        }
        predictedSelect(PRED_HARRIS_BENEDICT);
    }

    /* --- todo clicavel de todas as telas recebe o proprio toque ---
     *
     * Generaliza para as 25 telas o que existia para tres botoes de uma. Usa a
     * mesma lista do tour de capturas, para nao existirem duas listas de telas
     * que possam divergir.
     *
     * O ganho sobre lv_obj_send_event() e o mesmo dos tres casos originais, em
     * escala: o evento chega ao widget coberto, o dedo nao. A superficie
     * cresceu muito desde 10/08 — limites de alarme, fatores, resultado, busca
     * de paciente, licencas e os dois estados novos do cartao entraram depois. */
    {
        int total = 0, pequenos = 0, zonaRuim = 0, telasZona = 0;
        /* PEN-136: tela que abre sem pagina visivel era pulada calada, e o nome
         * do caso dizia "das 43 telas" mesmo assim. Agora as modais e as sem
         * pagina sao contadas, e tela sem pagina e acusada pelo nome. */
        int modais = 0, semPagina = 0;
        QStringList nomesSemPagina;
        for(int i = 0; i < S_TOUR_N; i++) {
            if(s_tour[i].modal) { modais++; continue; }   /* ver o comentario em s_tour */

            guiShowPage(NULL);
            simSensorsSetMute(false);
            s_tour[i].load();

            lv_obj_t * page = visiblePageObj();   /* PEN-136: sem pagina e acusada */
            if(!page) {
                semPagina++;
                nomesSemPagina << QString(s_tour[i].name);
                continue;
            }

            /* O LAYOUT ANTES DE MEDIR.
             *
             * Sem isto, tela com flex (a lista da busca de paciente) e varrida
             * com as linhas ainda na ORIGEM do container: todas no mesmo
             * retangulo, e a varredura acusa "inalcancavel" onde a tela mostra
             * as linhas separadas. Pior que o falso positivo: no mesmo estado
             * ela fica CEGA para sobreposicao de verdade, que e o unico defeito
             * que esta varredura existe para achar.
             *
             * Apareceu em 11/09/2026 com o arquivo de exames vazio -- o estado
             * do aparelho novo, que e como a Advantech vai comecar. Com o
             * arquivo do desenvolvedor a tela ja tinha sido montada antes e a
             * falha nao aparecia: o resultado dependia do dado. */
            lv_obj_update_layout(page);

            /* CAMADA DE CIMA, e nao a pagina inteira. Painel de informacoes,
             * confirmacao de apagar e teclado cobrem o que esta atras DE
             * PROPOSITO — enquanto um deles esta aberto, o que ficou embaixo
             * nao deve mesmo receber toque, e cobra-lo seria acusar o desenho
             * correto. Varre-se quem esta na frente. */
            lv_obj_t * alvo = page;
            lv_point_t meio = { 400, 240 };
            uint32_t nf = lv_obj_get_child_count(page);
            for(uint32_t k = nf; k > 0; k--) {
                lv_obj_t * f = lv_obj_get_child(page, (int32_t)(k - 1));
                if(lv_obj_has_flag(f, LV_OBJ_FLAG_HIDDEN)) continue;
                if(lv_obj_hit_test(f, &meio)) { alvo = f; break; }
            }

            total += sweepTouch(alvo, alvo, s_tour[i].name);
            pequenos += sweepTouchSize(alvo, alvo, s_tour[i].name);

            /* A ZONA DO GESTO DE SAIDA TEM DE SER NEUTRA EM TODA TELA.
             *
             * O dedo fica 3 s ali, e o LVGL recebe esse aperto. Se houver algo
             * que reaja a toque no canto -- o sino silencia alarme, e mora ao
             * lado --, sair da tela cheia acionaria junto. Neutro = ninguem, a
             * propria barra de estado, ou um clicavel SEM nenhum callback.
             *
             * Com lv_indev_search_obj, e NAO com o hitScan desta bateria: e a
             * funcao que o LVGL usa para decidir quem recebe o aperto, e ela
             * respeita o recorte dos ancestrais. O hitScan nao respeita, e
             * acusava na tela 10 o grafico do quadro de CIMA do tileview, com
             * coordenada logica ate y=75 mas fora da area do tileview. */
            telasZona++;
            /* Com as BORDAS: x=728 e x=799, y=0 e y=39. A grade de antes comecava
             * em x=729 e y=2 e parava antes da ultima linha (revisao, 14/09). */
            QList<int> zxs, zys;
            for(int v = MainWindow::SAIDA_X0; v < 800; v += 9) zxs << v;
            if(zxs.last() != 799) zxs << 799;
            for(int v = 0; v < MainWindow::SAIDA_Y1; v += 9) zys << v;
            if(zys.last() != MainWindow::SAIDA_Y1 - 1) zys << (MainWindow::SAIDA_Y1 - 1);
            for(int zy : zys)
                for(int zx : zxs) {
                    lv_point_t zp = { zx, zy };
                    lv_obj_t * q = lv_indev_search_obj(lv_screen_active(), &zp);
                    if(q && q != StatusBar && lv_obj_get_event_count(q) > 0) {
                        if(zonaRuim++ < 6) {
                            lv_area_t qa; lv_obj_get_coords(q, &qa);
                            navLog << QString("      zona de saida ocupada em %1: (%2,%3) cai em "
                                              "(%4,%5)-(%6,%7), com %8 callback(s)")
                                          .arg(s_tour[i].name).arg(zx).arg(zy)
                                          .arg(qa.x1).arg(qa.y1).arg(qa.x2).arg(qa.y2)
                                          .arg(lv_obj_get_event_count(q));
                        }
                    }
                }
        }
        simSensorsSetMute(false);
        /* PEN-136: o nome conta as telas VARRIDAS, como o da zona de saida
         * abaixo; com S_TOUR_N ele anunciava as modais e as puladas tambem. */
        navCheck(qPrintable(QString("todo clicavel das %1 telas varridas recebe o proprio toque "
                                    "(%2 inalcancavel)").arg(telasZona).arg(total)),
                 total == 0);
        /* A unica tela sem pagina ESPERADA e a abertura: o wd_splashPage nao
         * esta em visiblePageObj() e nao tem nada que reaja a toque (splash.c,
         * sem add_event_cb). Qualquer outra que abrir sem pagina fica vermelha
         * aqui com o nome, em vez de sumir da varredura. */
        navCheck(qPrintable(QString("PEN-136: toda tela nao modal do tour foi varrida, "
                                    "menos a abertura (%1 de %2; %3 modal(is) fora; sem pagina: %4)")
                                .arg(telasZona).arg(S_TOUR_N).arg(modais)
                                .arg(nomesSemPagina.isEmpty() ? QString("nenhuma")
                                                              : nomesSemPagina.join(", "))),
                 nomesSemPagina == QStringList{ QStringLiteral("16-abertura") }
                     && semPagina == 1 && telasZona + modais + semPagina == S_TOUR_N
                     && telasZona > 0);
        navCheck(qPrintable(QString("todo comando tem alvo de %1 px (%2 menor)")
                                .arg(TOUCH_MIN).arg(pequenos)),
                 pequenos == 0);
        /* Conta as telas VARRIDAS, e nao o tamanho do tour: as modais ficam de
         * fora, e a mensagem dizia "35" varrendo 33 (revisao, 14/09). */
        navCheck(qPrintable(QString("a zona do gesto de saida e neutra nas %1 telas varridas "
                                    "(%2 ponto(s) sobre algo que reage)").arg(telasZona).arg(zonaRuim)),
                 zonaRuim == 0);
    }

    /* --- os tres destinos da tela de ajustes ---
     *
     * Existe porque um botao novo foi posto na posicao exata de outro e o
     * cobriu: a tela de data, hora e idioma ficou inalcancavel e nada acusou.
     * Captura nao pega, porque o tour abre cada tela por atalho e nao pelo
     * caminho de toque. */
    loadCalSettingsScreen();

    /* Os dois botoes do painel da nota, pelo dedo.
     *
     * A varredura das telas pula a 27 (ver s_tour), entao o alcance deles nao
     * seria conferido por ninguem. E e justamente onde o risco mora: o painel
     * divide a tela com um teclado de 232 px, e ja nasceu com a borda de baixo
     * atras dele. */
    {
        examFlowAbort();
        examStoreInstallSimBackend();
        examFlowEnterMonitoring();
        examFlowStartRecording();
        lv_obj_send_event(calorimeterMarkerButton(), LV_EVENT_CLICKED, NULL);

        lv_obj_t * pn = calorimeterNotePanel();
        lv_obj_t * btSalvar = lv_obj_get_child(pn, 3);   /* Anotar */
        lv_obj_t * btSem    = lv_obj_get_child(pn, 4);   /* Sem nota */

        /* Fechado o teclado, o painel esta no meio da tela e o veu cobre o
         * resto: o toque nos graficos de tras tem de parar no veu. */
        lv_obj_update_layout(lv_screen_active());
        lv_area_t gc;
        lv_obj_get_coords(calorimeterNotePanel(), &gc);
        lv_point_t pFora = { 60, 400 };   /* grafico de baixo, fora do painel */
        lv_obj_t * quem = lv_indev_search_obj(lv_screen_active(), &pFora);
        navCheck("com a nota aberta, o toque fora do painel para no veu",
                 quem != NULL && quem != calorimeterNotePanel() &&
                 lv_obj_get_parent(quem) == wd_calorimeterPage &&
                 lv_obj_has_flag(quem, LV_OBJ_FLAG_CLICKABLE) &&
                 lv_obj_get_width(quem) == 800);

        /* E o caso de risco: teclado aberto, painel no alto. */
        lv_obj_send_event(calorimeterNoteTextarea(), LV_EVENT_FOCUSED, NULL);
        lv_obj_update_layout(lv_screen_active());
        navCheck("o painel da nota tem os dois botoes",
                 btSalvar != NULL && btSem != NULL);
        navCheck("o botao Anotar recebe o proprio toque",
                 whoGetsTouchAt(btSalvar) == btSalvar);
        navCheck("o botao Sem nota recebe o proprio toque",
                 whoGetsTouchAt(btSem) == btSem);
        navCheck("o campo da nota recebe o proprio toque",
                 whoGetsTouchAt(calorimeterNoteTextarea()) == calorimeterNoteTextarea());
        /* O painel nao pode cobrir a barra de alarme: com o teclado aberto ela
         * continua sendo o unico anunciador da tela. */
        lv_area_t pa;
        lv_obj_get_coords(pn, &pa);
        navCheck("o painel da nota nao invade a barra de status", pa.y1 >= 44);

        examFlowAbort();
    }

    /* Primeiro o dedo, depois o destino. Enviar o evento ao widget prova que o
     * callback esta ligado; so o teste geometrico prova que da para toca-lo. */
    navCheck("botao de data e hora recebe o proprio toque",
             whoGetsTouchAt(calSettingsDateButton()) == calSettingsDateButton());
    navCheck("botao de calibracao recebe o proprio toque",
             whoGetsTouchAt(calSettingsCalibButton()) == calSettingsCalibButton());
    navCheck("botao de servico recebe o proprio toque",
             whoGetsTouchAt(calSettingsSvcButton()) == calSettingsSvcButton());

    lv_obj_send_event(calSettingsDateButton(), LV_EVENT_CLICKED, NULL);
    navExpect("ajustes -> data, hora e idioma", "gerais");

    loadCalSettingsScreen();
    lv_obj_send_event(calSettingsCalibButton(), LV_EVENT_CLICKED, NULL);
    navExpect("ajustes -> calibracao", "calibracao-fatores");

    loadCalSettingsScreen();
    lv_obj_send_event(calSettingsSvcButton(), LV_EVENT_CLICKED, NULL);
    navExpect("ajustes -> servico", "servico");

    /* --- fatores de calibracao dos analisadores --- */
    calFactorsRestoreDefaults();
    loadCalCalibScreen();
    navCheck("ajustes levam aos fatores de calibracao", visiblePageIs("calibracao-fatores"));

    /* Padrao de fabrica tem de nascer aprovado: um aparelho que ainda nao foi
     * calibrado nao pode abrir a tela toda vermelha, senao o vermelho perde o
     * sentido quando houver defeito de verdade. */
    navCheck("padroes de fabrica ficam todos na faixa", calFactorsAllInRange());
    navCheck("sem calibracao executada nao ha data", calFactorsLastEpoch() == 0);

    /* ...mas nao pode dizer que foi calibrado. */
    navCheck("tela diz que nunca foi calibrado",
             QString(lv_label_get_text(calCalibLastLabel())) == QString(TXT(STR_CAL_NEVER)));

    /* Fator fora da faixa reprova o conjunto e aparece na contagem. */
    calFactorsSet(CAL_F_O2_GAIN, 1500.0f);          /* faixa 800-1200 */
    navCheck("fator fora da faixa e detectado", !calFactorsInRange(CAL_F_O2_GAIN));
    navCheck("um fator fora reprova o conjunto", !calFactorsAllInRange());
    navCheck("a contagem de fora da faixa e 1", calFactorsOutOfRangeCount() == 1);

    loadCalCalibScreen();
    navCheck("o cabecalho mostra quantos estao fora",
             QString(lv_label_get_text(calCalibResultLabel())).startsWith("1 "));

    /* Fator sem faixa nunca reprova: pressao ambiente e registro, nao criterio. */
    calFactorsSet(CAL_F_AMB_PRESS, 99999.0f);
    navCheck("fator sem faixa nao entra na reprovacao",
             calFactorsInRange(CAL_F_AMB_PRESS));
    navCheck("a contagem continua 1", calFactorsOutOfRangeCount() == 1);

    /* ----- B-1: calFactorsSet recusa o que nao pode ser medida (04/09/2026) --
     *
     * A LINHA QUE ESTAS ASSERÇÕES GUARDAM e sutil e cara de perder:
     *
     *   fora da faixa  -> DADO VALIDO. E uma calibracao reprovada, e o
     *                     invariante I-1 manda preservar. Tem de gravar.
     *   nao e medida   -> lixo. NaN, infinito, magnitude absurda. Tem de
     *                     recusar.
     *
     * Um predicado so separa os dois, e apertar o limite de 1e6 para "proteger
     * melhor" quebraria o primeiro caso em silencio -- o aparelho passaria a
     * descartar exatamente a evidencia de que a calibracao falhou. Por isso ha
     * caso POSITIVO aqui, e nao so os negativos.
     *
     * Sem esta guarda, um NaN vindo do driver era gravado pelo calStore e fazia
     * o bloco INTEIRO ser recusado no arranque seguinte, com a tela de Servico
     * culpando "registro corrompido" -- diagnostico apontando para o meio de
     * gravacao quando a causa foi uma amostra ruim. */
    {
        const uint32_t recAntes = calFactorsRecusados();

        navCheck("valor fora da faixa mas finito E aceito (I-1)",
                 calFactorsSet(CAL_F_O2_GAIN, 99999.0f));
        navCheck("e foi mesmo escrito",
                 calFactorsValue(CAL_F_O2_GAIN) == 99999.0f);
        navCheck("aceitar nao conta como recusa",
                 calFactorsRecusados() == recAntes);

        const float guardado = calFactorsValue(CAL_F_O2_GAIN);

        navCheck("NaN e recusado",       !calFactorsSet(CAL_F_O2_GAIN, NAN));
        navCheck("infinito e recusado",  !calFactorsSet(CAL_F_O2_GAIN, INFINITY));
        navCheck("infinito negativo e recusado",
                 !calFactorsSet(CAL_F_O2_GAIN, -INFINITY));
        navCheck("magnitude absurda e recusada",
                 !calFactorsSet(CAL_F_O2_GAIN, 1.0e30f));

        navCheck("recusar NAO altera o valor guardado",
                 calFactorsValue(CAL_F_O2_GAIN) == guardado);
        navCheck("as quatro recusas foram contadas",
                 calFactorsRecusados() == recAntes + 4u);

        /* Id invalido e erro de programacao, nao amostra ruim: recusa sem
         * mexer no contador, que existe para falar do que vem do analisador. */
        navCheck("id invalido e recusado", !calFactorsSet(CAL_F_COUNT, 1.0f));
        navCheck("id invalido nao entra na contagem de amostra ruim",
                 calFactorsRecusados() == recAntes + 4u);
    }

    /* ----- REV-28: as REFERENCIAS do cilindro tambem recusam nao-finito -----
     *
     * O bloco acima cobria calFactorsSet() e so ele. As referencias tinham
     * guarda de FAIXA apenas, e faixa nao pega NaN: `NaN < MIN` e `NaN > MAX`
     * sao ambas falsas, o `if` nao dispara e o valor entra.
     *
     * Isso importa mais que um fator: a referencia e o DIVISOR de toda medida
     * seguinte. Um NaN aqui contamina o exame inteiro.
     *
     * Achado por auditoria independente em 05/09/2026, depois de a esteira ter
     * declarado o bloco de calibracao blindado. Controle negativo obrigatorio:
     * tirar o `!calFactorsIsMeasurable(pct)` de calibration.c tem de deixar as
     * quatro primeiras asserções abaixo VERMELHAS.
     */
    {
        const float o2Antes  = calFactorsRefO2();
        const float co2Antes = calFactorsRefCO2();

        navCheck("refO2: NaN e recusado",       !calFactorsSetRefO2(NAN));
        navCheck("refCO2: NaN e recusado",      !calFactorsSetRefCO2(NAN));
        navCheck("refO2: infinito e recusado",  !calFactorsSetRefO2(INFINITY));
        navCheck("refCO2: infinito negativo e recusado",
                 !calFactorsSetRefCO2(-INFINITY));

        /* A recusa nao pode ser "aceitou e guardou NaN": conferir o VALOR, e
         * nao so o retorno. Sem isto, um setter que retornasse false depois de
         * escrever passaria verde. */
        navCheck("refO2 recusada continua o valor de antes",
                 calFactorsRefO2() == o2Antes);
        navCheck("refCO2 recusada continua o valor de antes",
                 calFactorsRefCO2() == co2Antes);
        navCheck("refO2 guardada nao e NaN",  calFactorsRefO2()  == calFactorsRefO2());
        navCheck("refCO2 guardada nao e NaN", calFactorsRefCO2() == calFactorsRefCO2());

        /* A guarda de faixa continua valendo, e e outra coisa. */
        navCheck("refO2 fora de faixa continua recusada",
                 !calFactorsSetRefO2(CAL_REF_O2_MAX + 1.0f));
        navCheck("refO2 dentro da faixa e aceita",
                 calFactorsSetRefO2(o2Antes));
    }

    /* ----- REV-30: o caminho de LEITURA do calStore, que nao tinha teste -----
     *
     * Com backend em RAM instalado, exercita o que era codigo morto para a
     * bateria: gravar, reler, e recusar bloco corrompido. Ver o cabecalho de
     * calRamBackend, la em cima, para por que em RAM e nao em arquivo.
     */
    {
        calRamLen = 0u;                    /* aparelho novo */
        calStoreInstall(&calRamBackend);

        navCheck("sem bloco gravado, a leitura diz VAZIO",
                 calStoreLoad() == CAL_STORE_EMPTY);

        /* 19.25 esta DENTRO de CAL_REF_O2_MIN..MAX (12.00-20.50) e e
         * distintivo o bastante para ser procurado no bloco adiante. A
         * primeira versao usava 21.0f, fora da faixa: o setter recusava em
         * silencio e a busca no bloco falhava. Conferir o retorno aqui faz o
         * erro aparecer no lugar onde ele acontece. */
        navCheck("referencia de teste dentro da faixa e aceita",
                 calFactorsSetRefO2(19.25f) && calFactorsSetRefCO2(5.0f));
        calFactorsSet(CAL_F_O2_GAIN, 1000.0f);

        navCheck("com backend, gravar devolve verdadeiro",
                 calStoreSaveIfChanged());
        navCheck("e o desfecho da gravacao e OK",
                 calStoreLastSaveResult() == CAL_SAVE_OK);
        navCheck("o backend recebeu bytes", calRamLen > 0u);

        navCheck("reler o bloco recem-gravado devolve OK",
                 calStoreLoad() == CAL_STORE_OK);
        navCheck("e o fator relido e o que foi gravado",
                 calFactorsValue(CAL_F_O2_GAIN) == 1000.0f);

        /* CRC: um unico byte trocado no MEIO do bloco tem de derrubar a
         * leitura. Escolhido um byte da area de dados, e nao do magic, para que
         * quem passe seja o CRC e nao a checagem de assinatura. */
        const uint8_t antes = calRamBuf[40];
        calRamBuf[40] = (uint8_t)(antes ^ 0xFFu);
        navCheck("um byte trocado derruba o bloco pelo CRC",
                 calStoreLoad() == CAL_STORE_REJECTED);
        calRamBuf[40] = antes;
        navCheck("desfeita a corrupcao, o bloco volta a ser aceito",
                 calStoreLoad() == CAL_STORE_OK);

        /* Assinatura: bloco zerado nao e "vazio", e bloco invalido. */
        const uint8_t m0 = calRamBuf[0];
        calRamBuf[0] = (uint8_t)(m0 ^ 0xFFu);
        navCheck("magic errado derruba o bloco",
                 calStoreLoad() == CAL_STORE_REJECTED);
        calRamBuf[0] = m0;

        /* Tamanho: o backend devolve false quando o tamanho nao bate, e isso
         * chega como VAZIO -- nao como bloco ruim. Sao coisas diferentes na
         * tela de Servico. */
        const uint32_t lenBom = calRamLen;
        calRamLen = 1u;
        navCheck("tamanho que nao bate chega como VAZIO",
                 calStoreLoad() == CAL_STORE_EMPTY);
        calRamLen = lenBom;

        /* ---- PLAUSIBILIDADE: bloco BEM FORMADO com referencia NaN ----------
         *
         * Este e o unico caso que exercita isPlausible(), e ele exige um bloco
         * com CRC VALIDO -- senao o CRC recusa antes e o teste nao prova nada.
         * Descoberto por controle negativo: sabotar isPlausible() para `return
         * true` nao deixava NENHUMA asserção vermelha sem este bloco.
         *
         * O offset de refO2 NAO e cravado. Procura-se o padrao de bits do valor
         * conhecido (21.0f) dentro do registro, o que sobrevive a mudanca de
         * layout da struct -- que e privada ao calStore.c. Se o valor nao for
         * achado, a asserção seguinte reprova em vez de passar de graca. */
        float alvo = 19.25f;
        uint8_t alvoBytes[4];
        memcpy(alvoBytes, &alvo, 4);

        int achou = -1;
        for(uint32_t i = 0; i + 4u <= lenBom - 4u; i++) {
            if(calRamBuf[i]   == alvoBytes[0] && calRamBuf[i+1] == alvoBytes[1] &&
               calRamBuf[i+2] == alvoBytes[2] && calRamBuf[i+3] == alvoBytes[3]) {
                achou = (int)i; break;
            }
        }
        navCheck("a referencia gravada foi localizada no bloco", achou >= 0);

        if(achou >= 0) {
            uint8_t bomBloco[256];
            memcpy(bomBloco, calRamBuf, lenBom);

            const float nan_ = NAN;
            memcpy(&calRamBuf[achou], &nan_, 4);
            /* Recalcula o CRC como o firmware faz: tudo menos os 4 ultimos. */
            const uint32_t novoCrc = crc32(calRamBuf, lenBom - 4u);
            memcpy(&calRamBuf[lenBom - 4u], &novoCrc, 4);

            navCheck("bloco com CRC VALIDO e referencia NaN e recusado",
                     calStoreLoad() == CAL_STORE_REJECTED);

            memcpy(calRamBuf, bomBloco, lenBom);
            navCheck("desfeito o NaN, o bloco volta a ser aceito",
                     calStoreLoad() == CAL_STORE_OK);
        }

        /* Devolve o calStore ao estado sem backend, que e como o resto da
         * bateria espera encontra-lo. */
        calRamLen = 0u;
        calStoreInstall(NULL);
    }

    /* ----- A-1: a gravacao passa a ter desfecho observavel (04/09/2026) -----
     *
     * O que mudou nao e "gravou ou nao gravou": e que os motivos de NAO gravar
     * deixaram de ser o mesmo false mudo. Em DEMO=0 nao ha backend, e antes
     * disto uma calibracao terminava com a tela normal e NADA em lugar nenhum
     * podendo observar que nao houve gravacao.
     *
     * As asserções sao agnosticas a haver backend de proposito: com backend o
     * segundo save da NO_CHANGE, sem backend da NO_BACKEND, e as duas sao
     * RESPOSTA. Amarrar num dos dois faria o caso passar a testar o simulador
     * em vez do contrato. */
    {
        const bool            gravou = calStoreSaveIfChanged();
        const calSaveResult_t r      = calStoreLastSaveResult();

        navCheck("depois de tentar gravar, o desfecho nunca e NEVER",
                 r != CAL_SAVE_NEVER);
        navCheck("o bool devolvido e exatamente 'desfecho == OK'",
                 gravou == (r == CAL_SAVE_OK));

        calStoreSaveIfChanged();
        const calSaveResult_t r2 = calStoreLastSaveResult();
        navCheck("regravar sem mudanca da um MOTIVO, nao silencio",
                 r2 == CAL_SAVE_NO_CHANGE || r2 == CAL_SAVE_NO_BACKEND);
    }

    /* Restaurar padroes conserta os valores E apaga a data. */
    calFactorsMarkDone(1000000000u);
    navCheck("marcar calibracao grava a data", calFactorsLastEpoch() != 0);
    lv_obj_send_event(calCalibDefaultsButton(), LV_EVENT_CLICKED, NULL);
    lv_obj_send_event(calCalibConfirmYes(), LV_EVENT_CLICKED, NULL);
    navCheck("restaurar padroes traz tudo para a faixa", calFactorsAllInRange());
    navCheck("restaurar padroes APAGA a data", calFactorsLastEpoch() == 0);

    /* Os botoes de ajuste mexem no valor de verdade e param na faixa. */
    calFactorsRestoreDefaults();
    loadCalCalibScreen();
    {
        float antes = calFactorsRefO2();
        lv_obj_send_event(calCalibRefO2Plus(), LV_EVENT_CLICKED, NULL);
        navCheck("botao + sobe a referencia de O2", calFactorsRefO2() > antes);
        lv_obj_send_event(calCalibRefO2Minus(), LV_EVENT_CLICKED, NULL);
        navCheck("botao - devolve ao valor anterior",
                 calFactorsRefO2() > antes - 0.001f && calFactorsRefO2() < antes + 0.001f);

        /* Levar ao teto e insistir: o botao nao pode passar da faixa. */
        for(int i = 0; i < 600; i++)
            lv_obj_send_event(calCalibRefO2Plus(), LV_EVENT_CLICKED, NULL);
        navCheck("ajuste para no teto da faixa",
                 calFactorsRefO2() <= CAL_REF_O2_MAX + 0.001f);
        navCheck("ajuste chegou ao teto",
                 calFactorsRefO2() > CAL_REF_O2_MAX - 0.02f);

        for(int i = 0; i < 1200; i++)
            lv_obj_send_event(calCalibRefO2Minus(), LV_EVENT_CLICKED, NULL);
        navCheck("ajuste para no piso da faixa",
                 calFactorsRefO2() >= CAL_REF_O2_MIN - 0.001f);
    }
    calFactorsRestoreDefaults();

    /* Referencias do cilindro: fora da faixa admissivel nao entram. */
    navCheck("referencia de O2 dentro da faixa e aceita", calFactorsSetRefO2(16.5f));
    navCheck("referencia de O2 foi aplicada", calFactorsRefO2() > 16.4f);
    navCheck("referencia de O2 fora da faixa e recusada", !calFactorsSetRefO2(99.0f));
    navCheck("recusar nao altera o valor anterior", calFactorsRefO2() > 16.4f);
    navCheck("referencia de CO2 fora da faixa e recusada", !calFactorsSetRefCO2(0.1f));

    calFactorsRestoreDefaults();

    runThemeTests();

    runTouchTests();

    runMagTests();

    runMagB0140Tests();

    runCivilTimeTests();

    runDailyTests();

    runPatientPersistTests();

    runFase1Tests();

    runAuditoriaTests();

    runFase1R2R3Tests();

    runFase1R4Tests();

    runFase1R8Tests();

    runPlausibilidadeTests();

    runFase2R5Tests();

    runFase2R9Tests();

    runP25Tests();

    runP23Tests();

    runPersistenciaTests();

    runAlarmeVisivelTests();

    runSubstratosTests();

    runTecladosTests();

    runTemaAuditoriaTests();

    runPluralTests();

    runSemMedidaTests();
    runMagValidadeTests();
    runMagZeramentoTests();

    runLaudoTests();

    runD10Tests();

    runGravacaoConfigTests();

    runGravaAoEscolherTests();

    runEspelhoGraficosTests();
    runEscalaImagemTests();
    runBrilhoTests();
    runArrastoDirecaoTests();
    runDecisoesRtTests();

    runInterrompidoTests();

    runRelogioSemHoraTests();
    runTelaDoRelogioTests();

    runEstavelResultadoTests();

    runRetomarEncerradoTests();

    runAlarmeContagemTests();

    runAlarmeSinalizacaoTests();

    runToqueDuploTests();

    runPreditoAdultoTests();

    runSubstratosEnergiaTests();

    runProteinaTests();

    runBaixosTecnicosATests();

    runBaixosTecnicosBTests();

    runAuditoriaP1Tests();
    runPendencias0312Tests();
    runPendencias0312bTests();

    runAuditoriaMediosTests();

    runAuditoriaBaixosTests();
    runCacheDeGlifoTests();
    runContadoresTests();
    runTelaParadaTests();
    runEspelhoMarcaTests();
    runMelhoresMinutosTests();

    runRoteiroTests();

    runHeapTests();

    navLog << (navFails ? QString("== FALHOU: %1 ==").arg(navFails)
                        : QString("== tudo certo =="));

    /* Em arquivo e nao qDebug(): com -subsystem,windows o qDebug() vai para o
     * OutputDebugString e so aparece dentro do Qt Creator. Rodando por linha de
     * comando o teste passava mudo, e um resultado que nao da para ler nao e
     * verificacao. */
    QString path = QString::fromLocal8Bit(qgetenv("HM_BL_NAVTEST"));
    if(path.isEmpty() || path == "1") path = "navtest.log";
    QFile f(path);
    if(f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QTextStream ts(&f);
        for(const QString & line : navLog) ts << line << Qt::endl;
    }
}



LvglSimulator * _lvglSimulator;

/* Base de tempo do LVGL. Em vez de somar 16 ms por iteracao (que mentia sempre
 * que o frame demorava mais que isso), entregamos o tempo real decorrido. */
static QElapsedTimer s_tick;

extern "C"
{

lv_indev_t * indev_keypad;

static uint32_t tick_get_cb(void)
{
    return (uint32_t)((s_tickVirtual ? s_tickVirtualMs : s_tick.elapsed()) + s_tickSalto);
}

void flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    /* Render mode DIRECT: px_map sempre aponta para o inicio do framebuffer
     * completo, entao a area alterada nao precisa ser tratada aqui. */
    Q_UNUSED(area);

    _lvglSimulator->update_frame(disp, px_map);
    lv_display_flush_ready(disp);
}

void touchpad_read_cb(lv_indev_t * indev, lv_indev_data_t * indev_data)
{
    Q_UNUSED(indev);

    static int32_t last_x = 0;
    static int32_t last_y = 0;

    /* O TRINCO: um aperto que ainda nao passou por esta leitura conta como
     * apertado UMA vez, mesmo que o dedo ja tenha saido.
     *
     * Este callback le o ESTADO do dedo a cada ~16 ms, e nao os eventos. Um
     * toque mais curto que isso -- apertar e soltar entre duas leituras --
     * nunca era visto: sem PRESSED nao ha RELEASED, e sem os dois nao ha
     * clique. Com toque injetado pelo Windows, um toque de 10 ms clicava 4 de 6
     * vezes. O mouse raramente cai nisso; dedo leve em painel resistivo, sim.
     *
     * Com o trinco a leitura seguinte ve PRESSED, a outra RELEASED, e o LVGL
     * entrega o clique no ponto onde o dedo encostou. */
    const bool dedo = _lvglSimulator->m_left_button_down || _lvglSimulator->m_press_latched;
    _lvglSimulator->m_press_latched = false;

    if(dedo)
    {
        indev_data->point.x = _lvglSimulator->m_last_x;
        indev_data->point.y = _lvglSimulator->m_last_y;
        indev_data->state = LV_INDEV_STATE_PRESSED;
        last_x = indev_data->point.x;
        last_y = indev_data->point.y;
    }
    else
    {
        indev_data->point.x = last_x;
        indev_data->point.y = last_y;
        indev_data->state = LV_INDEV_STATE_RELEASED;
    }
}

/*Will be called by the library to read the mouse*/
void keypad_read(lv_indev_t * indev, lv_indev_data_t * data)
{
    Q_UNUSED(indev);

    static uint32_t last_key = 0;

    /*Get whether the a key is pressed and save the pressed key*/
    if(_lvglSimulator->act_key != 0)
    {
        data->state = LV_INDEV_STATE_PRESSED;
        last_key = _lvglSimulator->act_key;
        _lvglSimulator->act_key = 0;
    }
    else {
        data->state = LV_INDEV_STATE_RELEASED;
    }

    data->key = last_key;
}
}


LvglSimulator::LvglSimulator(int32_t resHor, int32_t resVer, QWidget *parent)
    : QLabel(parent)
    , m_hor(resHor)
    , m_ver(resVer)
{
    _lvglSimulator = this;

    /* LV_COLOR_DEPTH 16 -> o framebuffer do LVGL ja e RGB565, mesmo formato do
     * QImage::Format_RGB16. A copia por pixel com lv_color_to32() da versao
     * antiga era desnecessaria e custava caro a cada frame. */
    m_screenBuffer = new QImage(resHor, resVer, QImage::Format_RGB16);

    const size_t fbBytes = (size_t)resHor * (size_t)resVer * 2u;
    m_fb1 = (uint8_t *)malloc(fbBytes);
    m_fb2 = (uint8_t *)malloc(fbBytes);

    /* Mesma ordem de Core/Src/main.c. initTTfont() TEM de vir depois de
     * lv_init() e antes de lv_display_create(): LV_FONT_DEFAULT e lv_font_tt_14,
     * e o LVGL ja cria labels durante lv_display_create() (o monitor do
     * LV_USE_SYSMON). Com o motor TrueType sem inicializar, isso desreferencia
     * a fonte vazia e o programa morre no arranque. */
    s_tick.start();
    s_tickVirtual = !qgetenv("HM_BL_SHOTS").isEmpty();   /* ver s_tickVirtual */
    perf_init();
    lv_init();
    lv_tick_set_cb(tick_get_cb);
    initTTfont();

    m_display = lv_display_create(resHor, resVer);
    lv_display_set_flush_cb(m_display, flush_cb);
    lv_display_set_buffers(m_display, m_fb1, m_fb2, (uint32_t)fbBytes,
                           LV_DISPLAY_RENDER_MODE_DIRECT);
    /* Os contadores de quadro da bancada 2, os mesmos do firmware: a bateria
     * confere por eles o que cada tela pede para desenhar. */
    perfDisplayAttach(m_display);

    lv_indev_t * indev_pointer = lv_indev_create();
    lv_indev_set_type(indev_pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev_pointer, touchpad_read_cb);

    /*Register a keypad input device*/
    indev_keypad = lv_indev_create();
    lv_indev_set_type(indev_keypad, LV_INDEV_TYPE_ENCODER);
    lv_indev_set_read_cb(indev_keypad, keypad_read);

    /* Persistencia — ANTES de main_app(), porque o SplashInit chama
     * settingsStoreLoad() e calStoreLoad() ali dentro.
     *
     * NAO instalada nos modos automaticos: navtest e captura precisam partir
     * sempre do mesmo estado, e carregar o que o desenvolvedor deixou na
     * sessao anterior tornaria os dois irreproduziveis. HM_BL_LANG tambem
     * desliga, senao o idioma gravado disputaria com o pedido na linha de
     * comando.
     *
     * A calibracao sai junto pelo mesmo motivo, e por mais um: o navtest passa
     * pela tela de calibracao, que carimba o desfecho ao terminar. Com backend
     * instalado, cada rodada do navtest gravaria uma calibracao no disco do
     * desenvolvedor. */
    if(qgetenv("HM_BL_NAVTEST").isEmpty() &&
       qgetenv("HM_BL_SHOTS").isEmpty() &&
       qgetenv("HM_BL_LANG").isEmpty()) {
        settingsStoreInstallSimBackend();
        calStoreInstallSimBackend();
        alarmStoreInstallSimBackend();
    }

    /* Tema pela linha de comando: HM_BL_THEME=ardosia|claro|contraste.
     *
     * ANTES do main_app(), e nao depois como o HM_BL_LANG logo abaixo. A cor de
     * cada widget e resolvida quando o widget e CONSTRUIDO, e quem constroi e o
     * main_app(); chamar depois deixaria a tela com dois temas ao mesmo tempo —
     * o mesmo motivo pelo qual o seletor de ajustes usa themeSetPending().
     *
     * Existe para a captura: sao 35 telas por tema, e revisar tema novo sem
     * poder ve-lo inteiro e opinar, nao verificar.
     *
     * Sem backend de persistencia instalado (o caso da captura e do navtest) o
     * settingsStoreLoad() do SplashInit devolve false e nao desfaz isto. */
    {
        const QByteArray quer = qgetenv("HM_BL_THEME").trimmed().toLower();
        if(!quer.isEmpty()) {
            bool achou = false;
            for(int i = 0; i < THEME_COUNT; i++) {
                if(quer == themeName((themeId_t)i)) {
                    themeSet((themeId_t)i);
                    achou = true;
                    break;
                }
            }
            /* Nome errado NAO cai calado no padrao: a captura sairia inteira no
             * tema errado e ninguem notaria ate comparar 35 imagens. */
            if(!achou) {
                qDebug().noquote() << "HM_BL_THEME desconhecido:" << quer
                                   << "-- temas validos:";
                for(int i = 0; i < THEME_COUNT; i++)
                    qDebug().noquote() << "   " << themeName((themeId_t)i);
                ::exit(2);
            }
            qDebug().noquote() << "tema da captura:" << themeName(themeActive());
        }
    }

    /* Backend de armazenamento SEMPRE, nao so no modo de demonstracao. Ficava
     * dentro de simulateExamRecording(), que so roda com HM_BL_EXAM_CSV
     * definida — sem ela o examStore ficava sem backend, examStoreBegin()
     * falhava na primeira linha e o botao "Iniciar gravacao" nao fazia nada
     * nem mudava o estado.
     *
     * ANTES do main_app, como em main.c (AUD-CORE-APP-001): o SplashInit procura
     * nele o exame que um reinicio interrompeu. Depois, a procura achava o
     * armazenamento vazio, e o simulador nunca avisava nada. */
    examStoreInstallSimBackend();
    if(!qgetenv("HM_BL_NAVTEST").isEmpty()) ap1DeixaExameAberto();

    main_app();
    ab043Enlace = alarmsTechActive(ALARM_TECH_SENSOR_LINK);

    /* Idioma pela linha de comando: HM_BL_LANG=en|es|pt.
     *
     * Existe para capturar as 23 telas em cada idioma sem navegar ate os
     * ajustes a cada vez. Rotulo cortado por traducao mais longa nao aparece em
     * compilacao nem no navtest — so olhando —, e ate 14/08/2026 se descobria
     * um de cada vez, por acaso, enquanto se conferia outra coisa.
     *
     * DEPOIS de main_app() e sem chamar i18nRetranslateAll(). Os dois lados
     * importam:
     *
     *   - depois, porque main_app() carrega as configuracoes e sobrescreve o
     *     idioma; posto antes, a captura saia toda em portugues sem reclamar;
     *   - sem retraduzir, porque as telas so nascem depois, uma por tick dentro
     *     do SplashTask. Chamar i18nRetranslateAll() aqui pega ponteiro nulo e
     *     o processo morre calado (exit 3) — mesma armadilha que o comentario
     *     do tick ja registrava para o teste de navegacao.
     *
     * Como as telas se montam adiante, basta o idioma estar posto agora.
     * Nao muda nada sem a variavel definida. */
    {
        const QByteArray lang = qgetenv("HM_BL_LANG").toLower();
        if(lang == "en")      IDIOM = ENGLISH;
        else if(lang == "es") IDIOM = SPANISH;
        else if(lang == "pt") IDIOM = PORTUGUESE;
    }

    /* Backend de armazenamento SEMPRE, nao so no modo de demonstracao. Ficava
     * dentro de simulateExamRecording(), que so roda com HM_BL_EXAM_CSV
     * definida — sem ela o examStore ficava sem backend, examStoreBegin()
     * falhava na primeira linha e o botao "Iniciar gravacao" nao fazia nada
     * nem mudava o estado. */
    examStoreInstallSimBackend();

    simulateSensorsStart();

    /* Exercita FW04/FW05 quando HM_BL_EXAM_CSV aponta para um destino. */
    {
        QString csv = QString::fromLocal8Bit(qgetenv("HM_BL_EXAM_CSV"));
        if(!csv.isEmpty()) simulateExamRecording(csv.toLocal8Bit().constData());
    }

    m_navTest = !qgetenv("HM_BL_NAVTEST").isEmpty();

    m_shotDir = QString::fromLocal8Bit(qgetenv("HM_BL_SHOTS"));
    if(!m_shotDir.isEmpty()) QDir().mkpath(m_shotDir);

    /* Uma tela do tour aberta NO ARRANQUE: HM_BL_TOUR=<1..N>, o numero do
     * prefixo do nome ("30" abre a 30-grafico-no-passado).
     *
     * Existe para o toque real (tools/toque-real-windows.py --arrasto). Da tela
     * 16 em diante o tour so se alcanca por PageDown ou PageUp, uma tecla por
     * tela, e desde o R8-02 as teclas sao recusadas com exame gravando: a tela
     * 14 do roteiro deixa um gravando, e o percurso para nela (visto em
     * 07/10/2026); vindo de tras, para na 39.
     * E a tela 30 e o unico jeito de ter, em segundos, um exame gravando com
     * mais de uma janela de historia: pelo fluxo real sao mais de dez minutos
     * de relogio, porque o tempo do exame e o tempo real (R-4, decisao D-4).
     *
     * NAO E OUTRA PORTA PARA O TOUR. Vale uma vez, quando o splash acaba e
     * ainda nao ha exame; abre por tourOpen(), a mesma funcao das teclas, com a
     * mesma guarda. Fora da captura e da bateria, que tem roteiro proprio.
     *
     * Numero errado NAO cai calado na tela inicial, pela razao do HM_BL_THEME:
     * o teste tocaria a tela errada achando que era a pedida. */
    {
        const QByteArray quer = qgetenv("HM_BL_TOUR").trimmed();
        if(!quer.isEmpty() && m_shotDir.isEmpty() && !m_navTest) {
            bool ok = false;
            const int n = quer.toInt(&ok);
            if(!ok || n < 1 || n > S_TOUR_N) {
                qDebug().noquote() << "HM_BL_TOUR desconhecido:" << quer
                                   << "-- vale de 1 a" << S_TOUR_N;
                ::exit(2);
            }
            m_tourInicial = n - 1;
        }
    }

    /* Pendrive com exames (exames_usb.h). Fora da captura e da bateria, que
     * precisam ser deterministicas: um pendrive esquecido na porta mudaria o
     * que as duas veem, e a bateria passaria ou falharia conforme a mesa. */
    if(m_shotDir.isEmpty() && !m_navTest) {
        m_desdeInicio.start();
        m_usbTimer.setInterval(2000);
        connect(&m_usbTimer, &QTimer::timeout, this, &LvglSimulator::usbVerifica);
        m_usbTimer.start();
    }

    /* Agendamento dirigido pelo proprio LVGL.
     *
     * Um QTimer periodico nao funciona bem aqui. Com 16 ms (igual a
     * LV_DEF_REFR_PERIOD) e a granularidade grossa do timer do Windows, um tick
     * que chega um fio cedo faz o LVGL adiar o redesenho para o tick seguinte:
     * o periodo vira 2-3 ticks e caem-se para ~22 fps, mesmo com o quadro
     * custando so ~1,7 ms. Encurtar o periodo tambem nao resolve: a 1 ms sao
     * 1000 eventos/s inundando o laco de eventos, os eventos de repintura ficam
     * para tras e o resultado piora (~39 fps).
     *
     * lv_timer_handler() devolve quantos ms faltam ate o proximo temporizador
     * vencer. Reagendando com esse valor acordamos na hora exata, sem batimento
     * e sem inundar a fila. O teto de 16 ms garante que nunca dormimos mais que
     * um quadro. */
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &LvglSimulator::tick);
    m_timer.start(0);
}

LvglSimulator::~LvglSimulator()
{
    m_timer.stop();
    delete m_screenBuffer;
    free(m_fb1);
    free(m_fb2);
}

/* Reparticao do custo de entregar o quadro ao Qt, por tick. Sao estes tres
 * numeros que mostraram, em 21/08/2026, que o pico chamado de "render" era
 * quase todo redimensionamento, e nao desenho. Ver perfReportMax(). */
static uint32_t s_cpy_us, s_scale_us, s_pix_us;

void LvglSimulator::tick()
{
    /* Mesma instrumentacao que Core/Src/main.c faz no laco do MCU, para que a
     * tela de performance mostre algo tambem no simulador. Os numeros aqui vem
     * de clock() (ver perf_measure.h) e nao sao comparaveis com o hardware. */
    g_perf.flush_us = 0u;
    s_cpy_us = s_scale_us = s_pix_us = 0u;
    uint32_t t_render_start = perf_start();

    /* O relogio do exame, pelo mesmo examTimerTick() que o main.c do firmware
     * chama (R-4, decisao D-4). O delta sai do tique do LVGL, que aqui e o
     * QElapsedTimer do simulador. A bateria roda DENTRO deste tick(), entao
     * enquanto ela roda isto nao e chamado: cada caso injeta o delta que quer. */
    if(s_tickVirtual) s_tickVirtualMs += CAPTURA_MS_POR_TIQUE;
    {
        static uint32_t relogioAntes = lv_tick_get();
        const uint32_t relogioAgora = lv_tick_get();
        examTimerTick(relogioAgora - relogioAntes);
        relogioAntes = relogioAgora;
    }

    uint32_t next_ms = lv_timer_handler();

    /* A medida FECHA AQUI, e nao no fim da funcao.
     *
     * Antes ela envolvia tambem captureStep() e o disparo do teste de
     * navegacao. captureStep() grava um PNG em disco; runNavTest() roda as 511
     * verificacoes. Nenhum dos dois e render, e ambos entravam no numero que a
     * barra de titulo chama de "render" — inclusive no maximo, que e acumulado
     * desde o arranque e nunca se reduz. */
    g_perf.render_us = perf_stop_us(t_render_start);
    if(g_perf.render_us > g_perf.max_render_us) {
        g_perf.max_render_us = g_perf.render_us;
        perfReportMax();
    }
    g_perf.frame_count++;

    if(next_ms > LV_DEF_REFR_PERIOD) next_ms = LV_DEF_REFR_PERIOD;
    m_timer.start((int)next_ms);

    if(!m_shotDir.isEmpty()) captureStep();

    /* Depois do splash, nao no construtor: as telas so passam a existir quando
     * SplashTask() as inicializa, uma por tick. Rodar antes disso pegava
     * ponteiros nulos e travava sem dizer nada. Os 1500 ms sao os mesmos que a
     * captura espera, pela mesma razao.
     *
     * E com o splash ENCERRADO (AUD-CORE-APP-001): a bateria corria com ele em
     * pe, e o fim dele chama loadCalHomeScreen() no meio do que estivesse
     * rodando. Os 30 s sao so para nao travar: splash que nao acaba cai no
     * controle do primeiro caso. */
    if(m_navTest) {
        if(!m_shotTimer.isValid()) m_shotTimer.start();
        if((m_shotTimer.elapsed() >= 1500 && wd_splashPage == NULL) ||
           m_shotTimer.elapsed() >= 30000) {
            m_navTest = false;
            runNavTest();
            ::exit(navFails ? 1 : 0);
        }
    }

    /* HM_BL_TOUR (ver o construtor). So quando o splash acaba, e nao por tempo:
     * ele termina chamando loadCalHomeScreen(), que cobriria a tela pedida. */
    if(m_tourInicial >= 0 && wd_splashPage == NULL) {
        const int idx = m_tourInicial;
        m_tourInicial = -1;
        tourOpen(idx);
    }

    updateTitleStats();
}

/**
 * Diagnostico do pico de render, ligado por HM_BL_PERF.
 *
 * O maximo da barra de titulo e acumulado desde o arranque e nunca dizia
 * QUANDO aconteceu: ficava um numero grande sem dono, e "provavelmente e o
 * arranque" nao e medida. Cada novo maximo sai aqui com o instante e o quadro,
 * que e o que separa construcao de tela (arranque) de custo de desenho (uso).
 *
 * clock() no Windows conta tempo de parede desde o inicio do processo, entao
 * serve como relogio de parede para dizer o instante.
 */
void LvglSimulator::perfReportMax()
{
    static const bool ligado = !qgetenv("HM_BL_PERF").isEmpty();
    if(!ligado) return;

    const char * onde = "(uso)";
    if(!m_shotDir.isEmpty() && m_shot >= 0 && m_shot < tourCount()) {
        onde = tourName(m_shot);
    }

    fprintf(stderr,
            "perf: novo maximo %6.1f ms (entrega %5.1f = copia %.1f + escala %.1f + pixmap %.1f, %.2fx)"
            " | t=%6lld ms | quadro %6u | tela %-24s %p\n",
            g_perf.max_render_us / 1000.0,
            g_perf.flush_us / 1000.0,
            s_cpy_us / 1000.0, s_scale_us / 1000.0, s_pix_us / 1000.0,
            m_scale,
            (long long)(clock() * 1000LL / CLOCKS_PER_SEC),
            (unsigned)g_perf.frame_count,
            onde,
            (void *)lv_screen_active());
    fflush(stderr);
}

/**
 * Desempenho na barra de titulo da janela, e nao sobre a tela do aparelho.
 *
 * O overlay do LVGL (LV_USE_PERF_MONITOR) desenha dentro dos 800x480, e ali
 * nao ha canto livre: inferior esquerdo cobre o Abortar, inferior direito o
 * Salvar, superior esquerdo o nome do paciente. Escolher canto era escolher
 * qual elemento esconder — e escondia justamente durante o teste por uso, que
 * e quando a interface precisa ser vista inteira.
 *
 * Aqui a medida fica fora do canvas, visivel o tempo todo e sem custo de
 * pixel.
 *
 * ATENCAO ao ler o FPS: os quadros sao contados em update_frame(), que roda
 * uma vez por flush. E quadro ENTREGUE, nao periodo de atualizacao como no
 * overlay do LVGL. Com a tela parada o numero cai — nao ha o que redesenhar —
 * e isso e o esperado, nao queda de desempenho.
 *
 * E ATENCAO ao ler o tempo: o campo se chamava "render" e media o tick inteiro,
 * entrega do quadro ao Qt inclusive. Como a entrega custa uma ordem de grandeza
 * mais que o desenho, o numero era lido como custo da interface quando era, na
 * quase totalidade, custo do simulador. Agora sao dois:
 *
 *   laco    — o lv_timer_handler() inteiro, entrega inclusive, com o maximo
 *             acumulado desde o arranque (nunca se reduz).
 *   entrega — quanto daquilo foi copia + redimensionamento + pixmap, ou seja,
 *             a parte que NAO existe no aparelho.
 *
 * Custo de interface e (laco - entrega). Para saber quando o maximo aconteceu e
 * em que tela, rode com HM_BL_PERF=1: cada novo maximo sai no stderr repartido.
 */
void LvglSimulator::updateTitleStats()
{
#ifdef QT_NO_DEBUG
    /* NO PACOTE, O TITULO E SO O NOME (27/10/2026). Os numeros abaixo sao do
     * simulador (quadros por segundo da JANELA, com a ampliacao para o monitor
     * dentro), e apareciam no Alt+Tab e fora da tela cheia para quem recebe o
     * pacote: um medico leria "30 fps" como aparelho lento. No build de
     * depuracao eles continuam. */
    if(window()->windowTitle() != QLatin1String("Metabolix M1"))
        window()->setWindowTitle(QStringLiteral("Metabolix M1"));
    return;
#endif
    if(!m_titleTimer.isValid()) m_titleTimer.start();

    const qint64 elapsed = m_titleTimer.elapsed();
    if(elapsed < 1000) return;

    const double fps = m_framesSinceTitle * 1000.0 / (double)elapsed;

    window()->setWindowTitle(
        QString("Metabolix M1  —  %1 fps | CPU %2% | laco %3 ms (max %4 ms) | entrega %5 ms")
            .arg(fps, 0, 'f', 0)
            .arg(100u - lv_timer_get_idle())
            .arg(g_perf.render_us / 1000.0, 0, 'f', 1)
            .arg(g_perf.max_render_us / 1000.0, 0, 'f', 1)
            .arg(g_perf.flush_us / 1000.0, 0, 'f', 1));

    m_framesSinceTitle = 0;
    m_titleTimer.restart();
}

int LvglSimulator::tourCount()
{
    return S_TOUR_N;
}

const char * LvglSimulator::tourName(int idx)
{
    if(idx < 0 || idx >= S_TOUR_N) return "?";
    return s_tour[idx].name;
}

void LvglSimulator::showTourScreen(int idx)
{
    if(idx < 0 || idx >= S_TOUR_N) return;

    /* guiShowPage() esconde as demais e faz o fade de entrada. Antes isto
     * estava duplicado aqui no simulador, justamente porque o firmware nao
     * tinha navegacao central — agora tem. */
    guiShowPage(NULL);

    /* Sensor de volta antes de cada tela: quem precisa dele mudo cala de novo
     * no proprio loader. Sem isto, a primeira captura com alarme deixaria o
     * enlace caido para todas as seguintes. */
    simSensorsSetMute(false);

    s_tour[idx].load();
    lv_obj_invalidate(lv_screen_active());
}

/* Posicao atual para o ciclo PageUp/PageDown. Estatica, como tourKey. */
static int s_tourIdx = 0;

bool LvglSimulator::tourOpen(int idx)
{
    if(idx < 0 || idx >= S_TOUR_N) return false;

    /* Ver o cabecalho: com gravacao em curso, nenhuma tela do tour abre. */
    if(examFlowState() == EXAM_RECORDING) {
        qDebug() << "tour recusado: exame gravando";
        return false;
    }

    s_tourIdx = idx;
    showTourScreen(idx);
    qDebug() << "tela" << (idx + 1) << tourName(idx);
    return true;
}

bool LvglSimulator::tourKey(int key)
{
    int idx;
    if(key == Qt::Key_PageDown)
        idx = (s_tourIdx + 1) % S_TOUR_N;
    else if(key == Qt::Key_PageUp)
        idx = (s_tourIdx + S_TOUR_N - 1) % S_TOUR_N;
    else if(key >= Qt::Key_F1 && key <= Qt::Key_F15 && key - Qt::Key_F1 < S_TOUR_N)
        idx = key - Qt::Key_F1;
    else
        return false;

    /* Consumida tambem quando recusada: e tecla do tour, e nao sobra para o
     * teclado do LVGL. */
    tourOpen(idx);
    return true;
}

/* A cada 2 s. Barato: GetLogicalDrives e uma listagem de uma ou duas pastas. */
void LvglSimulator::usbVerifica()
{
    /* So depois do splash: antes disso as telas ainda estao sendo montadas uma
     * por tick, e escolher um exame zeraria curvas que nao existem. */
    if(m_desdeInicio.elapsed() < 3000) return;

    const QStringList raizes = exameUsbRaizes();

    /* Esquece o que saiu: tirar e espetar de novo reabre o seletor. */
    for(int i = m_usbVistos.size() - 1; i >= 0; i--)
        if(!raizes.contains(m_usbVistos[i])) m_usbVistos.removeAt(i);

    for(const QString & r : raizes) {
        if(m_usbVistos.contains(r)) continue;
        m_usbVistos << r;
        if(exameUsbListar(r).isEmpty()) continue;   /* pendrive sem CSV: nada */
        if(!exameUsbSeletorAberto()) exameUsbSeletorAbrir(r);
        break;
    }
}

void LvglSimulator::abrirSeletorUsb()
{
    for(const QString & r : exameUsbRaizes()) {
        if(exameUsbListar(r).isEmpty()) continue;
        exameUsbSeletorAbrir(r);
        return;
    }
    exameUsbSeletorAbrir(QString());
}

void LvglSimulator::captureStep()
{
    /* Da um tempo para a tela assentar (animacoes, primeiro desenho) antes de
     * salvar e passar para a proxima: 1,5 s, contados em TIQUES do relogio
     * virtual da captura (ver s_tickVirtual), e nao em relogio real. Com 1,5 s
     * reais, os temporizadores do aparelho disparavam duas ou tres vezes
     * conforme a maquina, e as telas 09, 29 e 40 mudavam de uma rodada para
     * outra sem mudanca de codigo (14/10/2026). */
    static int tiquesNaTela = 0;
    if(++tiquesNaTela < CAPTURA_TIQUES_POR_TELA) return;
    tiquesNaTela = 0;

    if(m_shot >= 0 && m_shot < S_TOUR_N) {
        m_screenBuffer->save(QString("%1/%2.png").arg(m_shotDir, s_tour[m_shot].name), "PNG");

        /* Telemetria do heap do LVGL, gravada tela a tela.
         *
         * A captura travava com a CPU a 100%% num nucleo, sem log e sem crash,
         * em telas diferentes a cada vez. CPU pegada exclui despertar perdido:
         * e laco infinito, e o unico do projeto e LV_ASSERT_HANDLER (while(1)),
         * que dispara quando lv_malloc devolve NULL. A intermitencia bate com
         * exaustao de pool. Este arquivo diz se e isso, em vez de supor. */
        lv_mem_monitor_t mem;
        lv_mem_monitor(&mem);
        QFile f(m_shotDir + "/heap.csv");
        if(f.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream(&f) << s_tour[m_shot].name << ';' << mem.used_pct << ';'
                            << mem.frag_pct << ';' << (qulonglong)mem.free_size
                            << ';' << (qulonglong)mem.max_used << Qt::endl;
        }

        /* O ESTADO em que cada foto foi tirada (06/10/2026).
         *
         * "38 png, codigo 0" diz que os arquivos sairam, e nao o que mostram:
         * por onze dias as telas com exame foram fotografadas com o ar no lugar
         * do paciente. Este arquivo poe ao lado de cada foto o que o aparelho
         * tinha na hora -- estado do exame, VO2 do modelo, alarmes tecnicos (um
         * bit por alarmTech_t), e o exame gravado com o motivo de invalidez da
         * primeira amostra (bits EXAM_WHY_*). */
        QFile e(m_shotDir + "/estado.csv");
        const bool novo = !e.exists();
        if(e.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream ts(&e);
            if(novo) ts << "tela;estado;contexto;vo2_modelo;alarmes_tecnicos;exame;amostras;"
                           "vo2_amostra0;why_amostra0" << Qt::endl;
            const uint32_t id = (examFlowState() == EXAM_RECORDING) ? examStoreRecordingId()
                                                                    : examFlowLastExamId();
            const uint32_t n = id ? examStoreSampleCount(id) : 0u;
            examSample_t p;
            memset(&p, 0, sizeof(p));
            if(n > 0u) examStoreReadSample(id, 0, &p);
            unsigned tec = 0u;
            for(int a = 0; a < (int)ALARM_TECH_COUNT; a++)
                if(alarmsTechActive((alarmTech_t)a)) tec |= 1u << a;
            ts << s_tour[m_shot].name << ';' << (int)examFlowState() << ';'
               << (int)examFlowContext() << ';' << hmbl.sensorData.VO2 << ';' << tec << ';'
               << id << ';' << n << ';' << p.VO2 << ';' << p.invalidWhy << Qt::endl;
        }
    }

    m_shot++;
    if(m_shot >= S_TOUR_N) {
        QCoreApplication::quit();
        return;
    }

    showTourScreen(m_shot);
}

void LvglSimulator::update_frame(lv_display_t *disp, uint8_t *px_map)
{
    Q_UNUSED(disp);

    /* Isto roda DENTRO do lv_timer_handler(), entao entra no numero que a
     * barra chama de render. Medido a parte para separar o que o LVGL
     * desenha do que custa entregar o quadro ao Qt. */
    const uint32_t t_flush = perf_start();

    memcpy(m_screenBuffer->bits(), px_map, (size_t)m_hor * (size_t)m_ver * 2u);
    s_cpy_us += perf_stop_us(t_flush);

    /* A escala existe para o olho humano, e nas suites nao ha olho nenhum: o PNG
     * da captura sai de m_screenBuffer, que e o buffer SEM escala, e o teste de
     * navegacao nem olha a tela. Redimensionar ali era trabalho jogado fora — e
     * o mais caro do quadro, medido em 21/08/2026. */
    const bool paraOlho = m_shotDir.isEmpty() && !m_navTest;

    /* A escala da tela do Windows (125% e 150% sao comuns em notebook). */
    const double dpr = devicePixelRatioF();

    if((m_scale != 1.0 || dpr != 1.0) && paraOlho) {
        /* NITIDEZ (27/10/2026, o Thiago: "aumenta a nitidez, ainda os pixels
         * estao mt grande").
         *
         * A interface tem 800x480 pontos, a resolucao do aparelho, e ampliar
         * nao cria detalhe. O que se escolhe e COMO ampliar:
         *   - o vizinho-mais-proximo direto a 2,25x faz blocos desiguais (2 e 3
         *     pixels alternados), e o texto vira serra;
         *   - a suavizacao direta, que era a unica ate aqui, borra todas as
         *     bordas;
         *   - dobrar cada ponto pelo MAIOR MULTIPLO INTEIRO, que da blocos
         *     exatos, e suavizar so o resto (de 2x a 2,25x num monitor de
         *     1080p) mantem as bordas e ainda preenche a tela.
         * Comparadas as tres numa captura em 27/10: a terceira e a mais nitida.
         *
         * E NO TAMANHO FISICO DA TELA. Com a escala do Windows acima de 100%, a
         * imagem feita no tamanho logico seria ampliada DE NOVO pelo Qt na hora
         * de pintar: duas ampliacoes, duas borradas. Feita em pixels fisicos e
         * marcada com o devicePixelRatio, o Qt pinta um para um. Vale tambem no
         * painel de 800x480 a 125%: ali a interface encolhe para 640x384
         * logicos, que sao os mesmos 800x480 fisicos, e sai sem reamostragem.
         *
         * O custo NAO e desprezivel: a 2x, o redimensionamento sozinho deu ~22
         * ms por quadro nesta maquina em 21/08/2026, contra ~2 ms do desenho do
         * LVGL. E custo do simulador; no aparelho o LTDC recebe o framebuffer
         * direto. */
        const uint32_t t_sc = perf_start();
        const int larg = (int)std::lround(m_hor * m_scale * dpr);
        const int alt  = (int)std::lround(m_ver * m_scale * dpr);
        const int k    = (int)std::floor(m_scale * dpr + 1e-9);
        QImage grande;
        if(k >= 2) {
            QImage inteira = m_screenBuffer->scaled(m_hor * k, m_ver * k,
                                                    Qt::IgnoreAspectRatio,
                                                    Qt::FastTransformation);
            grande = (inteira.width() == larg && inteira.height() == alt)
                   ? inteira
                   : inteira.scaled(larg, alt, Qt::IgnoreAspectRatio,
                                    Qt::SmoothTransformation);
        }
        else {
            /* Abaixo de 2x, e ao ENCOLHER quando 800x480 nao cabe: suavizacao
             * direta, que nao tem degrau inteiro para preservar. */
            grande = m_screenBuffer->scaled(larg, alt, Qt::IgnoreAspectRatio,
                                            Qt::SmoothTransformation);
        }
        grande.setDevicePixelRatio(dpr);
        s_scale_us += perf_stop_us(t_sc);
        const uint32_t t_px = perf_start();
        setPixmap(QPixmap::fromImage(grande));
        s_pix_us += perf_stop_us(t_px);
    }
    else {
        setPixmap(QPixmap::fromImage(*m_screenBuffer));
    }

    g_perf.flush_us += perf_stop_us(t_flush);
    m_framesSinceTitle++;   /* um por quadro entregue; ver updateTitleStats() */
}

void LvglSimulator::setDisplayScale(double s)
{
    /* ENCOLHER E PERMITIDO. Ate 11/09/2026 isto prendia a escala em 1,0, e
     * numa tela onde 800x480 nao cabe o resto ficava para fora -- a mesma
     * falha da barra de titulo de 08/09, so que sem barra de titulo. Acontece
     * se o Windows do painel estiver com escala diferente de 100%: os 800x480
     * fisicos viram 640x384 logicos a 125%, e some justamente a ultima faixa,
     * onde ficam "Continuar" e "Iniciar gravacao".
     *
     * O piso de 0,25 e so para a janela nao virar nada. */
    if(s < 0.25) s = 0.25;
    m_scale = s;
    setFixedSize((int)(m_hor * s), (int)(m_ver * s));
}

void LvglSimulator::setLeft_button_down(bool click, int32_t x, int32_t y)
{
    /* So a TRANSICAO de solto para apertado arma o trinco: arrastar chama isto
     * com click=true a cada movimento, e isso nao e aperto novo. */
    if(click && !m_left_button_down) m_press_latched = true;
    m_left_button_down = click;
    m_last_x = x;
    m_last_y = y;
}

void LvglSimulator::cancelTouch()
{
    m_left_button_down = false;
    m_press_latched = false;
}
