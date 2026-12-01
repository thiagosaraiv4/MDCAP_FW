/**
 * @file magSensor.h
 * @brief O backend de sensores do MAG real: quadro do protocolo B01.40 ->
 *        sensorReading_t.
 *
 * E aqui, e so aqui, que as unidades do MAG viram as da tela (sensors.h):
 * L/min -> mL/min no VO2 e no VCO2, L -> mL no volume do ciclo. Trocar de
 * sensor nao pode mexer na aplicacao.
 */
#ifndef APPLICATION_APP_MAGSENSOR_H_
#define APPLICATION_APP_MAGSENSOR_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "sensors.h"
#include "magProto.h"

/**
 * FiO2 SUPOSTA, PROVISORIA. O quadro do B01.40 nao traz FiO2 (so O2 e CO2
 * EXPIRADOS), e a tela, os alarmes, os graficos, a exportacao e o motivo
 * "FiO2 alta" da amostra contam com ela.
 *
 * 20,93 % e o ar ambiente. Com isto fixo, o alarme de FiO2 nunca dispara e o
 * numero na tela parece medida sem ser. DECISAO DO RT EM ABERTO (26/11/2026):
 * assumir o ar, mostrar "--" ou pedir o campo ao fornecedor. Ate la, vale so
 * para a bancada com o MAG, no build DEMO=0.
 */
#define MAG_FIO2_SUPOSTA_PCT 20.93f

/**
 * Por quanto tempo um quadro vale: 2,5 RESPIRACOES, pela FR do proprio quadro
 * (decisao do RT, 30/11/2026). O MAG manda um quadro por respiracao, e os 3 s
 * fixos acendiam o alarme de comunicacao no meio de um exame normal (medido no
 * kit em 30/11, FR 12). O teto de 15 s e o piso de 3 s sao do sensors.c.
 *
 * Consequencias: com FR 10 ou menos o teto vale menos que 2,5 respiracoes; com
 * FR 4 ou menos o intervalo entre quadros ja chega aos 15 s, e o alarme volta
 * a piscar.
 */
#define MAG_VALIDADE_MS_POR_FR 150000u       /* 2,5 x 60000 ms / FR */

/** O backend, para sensorsSetBackend(). */
const sensorBackend_t * magSensorBackend(void);

/**
 * Converte um quadro, sem passar pela fila. Exposto para a bateria.
 *
 * fault = true quando o proprio protocolo diz que o valor nao e medida: CO2
 * 0,00 ("indisponivel, nao ausencia de CO2", secao 7) e VO2, VCO2, VE ou FR
 * zerados ("sem ciclo fechado, saem zerados").
 */
void magSensorConverte(const magQuadroExame_t * q, sensorReading_t * out);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_MAGSENSOR_H_ */
