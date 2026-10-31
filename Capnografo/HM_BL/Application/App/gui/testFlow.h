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
/** Volta ao cadastro SEM repreencher: o que foi digitado continua nos campos. */
void patientSetupResume(void);
/** Descarta peso e altura digitados antes de uma ida a "Buscar paciente".
 *  Chamado ao comecar cadastro novo: o digitado era de outra sessao. */
void patientSetupForgetTyped(void);
void testFlowTranslateWidgets(void);
void testFlowTranslateWidgets(void);

void calibrationInit(void);
void loadCalibrationScreen(void);

/** Passo atual da cenografia de calibracao; 0 = ainda nao comecou.
 *  Existe para o teste conferir que reentrar na tela recomeca do zero — foi
 *  justamente nao recomecar que impediu o segundo exame de calibrar. */
uint8_t calibrationDebugStep(void);

/** Quando a ultima calibracao terminou (epoch) e se ela passou.
 *  Zero significa "sem registro nesta sessao": sem memoria nao volatil nao da
 *  para distinguir isso de "nunca calibrou", e afirmar "nunca" seria pior. */
/* Expostos para o teste. O botao dispara o evento real, pelo mesmo motivo dos
 * outros: o rodape desta aplicacao ja teve quatro botoes desenhados sem
 * callback registrado. O setter escreve nos campos como o teclado escreveria. */
lv_obj_t * patientContinueButton(void);

/** Os campos do cadastro, para o teste ler O QUE A TELA MOSTRA.
 *
 *  Existem porque o caso da busca de paciente conferia hmbl.patient e passava
 *  verde com a tela em branco: o modelo estava certo e o operador via vazio. */
/** Os dois botoes do tipo de exame, para o teste alcancar o WIDGET. */
lv_obj_t * patientTypeSpotButton(void);
lv_obj_t * patientTypeContButton(void);

lv_obj_t * patientNameField(void);
lv_obj_t * patientKeyboard(void);
lv_obj_t * patientDobField(void);
lv_obj_t * patientWeightField(void);
lv_obj_t * patientHeightField(void);
lv_obj_t * calibrationBackButton(void);
lv_obj_t * patientBackButton(void);
lv_obj_t * patientModeTitle(void);
lv_obj_t * patientSearchButton(void);
lv_obj_t * patientModeHint(void);
lv_obj_t * patientMissingLabel(void);
lv_obj_t * calibrationStartButton(void);
void patientSetFieldsForTest(const char * name, const char * dob,
                             uint16_t weightKg, uint16_t heightCm,
                             patientGender_t gender);

uint32_t calibrationLastEpoch(void);
bool     calibrationLastPassed(void);

/** Restaura o registro lido do disco. So o calStore.c chama isto, no arranque;
 *  durante o uso quem carimba e a propria corrida de calibracao. */
void calibrationSetLastRecord(uint32_t epoch, bool passed);

/** Atualiza o estado de um sensor e reavalia a liberacao do botao. */
void calibrationSetStatus(uint8_t sensorIdx, calStatus_t st);

/* Duracao total da tela de calibracao. Ver a nota em testFlow.c. */
uint32_t testFlowCalDuracaoMs(void);
/* A do aparelho (MAG), igual em qualquer build. */
uint32_t testFlowCalDuracaoAparelhoMs(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_TESTFLOW_H_ */
