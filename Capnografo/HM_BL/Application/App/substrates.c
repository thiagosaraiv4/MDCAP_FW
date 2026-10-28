/**
 * @file substrates.c
 * @brief Composicao da energia por substrato. Ver substrates.h.
 */
#include "substrates.h"
#include "calibration.h"   /* calFactorsIsMeasurable: NaN e infinito nao sao medida */

/* Equivalentes caloricos do O2 da tabela de Lusk (kcal por litro de O2). */
#define KCAL_L_O2_CHO  5.047f
#define KCAL_L_O2_FAT  4.686f

/* RQ da gordura pura e do carboidrato puro: os extremos da tabela. */
#define RQ_FAT  0.707f
#define RQ_CHO  1.000f

static substrates_t semComposicao(void)
{
    substrates_t s = { false, false, 0, 0, 0 };
    return s;
}

substrates_t substratesCompute(float rq, float vo2, float vco2, uint16_t urineN_dg)
{
    substrates_t s = semComposicao();

    if(urineN_dg == 0u) {
        /* SEM NITROGENIO: a conta da D-19, operacao por operacao igual a que
         * estava em calorimeter.c, para os arcos nao mudarem um ponto. Sem RQ
         * positivo (derive() devolve zero sem consumo de O2 mensuravel, R-5;
         * NaN tambem falha aqui), nao ha composicao. */
        if(!(rq > 0.0f)) return s;
        if(rq < RQ_FAT) rq = RQ_FAT;
        if(rq > RQ_CHO) rq = RQ_CHO;

        /* FRACAO DA ENERGIA, e nao do O2 (R16-27, D-19): a posicao do RQ entre
         * os extremos e a fracao do O2, e cada litro de O2 rende 5,047 kcal no
         * carboidrato e 4,686 na gordura. */
        const float o2Cho = (rq - RQ_FAT) / (RQ_CHO - RQ_FAT);
        const float eCho  = o2Cho * KCAL_L_O2_CHO;
        const float eFat  = (1.0f - o2Cho) * KCAL_L_O2_FAT;
        s.cho = (int)((eCho / (eCho + eFat)) * 100.0f + 0.5f);
        s.fat = 100 - s.cho;
        s.ok  = true;
        return s;
    }

    /* COM NITROGENIO (D-20): a proteina sai do O2 e do CO2 antes da divisao.
     * VO2 e VCO2 em mL/min viram litros por dia (x 1440 / 1000); o nitrogenio
     * vem em decigramas por dia. */
    if(!calFactorsIsMeasurable(vo2) || !calFactorsIsMeasurable(vco2)) return s;
    if(!(vo2 > 0.0f) || !(vco2 > 0.0f)) return s;

    const float nG    = (float)urineN_dg / 10.0f;
    const float npO2  = vo2  * 1.44f - nG * SUBST_PROT_O2_L_PER_GN;
    const float npCO2 = vco2 * 1.44f - nG * SUBST_PROT_CO2_L_PER_GN;

    /* Nitrogenio que nao cabe no que o paciente consumiu: um zero a mais na
     * digitacao, ou um exame de outra pessoa. Composicao negativa nao existe. */
    if(!(npO2 > 0.0f) || !(npCO2 > 0.0f)) return s;

    float npRq = npCO2 / npO2;
    if(npRq < RQ_FAT) npRq = RQ_FAT;
    if(npRq > RQ_CHO) npRq = RQ_CHO;

    const float o2Cho = (npRq - RQ_FAT) / (RQ_CHO - RQ_FAT);
    const float eCho  = npO2 * o2Cho * KCAL_L_O2_CHO;
    const float eFat  = npO2 * (1.0f - o2Cho) * KCAL_L_O2_FAT;
    const float eProt = nG * SUBST_PROT_O2_L_PER_GN * SUBST_PROT_KCAL_PER_L_O2;
    const float tot   = eCho + eFat + eProt;
    if(!(tot > 0.0f)) return s;

    /* A gordura fecha os 100: arredondar os tres somaria 99 ou 101. */
    s.prot = (int)(eProt / tot * 100.0f + 0.5f);
    s.cho  = (int)(eCho  / tot * 100.0f + 0.5f);
    s.fat  = 100 - s.prot - s.cho;
    if(s.fat < 0) {
        s.cho += s.fat;
        s.fat  = 0;
    }
    s.hasProt = true;
    s.ok      = true;
    return s;
}
