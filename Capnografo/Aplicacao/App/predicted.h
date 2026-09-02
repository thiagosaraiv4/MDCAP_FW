/**
 * @file predicted.h
 * @brief Equacoes de gasto energetico predito, selecionaveis pelo operador.
 *
 * O predito nao mede nada: e a referencia contra a qual o REE medido e
 * comparado ("85% do predito"). Qual equacao usar e decisao clinica, e ela
 * muda com a populacao — em UTI a ESPEN de 25 kcal/kg/dia e comum, em ambulatorio
 * Harris-Benedict ou Mifflin. Deixar uma so fixa no codigo, como estava,
 * esconde uma escolha clinica dentro do firmware.
 *
 * A lista segue a do equipamento de referencia (COSMED Q-NRG, manual 4.2,
 * "Settings/Predicteds").
 *
 * ATENCAO AOS COEFICIENTES
 * ------------------------
 * O manual do Q-NRG cita as REFERENCIAS mas nao publica os coeficientes. Os que
 * estao em predicted.c vieram das equacoes publicadas de cada autor e **nao
 * foram conferidos contra os artigos originais por ninguem da area**. Sao da
 * mesma natureza dos limiares de alarme: o mecanismo esta pronto e correto, os
 * NUMEROS precisam de confirmacao da equipe clinica antes de uso fora de
 * bancada. Um coeficiente errado aqui nao trava nada e nao aparece em teste —
 * so produz um alvo de dieta errado.
 */

#ifndef APPLICATION_APP_PREDICTED_H_
#define APPLICATION_APP_PREDICTED_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "app.h"

typedef enum {
    PRED_HARRIS_BENEDICT,  /**< Roza & Shizgal 1984 (revisada). Padrao. */
    PRED_ESPEN,            /**< 25 kcal/kg/dia. Guia de nutricao em UTI. */
    PRED_MIFFLIN,          /**< Mifflin-St Jeor 1990. */
    PRED_OWEN,             /**< Owen 1986/1987. So peso. */
    PRED_SCHOFIELD,        /**< Schofield 1985. Faixas de idade, so peso. */
    PRED_WHO,              /**< FAO/WHO/UNU 1985. Faixas de idade, so peso. */
    PRED_COUNT
} predictedEq_t;

/** Nome curto para a tela. Nomes proprios nao se traduzem. */
const char * predictedName(predictedEq_t eq);

/** Opcoes separadas por \n, para o dropdown. */
const char * predictedOptions(void);

predictedEq_t predictedSelected(void);
void          predictedSelect(predictedEq_t eq);

/**
 * Gasto energetico predito em kcal/dia.
 *
 * @return 0 quando os dados do paciente nao bastam para a equacao escolhida.
 *         Zero e "nao ha predito", e a tela mostra isso em vez de um numero:
 *         predito inventado orienta prescricao errada.
 *
 * Cada equacao exige um conjunto diferente. ESPEN e Owen precisam so de peso
 * (e Owen tambem do sexo); Harris-Benedict e Mifflin precisam de peso, altura,
 * idade e sexo. Por isso trocar de equacao pode fazer o predito APARECER num
 * cadastro incompleto — e correto, nao e defeito.
 */
float predictedREE(void);

/** Quais campos faltam para a equacao corrente, para a tela poder dizer.
 *  Bits: 1 peso, 2 altura, 4 idade, 8 sexo. Zero = nao falta nada. */
uint8_t predictedMissingFields(void);

#define PRED_NEED_WEIGHT 0x01u
#define PRED_NEED_HEIGHT 0x02u
#define PRED_NEED_AGE    0x04u
#define PRED_NEED_SEX    0x08u

/** Idade do paciente em anos, 0 se a data de nascimento nao permite calcular.
 *  Estava dentro do calorimeter.c e passou para ca porque agora seis equacoes
 *  precisam dela. */
uint16_t patientAgeYears(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_PREDICTED_H_ */
