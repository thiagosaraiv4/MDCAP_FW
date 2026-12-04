/**
 * @file alarmStore.c
 * @brief Ver alarmStore.h — sobretudo por que a recusa aqui levanta alarme.
 */

#include "app.h"
#include "alarmStore.h"
#include "alarms.h"          /* a falha de gravacao vira alarme (R16-13) */
#include "crc32.h"

#include "gui/calAlarms.h"   /* quais variaveis sao ajustaveis, e em que faixa */

#include <string.h>

/* Magico PROPRIO dos limites (PEN-116, revisao de 24/11/2026, B-8). Ate
 * 03/12/2026 era 0x4D444341, "MDCA", o mesmo EXAM_MAGIC do arquivo de exame
 * (examStore.h): um cabecalho de exame entregue no lugar do bloco de limites
 * passava pelo magico, e so o tamanho e o CRC o recusavam. Agora "MDCL", ao
 * lado de "MDCC" (calStore) e "MDCS" (settingsStore).
 *
 * O ANTIGO CONTINUA SENDO LIDO: o aparelho que ja tem limites gravados com ele
 * nao pode perde-los na atualizacao (voltariam os de fabrica, com LIMITS_LOST
 * no arranque). O CRC cobre o magico como foi gravado, entao o bloco antigo
 * confere igual. Gravar, sempre com o novo: a primeira alarmStoreSaveIfChanged
 * depois de ler um bloco antigo regrava o bloco (o CRC muda com o magico),
 * mesmo sem limite mudado, e dali em diante o disco so tem o novo. O antigo
 * so pode sair da leitura quando nenhum aparelho em campo tiver bloco dele. */
#define ALARMSTORE_MAGIC        0x4D44434Cu   /* "MDCL" */
#define ALARMSTORE_MAGIC_ANTIGO 0x4D444341u   /* "MDCA", so leitura: ver acima */
#define ALARMSTORE_VERSION 1

/**
 * Teto de entradas gravadas.
 *
 * Folga deliberada sobre as seis de hoje: o bloco tem tamanho fixo, entao
 * acrescentar uma variavel ajustavel nao muda o LAYOUT — muda o campo count.
 * Chegar a nove exige subir a versao, e o static assert avisa antes.
 *
 * Mas nao e migracao gratis (revisao de 24/11/2026, B-7): isPlausible()
 * recusa count diferente das variaveis que a tela ajusta HOJE. Um firmware
 * com uma variavel a mais recusa o bloco inteiro do anterior: os limites
 * voltam aos de fabrica e LIMITS_LOST acende no arranque. Aceitar bloco
 * menor, aplicando as entradas presentes, e decisao pendente do RT. Ate la,
 * acrescentar variavel ajustavel e mudanca de versao com essa consequencia.
 */
#define ALARM_STORE_MAX 8

/**
 * O que vai a disco.
 *
 * `var` vai gravado em cada entrada, e nao implicito pela posicao. sensor_t e
 * um enum que ja mudou uma vez neste projeto e vai mudar de novo quando as
 * sobras do capnografo sairem; posicao implicita faria os limites de VO2
 * reaparecerem como limites de outra coisa, com CRC valido.
 */
typedef struct
{
    uint32_t magic;
    uint16_t version;
    uint16_t size;
    uint8_t  count;             /**< Entradas com significado. <= ALARM_STORE_MAX. */
    uint8_t  pad[3];

    struct {
        uint8_t var;            /**< sensor_t. Gravado explicito, ver acima. */
        uint8_t flags;          /**< bit0 minEnable, bit1 maxEnable. */
        int16_t min;
        int16_t max;
    } e[ALARM_STORE_MAX];

    uint32_t crc;
} alarmRecord_t;

/* 4+2+2+1+3 + 8*6 + 4 = 64. Se o layout mudar, sobe a versao. */
typedef char alarmstore_size_check[(sizeof(alarmRecord_t) == 64) ? 1 : -1];

#define FLAG_MIN 0x01u
#define FLAG_MAX 0x02u

static const alarmBackend_t * be;
static alarmRecord_t          lastSaved;
static bool                   haveLast;
static alarmStoreResult_t     lastResult = ALARM_STORE_NO_BACKEND;
static alarmSaveResult_t      lastSave   = ALARM_SAVE_NEVER;

void alarmStoreInstall(const alarmBackend_t * backend)
{
    be = backend;
}

alarmStoreResult_t alarmStoreLastResult(void)
{
    return lastResult;
}

alarmSaveResult_t alarmStoreLastSaveResult(void)
{
    return lastSave;
}

static uint32_t recordCrc(const alarmRecord_t * r)
{
    return crc32(r, (uint32_t)(sizeof(*r) - sizeof(uint32_t)));
}

static void fillFromModel(alarmRecord_t * r)
{
    uint32_t n = calAlarmsEditableCount();
    if(n > ALARM_STORE_MAX) n = ALARM_STORE_MAX;

    memset(r, 0, sizeof(*r));
    r->magic   = ALARMSTORE_MAGIC;
    r->version = ALARMSTORE_VERSION;
    r->size    = (uint16_t)sizeof(*r);
    r->count   = (uint8_t)n;

    for(uint32_t i = 0; i < n; i++) {
        sensor_t v;
        int16_t lo, hi;
        if(!calAlarmsEditableAt(i, &v, &lo, &hi)) continue;

        r->e[i].var   = (uint8_t)v;
        r->e[i].min   = hmbl.settings.Alarms[v].min;
        r->e[i].max   = hmbl.settings.Alarms[v].max;
        r->e[i].flags = (uint8_t)((hmbl.settings.Alarms[v].minEnable ? FLAG_MIN : 0u) |
                                  (hmbl.settings.Alarms[v].maxEnable ? FLAG_MAX : 0u));
    }

    r->crc = recordCrc(r);
}

/** Faixa ajustavel desta variavel, se ela for ajustavel hoje. */
static bool rangeOf(uint8_t var, int16_t * lo, int16_t * hi)
{
    uint32_t n = calAlarmsEditableCount();
    for(uint32_t i = 0; i < n; i++) {
        sensor_t v;
        if(!calAlarmsEditableAt(i, &v, lo, hi)) continue;
        if((uint8_t)v == var) return true;
    }
    return false;
}

/**
 * Recusa o bloco inteiro se algo nele nao puder ter saido desta tela.
 *
 * Confere contra a MESMA tabela que a tela oferece, e nao contra uma copia:
 * duas listas de faixa divergem no dia em que alguem corrige uma. Isto valida
 * procedencia, nao seguranca clinica — ver o cabecalho.
 */
static bool isPlausible(const alarmRecord_t * r)
{
    if(r->count > ALARM_STORE_MAX)            return false;
    if(r->count != calAlarmsEditableCount())  return false;

    for(uint32_t i = 0; i < r->count; i++) {
        int16_t lo, hi;

        /* Variavel que a tela nao ajusta mais: bloco de outra versao do
         * firmware, com significado que este nao sabe reproduzir. */
        if(!rangeOf(r->e[i].var, &lo, &hi)) return false;

        /* Variavel repetida (B-7): a segunda entrada sobrescreveria a primeira
         * e outra variavel ficaria sem restaurar, com o CRC valido. Nao sai
         * da tela, que grava cada variavel uma vez. */
        for(uint32_t j = 0; j < i; j++)
            if(r->e[j].var == r->e[i].var) return false;

        if(r->e[i].flags & ~(FLAG_MIN | FLAG_MAX)) return false;

        if(r->e[i].min < lo || r->e[i].min > hi) return false;
        if(r->e[i].max < lo || r->e[i].max > hi) return false;

        /* Cruzados, TODA leitura fica fora de faixa e o alarme dispara para
         * sempre — o operador desligaria o alarme para calar, que e o desfecho
         * que a norma quer evitar. A tela ja impede pela frente; um bloco em
         * disco nao pode reintroduzir isso por tras. */
        if(r->e[i].min > r->e[i].max) return false;
    }

    return true;
}

alarmStoreResult_t alarmStoreLoad(void)
{
    alarmRecord_t r;

    if(!be || !be->load) {
        lastResult = ALARM_STORE_NO_BACKEND;
        return lastResult;
    }

    if(!be->load(&r, sizeof(r))) {
        lastResult = ALARM_STORE_EMPTY;
        return lastResult;
    }

    /* Daqui para baixo havia bloco gravado, entao qualquer recusa e REJECTED e
     * nao EMPTY: aparelho novo nao alarma, aparelho que perdeu os limites
     * alarma. */
    /* O magico antigo tambem passa (PEN-116): ver ALARMSTORE_MAGIC. */
    if(r.magic != ALARMSTORE_MAGIC && r.magic != ALARMSTORE_MAGIC_ANTIGO) { lastResult = ALARM_STORE_REJECTED; return lastResult; }
    if(r.version >  ALARMSTORE_VERSION) { lastResult = ALARM_STORE_REJECTED; return lastResult; }
    if(r.size    != sizeof(r))          { lastResult = ALARM_STORE_REJECTED; return lastResult; }
    if(r.crc     != recordCrc(&r))      { lastResult = ALARM_STORE_REJECTED; return lastResult; }
    if(!isPlausible(&r))                { lastResult = ALARM_STORE_REJECTED; return lastResult; }

    for(uint32_t i = 0; i < r.count; i++) {
        sensor_t v = (sensor_t)r.e[i].var;
        hmbl.settings.Alarms[v].min       = r.e[i].min;
        hmbl.settings.Alarms[v].max       = r.e[i].max;
        hmbl.settings.Alarms[v].minEnable = (r.e[i].flags & FLAG_MIN) != 0u;
        hmbl.settings.Alarms[v].maxEnable = (r.e[i].flags & FLAG_MAX) != 0u;
    }

    lastSaved  = r;
    haveLast   = true;
    lastResult = ALARM_STORE_OK;
    return lastResult;
}

bool alarmStoreSaveIfChanged(void)
{
    alarmRecord_t r;

    /* CADA SAIDA REGISTRA O SEU MOTIVO, como no calStore (R16-13, 16/10/2026):
     * a tela de limites apagava o aviso de limites perdidos sem saber se a
     * gravacao tinha dado certo. Sem backend nao ha o que acusar: e o build,
     * e nao uma falha (P-18). */
    if(!be || !be->save) { lastSave = ALARM_SAVE_NO_BACKEND; return false; }

    fillFromModel(&r);

    /* Nada mudou: o disco ja tem o que esta em uso, e uma falha anterior deixa
     * de ter sobre o que falar. */
    if(haveLast && lastSaved.crc == r.crc) {
        lastSave = ALARM_SAVE_NO_CHANGE;
        alarmsReportConfigSave(ALARM_CFG_LIMITS, false);
        return false;
    }

    if(!be->save(&r, sizeof(r))) {
        lastSave = ALARM_SAVE_FAILED;
        alarmsReportConfigSave(ALARM_CFG_LIMITS, true);
        return false;
    }

    lastSaved = r;
    haveLast  = true;
    lastSave  = ALARM_SAVE_OK;
    alarmsReportConfigSave(ALARM_CFG_LIMITS, false);

    /* Gravou com sucesso: o que estava em disco agora e valido de novo, e o
     * alarme de limites perdidos nao tem mais sobre o que falar. Quem o
     * desliga e a tela, que sabe quando o operador terminou de reconfigurar. */
    return true;
}
