/*
 * sim_stubs.cpp
 *
 * Substitui, no simulador Qt, o codigo do firmware que fala direto com
 * hardware I2C. Core/Application/App/powerManager.cpp nao entra na build do
 * simulador (depende dos CIs BQ24295/BQ27441 via hi2c4); estes stubs ocupam
 * o lugar dele, com valores fixos plausiveis para a barra de status.
 */

#include <app.h>
#include <stdio.h>
#include <time.h>
#include <examStore.h>
#include <examResults.h>
#include <sensors.h>

extern void examStoreInstallSimBackend();

void initPowerManager()
{
    /* Sem PMIC no simulador. */
}

/* Dados de calorimetria plausiveis para o simulador. Nao existe sensor aqui, e
 * uma tela inteira de "--" nao permite julgar diagramacao nem hierarquia.
 *
 * Os valores rondam um adulto ventilado tipico (REE ~1800 kcal/d, RQ ~0,85,
 * VO2 ~250 mL/min) com deriva lenta, para as curvas terem forma sem virar
 * ruido. Nao e modelo fisiologico — e cenografia para avaliar a interface. */
static uint32_t simSeq;

/* Enlace mudo, para a captura conseguir fotografar um alarme tecnico.
 *
 * Calar o BACKEND, e nao levantar a condicao por fora com
 * alarmsSetCondition(): assim o alarme aparece pelo caminho de verdade — o
 * sensors.c conta o silencio e declara o enlace caido —, e a foto mostra o que
 * o aparelho mostraria. Forcar a condicao daria uma imagem bonita e um teste
 * que nao exercita nada. */
static bool simMuted = false;

void simSensorsSetMute(bool on) { simMuted = on; }

static bool simPoll(sensorReading_t * out)
{
    uint32_t k = ++simSeq;

    /* lv_trigo_sin devolve -32767..32767 para um angulo em graus. Dividindo
     * pela amplitude cheia temos -1..1, e dai a oscilacao em torno da linha de
     * base. A versao anterior multiplicava de novo por 10 e a curva escapava
     * para cima em vez de oscilar. */
    float osc = (float)lv_trigo_sin((int16_t)((k * 3) % 360)) / 32767.0f;
    float wobble = (float)((k * 37) % 100) / 100.0f - 0.5f;

    /* Nao preenche RQ nem REE: eles sao derivados de VO2 e VCO2 pela camada de
     * sensores, como sera com o MAG4. Calcula-los aqui deixaria o simulador
     * exercitando um caminho que o aparelho nao tem. */
    out->VO2   = 250.0f + 15.0f * osc + wobble * 4.0f;
    out->VCO2  = out->VO2 * 0.85f + wobble * 3.0f;
    out->FiO2  = 40.0f + wobble * 0.6f;
    out->FeO2  = 34.5f + wobble * 0.5f;
    out->FeCO2 = 4.2f + wobble * 0.2f;
    out->VT    = (uint16_t)(480 + wobble * 20);
    out->VE    = 7.8f + wobble * 0.4f;
    out->FR    = (uint16_t)(16 + (k % 3));
    out->seq   = k;
    out->fault = false;
    return !simMuted;
}

static void simSensorInit(void) { simSeq = 0; }

static const sensorBackend_t simSensorBackend = {
    simSensorInit, simPoll, nullptr,
};

/* Bomba a camada de sensores. No aparelho quem chama sensorsTick() e o laco
 * principal ou a interrupcao da serial; aqui, um timer do LVGL. */
static void sensorPump(lv_timer_t * t)
{
    LV_UNUSED(t);
    sensorsTick(500);
}

/* Grava um exame completo e exporta o CSV, exercitando FW04 e FW05 de ponta a
 * ponta sem hardware. Roda uma vez no arranque do simulador, com MDCAP_EXAMS
 * apontando para onde os arquivos devem sair. */
void simulateExamRecording(const char * csvPath)
{
    examStoreInstallSimBackend();

    /* 30 minutos a uma amostra por 10 s = 180 amostras, que e a ordem de
     * grandeza de um exame real de calorimetria de beira de leito. */
    const uint32_t N = 180;
    if(!examStoreBegin((uint32_t)time(NULL), 10000)) return;

    for(uint32_t i = 0; i < N; i++) {
        sensorsTick(500);

        examSample_t s = {};
        s.t_s   = i * 10;
        s.REE   = mdcap.sensorData.REE;
        s.RQ    = mdcap.sensorData.RQ;
        s.VO2   = mdcap.sensorData.VO2;
        s.VCO2  = mdcap.sensorData.VCO2;
        s.FiO2  = mdcap.sensorData.FiO2;
        s.FeO2  = mdcap.sensorData.FeO2;
        s.FeCO2 = mdcap.sensorData.FeCO2;
        s.VE    = mdcap.sensorData.VE;
        s.VT    = mdcap.sensorData.VT;
        s.FR    = mdcap.sensorData.FR;
        /* Primeiras amostras fora do estado estacionario, como num teste real:
         * o paciente leva alguns minutos para estabilizar. */
        s.flags = (i > 18) ? EXAM_FLAG_STEADY : 0;
        if(i == 60) s.flags |= EXAM_FLAG_MARKER;

        examStoreAppend(&s);
    }

    examStoreEnd();

    examInfo_t info[8];
    uint32_t n = examStoreList(info, 8, 0);
    /* Pelo examResults: assim a exportacao de demonstracao exercita o caminho
     * COMPLETO, com o bloco do intervalo de media, e o arquivo que sai daqui e
     * igual ao que o operador leva. Com NULL saia sem o resumo, e quem
     * inspecionasse este CSV veria um export que nao e o de verdade. */
    if(n > 0) examResultsExportCsv(info[0].id, csvPath);
}

void simulateSensorsStart()
{
    /* Paciente de demonstracao, para o cabecalho e o predito nao ficarem vazios. */
    snprintf(mdcap.patient.name, sizeof(mdcap.patient.name), "Demo Ventilador");
    mdcap.patient.gender   = MALE;
    mdcap.patient.weightKg = 80;
    mdcap.patient.heightCm = 170;

    sensorsSetBackend(&simSensorBackend);
    sensorsInit();
    lv_timer_create(sensorPump, 500, NULL);
}

void BatteryStats()
{
    /* Bateria ficticia: 76%, descarregando, para a barra de status ter o que
     * mostrar. Corrente negativa = descarga (positiva acionaria o icone de
     * carregamento em app.cpp). */
    mdcap.batt.soc          = 76;
    mdcap.batt.volts        = 3900;
    mdcap.batt.current      = -250;
    mdcap.batt.fullCapacity = 2200;
    mdcap.batt.capacity     = 1672;
    mdcap.batt.power        = -975;
    mdcap.batt.health       = 98;

    /* O simulador TEM medidor de bateria, por definicao: os numeros acima sao
     * a cenografia. Sem esta linha o app.cpp -- que e compartilhado -- cairia
     * no ramo "sem medidor" e o simulador mostraria "--%" para sempre.
     *
     * Este stub existe justamente porque o powerManager.cpp real NAO e
     * compilado aqui; entao todo campo novo daquele lado precisa aparecer
     * deste. Acrescentado em 29/08/2026 junto com batt.valido. */
    mdcap.batt.valido       = true;
}
