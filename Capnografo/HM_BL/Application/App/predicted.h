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
#include <time.h>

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

/** Sigla para a linha do "% do predito" no resultado (decisao 5 do RT): o nome
 *  inteiro nao cabe ao lado da composicao. */
const char * predictedShortName(predictedEq_t eq);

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

/* ----- o predito de QUALQUER paciente, numa data dada (R16-06, 16/10/2026) ----
 *
 * As tres funcoes acima leem o paciente cadastrado AGORA e a data de hoje, e e
 * isso que a monitoracao quer. O resultado de um exame aberto pela lista quer o
 * paciente DO EXAME, na data do exame: ate 16/10 ele usava o de agora, e o
 * "% do predito" de um exame antigo saia contra o predito de outra pessoa. */

/** Os dados de que as equacoes precisam. Zero e "nao informado". */
typedef struct {
    uint16_t weightKg;
    uint16_t heightCm;
    uint8_t  gender;     /**< patientGender_t */
    uint16_t ageYears;
} predictedSubject_t;

/** Idade em anos completos na data `ref`, a partir de "DD/MM/AAAA"; 0 se a
 *  data de nascimento ou a de referencia nao permitem calcular. */
uint16_t predictedAgeAt(const char * dob, const struct tm * ref);

/** predictedREE() e predictedMissingFields() para o paciente dado, com a
 *  equacao escolhida nos Ajustes. */
float   predictedREEFor(const predictedSubject_t * s);
uint8_t predictedMissingFor(const predictedSubject_t * s);

/**
 * Predito so para adultos (R16-26, decisao D-18 do Thiago, 16/10/2026).
 *
 * As seis equacoes sao de adulto, e em crianca davam numero sem sentido. Com a
 * idade conhecida e abaixo desta, nao ha predito, em qualquer equacao. Idade
 * desconhecida segue a regra de cada uma: ESPEN e Owen nao pedem idade e
 * continuam calculando; as outras pedem e ficam sem predito.
 */
#define PRED_AGE_MIN 18u

/** ageYears do sujeito com idade CONHECIDA e abaixo de um ano. Zero segue sendo
 *  "nao informado": era a mesma coisa, e quem tinha seis meses saia com predito
 *  de adulto em ESPEN e Owen (AUD-CORE-APP-037). */
#define PRED_AGE_INFANT 0xFFFFu

/** predictedAgeAt() para preencher um predictedSubject_t: distingue o menor de um
 *  ano (PRED_AGE_INFANT) de quem nao tem idade conhecida (0). */
uint16_t predictedSubjectAgeAt(const char * dob, const struct tm * ref);

/** Maior "% do predito" que a tela escreve (D-18). Com cadastro absurdo dentro
 *  das faixas aceitas (1 kg, 33 cm), o predito sai de poucas kcal/dia e o
 *  percentual passava de 800000 %. */
#define PRED_PCT_MAX 999

/** O "% do predito" para a tela, ou -1 quando nao ha o que escrever: sem
 *  predito, sem medida, ou acima de PRED_PCT_MAX. */
int predictedPercent(float ree, float pred);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_PREDICTED_H_ */
