/**
 * @file settingsStore.c
 * @brief Ver settingsStore.h para o escopo e o porque de ele ser estreito.
 */

#include "app.h"
#include "settingsStore.h"
#include "predicted.h"
#include "alarms.h"          /* a falha de gravacao vira alarme (R16-13) */
#include "gui/mdiTheme.h"
#include "crc32.h"

#include <string.h>

#define SETTINGS_MAGIC   0x4D444353u   /* "MDCS" */
#define SETTINGS_VERSION 1

/**
 * O que vai a disco.
 *
 * Campos EXPLICITOS, e nao um memcpy de hmbl.settings.general. Gravar struct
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
    /* Era `reserved`, um byte de padding zerado. Virou o tema em 09/09/2026,
     * e essa escolha e o ponto todo: sizeof continua 24, o static assert
     * abaixo nao muda, e TODO bloco ja gravado tem este byte em 0 por causa do
     * memset() de fillFromModel() -- ou seja, le como THEME_ARDOSIA, que e o
     * padrao certo. Zero migracao, zero perda de ajuste.
     *
     * Crescer o registro seria o caminho obvio e o errado: com sizeof em 28, o
     * bloco de 24 e recusado pelo backend E pelo `r.size != sizeof(r)` abaixo,
     * e idioma, volume, brilho e intervalos voltam a fabrica EM SILENCIO --
     * porque splash.c descarta o retorno de settingsStoreLoad(). */
    uint8_t  themeId;
    uint16_t sampleIntervalS;
    uint16_t averageIntervalMin;
    /* A equacao do predito (AUD-CORE-APP-012). Saiu do `pad`, pelo mesmo
     * motivo do tema: sizeof continua 24, e todo bloco ja gravado tem aqui o 0
     * do memset(), que le como Harris-Benedict, o padrao. */
    uint8_t  equation;
    uint8_t  pad;               /**< Fecha em multiplo de 4 antes do crc. */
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
    r->idiom              = (uint8_t)hmbl.settings.general.idiom;
    r->dateFormat         = (uint8_t)hmbl.settings.general.dateFormat;
    r->hourFormat         = (uint8_t)hmbl.settings.general.hourFormat;
    r->volume             = hmbl.settings.general.volume;
    r->backLigth          = hmbl.settings.general.backLigth;
    r->sampleIntervalS    = hmbl.settings.general.sampleIntervalS;
    r->averageIntervalMin = hmbl.settings.general.averageIntervalMin;
    /* O PENDENTE, e nao o ativo: o seletor grava a escolha para o proximo
     * arranque, e o ativo so muda quando o aparelho reinicia. Gravar o ativo
     * faria a escolha do operador nunca chegar ao disco. */
    r->themeId            = (uint8_t)themePending();
    r->equation           = (uint8_t)predictedSelected();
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

    /* Tema gravado por firmware que tinha mais temas que este. Recusar o bloco
     * inteiro e o certo: aceitar e cair no themeSet() faria o setter recusar
     * calado e o aparelho ficaria com o tema errado sem ninguem saber. */
    if(r->themeId >= (uint8_t)THEME_COUNT) return false;
    if(r->equation >= (uint8_t)PRED_COUNT) return false;

    return true;
}

/* Le o bloco e aplica TODAS as checagens, sem tocar no modelo. Unico ponto
 * de validacao: o load completo e a leitura estreita do tema passam por aqui. */
static bool readValidRecord(settingsRecord_t * r)
{
    if(!be || !be->load) return false;
    if(!be->load(r, sizeof(*r))) return false;

    if(r->magic   != SETTINGS_MAGIC)      return false;
    if(r->version >  SETTINGS_VERSION)    return false;  /* gravado por firmware mais novo */
    if(r->size    != sizeof(*r))          return false;
    if(r->crc     != recordCrc(r))        return false;
    return isPlausible(r);
}

bool settingsStorePeekTheme(uint8_t * out)
{
    settingsRecord_t r;
    if(out == NULL || !readValidRecord(&r)) return false;
    *out = r.themeId;
    return true;
}

bool settingsStoreLoad(void)
{
    settingsRecord_t r;

    if(!readValidRecord(&r)) return false;

    hmbl.settings.general.idiom              = (systemLang_t)r.idiom;
    hmbl.settings.general.dateFormat         = (dateFormat_t)r.dateFormat;
    hmbl.settings.general.hourFormat         = (hourFormat_t)r.hourFormat;
    hmbl.settings.general.volume             = r.volume;
    hmbl.settings.general.backLigth          = r.backLigth;
    hmbl.settings.general.sampleIntervalS    = r.sampleIntervalS;
    hmbl.settings.general.averageIntervalMin = r.averageIntervalMin;

    /* O tema NAO mora em hmbl.settings.general: a fonte da verdade e o proprio
     * modulo de tema.
     *
     * QUEM APLICA O TEMA GRAVADO E O main_app(), e nao este load. Ele le o tema
     * com settingsStorePeekTheme() antes do themeInstallLvgl() e do appInit(),
     * quando nenhuma tela existe (correcao do A-01, 11/09/2026). Este load roda
     * DEPOIS, no SplashInit(), com as telas ja montadas: o themeSet() daqui
     * repete o mesmo valor, lido do mesmo bloco, e so mantem o ativo e o
     * pendente coerentes. Ate 14/10/2026 este comentario dizia que aplicar
     * aqui era "seguro e obrigatorio" porque rodaria antes de qualquer tela:
     * era a justificativa escrita do defeito A-01 (AUDITORIA_TEMAS.md, A-13). */
    themeSet((themeId_t)r.themeId);
    predictedSelect((predictedEq_t)r.equation);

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
    /* Nada mudou: o disco ja tem o que esta em uso, e uma falha anterior
     * deixa de ter sobre o que falar. A falha, ao contrario, vira alarme
     * (R16-13, 16/10/2026): o retorno daqui era descartado nas tres telas
     * que gravam, e depois de reiniciar voltavam os ajustes antigos. */
    if(haveLast && lastSaved.crc == r.crc) {
        alarmsReportConfigSave(ALARM_CFG_SETTINGS, false);
        return false;
    }

    if(!be->save(&r, sizeof(r))) {
        alarmsReportConfigSave(ALARM_CFG_SETTINGS, true);
        return false;
    }

    lastSaved = r;
    haveLast  = true;
    alarmsReportConfigSave(ALARM_CFG_SETTINGS, false);
    return true;
}
