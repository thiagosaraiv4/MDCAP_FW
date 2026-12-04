/* Testes de unidade da camada de sensores (sensors.c; PEN-065): Weir e RQ,
 * leitura nao finita, quadro com fault, enlace e sequencial (PEN-109).
 * sensors.c e calibration.c reais; alarmsSetCondition e calorimeterSignalOk
 * de mentira (stubs.c), para o caso ver o que o modulo empurrou. */
#include <math.h>
#include <string.h>
#include "check.h"
#include "app.h"
#include "sensors.h"
#include "stubs.h"

CHECK_GLOBAIS;

static sensorReading_t s_prox;
static bool            s_entrega = true;
static uint32_t        s_seq;

static void beInit(void) {}
static bool bePoll(sensorReading_t * o)
{
    if(!s_entrega) return false;
    *o = s_prox;
    o->seq = ++s_seq;
    return true;
}
static const sensorBackend_t s_be = { beInit, bePoll, 0 };

static void leitura(float vo2, float vco2)
{
    s_prox = (sensorReading_t){ 0 };
    s_prox.VO2 = vo2;     s_prox.VCO2 = vco2;
    s_prox.FiO2 = 21.0f;  s_prox.FeO2 = 17.0f; s_prox.FeCO2 = 3.5f;
    s_prox.VE = 8.0f;     s_prox.VT = 500u;    s_prox.FR = 16u;
}

static void comeca(void)
{
    stubAlarmesZera();
    stubSinalOk = true;
    s_entrega = true;
    s_seq = 0u;
    memset(&hmbl.sensorData, 0, sizeof(hmbl.sensorData));
    sensorsSetBackend(&s_be);
    sensorsInit();
}

static void weir(void)
{
    CASE("weir: VO2 250 e VCO2 200 dao RQ 0,80 e REE 1737,3 kcal/dia");
    comeca();
    leitura(250.0f, 200.0f);
    sensorsTick(500u);
    CHECK_NEAR(hmbl.sensorData.RQ, 0.80, 1e-5);
    CHECK_NEAR(hmbl.sensorData.REE, (3.941 * 250.0 + 1.106 * 200.0) * 1.44, 0.01);
    CHECK(sensorsReadingCurrent() && sensorsLinkUp());

    CASE("weir: sem consumo de O2 medido, RQ e REE sao zero");
    leitura(0.5f, 200.0f);
    sensorsTick(500u);
    CHECK(hmbl.sensorData.RQ == 0.0f && hmbl.sensorData.REE == 0.0f);
    leitura(250.0f, -1.0f);
    sensorsTick(500u);
    CHECK(hmbl.sensorData.RQ == 0.0f && hmbl.sensorData.REE == 0.0f);

    CASE("weir: VO2 no limite de 1 mL/min ainda deriva");
    leitura(1.0f, 0.8f);
    sensorsTick(500u);
    CHECK_NEAR(hmbl.sensorData.RQ, 0.8, 1e-5);
}

static void naoFinito(void)
{
    CASE("nao finito: o quadro com NaN nao e aplicado e conta como recusado");
    comeca();
    leitura(250.0f, 200.0f);
    sensorsTick(500u);
    leitura(NAN, 200.0f);
    sensorsTick(500u);
    CHECK(hmbl.sensorData.VO2 == 250.0f);
    CHECK(!sensorsReadingCurrent() && sensorsFrameRejected() && sensorsLinkUp());

    CASE("nao finito: infinito em qualquer campo tambem");
    leitura(250.0f, 200.0f);
    s_prox.VE = INFINITY;
    sensorsTick(500u);
    CHECK(!sensorsReadingCurrent() && sensorsFrameRejected());

    CASE("nao finito: o quadro bom seguinte volta a valer");
    leitura(260.0f, 210.0f);
    sensorsTick(500u);
    CHECK(sensorsReadingCurrent() && !sensorsFrameRejected() && hmbl.sensorData.VO2 == 260.0f);
}

static void fault(void)
{
    CASE("fault: nao e aplicado, acende a falha do sensor e nao e recusa por valor");
    comeca();
    leitura(250.0f, 200.0f);
    sensorsTick(500u);
    leitura(300.0f, 200.0f);
    s_prox.fault = true;
    sensorsTick(500u);
    CHECK(hmbl.sensorData.VO2 == 250.0f);
    CHECK(!sensorsReadingCurrent() && !sensorsFrameRejected());
    CHECK(stubAlarmeAtivo[ALARM_TECH_SENSOR_FAIL]);
    leitura(300.0f, 200.0f);
    sensorsTick(500u);
    CHECK(!stubAlarmeAtivo[ALARM_TECH_SENSOR_FAIL] && hmbl.sensorData.VO2 == 300.0f);
}

static void enlace(void)
{
    CASE("enlace: nasce caido, com alarme");
    comeca();
    CHECK(!sensorsLinkUp() && stubAlarmeAtivo[ALARM_TECH_SENSOR_LINK]);

    CASE("enlace: o primeiro quadro levanta");
    leitura(250.0f, 200.0f);
    sensorsTick(100u);
    CHECK(sensorsLinkUp() && !stubAlarmeAtivo[ALARM_TECH_SENSOR_LINK]);

    CASE("enlace: silencio ate um passo antes da validade nao derruba");
    s_entrega = false;
    sensorsTick(SENSOR_TIMEOUT_MS - 1u);
    CHECK(sensorsLinkUp());
    sensorsTick(1u);
    CHECK(!sensorsLinkUp() && stubAlarmeAtivo[ALARM_TECH_SENSOR_LINK]);

    CASE("enlace: validade do quadro e respeitada, com teto de 15 s");
    s_entrega = true;
    leitura(250.0f, 200.0f);
    s_prox.validoMs = 60000u;
    sensorsTick(100u);
    s_entrega = false;
    sensorsTick(SENSOR_VALIDADE_MAX_MS - 1u);
    CHECK(sensorsLinkUp());
    sensorsTick(1u);
    CHECK(!sensorsLinkUp());
}

static void sequencial(void)
{
    CASE("sequencial: buraco pequeno conta como perdido");
    comeca();
    leitura(250.0f, 200.0f);
    sensorsTick(100u);
    s_seq += 3u;
    sensorsTick(100u);
    CHECK(sensorsLostCount() == 3u && sensorsResyncCount() == 0u);

    CASE("sequencial: repetido nao e quadro e nao renova o enlace (PEN-109)");
    sensorsResetStats();
    {
        const uint32_t q = sensorsFrameCount();
        s_seq -= 1u;
        sensorsTick(1000u);
        CHECK(sensorsRepeatCount() == 1u && sensorsFrameCount() == q && sensorsMsSinceFrame() == 1000u);
        s_seq -= 1u; sensorsTick(1000u);
        s_seq -= 1u; sensorsTick(1000u);
        CHECK(!sensorsLinkUp() && stubAlarmeAtivo[ALARM_TECH_SENSOR_LINK]);
    }

    CASE("sequencial: salto acima do teto e recomeco ressincronizam (PEN-109)");
    sensorsTick(100u);
    sensorsResetStats();
    s_seq += SENSOR_SALTO_MAX + 1u;
    sensorsTick(100u);
    s_seq = 0u;
    sensorsTick(100u);
    CHECK(sensorsLostCount() == 0u && sensorsResyncCount() == 2u && sensorsLinkUp());
}

int main(void)
{
    weir();
    naoFinito();
    fault();
    enlace();
    sequencial();
    CHECK_FIM();
}
