/**
 * @file calStore.c
 * @brief Ver calStore.h — sobretudo as tres diferencas em relacao ao
 *        settingsStore, que explicam quase toda decisao deste arquivo.
 */

#include "app.h"
#include "calStore.h"
#include "calibration.h"
#include "crc32.h"

#include "gui/testFlow.h"   /* registro pre-exame: calibrationLastEpoch/Passed */

#include <string.h>

#define CALSTORE_MAGIC   0x4D444343u   /* "MDCC" */
#define CALSTORE_VERSION 1

/**
 * O que vai a disco.
 *
 * Campos explicitos e travados por static assert, como o settingsStore e o
 * cabecalho do exame. Os fatores sao float porque sao medidas — converter para
 * inteiro escalado exigiria escolher a escala de cada um dos doze, e uma
 * escala errada em um deles e um erro que so aparece meses depois.
 *
 * factorCount fecha um buraco que os outros formatos nao tem: CAL_F_COUNT pode
 * crescer quando o hardware de fluxo entrar. Um bloco de 12 fatores lido por
 * um firmware de 15 tem CRC valido, tamanho diferente e significado trocado.
 * Guardar a contagem faz esse caso ser recusado em vez de mal interpretado.
 */
typedef struct
{
    uint32_t magic;
    uint16_t version;
    uint16_t size;              /**< Permite crescer o bloco sem quebrar leitores. */

    uint32_t lastEpoch;         /**< Ultima calibracao. 0 = nunca. */
    uint32_t checkEpoch;        /**< Ultima verificacao pre-exame. 0 = nunca. */
    uint8_t  checkPassed;       /**< 0/1. So tem sentido com checkEpoch != 0. */
    uint8_t  factorCount;       /**< Quantos floats seguem. Ver acima. */
    uint16_t pad;

    float    refO2;             /**< Certificado do cilindro, digitado. */
    float    refCO2;
    float    value[CAL_F_COUNT];

    uint32_t crc;
} calRecord_t;

/* 4+2+2 +4+4+1+1+2 +4+4+48 +4 = 80 com CAL_F_COUNT == 12.
 * Se o layout mudar, sobe a versao — mesmo contrato do examStore. */
typedef char calstore_size_check[(sizeof(calRecord_t) == 80) ? 1 : -1];

static const calBackend_t * be;
static calRecord_t          lastSaved;
static bool                 haveLast;
static calStoreResult_t     lastResult = CAL_STORE_NO_BACKEND;

void calStoreInstall(const calBackend_t * backend)
{
    be = backend;
}

calStoreResult_t calStoreLastResult(void)
{
    return lastResult;
}

static uint32_t recordCrc(const calRecord_t * r)
{
    /* Tudo menos o proprio crc, que e o ultimo campo. */
    return crc32(r, (uint32_t)(sizeof(*r) - sizeof(uint32_t)));
}

static void fillFromModel(calRecord_t * r)
{
    memset(r, 0, sizeof(*r));
    r->magic       = CALSTORE_MAGIC;
    r->version     = CALSTORE_VERSION;
    r->size        = (uint16_t)sizeof(*r);
    r->lastEpoch   = calFactorsLastEpoch();
    r->checkEpoch  = calibrationLastEpoch();
    r->checkPassed = calibrationLastPassed() ? 1u : 0u;
    r->factorCount = (uint8_t)CAL_F_COUNT;
    r->refO2       = calFactorsRefO2();
    r->refCO2      = calFactorsRefCO2();

    for(uint32_t i = 0; i < CAL_F_COUNT; i++)
        r->value[i] = calFactorsValue((calFactorId_t)i);

    r->crc = recordCrc(r);
}

/**
 * O valor pode ter sido medido por um analisador?
 *
 * NAO confere a faixa aceitavel do fator, e isso e o ponto: fator fora da
 * faixa e uma calibracao REPROVADA, que e informacao a preservar, nao lixo a
 * descartar. Ver calStore.h, diferenca 1.
 *
 * `v != v` e o teste de NaN sem depender de math.h — NaN e o unico valor que
 * nao e igual a si mesmo. A comparacao seguinte derruba os dois infinitos.
 */
static bool isMeasurable(float v)
{
    if(v != v) return false;
    return v <= 1.0e6f && v >= -1.0e6f;
}

/**
 * Recusa o bloco inteiro se algo nele nao puder ter sido escrito por este
 * firmware.
 *
 * As referencias do cilindro SAO conferidas contra a faixa, ao contrario dos
 * fatores: quem as escreve e calFactorsSetRefO2/CO2, que recusa fora da
 * faixa. Um valor fora, no disco, nao veio daqui.
 */
static bool isPlausible(const calRecord_t * r)
{
    if(r->factorCount != (uint8_t)CAL_F_COUNT) return false;
    if(r->checkPassed > 1u)                    return false;

    /* Registro pre-exame sem data nao pode trazer desfecho: "reprovou" sem
     * quando e uma linha que a tela de Servico nao sabe exibir. */
    if(r->checkEpoch == 0u && r->checkPassed != 0u) return false;

    if(r->refO2  < CAL_REF_O2_MIN  || r->refO2  > CAL_REF_O2_MAX)  return false;
    if(r->refCO2 < CAL_REF_CO2_MIN || r->refCO2 > CAL_REF_CO2_MAX) return false;

    for(uint32_t i = 0; i < CAL_F_COUNT; i++)
        if(!isMeasurable(r->value[i])) return false;

    return true;
}

calStoreResult_t calStoreLoad(void)
{
    calRecord_t r;

    if(!be || !be->load) {
        lastResult = CAL_STORE_NO_BACKEND;
        return lastResult;
    }

    if(!be->load(&r, sizeof(r))) {
        lastResult = CAL_STORE_EMPTY;
        return lastResult;
    }

    /* Daqui para baixo havia bloco gravado. Qualquer recusa e CAL_STORE_REJECTED
     * e nao CAL_STORE_EMPTY: o aparelho tinha calibracao e perdeu, e quem olhar
     * a tela de Servico precisa saber a diferenca. */
    if(r.magic   != CALSTORE_MAGIC)   { lastResult = CAL_STORE_REJECTED; return lastResult; }
    if(r.version >  CALSTORE_VERSION) { lastResult = CAL_STORE_REJECTED; return lastResult; }
    if(r.size    != sizeof(r))        { lastResult = CAL_STORE_REJECTED; return lastResult; }
    if(r.crc     != recordCrc(&r))    { lastResult = CAL_STORE_REJECTED; return lastResult; }
    if(!isPlausible(&r))              { lastResult = CAL_STORE_REJECTED; return lastResult; }

    for(uint32_t i = 0; i < CAL_F_COUNT; i++)
        calFactorsSet((calFactorId_t)i, r.value[i]);

    /* O retorno destas duas nao e conferido de proposito: isPlausible ja
     * garantiu a faixa, e tratar aqui de novo esconderia onde a regra mora. */
    calFactorsSetRefO2(r.refO2);
    calFactorsSetRefCO2(r.refCO2);

    /* A data vai DEPOIS dos fatores. Marcar calibracao antes de aplicar os
     * valores deixaria, no meio da funcao, um aparelho que se diz calibrado
     * com fatores de fabrica. */
    calFactorsMarkDone(r.lastEpoch);

    calibrationSetLastRecord(r.checkEpoch, r.checkPassed != 0u);

    lastSaved  = r;
    haveLast   = true;
    lastResult = CAL_STORE_OK;
    return lastResult;
}

bool calStoreSaveIfChanged(void)
{
    calRecord_t r;

    if(!be || !be->save) return false;

    fillFromModel(&r);

    /* Compara pelo CRC, como o settingsStore: e o mesmo numero que ja resume o
     * bloco, e nao ha o que esquecer quando alguem acrescentar um campo. */
    if(haveLast && lastSaved.crc == r.crc) return false;

    if(!be->save(&r, sizeof(r))) return false;

    lastSaved = r;
    haveLast  = true;
    return true;
}
