/**
 * @file settingsStore.c
 * @brief Ver settingsStore.h para o escopo e o porque de ele ser estreito.
 */

#include "app.h"
#include "settingsStore.h"
#include "crc32.h"

#include <string.h>

#define SETTINGS_MAGIC   0x4D444353u   /* "MDCS" */
#define SETTINGS_VERSION 1

/**
 * O que vai a disco.
 *
 * Campos EXPLICITOS, e nao um memcpy de mdcap.settings.general. Gravar struct
 * crua e a forma classica de corromper em silencio: basta o compilador mudar o
 * padding, ou alguem inserir um campo no meio, e o bloco gravado por uma versao
 * vira lixo bem formado na seguinte. Aqui o formato e explicito e travado por
 * static assert, como o cabecalho do exame ja faz.
 *
 * Tipos largos o bastante para o dominio, e nao os tipos do modelo: idiom e
 * enum e enum tem tamanho de implementacao.
 */
typedef struct
{
    uint32_t magic;
    uint16_t version;
    uint16_t size;              /**< Permite crescer o bloco sem quebrar leitores. */
    uint8_t  idiom;
    uint8_t  dateFormat;
    uint8_t  hourFormat;
    uint8_t  volume;
    uint8_t  backLigth;
    uint8_t  reserved;
    uint16_t sampleIntervalS;
    uint16_t averageIntervalMin;
    uint16_t pad;               /**< Fecha em multiplo de 4 antes do crc. */
    uint32_t crc;
} settingsRecord_t;

/* Mesmo contrato do examStore: se o layout mudar, sobe a versao. */
typedef char settings_size_check[(sizeof(settingsRecord_t) == 24) ? 1 : -1];

static const settingsBackend_t * be;
static settingsRecord_t          lastSaved;   /**< Para saber se algo mudou. */
static bool                      haveLast;

void settingsStoreInstall(const settingsBackend_t * backend)
{
    be = backend;
}

static uint32_t recordCrc(const settingsRecord_t * r)
{
    /* Tudo menos o proprio crc, que e o ultimo campo. */
    return crc32(r, (uint32_t)(sizeof(*r) - sizeof(uint32_t)));
}

static void fillFromModel(settingsRecord_t * r)
{
    memset(r, 0, sizeof(*r));
    r->magic              = SETTINGS_MAGIC;
    r->version            = SETTINGS_VERSION;
    r->size               = (uint16_t)sizeof(*r);
    r->idiom              = (uint8_t)mdcap.settings.general.idiom;
    r->dateFormat         = (uint8_t)mdcap.settings.general.dateFormat;
    r->hourFormat         = (uint8_t)mdcap.settings.general.hourFormat;
    r->volume             = mdcap.settings.general.volume;
    r->backLigth          = mdcap.settings.general.backLigth;
    r->sampleIntervalS    = mdcap.settings.general.sampleIntervalS;
    r->averageIntervalMin = mdcap.settings.general.averageIntervalMin;
    r->crc                = recordCrc(r);
}

/** true se o valor esta entre as opcoes que a interface oferece. */
static bool isOneOf(uint16_t v, const uint16_t * opts, uint32_t n)
{
    for(uint32_t i = 0; i < n; i++) if(opts[i] == v) return true;
    return false;
}

/**
 * Recusa o bloco inteiro se qualquer campo estiver fora de faixa.
 *
 * CRC valido nao basta: um bloco gravado por uma versao com outro conjunto de
 * opcoes passa no CRC e traz, por exemplo, intervalo de 20 s — que nao existe
 * no dropdown e faria a tela abrir sem selecao correspondente.
 *
 * Recusar TUDO, e nao so o campo ruim: meia configuracao aplicada e mais
 * dificil de diagnosticar que nenhuma, e o custo de perder brilho e volume e
 * baixo perto de ficar num estado que ninguem sabe reproduzir.
 */
static bool isPlausible(const settingsRecord_t * r)
{
    static const uint16_t sampleOpts[]  = { 10, 30, 60 };
    static const uint16_t averageOpts[] = { 1, 5, 10 };

    if(r->idiom      >= __NUM_LANG__)   return false;
    if(r->dateFormat >= __NUM_DATA_F__) return false;
    if(r->hourFormat >= __NUM_HOUR_F__) return false;

    /* O minimo de 10 nao e estetica. Silenciar alarme por configuracao
     * contraria a IEC 60601-1-8 — o slider comeca em 10% por isso, e um bloco
     * que trouxesse zero reintroduziria pela porta dos fundos o que a tela
     * impede pela frente. */
    if(r->volume < 10u || r->volume > 100u)  return false;
    if(r->backLigth > 100u)                  return false;

    if(!isOneOf(r->sampleIntervalS,  sampleOpts,  3)) return false;
    if(!isOneOf(r->averageIntervalMin, averageOpts, 3)) return false;

    return true;
}

bool settingsStoreLoad(void)
{
    settingsRecord_t r;

    if(!be || !be->load) return false;
    if(!be->load(&r, sizeof(r))) return false;

    if(r.magic   != SETTINGS_MAGIC)       return false;
    if(r.version >  SETTINGS_VERSION)     return false;  /* gravado por firmware mais novo */
    if(r.size    != sizeof(r))            return false;
    if(r.crc     != recordCrc(&r))        return false;
    if(!isPlausible(&r))                  return false;

    mdcap.settings.general.idiom              = (systemLang_t)r.idiom;
    mdcap.settings.general.dateFormat         = (dateFormat_t)r.dateFormat;
    mdcap.settings.general.hourFormat         = (hourFormat_t)r.hourFormat;
    mdcap.settings.general.volume             = r.volume;
    mdcap.settings.general.backLigth          = r.backLigth;
    mdcap.settings.general.sampleIntervalS    = r.sampleIntervalS;
    mdcap.settings.general.averageIntervalMin = r.averageIntervalMin;

    lastSaved = r;
    haveLast  = true;
    return true;
}

bool settingsStoreSaveIfChanged(void)
{
    settingsRecord_t r;

    if(!be || !be->save) return false;

    fillFromModel(&r);

    /* Compara pelo CRC e nao campo a campo: e o mesmo numero que ja resume o
     * bloco, e nao ha o que esquecer de comparar quando alguem acrescentar um
     * campo aqui. */
    if(haveLast && lastSaved.crc == r.crc) return false;

    if(!be->save(&r, sizeof(r))) return false;

    lastSaved = r;
    haveLast  = true;
    return true;
}
