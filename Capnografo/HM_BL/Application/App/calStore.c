/**
 * @file calStore.c
 * @brief Ver calStore.h — sobretudo as tres diferencas em relacao ao
 *        settingsStore, que explicam quase toda decisao deste arquivo.
 */

#include "app.h"
#include "calStore.h"
#include "calibration.h"
#include "alarms.h"          /* a falha de gravacao vira alarme (R16-13) */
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
static calSaveResult_t      lastSave   = CAL_SAVE_NEVER;

void calStoreInstall(const calBackend_t * backend)
{
    be = backend;
}

calStoreResult_t calStoreLastResult(void)
{
    return lastResult;
}

calSaveResult_t calStoreLastSaveResult(void)
{
    return lastSave;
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
 * O criterio de "isto pode ter sido medido" mora em calFactorsIsMeasurable(),
 * no calibration.c, e este arquivo o CHAMA em vez de ter o seu.
 *
 * Ate 04/09/2026 havia uma copia aqui, com o truque `v != v` para nao depender
 * de math.h. Duas definicoes do mesmo predicado no mesmo bloco divergem na
 * primeira manutencao -- e ja tinham divergido em consequencia: como so o
 * calStore checava, um 1e30 vindo do driver entrava no modelo, era gravado, e
 * fazia o bloco INTEIRO ser recusado no arranque seguinte.
 *
 * NAO confere a faixa aceitavel do fator, e isso e o ponto: fator fora da
 * faixa e uma calibracao REPROVADA, que e informacao a preservar, nao lixo a
 * descartar. Ver calStore.h, diferenca 1.
 */

/**
 * Recusa o bloco inteiro se algo nele nao puder ter sido escrito por este
 * firmware.
 *
 * As referencias do cilindro sao conferidas contra a faixa E contra o
 * nao-finito, na ordem. A checagem de faixa sozinha nao basta: comparacao com
 * NaN e sempre falsa, entao `NaN < MIN || NaN > MAX` reprova as duas e o bloco
 * PASSAVA na plausibilidade ate 05/09/2026.
 *
 * O comentario antigo aqui dizia que bastava a faixa "porque quem escreve e
 * calFactorsSetRefO2/CO2, que recusa fora da faixa". A premissa era falsa nos
 * dois lados ao mesmo tempo -- aqueles setters tambem deixavam NaN passar, pelo
 * mesmo motivo. Os dois foram corrigidos juntos; ver calibration.c.
 */
static bool isPlausible(const calRecord_t * r)
{
    if(r->factorCount != (uint8_t)CAL_F_COUNT) return false;
    if(r->checkPassed > 1u)                    return false;

    /* Registro pre-exame sem data nao pode trazer desfecho: "reprovou" sem
     * quando e uma linha que a tela de Servico nao sabe exibir. */
    if(r->checkEpoch == 0u && r->checkPassed != 0u) return false;

    if(!calFactorsIsMeasurable(r->refO2))                          return false;
    if(!calFactorsIsMeasurable(r->refCO2))                         return false;
    if(r->refO2  < CAL_REF_O2_MIN  || r->refO2  > CAL_REF_O2_MAX)  return false;
    if(r->refCO2 < CAL_REF_CO2_MIN || r->refCO2 > CAL_REF_CO2_MAX) return false;

    for(uint32_t i = 0; i < CAL_F_COUNT; i++)
        if(!calFactorsIsMeasurable(r->value[i])) return false;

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

    /* O retorno nao e conferido, e agora isso e uma GARANTIA e nao um descuido:
     * isPlausible acabou de aprovar cada valor com calFactorsIsMeasurable, que
     * e o mesmo predicado que o calFactorsSet aplica. Uma recusa aqui seria
     * contradicao entre as duas chamadas do mesmo teste. */
    for(uint32_t i = 0; i < CAL_F_COUNT; i++)
        (void)calFactorsSet((calFactorId_t)i, r.value[i]);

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

    /* CADA SAIDA REGISTRA O SEU MOTIVO. Os tres chamadores descartam o bool, e
     * em DEMO=0 nao ha backend -- sem isto, uma calibracao terminava sem
     * gravar e nada em lugar nenhum podia dizer isso. */
    if(!be || !be->save) { lastSave = CAL_SAVE_NO_BACKEND; return false; }

    fillFromModel(&r);

    /* Compara pelo CRC, como o settingsStore: e o mesmo numero que ja resume o
     * bloco, e nao ha o que esquecer quando alguem acrescentar um campo. */
    /* E o motivo vira alarme quando e falha (R16-13, 16/10/2026): registrado,
     * ele nao tinha leitor -- as tres telas que gravam descartam o retorno. */
    if(haveLast && lastSaved.crc == r.crc) {
        lastSave = CAL_SAVE_NO_CHANGE;
        alarmsReportConfigSave(ALARM_CFG_CALIB, false);
        return false;
    }

    if(!be->save(&r, sizeof(r))) {
        lastSave = CAL_SAVE_FAILED;
        alarmsReportConfigSave(ALARM_CFG_CALIB, true);
        return false;
    }

    lastSaved = r;
    haveLast  = true;
    lastSave  = CAL_SAVE_OK;
    alarmsReportConfigSave(ALARM_CFG_CALIB, false);
    return true;
}
