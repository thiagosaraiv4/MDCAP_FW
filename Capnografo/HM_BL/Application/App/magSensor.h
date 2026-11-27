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
