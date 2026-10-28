/**
 * @file substrates.h
 * @brief De onde veio a energia: gordura, carboidrato e, com o nitrogenio
 *        urinario, proteina (D-19 e D-20).
 *
 * Uma conta so, para a monitoracao, a tela de resultado e o CSV: ate 27/10/2026
 * ela vivia dentro de calorimeter.c, e o resultado e o CSV nao tinham
 * composicao nenhuma.
 *
 * SEM O NITROGENIO, o RQ medido e tratado como RQ nao proteico, como desde a
 * D-19: a proteina nao entra, e GORD + CARB somam 100 %. E o que o aparelho
 * mede sozinho.
 *
 * COM O NITROGENIO URINARIO DE 24 H (D-20 do Thiago, 27/10/2026), a parte da
 * proteina sai do VO2 e do VCO2 antes de dividir o resto entre gordura e
 * carboidrato. Fatores classicos de Lusk e Consolazio, coerentes com a tabela
 * de Lusk que os arcos ja usam: cada grama de nitrogenio urinario corresponde a
 * 6,25 g de proteina oxidada, com 5,92 L de O2 consumidos e 4,75 L de CO2
 * produzidos (RQ da proteina 0,80), e 4,485 kcal por litro de O2 (cerca de
 * 26,5 kcal por grama de nitrogenio). ⚠ A conferir pela equipe clinica: as
 * referencias variam um pouco (Frayn, 1983, da 6,04 e 4,89 L).
 */
#ifndef SUBSTRATES_H
#define SUBSTRATES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Fracoes da ENERGIA, em porcento inteiro. Somam 100 quando `ok`. */
typedef struct
{
    bool ok;        /**< false: nao ha composicao a mostrar ("--" em tudo). */
    bool hasProt;   /**< false: sem nitrogenio, a proteina nao foi separada. */
    int  fat;
    int  cho;
    int  prot;      /**< 0 quando !hasProt. */
} substrates_t;

/** Fatores por grama de nitrogenio urinario e o equivalente calorico da
 *  proteina (ver o cabecalho). */
#define SUBST_PROT_O2_L_PER_GN    5.92f
#define SUBST_PROT_CO2_L_PER_GN   4.75f
#define SUBST_PROT_KCAL_PER_L_O2  4.485f

/** Faixa aceita na digitacao do nitrogenio, em DECIGRAMAS por 24 h: de 0,5 a
 *  60 g/24 h. So pega erro de digitacao (um zero a mais ou a menos); nao e
 *  faixa clinica. */
#define SUBST_N_MIN_DG    5u
#define SUBST_N_MAX_DG  600u

/**
 * Composicao da energia.
 *
 * @param rq        RQ medido. Sem nitrogenio, e ele que decide (a conta da D-19,
 *                  identica a de antes).
 * @param vo2       VO2 em mL/min; so usado com nitrogenio.
 * @param vco2      VCO2 em mL/min; so usado com nitrogenio.
 * @param urineN_dg nitrogenio urinario em decigramas por 24 h; 0 = nao informado.
 *
 * Sem RQ positivo, sem medida (NaN, infinito) ou com o nitrogenio maior que o
 * que o VO2 e o VCO2 comportam, devolve ok = false.
 */
substrates_t substratesCompute(float rq, float vo2, float vco2, uint16_t urineN_dg);

#ifdef __cplusplus
}
#endif

#endif /* SUBSTRATES_H */
