/**
 * @file examFlow.c
 * @brief Maquina de estados do exame (FW07 — regra de negocio).
 */

#include "app.h"
#include "examFlow.h"
#include "examStore.h"
#include "gui/calorimeter.h"
#include "gui/testFlow.h"
#include "alarms.h"

#include <time.h>

/** Intervalo usado quando o ajuste esta zerado ou fora de faixa.
 *
 *  Nao e mais O intervalo: desde 14/08/2026 quem manda e
 *  mdcap.settings.general.sampleIntervalS (10/30/60 s). Isto e so o piso de
 *  seguranca — gravar a cada 0 ms travaria o laco, e um exame sem intervalo
 *  declarado seria ilegivel. */
#define SAMPLE_INTERVAL_FALLBACK_MS 10000u

static examState_t state = EXAM_IDLE;
static uint32_t    elapsedMs;
static uint32_t    sinceSampleMs;
/** Intervalo DESTE exame, congelado no inicio. Ver examFlowSampleIntervalMs. */
static uint32_t    intervalMs = SAMPLE_INTERVAL_FALLBACK_MS;
static bool        markerPending;
static uint16_t    markerCount;
static uint32_t    lastExamId;

void examFlowInit(void)
{
    state = EXAM_IDLE;
    elapsedMs = 0;
    sinceSampleMs = 0;
    markerPending = false;
    lastExamId = 0;
}

examState_t examFlowState(void)
{
    return state;
}

uint32_t examFlowLastExamId(void)
{
    return lastExamId;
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

    uint32_t s = (uint32_t)mdcap.settings.general.sampleIntervalS * 1000u;
    return s ? s : SAMPLE_INTERVAL_FALLBACK_MS;
}

void examFlowStartSetup(void)
{
    /* Exame anterior em curso e descartado aqui e nao silenciosamente mais
     * tarde: comecar um cadastro novo e uma decisao explicita do operador. */
    if(state == EXAM_RECORDING) examStoreAbort();

    examFlowInit();
    state = EXAM_SETUP;
    loadPatientSetupScreen();
}

void examFlowEnterSetup(void)
{
    /* Nao descarta exame em curso, ao contrario de examFlowStartSetup: isto e
     * so "abrir a tela de cadastro", nao "comecar exame novo". */
    state = EXAM_SETUP;
    loadPatientSetupScreen();
}

void examFlowEnterCalibration(void)
{
    state = EXAM_CALIBRATING;
    loadCalibrationScreen();
}

void examFlowEnterMonitoring(void)
{
    /* Nao mexe no estado se houver gravacao em curso: abrir a tela nao pode
     * interromper um exame. */
    if(state != EXAM_RECORDING) state = EXAM_READY;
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

    /* CONGELA o intervalo aqui, e so aqui (decisao de produto de 14/08/2026).
     *
     * O cabecalho declara um intervalo e o arquivo e indexado por
     * multiplicacao; se o ajuste valesse em tempo real, mudar o dropdown no
     * meio de um exame faria as amostras seguintes nascerem noutra cadencia
     * que a declarada, e o exame passaria a mentir sobre si mesmo. Por isto
     * mexer no dropdown durante a gravacao nao altera o exame em andamento —
     * vale para o proximo. */
    intervalMs = (uint32_t)mdcap.settings.general.sampleIntervalS * 1000u;
    if(intervalMs == 0u) intervalMs = SAMPLE_INTERVAL_FALLBACK_MS;

    if(!examStoreBegin((uint32_t)time(NULL), intervalMs)) {
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        return false;
    }

    /* So aqui a condicao se apaga: exame novo, arquivo novo. */
    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);

    state = EXAM_RECORDING;
    elapsedMs = 0;
    sinceSampleMs = intervalMs;  /* grava a primeira amostra de imediato */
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

void examFlowAbort(void)
{
    if(state == EXAM_RECORDING) examStoreAbort();

    state = EXAM_IDLE;
    elapsedMs = 0;
    markerPending = false;
}

uint32_t examFlowFinish(void)
{
    if(state != EXAM_RECORDING) return 0;

    /* Falhar aqui e pior do que parece: e nesta escrita que o cabecalho recebe
     * a contagem de amostras. Sem ela o arquivo fica com sampleCount = 0 e o
     * exame inteiro se torna ilegivel, ainda que as amostras estejam la. O
     * estado NAO passa para FINISHED — a tela precisa poder tentar de novo. */
    if(!examStoreEnd()) {
        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
        return 0;
    }

    examInfo_t info[1];
    lastExamId = (examStoreList(info, 1, 0) > 0) ? info[0].id : 0;

    state = EXAM_FINISHED;
    return lastExamId;
}

void examFlowTick(uint32_t dtMs)
{
    if(state != EXAM_RECORDING) return;

    elapsedMs     += dtMs;
    sinceSampleMs += dtMs;

    if(sinceSampleMs < intervalMs) return;
    sinceSampleMs -= intervalMs;

    examSample_t s;
    s.t_s      = elapsedMs / 1000u;
    s.REE      = mdcap.sensorData.REE;
    s.RQ       = mdcap.sensorData.RQ;
    s.VO2      = mdcap.sensorData.VO2;
    s.VCO2     = mdcap.sensorData.VCO2;
    s.FiO2     = mdcap.sensorData.FiO2;
    s.FeO2     = mdcap.sensorData.FeO2;
    s.FeCO2    = mdcap.sensorData.FeCO2;
    s.VE       = mdcap.sensorData.VE;
    s.VT       = mdcap.sensorData.VT;
    s.FR       = mdcap.sensorData.FR;
    s.reserved = 0;

    s.flags = 0;
    /* A tela ja calcula o coeficiente de variacao para os arcos; reaproveitar
     * o mesmo criterio evita que o arquivo diga "estavel" e a tela diga o
     * contrario no mesmo instante. */
    if(calorimeterIsSteady()) s.flags |= EXAM_FLAG_STEADY;
    /* Marca a amostra no arquivo tambem: quem ler o CSV depois precisa saber
     * que aquele instante nao era confiavel, nao so quem estava na frente da
     * tela na hora. */
    if(!calorimeterSignalOk()) s.flags |= EXAM_FLAG_SUSPECT;
    if(markerPending) {
        s.flags |= EXAM_FLAG_MARKER;
        markerPending = false;
        markerCount++;
    }

    /* Gravacao que falha VIRA ALARME, e nao um retorno descartado.
     *
     * Antes o retorno era ignorado: a amostra sumia, sampleCount nao andava, e
     * a tela seguia com o cronometro correndo e os graficos desenhando. Dava
     * exame de quarenta minutos que exportava tres amostras, descoberto no
     * Excel, depois que o paciente ja tinha ido.
     *
     * A condicao FICA ligada ate a proxima gravacao comecar. Limpar na
     * primeira escrita que voltasse a funcionar apagaria o aviso de um buraco
     * que continua no arquivo — o operador precisa saber que aquele exame tem
     * falha, mesmo que a memoria tenha voltado a aceitar. */
    if(!examStoreAppend(&s)) alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);
}
