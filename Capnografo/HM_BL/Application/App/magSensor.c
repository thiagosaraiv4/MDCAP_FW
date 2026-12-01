/**
 * @file magSensor.c
 * @brief Backend de sensores do MAG real. Ver magSensor.h.
 *
 * O poll() so le o que o magProto ja montou. Quem tira os bytes da fila e os
 * entrega ao magProto e o laco principal (magUartDrena, no firmware), a cada
 * volta: o poll() roda a cada 500 ms, e a fila de 1024 bytes nao pode esperar
 * por ele.
 *
 * SEQUENCIAL: o protocolo B01.40 nao tem. O campo `t` (segundos desde o inicio)
 * nao serve: dois ciclos no mesmo segundo repetiriam, e um ciclo a cada 6 s
 * contaria cinco quadros "perdidos" na tela de servico. Aqui o sequencial e
 * nosso, um por quadro aceito: a contagem de perdidos do sensors.c fica em zero
 * por construcao, e isso e o certo -- o MAG nao da como saber o que se perdeu.
 */
#include "magSensor.h"

static uint32_t s_seq;

static uint16_t paraU16(int32_t v)
{
    if(v < 0) return 0u;
    if(v > 65535) return 65535u;
    return (uint16_t)v;
}

void magSensorConverte(const magQuadroExame_t * q, sensorReading_t * r)
{
    if(q == 0 || r == 0) return;

    r->VO2   = (float)q->vo2_mLmin;            /* L/min x 1000 = mL/min */
    r->VCO2  = (float)q->vco2_mLmin;
    r->FiO2  = MAG_FIO2_SUPOSTA_PCT;           /* nao vem no quadro: ver .h */
    r->FeO2  = (float)q->o2_mpct  / 1000.0f;   /* % */
    r->FeCO2 = (float)q->co2_mpct / 1000.0f;   /* % */
    r->VE    = (float)q->ve_mLmin / 1000.0f;   /* L/min */
    r->VT    = paraU16(q->veCiclo_mL);         /* L x 1000 = mL */
    r->FR    = (q->fr_rpm > 65535u) ? 65535u : (uint16_t)q->fr_rpm;

    /* O PROTOCOLO DIZ QUANDO NAO E MEDIDA (secao 7, observacoes). Zero aqui nao
     * e "zero medido": e o sensor de CO2 aquecendo ou sem zero valido, ou o
     * ciclo que nao fechou. Aplicar mostraria RQ e REE zerados como numero. */
    r->fault = (q->co2_mpct <= 0)   || (q->vo2_mLmin <= 0) || (q->vco2_mLmin <= 0) ||
               (q->ve_mLmin <= 0)   || (q->fr_rpm == 0u);

    /* Sem FR nao ha ritmo a esperar: o teto. E esse quadro ja e fault, entao
     * nenhum valor fica na tela por causa dele. */
    r->validoMs = (q->fr_rpm == 0u) ? SENSOR_VALIDADE_MAX_MS
                                    : MAG_VALIDADE_MS_POR_FR / q->fr_rpm;
}

static void magSensorInit(void)
{
    s_seq = 0u;
    magProtoReset();
}

static bool magSensorPoll(sensorReading_t * out)
{
    magQuadroExame_t q;

    if(out == 0 || !magProtoQuadro(&q)) return false;

    magSensorConverte(&q, out);
    out->seq = ++s_seq;
    return true;
}

static const sensorBackend_t s_backend = { magSensorInit, magSensorPoll, 0 };

const sensorBackend_t * magSensorBackend(void) { return &s_backend; }
