/**
 * @file examDaily.c
 * @brief O exame em curso, dia a dia. Ver examDaily.h.
 */

#include "app.h"
#include "examDaily.h"

#include <string.h>
#include <time.h>

static examDay_t s_dias[EXAM_DAILY_MAX];
static uint16_t  s_n;
static uint32_t  s_inicio;
static uint32_t  s_intervalMs;
static bool      s_estourou;

void examDailyReset(uint32_t startEpoch, uint32_t intervalMs)
{
    memset(s_dias, 0, sizeof(s_dias));
    s_n         = 0;
    s_inicio    = startEpoch;
    s_intervalMs = intervalMs;
    s_estourou  = false;
}

static struct {
    examDay_t dias[EXAM_DAILY_MAX];
    uint16_t  n;
    uint32_t  inicio;
    uint32_t  intervalMs;
    bool      estourou;
} s_guardado;

void examDailyGuarda(void)
{
    memcpy(s_guardado.dias, s_dias, sizeof(s_dias));
    s_guardado.n          = s_n;
    s_guardado.inicio     = s_inicio;
    s_guardado.intervalMs = s_intervalMs;
    s_guardado.estourou   = s_estourou;
}

void examDailyDevolve(void)
{
    memcpy(s_dias, s_guardado.dias, sizeof(s_dias));
    s_n          = s_guardado.n;
    s_inicio     = s_guardado.inicio;
    s_intervalMs = s_guardado.intervalMs;
    s_estourou   = s_guardado.estourou;
}

/* A chave do dia de uma amostra. Com data: ano/mes/dia locais. Sem data: o
 * bloco de 24 h desde o inicio, e o numero do dia faz as vezes de chave. */
static void chave(uint32_t t_s, uint16_t * ano, uint8_t * mes, uint8_t * dia,
                  uint16_t * bloco)
{
    struct tm tmv;
    *bloco = (uint16_t)(t_s / 86400u + 1u);
    if(s_inicio != 0u && appLocalTimeFromEpoch(s_inicio + t_s, &tmv)) {
        *ano = (uint16_t)(tmv.tm_year + 1900);
        *mes = (uint8_t)(tmv.tm_mon + 1);
        *dia = (uint8_t)tmv.tm_mday;
    }
    else {
        *ano = 0;
        *mes = 0;
        *dia = 0;
    }
}

void examDailyAdd(const examSample_t * s)
{
    if(s == NULL) return;

    uint16_t ano, bloco;
    uint8_t  mes, dia;
    chave(s->t_s, &ano, &mes, &dia, &bloco);

    examDay_t * d = (s_n > 0u) ? &s_dias[s_n - 1u] : NULL;

    /* Mesmo dia da ultima amostra? Com data compara a data; sem data, o bloco.
     *
     * So o ULTIMO dia e comparado, porque as amostras chegam em ordem. Um
     * relogio acertado para tras no meio do exame abriria um dia novo com data
     * anterior — raro, e aparece como e: dois dias com a mesma data seria
     * esconder o acerto. */
    bool mesmo = (d != NULL) &&
                 ((ano != 0u) ? (d->year == ano && d->month == mes && d->mday == dia)
                              : (d->year == 0u && d->dayNumber == bloco));

    if(!mesmo) {
        if(s_n < EXAM_DAILY_MAX) {
            d = &s_dias[s_n++];
            memset(d, 0, sizeof(*d));
            d->year  = ano;
            d->month = mes;
            d->mday  = dia;
            /* Com data, o numero do dia e a posicao na lista: o dia 2 e o
             * segundo dia de calendario, mesmo que o exame tenha comecado as
             * 23h. Sem data, e o bloco de 24 h — nao ha calendario a seguir. */
            d->dayNumber = (ano != 0u) ? s_n : bloco;
        }
        else {
            /* Passou de um mes: soma no ultimo e avisa. Perder amostra calado
             * faria a media do ultimo dia mentir sem que ninguem soubesse. */
            s_estourou = true;
        }
    }

    d->samples++;
    if(s->flags & EXAM_FLAG_MARKER) d->markers++;
    if(s->invalidWhy == 0u) {
        d->valid++;
        d->sumREE += (double)s->REE;
        if(s->flags & EXAM_FLAG_STEADY) d->steady++;
    }
}

uint16_t examDailyCount(void)
{
    return s_n;
}

const examDay_t * examDailyDay(uint16_t i)
{
    return (i < s_n) ? &s_dias[i] : NULL;
}

bool examDailyMeanREE(const examDay_t * d, float * out)
{
    if(d == NULL || d->valid == 0u || out == NULL) return false;
    *out = (float)(d->sumREE / (double)d->valid);
    return true;
}

uint32_t examDailyCoveredSec(const examDay_t * d)
{
    if(d == NULL) return 0;
    return (uint32_t)(((uint64_t)d->samples * s_intervalMs) / 1000u);
}

uint32_t examDailyIntervalMs(void)
{
    return s_intervalMs;
}

bool examDailyOverflow(void)
{
    return s_estourou;
}
