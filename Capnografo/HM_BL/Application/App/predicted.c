/**
 * @file predicted.c
 * @brief Equacoes de gasto energetico predito (ver predicted.h).
 *
 * ATENCAO: os coeficientes aqui NAO foram conferidos contra os artigos
 * originais por profissional da area. Ver o cabecalho de predicted.h.
 */

#include "app.h"
#include "predicted.h"

#include <time.h>
#include "lvgl.h"

/* Selecao corrente. Gravada pelo settingsStore com os ajustes gerais
 * (AUD-CORE-APP-012): sem memoria nao volatil, volta ao padrao a cada arranque,
 * como eles. */
static predictedEq_t selected = PRED_HARRIS_BENEDICT;

/* Nomes proprios: nao entram na tabela de traducao. "Harris-Benedict" e
 * "Harris-Benedict" em qualquer idioma. */
static const char * const name[PRED_COUNT] = {
    "Harris-Benedict",
    "ESPEN 25 kcal/kg",
    "Mifflin-St Jeor",
    "Owen",
    "Schofield",
    "WHO/FAO/UNU",
};

const char * predictedName(predictedEq_t eq)
{
    return (eq < PRED_COUNT) ? name[eq] : "?";
}

/* Na ordem de `name`. As siglas que o clinico usa; "WHO" como no nome inteiro. */
static const char * const shortName[PRED_COUNT] = {
    "HB",
    "ESPEN",
    "Mifflin",
    "Owen",
    "Schofield",
    "WHO",
};

const char * predictedShortName(predictedEq_t eq)
{
    return (eq < PRED_COUNT) ? shortName[eq] : "?";
}

const char * predictedOptions(void)
{
    /* Montada uma vez e guardada: lv_dropdown_set_options copia a string, mas
     * remonta-la a cada chamada seria trabalho por nada. */
    static char opts[128];
    if(opts[0] == '\0') {
        int n = 0;
        for(uint32_t i = 0; i < PRED_COUNT; i++) {
            n += lv_snprintf(opts + n, sizeof(opts) - n, "%s%s",
                             i ? "\n" : "", name[i]);
        }
    }
    return opts;
}

predictedEq_t predictedSelected(void) { return selected; }

void predictedSelect(predictedEq_t eq)
{
    if(eq < PRED_COUNT) selected = eq;
}

/* A idade em anos completos; falso se nao ha como saber. */
static bool idadeEm(const char * s, const struct tm * ref, uint16_t * out)
{
    if(!s || !ref || lv_strlen(s) < 10) return false;

    int d = (s[0] - '0') * 10 + (s[1] - '0');
    int m = (s[3] - '0') * 10 + (s[4] - '0');
    int y = (s[6] - '0') * 1000 + (s[7] - '0') * 100 + (s[8] - '0') * 10 + (s[9] - '0');
    if(d < 1 || d > 31 || m < 1 || m > 12 || y < 1900) return false;

    /* RTC sem hora valida (dominio de backup perdido) devolve ano 1900. Idade
     * calculada disso sairia por volta de -126 e o guarda-chuva la embaixo a
     * rejeitaria, mas por acidente; recusar aqui diz o motivo. */
    if(ref->tm_year + 1900 < 1970) return false;

    int age = (ref->tm_year + 1900) - y;
    /* Desconta o ano se o aniversario ainda nao chegou: sem isto, alguem que
     * faz anos em dezembro apareceria um ano mais velho durante onze meses. */
    if((ref->tm_mon + 1) < m || ((ref->tm_mon + 1) == m && ref->tm_mday < d)) age--;

    if(age < 0 || age > 130) return false;
    *out = (uint16_t)age;
    return true;
}

uint16_t predictedAgeAt(const char * s, const struct tm * ref)
{
    uint16_t age = 0u;
    return idadeEm(s, ref, &age) ? age : 0u;
}

uint16_t predictedSubjectAgeAt(const char * s, const struct tm * ref)
{
    uint16_t age = 0u;
    if(!idadeEm(s, ref, &age)) return 0u;
    return age == 0u ? PRED_AGE_INFANT : age;
}

static bool hojeValido(struct tm * tmv)
{
    /* Aqui nao ha epoch nenhum: a data de nascimento e string "DD/MM/AAAA" e o
     * que falta e o DIA DE HOJE. Ler o RTC direto e mais curto e imune a fuso
     * por construcao — converter para epoch e de volta so introduziria duas
     * chances de errar o sinal do deslocamento. */
    appGetDateTime(tmv);
    /* Sem hora valida nao ha dia de hoje (R16-11, decisao D-15). O RTC que
     * voltou a 01/01/2000 passava pelo guarda de 1970 de predictedAgeAt(), e a
     * idade saia 26 ou 27 anos menor: na conta da revisao de 16/10, +153 kcal
     * de predito pela Harris-Benedict num homem de 66 anos. A regra fica aqui,
     * e nao em predictedAgeAt(), que tambem calcula a idade na data de um exame
     * gravado. */
    return tmv->tm_year + 1900 >= APP_CLOCK_YEAR_MIN;
}

uint16_t patientAgeYears(void)
{
    struct tm tmv;
    return hojeValido(&tmv) ? predictedAgeAt(hmbl.patient.dateOfBirth, &tmv) : 0u;
}

/* O paciente cadastrado agora, com a idade de hoje: o que a monitoracao usa. */
static predictedSubject_t pacienteDeAgora(void)
{
    predictedSubject_t s;
    struct tm tmv;
    s.weightKg = (uint16_t)hmbl.patient.weightKg;
    s.heightCm = (uint16_t)hmbl.patient.heightCm;
    s.gender   = (uint8_t)hmbl.patient.gender;
    s.ageYears = hojeValido(&tmv) ? predictedSubjectAgeAt(hmbl.patient.dateOfBirth, &tmv) : 0u;
    return s;
}

/** O que cada equacao exige. */
static uint8_t needs(predictedEq_t eq)
{
    switch(eq) {
    case PRED_ESPEN:      return PRED_NEED_WEIGHT;
    case PRED_OWEN:       return PRED_NEED_WEIGHT | PRED_NEED_SEX;
    case PRED_SCHOFIELD:
    case PRED_WHO:        return PRED_NEED_WEIGHT | PRED_NEED_AGE | PRED_NEED_SEX;
    default:              return PRED_NEED_WEIGHT | PRED_NEED_HEIGHT
                               | PRED_NEED_AGE | PRED_NEED_SEX;
    }
}

uint8_t predictedMissingFor(const predictedSubject_t * s)
{
    uint8_t need = needs(selected);
    uint8_t miss = 0;

    if((need & PRED_NEED_WEIGHT) && s->weightKg == 0) miss |= PRED_NEED_WEIGHT;
    if((need & PRED_NEED_HEIGHT) && s->heightCm == 0) miss |= PRED_NEED_HEIGHT;
    if((need & PRED_NEED_AGE)    && s->ageYears == 0) miss |= PRED_NEED_AGE;
    /* Sexo nao informado conta como faltando: as equacoes divergem demais entre
     * os dois para escolher um por conta. */
    if((need & PRED_NEED_SEX)    && s->gender != (uint8_t)MALE
                                 && s->gender != (uint8_t)FEMALE) miss |= PRED_NEED_SEX;
    return miss;
}

uint8_t predictedMissingFields(void)
{
    const predictedSubject_t s = pacienteDeAgora();
    return predictedMissingFor(&s);
}

float predictedREE(void)
{
    const predictedSubject_t s = pacienteDeAgora();
    return predictedREEFor(&s);
}

float predictedREEFor(const predictedSubject_t * s)
{
    if(!s || predictedMissingFor(s) != 0) return 0.0f;
    /* So adultos (R16-26, decisao D-18): ver PRED_AGE_MIN. Schofield e OMS ja
     * recusavam abaixo de 18 por conta propria; as outras quatro calculavam
     * para crianca. */
    if(s->ageYears == PRED_AGE_INFANT) return 0.0f;
    if(s->ageYears > 0u && s->ageYears < PRED_AGE_MIN) return 0.0f;

    float    w   = (float)s->weightKg;
    float    h   = (float)s->heightCm;
    uint16_t age = s->ageYears;
    bool     male = (s->gender == (uint8_t)MALE);

    switch(selected) {

    /* Harris-Benedict revisada por Roza & Shizgal (1984). E a revisao, nao a
     * original de 1919 que o manual do Q-NRG cita: a de 1919 superestima em
     * populacao moderna. */
    case PRED_HARRIS_BENEDICT:
        return male ? (88.362f  + 13.397f * w + 4.799f * h - 5.677f * (float)age)
                    : (447.593f +  9.247f * w + 3.098f * h - 4.330f * (float)age);

    /* ESPEN: regra de bolso de UTI, 25 kcal por quilo por dia. Nao usa altura,
     * idade nem sexo — e por isso da predito onde as outras nao dao. */
    case PRED_ESPEN:
        return 25.0f * w;

    /* Mifflin-St Jeor (1990). */
    case PRED_MIFFLIN:
        return male ? (10.0f * w + 6.25f * h - 5.0f * (float)age + 5.0f)
                    : (10.0f * w + 6.25f * h - 5.0f * (float)age - 161.0f);

    /* Owen (1986 mulheres, 1987 homens). So peso. */
    case PRED_OWEN:
        return male ? (879.0f + 10.2f * w)
                    : (795.0f +  7.18f * w);

    /* Schofield (1985), por faixa de idade e sexo, so peso.
     * As faixas do adulto sao 18-30, 30-60 e acima de 60. Abaixo de 18 esta
     * fora da faixa publicada para adulto: devolve 0 em vez de extrapolar. */
    case PRED_SCHOFIELD:
        if(age < 18) return 0.0f;
        if(male)  return (age < 30) ? (15.057f * w + 692.2f)
                       : (age < 60) ? (11.472f * w + 873.1f)
                                    : (11.711f * w + 587.7f);
        return          (age < 30) ? (14.818f * w + 486.6f)
                      : (age < 60) ? ( 8.126f * w + 845.6f)
                                   : ( 9.082f * w + 658.5f);

    /* FAO/WHO/UNU (1985), mesmas faixas. */
    case PRED_WHO:
        if(age < 18) return 0.0f;
        if(male)  return (age < 30) ? (15.3f * w + 679.0f)
                       : (age < 60) ? (11.6f * w + 879.0f)
                                    : (13.5f * w + 487.0f);
        return          (age < 30) ? (14.7f * w + 496.0f)
                      : (age < 60) ? ( 8.7f * w + 829.0f)
                                   : (10.5f * w + 596.0f);

    default:
        return 0.0f;
    }
}

int predictedPercent(float ree, float pred)
{
    /* As comparacoes estao escritas para que NaN caia fora: comparar com NaN
     * da sempre falso, e "!(x > 0)" e verdadeiro para ele. */
    if(!(pred > 0.0f) || !(ree >= 0.0f)) return -1;
    const float p = (ree / pred) * 100.0f;
    /* Teto antes do arredondamento e da conversao para int: com predito de
     * fracao de kcal o quociente nao cabe num int (D-18). */
    if(!(p < (float)PRED_PCT_MAX + 0.5f)) return -1;
    return (int)(p + 0.5f);
}
