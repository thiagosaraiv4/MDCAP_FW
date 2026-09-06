/**
 * @file sensors.c
 * @brief Entrada de dados dos sensores (FW06).
 */

#include "app.h"
#include "sensors.h"
#include "alarms.h"
#include "gui/calorimeter.h"
#include "calibration.h"   /* calFactorsIsMeasurable */

static const sensorBackend_t * be;

static bool     linkUp;

/* A ultima leitura recebida era finita?
 *
 * Comeca TRUE, e isso e escolha: antes do primeiro quadro nao ha leitura para
 * acusar, e nascer false somaria um alarme de sinal ruim ao de enlace caido,
 * que ja diz o que houve. O ALARM_TECH_SIGNAL_BAD so e avaliado com linkUp. */
static bool     ultimaLeituraFinita = true;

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

    /* Volta a true junto com o resto: reiniciar o modulo nao pode herdar a
     * acusacao de uma leitura ruim de antes do reinicio. */
    ultimaLeituraFinita = true;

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
    if(hmbl.sensorData.VO2 > 0.0f)
        hmbl.sensorData.RQ = hmbl.sensorData.VCO2 / hmbl.sensorData.VO2;
    else
        hmbl.sensorData.RQ = 0.0f;

    /* Weir abreviada, sem o termo de nitrogenio urinario: o erro fica abaixo
     * de 2% e a coleta de urina de 24 h nao acontece a beira do leito. O 1,44
     * converte mL/min em L/dia. */
    hmbl.sensorData.REE = (3.941f * hmbl.sensorData.VO2 +
                            1.106f * hmbl.sensorData.VCO2) * 1.44f;
}

/**
 * A leitura inteira e finita?
 *
 * BARREIRA DA RAIZ. Ate 06/09/2026 o apply() copiava os oito campos sem olhar,
 * e um NaN vindo do sensor entrava direto no hmbl.sensorData -- de onde
 * contaminava o RQ e o REE no derive(), o registro do exame e a tela, e, o que
 * e pior, DESLIGAVA o alarme: `v < min` e `v > max` sao ambos falsos com NaN.
 *
 * Predicado compartilhado, e nao um isfinite() solto: calFactorsIsMeasurable()
 * vive atras de um #error contra -ffast-math, que podaria a checagem calada.
 */
static bool leituraFinita(const sensorReading_t * r)
{
    /* SO OS SEIS FLOATS. VT e FR sao uint16_t (ver sensorReading_t): passa-los
     * por aqui converteria para float, daria sempre finito, e faria o leitor
     * acreditar numa checagem que nao existe. Inteiro nao tem NaN. */
    return calFactorsIsMeasurable(r->VO2)   && calFactorsIsMeasurable(r->VCO2)  &&
           calFactorsIsMeasurable(r->FiO2)  && calFactorsIsMeasurable(r->FeO2)  &&
           calFactorsIsMeasurable(r->FeCO2) && calFactorsIsMeasurable(r->VE);
}

static void apply(const sensorReading_t * r)
{
    hmbl.sensorData.VO2   = r->VO2;
    hmbl.sensorData.VCO2  = r->VCO2;
    hmbl.sensorData.FiO2  = r->FiO2;
    hmbl.sensorData.FeO2  = r->FeO2;
    hmbl.sensorData.FeCO2 = r->FeCO2;
    hmbl.sensorData.VE    = r->VE;
    hmbl.sensorData.VT    = r->VT;
    hmbl.sensorData.FR    = r->FR;
    derive();
}

void sensorsTick(uint32_t dtMs)
{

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

        /* NAO APLICA leitura com valor nao-finito, e os numeros na tela ficam
         * sendo os ultimos validos -- mesma politica do enlace caido, logo
         * abaixo. Aplicar e depois acusar deixaria o NaN gravado no exame e nos
         * graficos antes de qualquer alarme subir. */
        ultimaLeituraFinita = leituraFinita(&r);
        if(ultimaLeituraFinita) apply(&r);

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
    /* A leitura recusada por nao-finita TEM de acender o sinal ruim por conta
     * propria: como ela nao foi aplicada, o calorimeterSignalOk() continuaria
     * julgando os valores ANTIGOS, que sao plausiveis, e o alarme nunca subiria.
     * Foi exatamente esse buraco que a auditoria de 06/09/2026 achou. */
    alarmsSetCondition(ALARM_TECH_SIGNAL_BAD,
                       linkUp && (!ultimaLeituraFinita || !calorimeterSignalOk()));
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
