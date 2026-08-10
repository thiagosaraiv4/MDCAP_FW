/**
 * @file calibration.c
 * @brief Fatores de calibracao dos analisadores de gases (ver calibration.h).
 */

#include "app.h"
#include "calibration.h"

/* Faixas e padroes conforme o manual do Q-NRG, edicao 4.2, pagina 54-55.
 *
 * Onde o manual nao da valor padrao — trimmers, pressoes, ar ambiente — o
 * padrao aqui e o MEIO da faixa, e nao zero. Zero fora da faixa faria a tela
 * abrir reprovando tudo num aparelho que so ainda nao foi calibrado, e alarme
 * que nasce vermelho e alarme que se aprende a ignorar. A distincao entre
 * "nunca calibrado" e "calibrado e reprovado" fica com lastEpoch, nao com os
 * valores. */
static const calFactorDef_t def[CAL_F_COUNT] = {
    [CAL_F_WARMUP] = {
        "Warm-up", STR_CALF_WARMUP, "min",
        (float)CAL_WARMUP_MIN_MINUTES, 999.0f, 30.0f, 0, true },
    [CAL_F_AMB_PRESS] = {
        "Ambient Pressure", STR_CALF_AMB_PRESS, "mmHg",
        0.0f, 0.0f, 760.0f, 0, false },
    [CAL_F_ANALYZER_PRESS] = {
        "Analyzer Pressure", STR_CALF_ANA_PRESS, "mmHg",
        0.0f, 0.0f, 760.0f, 0, false },

    [CAL_F_O2_TRIMMER] = {
        "O2 Trimmer", STR_CALF_O2_TRIM, "",
        10.0f, 1000.0f, 505.0f, 0, true },
    [CAL_F_O2_GAIN] = {
        "O2 Gain", STR_CALF_O2_GAIN, "",
        800.0f, 1200.0f, 1000.0f, 0, true },
    [CAL_F_O2_BASE_SPONT] = {
        "O2 Base Line", STR_CALF_O2_BASE_SPONT, "mV",
        -300.0f, 300.0f, 0.0f, 0, true },
    [CAL_F_O2_BASE_VENT] = {
        "O2 Base Line", STR_CALF_O2_BASE_VENT, "mV",
        -100.0f, 100.0f, 0.0f, 0, true },

    [CAL_F_CO2_TRIMMER] = {
        "CO2 Trimmer", STR_CALF_CO2_TRIM, "",
        100.0f, 1000.0f, 550.0f, 0, true },
    /* A faixa do ganho de CO2 e dada "@sea level" no manual. Ao nivel do mar a
     * pressao barometrica e maior, e a absorcao no infravermelho depende dela;
     * em altitude a faixa se desloca. Fica registrado aqui porque quem calibrar
     * o aparelho em Brasilia, a 1.100 m, vai ver ganho fora de faixa sem que
     * haja defeito. */
    [CAL_F_CO2_GAIN] = {
        "CO2 Gain", STR_CALF_CO2_GAIN, "",
        600.0f, 2500.0f, 1000.0f, 0, true },
    [CAL_F_CO2_BASELINE] = {
        "CO2 Baseline", STR_CALF_CO2_BASE, "",
        3600.0f, 4000.0f, 3800.0f, 0, true },

    /* Ar ambiente. A faixa e estreita de proposito: 20,68-21,00% de O2 e o ar
     * de uma sala; fora disso a amostra nao era ar ambiente — havia gas
     * residual no circuito, ou o scrubber de CO2 esta saturado. */
    [CAL_F_FIO2] = {
        "Cal. FiO2", STR_CALF_FIO2, "%",
        20.68f, 21.00f, 20.90f, 2, true },
    [CAL_F_FICO2] = {
        "Cal. FiCO2", STR_CALF_FICO2, "%",
        0.01f, 0.25f, 0.04f, 2, true },
};

static float    value[CAL_F_COUNT];
static uint32_t lastEpoch;
static float    refO2;
static float    refCO2;

void calFactorsInit(void)
{
    calFactorsRestoreDefaults();
}

const calFactorDef_t * calFactorsDef(calFactorId_t id)
{
    return (id < CAL_F_COUNT) ? &def[id] : NULL;
}

float calFactorsValue(calFactorId_t id)
{
    return (id < CAL_F_COUNT) ? value[id] : 0.0f;
}

void calFactorsSet(calFactorId_t id, float v)
{
    if(id < CAL_F_COUNT) value[id] = v;
}

bool calFactorsInRange(calFactorId_t id)
{
    if(id >= CAL_F_COUNT) return false;
    if(!def[id].hasRange) return true;
    return value[id] >= def[id].min && value[id] <= def[id].max;
}

uint32_t calFactorsOutOfRangeCount(void)
{
    uint32_t n = 0;
    for(uint32_t i = 0; i < CAL_F_COUNT; i++)
        if(!calFactorsInRange((calFactorId_t)i)) n++;
    return n;
}

bool calFactorsAllInRange(void)
{
    return calFactorsOutOfRangeCount() == 0;
}

uint32_t calFactorsLastEpoch(void) { return lastEpoch; }

void calFactorsMarkDone(uint32_t epoch) { lastEpoch = epoch; }

void calFactorsRestoreDefaults(void)
{
    for(uint32_t i = 0; i < CAL_F_COUNT; i++) value[i] = def[i].dflt;

    /* A data vai junto. Ver calibration.h: restaurar padroes nao calibra. */
    lastEpoch = 0;

    refO2  = CAL_REF_O2_DFLT;
    refCO2 = CAL_REF_CO2_DFLT;
}

float calFactorsRefO2(void)  { return refO2; }
float calFactorsRefCO2(void) { return refCO2; }

bool calFactorsSetRefO2(float pct)
{
    if(pct < CAL_REF_O2_MIN || pct > CAL_REF_O2_MAX) return false;
    refO2 = pct;
    return true;
}

bool calFactorsSetRefCO2(float pct)
{
    if(pct < CAL_REF_CO2_MIN || pct > CAL_REF_CO2_MAX) return false;
    refCO2 = pct;
    return true;
}
