/**
 * @file testFlow.h
 * @brief Telas 1 e 2 do fluxo de teste: paciente/modo e calibracao.
 *
 * Cobrem "Sugestao de telas — Calorimetro hospitalar UTI":
 *   1. Paciente e modo de teste (ERU-R03, ERU-M01, ERU-M02)
 *   2. Calibracao e conexao     (ERU-K01, ERU-K02, ERU-K03)
 */

#ifndef APPLICATION_APP_GUI_TESTFLOW_H_
#define APPLICATION_APP_GUI_TESTFLOW_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/** Estado de cada sensor na calibracao (ERU-K01). */
typedef enum
{
    CAL_PENDING,  /**< Ainda nao comecou. */
    CAL_RUNNING,  /**< Em andamento. */
    CAL_PASS,     /**< Aprovado. */
    CAL_FAIL      /**< Falhou — bloqueia o inicio do teste. */
} calStatus_t;

extern lv_obj_t * wd_patientSetupPage;
extern lv_obj_t * wd_calibrationPage;

void patientSetupInit(void);
void loadPatientSetupScreen(void);

void calibrationInit(void);
void loadCalibrationScreen(void);

/** Passo atual da cenografia de calibracao; 0 = ainda nao comecou.
 *  Existe para o teste conferir que reentrar na tela recomeca do zero — foi
 *  justamente nao recomecar que impediu o segundo exame de calibrar. */
uint8_t calibrationDebugStep(void);

/** Atualiza o estado de um sensor e reavalia a liberacao do botao. */
void calibrationSetStatus(uint8_t sensorIdx, calStatus_t st);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_TESTFLOW_H_ */
