/**
 * @file sensors.c
 * @brief Entrada de dados dos sensores (FW06).
 */

#include "app.h"
#include "mag.h"
#include "sensors.h"
#include "alarms.h"
#include "gui/calorimeter.h"

static const sensorBackend_t * be;

static bool     linkUp;
static uint32_t sinceFrameMs;
static uint32_t frameCount;
static uint32_t lostCount;
static uint32_t lastSeq;
static bool     haveSeq;

void sensorsSetBackend(const sensorBackend_t * b)
{
    be = b;
}

void sensorsInit(void)
{
    linkUp       = false;
    sinceFrameMs = 0;
    frameCount   = 0;
    lostCount    = 0;
    lastSeq      = 0;
    haveSeq      = false;

    if(be && be->init) be->init();

    /* Comeca com o enlace declarado caido, e nao "ok ate prova em contrario":
     * antes do primeiro quadro nao ha nada que sustente dizer que o sensor
     * responde. */
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
}

/** Deriva o que a aplicacao usa mas o sensor nao entrega.
 *
 *  RQ e REE nao vem do MAG4: sao calculados a partir de VO2 e VCO2. Ficam aqui
 *  e nao na tela para que exista uma resposta so — a tela, o arquivo do exame
 *  e o CSV precisam concordar sobre qual REE foi medido em cada instante. */
static void derive(void)
{
    if(mdcap.sensorData.VO2 > 0.0f)
        mdcap.sensorData.RQ = mdcap.sensorData.VCO2 / mdcap.sensorData.VO2;
    else
        mdcap.sensorData.RQ = 0.0f;

    /* Weir abreviada, sem o termo de nitrogenio urinario: o erro fica abaixo
     * de 2% e a coleta de urina de 24 h nao acontece a beira do leito. O 1,44
     * converte mL/min em L/dia. */
    mdcap.sensorData.REE = (3.941f * mdcap.sensorData.VO2 +
                            1.106f * mdcap.sensorData.VCO2) * 1.44f;
}

static void apply(const sensorReading_t * r)
{
    mdcap.sensorData.VO2   = r->VO2;
    mdcap.sensorData.VCO2  = r->VCO2;
    mdcap.sensorData.FiO2  = r->FiO2;
    mdcap.sensorData.FeO2  = r->FeO2;
    mdcap.sensorData.FeCO2 = r->FeCO2;
    mdcap.sensorData.VE    = r->VE;
    mdcap.sensorData.VT    = r->VT;
    mdcap.sensorData.FR    = r->FR;
    derive();
}

void sensorsTick(uint32_t dtMs)
{
    /* O relogio do MAG anda no mesmo tique dos sensores: e o unico laco que
     * ja roda com dt conhecido nos dois alvos. Sem isto a espera de 40 s da
     * autocalibracao nunca terminaria. */
    magTick(dtMs);

    sensorReading_t r;

    if(be && be->poll && be->poll(&r)) {
        /* Buraco no sequencial e quadro perdido no caminho. Nao derruba o
         * enlace — perder um quadro entre dezenas e normal em serial; o que
         * interessa e a contagem subindo, que a tela de servico mostra. */
        if(haveSeq && r.seq > lastSeq + 1) lostCount += (r.seq - lastSeq - 1);
        lastSeq = r.seq;
        haveSeq = true;

        frameCount++;
        sinceFrameMs = 0;
        linkUp       = true;

        apply(&r);
        alarmsSetCondition(ALARM_TECH_SENSOR_FAIL, r.fault);
    }
    else {
        sinceFrameMs += dtMs;
        if(sinceFrameMs >= SENSOR_TIMEOUT_MS) linkUp = false;
    }

    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, !linkUp);

    /* Plausibilidade e a segunda barreira, depois do que o sensor diz de si.
     * Vale mesmo com o enlace saudavel: sensor pode responder bonito e estar
     * medindo ar ambiente por circuito desconectado.
     *
     * Com o enlace caido nao se avalia: os numeros na tela sao os ultimos
     * validos, e acusa-los de implausiveis somaria um alarme redundante ao de
     * comunicacao, que ja diz o que houve. */
    alarmsSetCondition(ALARM_TECH_SIGNAL_BAD, linkUp && !calorimeterSignalOk());
}

bool     sensorsLinkUp(void)       { return linkUp; }
uint32_t sensorsFrameCount(void)   { return frameCount; }
uint32_t sensorsLostCount(void)    { return lostCount; }
uint32_t sensorsMsSinceFrame(void) { return sinceFrameMs; }

void sensorsResetStats(void)
{
    /* Nao mexe em lastSeq/haveSeq: contador e estatistica, sequencial e estado
     * do enlace. Zerando os dois juntos, o primeiro quadro depois de "zerar
     * contadores" na tela de servico nunca contava perda — justamente o quadro
     * em que o tecnico esta olhando. */
    frameCount = 0;
    lostCount  = 0;
}
