/**
 * @file examFlow.c
 * @brief Maquina de estados do exame (FW07 — regra de negocio).
 */

#include "app.h"
#include "mag.h"
#include "examFlow.h"
#include "examDaily.h"
#include "patientArchive.h"
#include "examStore.h"
#include "gui/calorimeter.h"
#include "gui/testFlow.h"
#include "alarms.h"
#include "sensors.h"
#include "alarmStore.h"

#include <time.h>
#include <string.h>

/** Intervalo usado quando o ajuste esta zerado ou fora de faixa.
 *
 *  Nao e mais O intervalo: desde 14/08/2026 quem manda e
 *  hmbl.settings.general.sampleIntervalS (10/30/60 s). Isto e so o piso de
 *  seguranca — gravar a cada 0 ms travaria o laco, e um exame sem intervalo
 *  declarado seria ilegivel. */
#define SAMPLE_INTERVAL_FALLBACK_MS 10000u

static examState_t state = EXAM_IDLE;
static uint32_t    elapsedMs;
static uint32_t    sinceSampleMs;
/** Intervalo DESTE exame, congelado no inicio. Ver examFlowSampleIntervalMs. */
static uint32_t    intervalMs = SAMPLE_INTERVAL_FALLBACK_MS;
static bool        inicioRecusado; /* o MAG recusou o 0xCB: a tela ainda vai dizer */
static bool        markerPending;
static uint16_t    markerCount;
/* Instante da ULTIMA amostra que recebeu marcador, e a nota que ainda espera
 * uma amostra para se prender.
 *
 * Existem os dois porque digitar leva segundos e o intervalo entre amostras
 * pode ser menor que isso: quando o operador fecha o teclado, a amostra
 * marcada tanto pode ainda nao ter sido gravada (nota fica pendente) quanto ja
 * ter ido para o arquivo (nota se prende ao t_s dela). Sem os dois casos, a
 * nota se perderia calada em um deles. */
static uint32_t    lastMarkerT_s;
static char        pendingNote[EXAM_NOTE_LEN];
static uint32_t    lastExamId;
static bool        autoFinished;   /* encerrado pelo teto de 24 h */
static bool        capTentou;      /* no teto, o fechamento ja foi tentado (R16-20) */
static uint32_t    capDesdeMs;     /* desde a ultima tentativa no teto */
/* Exame que o reinicio interrompeu (R16-07): o aviso da tela inicial vale ate
 * comecar outro exame. */
static uint32_t    interruptedId;
static uint32_t    interruptedLastEpoch;
/* Exame descartado cujo arquivo NAO saiu do disco (PEN-115, segunda revisao
 * de 03/12/2026). Vale ate o proximo descarte que der certo; examFlowInit nao
 * o apaga, porque o descarte vem logo antes dele. */
static uint32_t    descarteQueFicou;

/* O que o inicio mudou, para o desfazer devolver (desfazInicio). */
static struct {
    examState_t state;
    uint32_t    elapsedMs;
    uint16_t    markerCount;
    uint16_t    urineN_dg;
    bool        autoFinished;
    uint32_t    interruptedId;
    uint32_t    interruptedLastEpoch;
    bool        falhaDeGravacao;
} antesDoInicio;

static void gravaAmostra(void);
static void desfazInicio(void);

/* Descarta a gravacao em curso e guarda o id se o arquivo ficou no disco
 * (PEN-115). Os tres caminhos que desfazem a gravacao passam por aqui. */
static void descartaGravacao(void)
{
    const uint32_t id = examStoreRecordingId();
    if(id == 0u) return;
    descarteQueFicou = examStoreAbort() ? 0u : id;
}

void examFlowInit(void)
{
    state = EXAM_IDLE;
    elapsedMs = 0;
    sinceSampleMs = 0;
    markerPending = false;
    lastMarkerT_s = 0;
    pendingNote[0] = 0;
    lastExamId = 0;
    /* interruptedId NAO se zera aqui (AUD-CORE-APP-001, auditoria de 30/10/2026).
     * Esta funcao e "comecar a sessao do zero", e roda no SplashTask DEPOIS de
     * o SplashInit achar o exame interrompido; e no cadastro novo tambem. Zerar
     * aqui apagava o aviso uns 100 ms depois de ele nascer, no aparelho e so no
     * aparelho: a bateria arrancava noutra ordem. O aviso e o que veio do disco,
     * e vale ate comecar outro exame (D-14): quem o apaga e o inicio da
     * gravacao, e a proxima checagem. */
}

void examFlowCheckInterrupted(void)
{
    interruptedId = 0;
    interruptedLastEpoch = 0;

    /* So o MAIS RECENTE: e ele que estava gravando quando o aparelho caiu. Um
     * mais antigo aberto e de uma queda anterior, ja avisada naquele arranque,
     * e a marca dele segue na lista e no CSV. */
    examInfo_t info[1];
    if(examStoreList(info, 1, 0) == 0u) return;
    /* O MAIS RECENTE COM O CABECALHO ILEGIVEL (revisao de 24/11/2026, B-1). O
     * cabecalho e reescrito no lugar durante a gravacao (a cada 60 amostras, a
     * cada nota, no nitrogenio), e a queda no meio dessa escrita deixa o CRC
     * errado: o bit de aberto nao se le mais, e o aviso nao saia. Danificado e
     * o mais novo: e interrupcao, sem a hora da ultima amostra, que nao se
     * sabe. O de firmware MAIS NOVO nao entra aqui: integro, nao foi queda. */
    if(info[0].unreadable == EXAM_UNREADABLE_DAMAGED) {
        interruptedId = info[0].id;
        return;
    }
    if(info[0].unreadable != 0u || !info[0].interrupted) return;

    interruptedId = info[0].id;
    interruptedLastEpoch = info[0].startEpoch;
    examSample_t s;
    if(info[0].startEpoch != 0u && info[0].sampleCount > 0u &&
       examStoreReadSample(info[0].id, info[0].sampleCount - 1u, &s))
        interruptedLastEpoch = info[0].startEpoch + s.t_s;
}

uint32_t examFlowInterruptedId(void)        { return interruptedId; }
uint32_t examFlowInterruptedLastEpoch(void) { return interruptedLastEpoch; }

examState_t examFlowState(void)
{
    return state;
}

examContext_t examFlowContext(void)
{
    switch(state) {
    case EXAM_SETUP:
    case EXAM_CALIBRATING: return EXAM_CTX_PREP;
    case EXAM_READY:
    case EXAM_RECORDING:   return EXAM_CTX_LIVE;
    case EXAM_FINISHED:    return EXAM_CTX_DONE;
    default:               return EXAM_CTX_NONE;
    }
}

uint32_t examFlowLastExamId(void)
{
    return lastExamId;
}

uint32_t examFlowDescarteQueFicou(void)
{
    return descarteQueFicou;
}

uint32_t examFlowMonitorExamId(void)
{
    if(state == EXAM_RECORDING) return examStoreRecordingId();
    if(state == EXAM_FINISHED)  return lastExamId;
    return 0u;
}

bool examFlowSetUrineN(uint16_t dg)
{
    /* Em Pronto ainda nao ha arquivo: fica em hmbl.monitor, e o
     * examStoreBegin o leva ao cabecalho quando a gravacao comeca. */
    const uint32_t id = examFlowMonitorExamId();
    /* Encerrado sem arquivo: o exame foi apagado (examFlowNotifyDeleted). */
    if(id == 0u && state == EXAM_FINISHED) return false;
    if(id != 0u && !examStoreSetUrineN(id, dg)) return false;
    hmbl.monitor.urineN_dg = dg;
    return true;
}

bool examFlowSetUrineNOf(uint32_t id, uint16_t dg)
{
    if(id == 0u || !examStoreSetUrineN(id, dg)) return false;
    /* Gravado pelo resultado no exame que a monitoracao tambem mostra: os
     * arcos dela passam a usar o mesmo valor. */
    if(id == examFlowMonitorExamId()) hmbl.monitor.urineN_dg = dg;
    return true;
}

uint32_t examFlowElapsedSec(void)
{
    return elapsedMs / 1000u;
}

uint32_t examFlowSampleIntervalMs(void)
{
    /* Gravando, vale o intervalo CONGELADO: e o que esta escrito no cabecalho,
     * e a tendencia da tela tem de andar no mesmo passo — senao a curva e as
     * linhas do CSV passam a falar de instantes diferentes, que e a divergencia
     * que este projeto ja pagou caro para eliminar.
     *
     * Fora da gravacao vale o ajuste corrente, para o operador ver na tendencia
     * a resolucao que acabou de escolher, antes de comecar. */
    if(state == EXAM_RECORDING) return intervalMs;

    uint32_t s = (uint32_t)hmbl.settings.general.sampleIntervalS * 1000u;
    return s ? s : SAMPLE_INTERVAL_FALLBACK_MS;
}

/* O que o exame anterior deixou e a tela ainda leria: o resumo dia a dia e a
 * contagem de marcadores.
 *
 * 24/09/2026, R3-04 da segunda revisao. O resumo diario so era zerado ao
 * COMECAR uma gravacao. Ate la, o painel Info do exame seguinte, que le o
 * resumo quando ha dia gravado, mostrava o "Medido" e o "% estavel" do exame
 * anterior com o nome do paciente novo. Medido no simulador: o paciente C, em
 * READY, via 2.464 kcal/d e "estavel 38%" do exame B, que o abortar tinha
 * acabado de apagar. Sem dia gravado o painel cai no modo "ao vivo", que usa a
 * contagem de marcadores do exame corrente, e por isso ela zera junto.
 *
 * NAO mexe no historico da monitoracao (janela de 5 min, curvas): quando zera-lo
 * e decisao em aberto (R3-01). */
static void forgetPreviousExam(void)
{
    examDailyReset(0u, intervalMs);
    markerCount = 0;
    /* O nitrogenio e do exame, e nao do paciente (D-20): o de ontem nao
     * vale para hoje. */
    hmbl.monitor.urineN_dg = 0;
    /* A FALHA DE GRAVACAO SAI COM O EXAME (achado D1, 17/11/2026).
     *
     * Ela fica acesa ate a proxima gravacao para avisar do buraco que ficou no
     * arquivo (ver gravaAmostra). Mas daqui o exame sai de cena: foi apagado,
     * ou o cadastro e de outro paciente. Ate aqui a faixa seguia dizendo
     * "dados do exame estao sendo perdidos" sem exame nenhum gravando, e por
     * ser media e tecnica vencia o empate com VO2, VCO2, REE, RQ e FR do
     * paciente seguinte; pausada, calava os medios novos dele. Se o
     * armazenamento continuar recusando, a proxima gravacao levanta de novo. */
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);
    /* E A HISTORIA DA MONITORACAO (P-25, decisao de 12/10/2026).
     *
     * A gravacao ja a zerava ao comecar (R-3). Faltava o intervalo ANTES dela:
     * em "Pronto", com o paciente novo no cabecalho, os dois graficos e a
     * janela de variabilidade ainda eram os do exame anterior, de outra pessoa.
     * Nada disso ia para o arquivo, mas estava na tela na hora em que o
     * operador decide se o sinal ja presta para gravar.
     *
     * Zera aqui, e NAO ao entrar na monitoracao: quem volta a tela para olhar um
     * exame que acabou de finalizar tem de reencontrar as curvas dele.
     * DEPOIS de zerar os marcadores: calorimeterResetTrends le a contagem. */
    calorimeterRestartHistory();
}

void examFlowStartSetup(void)
{
    /* Exame anterior em curso e descartado aqui e nao silenciosamente mais
     * tarde: comecar um cadastro novo e uma decisao explicita do operador. */
    if(state == EXAM_RECORDING) {
        /* O analisador sai do exame junto (N-3, auditoria de 30/10/2026): como
         * no abortar, MAG_EM_EXAME sem exame deste lado recusa a calibracao
         * seguinte, e a tela a aprova sem o comando ter saido. */
        (void)magEncerraExame();
        descartaGravacao();
    }

    forgetPreviousExam();
    examFlowInit();
    state = EXAM_SETUP;
    /* Cadastro NOVO: peso e altura digitados numa busca abandonada, ou trazidos
     * de exame para outro paciente, nao podem aparecer aqui. */
    patientSetupForgetTyped();
    patientArchiveForgetRestored();

    /* CADASTRO NOVO E VAZIO (decisao 1 do RT, 18/11/2026, DOC-SW-15,
     * AUD-CORE-APP-008, RS-FLX-18). Ate aqui nome, nascimento, sexo, peso e
     * altura do paciente anterior preenchiam o formulario: trocando so o nome,
     * o exame do paciente seguinte era gravado com a antropometria do anterior
     * (cabecalho, CSV, arquivo de pacientes e "% do predito"). Repetir o mesmo
     * paciente continua facil pela busca, que traz o cadastro com conferencia
     * (RS-ARM-06). */
    memset(&hmbl.patient, 0, sizeof(hmbl.patient));

    /* OS LIMITES DE ALARME VOLTAM AO PADRAO (decisao 2 do RT, 18/11/2026,
     * DOC-SW-15, AUD-CORE-APP-011, RS-ALM-17). O ajuste vale para um paciente:
     * ate aqui os limites abertos para A passavam a B, inclusive depois de
     * reiniciar, sem aviso nenhum. Gravados ja, para o reinicio no meio do
     * cadastro nao trazer de volta os do anterior. O aviso de limites perdidos
     * (registro recusado no arranque) perde o objeto: os limites agora sao os
     * de fabrica de proposito. Fica so se a gravacao falhar. */
    resetAlarmLimits();
    (void)alarmStoreSaveIfChanged();
    if(alarmStoreLastSaveResult() != ALARM_SAVE_FAILED)
        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);

    loadPatientSetupScreen();
}

/* TABELA DAS ENTRADAS DE TELA (PEN-169, AUD-CORE-APP-050, auditoria de
 * 30/10/2026). As tres examFlowEnter* aceitavam qualquer origem menos as que
 * cada uma testava a mao, e a regra de cada uma morava numa linha solta. Aqui
 * fica escrito, por entrada, de que estados ela TROCA o estado:
 *
 *   origem        cadastro   calibracao   monitoracao
 *   IDLE          SETUP      CALIBRATING  READY
 *   SETUP         SETUP      CALIBRATING  READY
 *   CALIBRATING   SETUP      CALIBRATING  READY
 *   READY         SETUP      CALIBRATING  READY
 *   RECORDING     nada (*)   nada (*)     fica, e abre a tela
 *   FINISHED      SETUP      CALIBRATING  fica, e abre a tela (D-12)
 *
 *   (*) nem abre a tela (P-24): a gravacao ficaria aberta sem ninguem para
 *       fecha-la.
 *
 * E A TABELA DO QUE JA ERA, e nao uma regra nova: as origens permitidas
 * continuam todas, porque sao usadas. IDLE -> monitoracao e a semeadura do
 * demo_backends.c e os atalhos da bateria; qualquer origem -> cadastro e a
 * lista de pacientes (calPatients.c) e o Voltar da calibracao (testFlow.c).
 * Fechar alguma delas (por exemplo, calibracao so a partir do cadastro) muda
 * o que o operador alcanca e fica para decisao. As outras transicoes tem guarda
 * propria: examFlowSetupDone (de SETUP), examFlowCalibrationPassed (de
 * CALIBRATING) e examFlowStartRecording (de READY e FINISHED). */
#define ORIGEM(s) (1u << (unsigned)(s))

enum { ENTRA_CADASTRO, ENTRA_CALIBRACAO, ENTRA_MONITORACAO, ENTRA_N };

static const uint8_t trocaEstadoDe[ENTRA_N] = {
    [ENTRA_CADASTRO]    = ORIGEM(EXAM_IDLE) | ORIGEM(EXAM_SETUP) | ORIGEM(EXAM_CALIBRATING) | ORIGEM(EXAM_READY) | ORIGEM(EXAM_FINISHED),
    [ENTRA_CALIBRACAO]  = ORIGEM(EXAM_IDLE) | ORIGEM(EXAM_SETUP) | ORIGEM(EXAM_CALIBRATING) | ORIGEM(EXAM_READY) | ORIGEM(EXAM_FINISHED),
    [ENTRA_MONITORACAO] = ORIGEM(EXAM_IDLE) | ORIGEM(EXAM_SETUP) | ORIGEM(EXAM_CALIBRATING) | ORIGEM(EXAM_READY),
};
/* Um bit por estado num uint8_t (segunda revisao de 03/12/2026): um estado
 * novo depois de EXAM_FINISHED, com numero 8 ou mais, cairia fora da mascara
 * e seria recusado calado. A sentinela EXAM_STATE_COUNT fica por ultimo no
 * enum (examFlow.h), entao estado acrescentado em qualquer lugar a empurra
 * (terceira revisao de 04/12/2026: com EXAM_FINISHED, um estado posto depois
 * dele escapava). */
EXAM_STATIC_ASSERT((unsigned)EXAM_STATE_COUNT <= 8u * sizeof(trocaEstadoDe[0]),
                   "estado novo nao cabe na mascara de trocaEstadoDe: alargar o tipo");

/** A entrada troca o estado a partir do estado de agora? */
static bool entradaTrocaEstado(int entrada)
{
    return (trocaEstadoDe[entrada] & ORIGEM(state)) != 0u;
}

void examFlowEnterSetup(void)
{
    /* Nao descarta exame em curso, ao contrario de examFlowStartSetup: isto e
     * so "abrir a tela de cadastro", nao "comecar exame novo". */
    /* GRAVANDO, NAO ENTRA (P-24, 07/10/2026). Trocar o estado aqui deixava a
     * gravacao ABERTA no armazenamento sem ninguem para fecha-la: abortar,
     * finalizar e comecar cadastro novo so a fecham a partir de RECORDING. Dali
     * em diante examStoreBegin recusava toda gravacao, com "Falha ao gravar",
     * ate reiniciar. A navegacao nao chega aqui gravando; o roteiro de captura
     * chegava, e duas capturas sairam com a faixa de falha por semanas.
     * A regra mora na tabela acima (PEN-169). */
    if(!entradaTrocaEstado(ENTRA_CADASTRO)) return;
    state = EXAM_SETUP;
    loadPatientSetupScreen();
}

void examFlowEnterCalibration(void)
{
    if(!entradaTrocaEstado(ENTRA_CALIBRACAO)) return;   /* P-24 e PEN-169: ver a tabela */
    state = EXAM_CALIBRATING;
    loadCalibrationScreen();
}

void examFlowEnterMonitoring(void)
{
    /* Nao mexe no estado se houver gravacao em curso: abrir a tela nao pode
     * interromper um exame.
     *
     * Nem num exame encerrado (R16-18, decisao D-12 do Thiago, 16/10/2026).
     * "Retomar" levava FINISHED a READY: apagava o aviso do teto de 24 h e
     * religava alarmes fisiologicos e plausibilidade com a mascara fora (D-1).
     * Agora a monitoracao abre no exame encerrado, e o exame novo comeca pelo
     * botao "Novo exame" dela, que examFlowStartRecording() aceita de FINISHED.
     * A tela abre de qualquer origem; o estado so troca pela tabela (PEN-169). */
    if(entradaTrocaEstado(ENTRA_MONITORACAO)) state = EXAM_READY;
    loadCalorimeterScreen();
}

void examFlowSetupDone(void)
{
    if(state != EXAM_SETUP) return;
    examFlowEnterCalibration();
}

void examFlowCalibrationPassed(void)
{
    if(state != EXAM_CALIBRATING) return;

    /* READY e nao RECORDING: o operador ve os valores ao vivo e decide quando
     * comeca o registro. Gravar automaticamente ao calibrar guardaria os
     * minutos em que o paciente ainda esta se acomodando. */
    state = EXAM_READY;
    elapsedMs = 0;
    loadCalorimeterScreen();
}

bool examFlowStartRecording(void)
{
    /* FINISHED tambem inicia: depois de salvar um exame, o passo natural e
     * comecar outro sem ter de voltar ao cadastro. */
    if(state != EXAM_READY && state != EXAM_FINISHED) return false;

    /* O MAG ainda zera do exame anterior: ele recusaria o 0xCB, e o arquivo
     * sairia sem dado (01/12/2026). Antes do arquivo: nada muda. */
    if(!magPodeIniciar()) return false;
    inicioRecusado = false;

    /* DE UM ENCERRADO, EXAME NOVO SEM O NITROGENIO DELE (D-20). Em Pronto, o
     * digitado antes de gravar vale para este exame, e o examStoreBegin o
     * grava no cabecalho. Por isso zera antes, e volta se o arquivo recusar. */
    const uint16_t nitrogenioAntes = hmbl.monitor.urineN_dg;
    antesDoInicio.state                = state;
    antesDoInicio.elapsedMs            = elapsedMs;
    antesDoInicio.markerCount          = markerCount;
    antesDoInicio.urineN_dg            = nitrogenioAntes;
    antesDoInicio.autoFinished         = autoFinished;
    antesDoInicio.interruptedId        = interruptedId;
    antesDoInicio.interruptedLastEpoch = interruptedLastEpoch;
    antesDoInicio.falhaDeGravacao      = alarmsTechActive(ALARM_TECH_STORAGE_FAIL);
    if(state == EXAM_FINISHED) {
        hmbl.monitor.urineN_dg = 0;
        calorimeterGuardaHistoria();
        examDailyGuarda();
    }

    /* CONGELA o intervalo aqui, e so aqui (decisao de produto de 14/08/2026).
     *
     * O cabecalho declara um intervalo e o arquivo e indexado por
     * multiplicacao; se o ajuste valesse em tempo real, mudar o dropdown no
     * meio de um exame faria as amostras seguintes nascerem noutra cadencia
     * que a declarada, e o exame passaria a mentir sobre si mesmo. Por isto
     * mexer no dropdown durante a gravacao nao altera o exame em andamento —
     * vale para o proximo. */
    uint32_t novoIntervalo = (uint32_t)hmbl.settings.general.sampleIntervalS * 1000u;
    if(novoIntervalo == 0u) novoIntervalo = SAMPLE_INTERVAL_FALLBACK_MS;

    /* Um so instante para o arquivo e para o resumo diario: lido duas vezes,
     * um segundo de diferenca na virada da meia-noite poria a primeira
     * amostra num dia no arquivo e noutro no resumo. */
    const uint32_t inicio = appNowEpoch();

    /* O ARQUIVO VEM PRIMEIRO (AUD-CORE-APP-017, auditoria de 30/10/2026): ou o
     * exame comeca inteiro, ou nada muda. Com o MAG avisado antes, a recusa do
     * armazenamento deixava o analisador em exame sem exame deste lado, e a
     * autocalibracao seguinte era recusada com a tela dizendo "aprovada". */
    if(!examStoreBegin(inicio, novoIntervalo)) {
        hmbl.monitor.urineN_dg = nitrogenioAntes;
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        return false;
    }
    intervalMs = novoIntervalo;

    /* Avisa o MAG que o exame comeca -- DEPOIS da guarda e do arquivo, e isso
     * importa.
     *
     * Ate 29/08/2026 esta chamada era a PRIMEIRA linha da funcao: o comando
     * saia, a guarda recusava logo abaixo, e o analisador ficava iniciado
     * enquanto a tela mostrava "falha ao gravar". Pior, o mag ficava em
     * EM_EXAME sem que ninguem fosse chamar examFlowFinish para tira-lo.
     *
     * EMITE, NAO BLOQUEIA: magIniciaExame() recusa se a autocalibracao nao
     * terminou, e essa recusa e a regra certa quando houver MAG de verdade --
     * mas virar veto hoje travaria um aparelho que funciona por causa de um
     * modulo que ninguem ligou. A decisao fica para a bancada. */
    (void)magIniciaExame();
    sensorsDescartaAnterior();   /* o ultimo valor do exame anterior nao e deste */

    examDailyReset(inicio, intervalMs);

    /* Exame novo, arquivo novo: a condicao se apaga. O outro lugar e o
     * forgetPreviousExam(), quando o exame sai de cena (achado D1, 17/11). */
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);

    state = EXAM_RECORDING;
    autoFinished = false;
    capTentou  = false;
    capDesdeMs = 0;
    interruptedId = 0;           /* o aviso do exame interrompido vale ate aqui (R16-07) */
    interruptedLastEpoch = 0;
    elapsedMs = 0;
    sinceSampleMs = intervalMs;  /* grava a primeira amostra de imediato */

    /* Exame novo, contagem nova. Ate 18/08/2026 markerCount so era
     * incrementado, nunca zerado: o painel de Info diz "Marcadores gravados"
     * do exame CORRENTE, e a partir do segundo exame da sessao ele somava os
     * marcadores dos anteriores. Nenhum caso pegava porque nenhum gravava
     * marcador em dois exames seguidos. */
    markerCount   = 0;
    markerPending = false;
    lastMarkerT_s = 0;
    pendingNote[0] = 0;

    /* A HISTORIA DA MONITORACAO COMECA AQUI (R-3, decisao D-3 de 25/09/2026).
     *
     * Janela de 5 min, curvas e marcas atravessavam de um exame para o outro: a
     * flag "estavel" das primeiras amostras do exame novo saia da janela do
     * anterior e ia para o CSV, e uma barra de marcador fantasma aparecia no
     * grafico. O tempo em "Pronto" tambem nao conta: e acomodacao do paciente e
     * vedacao da mascara, e nao pode entrar no estado estacionario do laudo.
     * DEPOIS de zerar os marcadores: calorimeterResetTrends le a contagem. */
    calorimeterRestartHistory();
    return true;
}

uint16_t examFlowMarkerCount(void)
{
    return markerCount;
}

void examFlowMarker(void)
{
    /* Marca a proxima amostra em vez de gravar uma fora do ritmo: manter o
     * intervalo constante e o que permite indexar o arquivo por multiplicacao
     * e ler a tendencia sem corrigir eixo. */
    if(state == EXAM_RECORDING) markerPending = true;
}

bool examFlowMarkerNote(const char * text)
{
    if(state != EXAM_RECORDING || !text || text[0] == 0) return false;

    /* Dois destinos, e qual vale depende de a amostra marcada ja ter sido
     * gravada ou nao — ver o comentario de pendingNote.
     *
     * A ordem importa para o CSV: as notas sao lidas em sequencia e casadas
     * pelo t_s crescente. Nos dois caminhos o t_s da nota e o da amostra
     * marcada mais recente, entao a sequencia nunca anda para tras. */
    if(markerPending) {
        /* SEGUNDA NOTA antes de a amostra marcada ser gravada (R16-23, revisao
         * de 16/10/2026): junta a primeira, separada por " / ", em vez de a
         * apagar calada. O que nao cabe em EXAM_NOTE_LEN sai do fim da
         * segunda, e nunca da primeira. */
        if(pendingNote[0] != 0) {
            const size_t usado = strlen(pendingNote);
            /* Nao coube nada: diz que nao gravou (AUD-CORE-APP-006), para a tela
             * nao escrever "Nota registrada" sobre um texto que foi fora. */
            if(usado + 3u >= (size_t)EXAM_NOTE_LEN - 1u) return false;
            strncat(pendingNote, " / ", (size_t)EXAM_NOTE_LEN - 1u - usado);
            strncat(pendingNote, text, (size_t)EXAM_NOTE_LEN - 1u - strlen(pendingNote));
            return true;
        }
        strncpy(pendingNote, text, EXAM_NOTE_LEN - 1);
        pendingNote[EXAM_NOTE_LEN - 1] = 0;
        return true;
    }

    /* Sem marcador nenhum ainda nao ha onde prender: recusa em vez de inventar
     * um instante. A tela avisa. */
    if(markerCount == 0) return false;

    return examStoreNote(lastMarkerT_s, text);
}

void examFlowAbort(void)
{
    /* ABORTAR TAMBEM ENCERRA NO MAG.
     *
     * Faltava ate 29/08/2026, e a consequencia era pegajosa: as unicas saidas
     * de MAG_EM_EXAME sao um ENCERRA bem-sucedido e o magReset, e o magReset
     * nao e chamado por ninguem no firmware (conferido: o simbolo nem entra no
     * binario). Abortar deixava o modulo em exame PARA SEMPRE -- e dali o
     * "Calibrar de novo" era recusado, o exame seguinte era recusado, e nada
     * disso aparecia, porque os tres retornos sao descartados. So reiniciando.
     *
     * Achado por revisao independente. */
    (void)magEncerraExame();

    /* Gravando, o arquivo e apagado aqui, e o resumo dele na tela seria o de um
     * exame que nao existe mais. Fora da gravacao o exame, se houve, esta
     * salvo, e o proximo so comeca por examFlowStartSetup, que esquece do
     * mesmo jeito. */
    if(state == EXAM_RECORDING) {
        descartaGravacao();
        forgetPreviousExam();
    }

    state = EXAM_IDLE;
    elapsedMs = 0;
    markerPending = false;
    lastMarkerT_s = 0;
    pendingNote[0] = 0;
}

uint32_t examFlowFinish(void)
{
    /* O 0xCF SAI DEPOIS DE SALVAR (revisao de 01/12/2026). Saia na primeira
     * linha: com a escrita falhando o exame seguia GRAVANDO, mas o MAG ja tinha
     * saido do exame e parado de mandar quadros; o enlace caia em segundos, e
     * a nova tentativa nao o religava. Hoje a escrita nao falha (backend em
     * RAM); passa a valer com a memoria nao volatil.
     *
     * Fora da gravacao, encerra como antes: o MAG nao fica em exame sem exame
     * deste lado (N-3). */
    if(state != EXAM_RECORDING) {
        (void)magEncerraExame();
        return 0;
    }

    /* A fila primeiro: a recusa do inicio pode estar nela, e entao nao ha
     * exame a salvar. Era o magEncerraExame que a lia. */
    magProcessaRespostas();

    /* Encerrando, achou-se na fila a recusa do inicio: nao ha exame a salvar. */
    if(magTomaInicioRecusado()) {
        desfazInicio();
        return 0;
    }

    /* A MARCA QUE ESPERAVA A AMOSTRA SEGUINTE (AUD-CORE-APP-006, auditoria de
     * 30/10/2026). So examFlowTick a consumia: quem marcava, lia "Nota
     * registrada" e finalizava antes de vencer o intervalo perdia a marca e a
     * nota, caladas. Sem amostra seguinte, a seguinte e esta: fora da cadencia,
     * com o tempo real, como depois de um atraso (D-4). Se a escrita falhar, o
     * alarme de gravacao diz. */
    if(markerPending) gravaAmostra();

    /* O id vem daqui, e nao da lista depois de fechar (AUD-CORE-APP-032): a
     * lista pula cabecalho ilegivel, e com a leitura falhando devolvia 0, que e
     * "falha ao salvar", ou o id de outro exame. */
    const uint32_t id = examStoreRecordingId();

    /* Falhar aqui e pior do que parece: e nesta escrita que o cabecalho recebe
     * a contagem de amostras. Sem ela o arquivo fica com sampleCount = 0 e o
     * exame inteiro se torna ilegivel, ainda que as amostras estejam la. O
     * estado NAO passa para FINISHED — a tela precisa poder tentar de novo. */
    if(!examStoreEnd()) {
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        return 0;     /* o MAG segue em exame, e as amostras seguem entrando */
    }

    (void)magEncerraExame();

    lastExamId = id;
    state = EXAM_FINISHED;
    return lastExamId;
}

void examFlowNotifyDeleted(uint32_t id)
{
    if(id == 0u) return;
    if(id == interruptedId) interruptedId = 0;
    if(id != lastExamId) return;

    lastExamId = 0;
    /* Encerrado pelo teto, o paciente segue ligado: a D-10 mantem os alarmes
     * fisiologicos, e apagar o arquivo nao muda isso. O estado fica, sem exame. */
    if(state != EXAM_FINISHED || autoFinished) return;

    state = EXAM_IDLE;
    elapsedMs = 0;
    forgetPreviousExam();
}

/**
 * Por que a medida deste instante nao vale, se e que nao vale.
 *
 * Cinco causas, todas DETECTAVEIS pelo aparelho. O que ele nao consegue ver
 * sozinho — nebulizacao, mudanca de decubito, um procedimento a beira do leito —
 * fica com o marcador de evento e a nota, que o operador insere. Inventar
 * deteccao que o hardware nao sustenta poria no arquivo uma causa que ninguem
 * mediu.
 */
uint16_t examFlowWhyInvalid(void)
{
    uint16_t why = 0u;

    /* 1. Valor impossivel. Ja existia como "sinal comprometido"; agora diz o
     *    que era. */
    if(!calorimeterSignalOk()) why |= EXAM_WHY_IMPLAUSIBLE;

    /* 2. Sensor mudo ou em falha: nao ha medida, ha o ultimo valor.
     *
     *    O QUADRO RECUSADO TAMBEM (R16-01, 16/10/2026). Com o enlace de pe e o
     *    quadro nao-finito, o sensors.c guarda os ultimos valores aceitos e
     *    acende o sinal ruim, mas a amostra nao via nada disso: o item 1
     *    julgava os valores congelados, que sao plausiveis, e este so olhava
     *    enlace e falha. Saia motivo zero, e minutos de lixo do MAG viravam um
     *    trecho de CV 0 que a busca dos melhores 5 min escolhia para o laudo.
     *    Pergunta-se ao sensors.c, que e quem sabe, e nao ao alarme, que e
     *    consequencia. (Desde entao o item 1 tambem acusa o quadro recusado,
     *    mas so com o exame ao vivo; este vale sempre.) */
    if(!sensorsReadingCurrent() ||
       alarmsTechActive(ALARM_TECH_SENSOR_LINK) ||
       alarmsTechActive(ALARM_TECH_SENSOR_FAIL))
        why |= EXAM_WHY_SENSOR;

    /* 3. FiO2 alta. NAO e limite de alarme e nao e sobre o paciente: acima
     *    desta fracao a transformacao de Haldane amplifica o erro e a
     *    calorimetria indireta perde confiabilidade. O aparelho ja desenha esta
     *    linha no grafico de FiO2 desde sempre — o que faltava era o arquivo
     *    concordar com ela. */
    if(hmbl.sensorData.FiO2 > (float)FIO2_RELIABLE_MAX_PCT)
        why |= EXAM_WHY_FIO2_HIGH;

    /* 4. Calibracao vencida: a medida existe, a validade dela e que nao. */
    if(alarmsTechActive(ALARM_TECH_CALIB_EXPIRED)) why |= EXAM_WHY_CALIB;

    /* 5. Sem ventilacao. E assim que aspiracao, desconexao de circuito e
     *    transporte aparecem nos gases: o ar para de passar. O limiar nao e
     *    clinico — e a fronteira do "nao esta ventilando", muito abaixo dos
     *    5 a 10 L/min de um adulto. */
    if(hmbl.sensorData.VE < VE_DISCONNECT_LPM) why |= EXAM_WHY_NO_FLOW;

    return why;
}

void examTimerTick(uint32_t deltaMs)
{
    if(deltaMs == 0u) return;
    calorimeterModelTick(deltaMs);
    examFlowTick(deltaMs);
}

bool examFlowAutoFinished(void)
{
    return autoFinished && state == EXAM_FINISHED;
}

bool examFlowPatientConnected(void)
{
    /* Ver o header (D-10). examFlowAutoFinished() ja so vale em FINISHED: sair
     * do encerrado (novo exame, retomar) devolve a regra ao contexto. */
    return examFlowContext() == EXAM_CTX_LIVE || examFlowAutoFinished();
}

bool examFlowTomaInicioRecusado(void)
{
    const bool v = inicioRecusado;
    inicioRecusado = false;
    return v;
}

/* O MAG recusou o 0xCB (01/12/2026). Nao ha resposta de "aceito" para esperar
 * -- o aceito e o primeiro quadro --, entao a gravacao comeca e se desfaz em
 * instantes. Sem 0xCF: o MAG nao entrou em exame. O nitrogenio digitado em
 * Pronto e deste paciente, e fica. */
static void desfazInicio(void)
{
    /* VOLTA AO QUE ERA, e nao sempre a Pronto (revisao de 01/12/2026): o
     * "Repetir" recusado que virasse Pronto gravaria no toque seguinte em nome
     * do paciente anterior, sem perguntar (decisao 3), e religaria os alarmes
     * (D-12). E com a tela que tinha: ate 01/12/2026, a tarde, o encerrado
     * ficava com "0 kcal acumulados", sem o resumo do dia e com um marcador
     * que ninguem fez (visto no kit). */
    const bool     deEncerrado = (antesDoInicio.state == EXAM_FINISHED);
    const uint16_t nitrogenio  = deEncerrado ? antesDoInicio.urineN_dg : hmbl.monitor.urineN_dg;

    descartaGravacao();
    forgetPreviousExam();
    hmbl.monitor.urineN_dg = nitrogenio;

    state                = antesDoInicio.state;
    elapsedMs            = antesDoInicio.elapsedMs;
    autoFinished         = antesDoInicio.autoFinished;
    markerCount          = antesDoInicio.markerCount;
    interruptedId        = antesDoInicio.interruptedId;
    interruptedLastEpoch = antesDoInicio.interruptedLastEpoch;
    markerPending = false;
    lastMarkerT_s = 0;
    pendingNote[0] = 0;
    if(deEncerrado) {
        calorimeterDevolveHistoria();
        examDailyDevolve();
        /* O buraco no arquivo dele continua la (RS-ALM-10). */
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, antesDoInicio.falhaDeGravacao);
    }
    inicioRecusado = true;
}

void examFlowTick(uint32_t dtMs)
{
    if(state != EXAM_RECORDING) return;

    if(magTomaInicioRecusado()) {
        desfazInicio();
        return;
    }

    /* TETO DE 24 H (decisao D-4). O exame que chega nele e finalizado e SALVO,
     * como se o operador tivesse tocado em Finalizar. Se o salvamento falhar o
     * estado continua RECORDING, o alarme de armazenamento sobe por
     * examFlowFinish(), e a proxima chamada tenta de novo. */
    if(dtMs >= EXAM_MAX_DURATION_MS - elapsedMs) {
        elapsedMs = EXAM_MAX_DURATION_MS;
        /* Uma tentativa por EXAM_CAP_RETRY_MS (R16-20, revisao de 16/10/2026).
         * Com o armazenamento falhando, a tentativa se repetia a cada volta do
         * laco: 200 escritas do cabecalho por segundo, ate a memoria voltar. */
        if(capTentou) {
            capDesdeMs += dtMs;
            if(capDesdeMs < EXAM_CAP_RETRY_MS) return;
        }
        capTentou  = true;
        capDesdeMs = 0;
        if(examFlowFinish() != 0u) autoFinished = true;
        return;
    }

    elapsedMs     += dtMs;
    sinceSampleMs += dtMs;

    if(sinceSampleMs < intervalMs) return;
    /* Resto, e nao subtracao (D-4): depois de um atraso de varios intervalos
     * grava-se UMA amostra agora, com o tempo real, e a cadencia segue dali.
     * Com a subtracao sobravam intervalos inteiros no acumulador, e as chamadas
     * seguintes gravavam amostras em rajada para "recuperar". */
    sinceSampleMs %= intervalMs;

    gravaAmostra();
}

/** Grava a amostra deste instante, com a marca que estiver esperando. */
static void gravaAmostra(void)
{
    examSample_t s;
    s.t_s      = elapsedMs / 1000u;
    s.REE      = hmbl.sensorData.REE;
    s.RQ       = hmbl.sensorData.RQ;
    s.VO2      = hmbl.sensorData.VO2;
    s.VCO2     = hmbl.sensorData.VCO2;
    s.FiO2     = hmbl.sensorData.FiO2;
    s.FeO2     = hmbl.sensorData.FeO2;
    s.FeCO2    = hmbl.sensorData.FeCO2;
    s.VE       = hmbl.sensorData.VE;
    s.VT       = hmbl.sensorData.VT;
    s.FR       = hmbl.sensorData.FR;
    s.invalidWhy = examFlowWhyInvalid();

    s.flags = 0;
    /* A tela ja calcula o coeficiente de variacao para os arcos; reaproveitar
     * o mesmo criterio evita que o arquivo diga "estavel" e a tela diga o
     * contrario no mesmo instante. */
    if(calorimeterIsSteady()) s.flags |= EXAM_FLAG_STEADY;
    /* O sinalizador de suspeita passa a ser DERIVADO do motivo: ha motivo, nao
     * vale. Manter os dois independentes deixaria existir amostra "suspeita sem
     * motivo" e "com motivo mas boa", e ninguem saberia qual acreditar. */
    if(s.invalidWhy != 0u) s.flags |= EXAM_FLAG_SUSPECT;
    if(markerPending) s.flags |= EXAM_FLAG_MARKER;

    /* Gravacao que falha VIRA ALARME, e nao um retorno descartado.
     *
     * Antes o retorno era ignorado: a amostra sumia, sampleCount nao andava, e
     * a tela seguia com o cronometro correndo e os graficos desenhando. Dava
     * exame de quarenta minutos que exportava tres amostras, descoberto no
     * Excel, depois que o paciente ja tinha ido.
     *
     * A condicao FICA ligada ate a proxima gravacao comecar, ou ate o exame
     * sair de cena (descartado, apagado, cadastro novo: forgetPreviousExam,
     * desde 17/11/2026; o RS-ALM-10 ainda nao diz isso, espera o RT). Limpar na
     * primeira escrita que voltasse a funcionar apagaria o aviso de um buraco
     * que continua no arquivo — o operador precisa saber que aquele exame tem
     * falha, mesmo que a memoria tenha voltado a aceitar.
     *
     * A marca e a nota ficam esperando a amostra seguinte (AUD-CORE-APP-030):
     * a nota entrava antes, com o t_s de uma amostra que podia nao chegar ao
     * arquivo. */
    if(!examStoreAppend(&s)) {
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        return;
    }
    /* So o que FOI gravado entra no resumo diario: o painel e o CSV contam a
     * mesma historia, inclusive quando a memoria falha no meio. */
    examDailyAdd(&s);

    if(markerPending) {
        markerPending = false;
        markerCount++;
        /* Guarda o instante para que uma nota digitada DEPOIS desta amostra
         * ainda encontre a que marcar. */
        lastMarkerT_s = s.t_s;
        if(pendingNote[0] != 0) {
            /* A tela ja disse "Nota registrada": se o arquivo recusar, nao pode
             * ser calado (AUD-CORE-APP-006). */
            if(!examStoreNote(s.t_s, pendingNote))
                alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
            pendingNote[0] = 0;
        }
    }
}
