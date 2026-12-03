/**
 * @file alarms.h
 * @brief Sistema de alarmes (FW03), na forma que a IEC 60601-1-8 exige.
 *
 * O mecanismo nao depende dos limiares. Prioridades, sinal visual E sonoro,
 * pausa de audio com retorno automatico e a proibicao de desligar alarme por
 * configuracao sao requisitos da norma; os numeros que disparam cada condicao
 * saem da planilha de ERU e entram como configuracao em
 * hmbl.settings.Alarms[]. Por isso este modulo foi escrito antes da planilha
 * existir — esperar por ela custaria semanas sem necessidade.
 *
 * Duas familias de alarme, com origem diferente:
 *
 *  - FISIOLOGICO: o valor medido saiu da faixa configurada para o paciente.
 *    Avaliado aqui, comparando hmbl.sensorData com hmbl.settings.Alarms —
 *    e SO enquanto o aparelho esta medindo alguem. Fora do exame os numeros
 *    nao vieram de paciente nenhum, e julga-los produzia alarme permanente em
 *    repouso; ver measuringPatient() em alarms.c.
 *  - TECNICO: o equipamento nao consegue medir — sensor sem comunicacao,
 *    calibracao vencida. Quem sabe disso e o driver, entao a condicao e
 *    empurrada de fora por alarmsSetCondition().
 *
 * A distincao importa porque alarme tecnico invalida a leitura: de nada serve
 * dizer que o VO2 esta na faixa se o numero veio de um sensor mudo.
 */

#ifndef APPLICATION_APP_ALARMS_H_
#define APPLICATION_APP_ALARMS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "app.h"

/**
 * Prioridades da norma. A ordem numerica importa: o codigo compara com > para
 * achar a condicao mais grave em curso.
 */
typedef enum {
    ALARM_PRIO_NONE = 0,
    ALARM_PRIO_LOW,      /**< Ciente. Sem intermitencia sonora. */
    ALARM_PRIO_MEDIUM,   /**< Resposta pronta. Rajada de 3 pulsos.  */
    ALARM_PRIO_HIGH      /**< Resposta imediata. Rajada de 10 pulsos. */
} alarmPriority_t;

/** Condicoes tecnicas. As fisiologicas nao entram aqui: sao derivadas do
 *  sensor_t + limite violado, e avaliadas a cada tick. */
typedef enum {
    ALARM_TECH_SENSOR_LINK,   /**< Sem comunicacao com a placa de sensores. */
    ALARM_TECH_SENSOR_FAIL,   /**< Sensor respondeu, mas acusou falha propria. */
    ALARM_TECH_SIGNAL_BAD,    /**< Valores implausiveis; medida nao confiavel. */
    ALARM_TECH_CALIB_EXPIRED, /**< Calibracao vencida para iniciar exame. */
    ALARM_TECH_STORAGE_FAIL,  /**< Nao consegue gravar o exame na memoria. */
    ALARM_TECH_LIMITS_LOST,   /**< Limites de alarme gravados foram recusados. */
    ALARM_TECH_CONFIG_SAVE,   /**< Limites, ajustes ou calibracao nao gravaram. */
    ALARM_TECH_CLOCK_UNSET,   /**< Relogio sem hora valida (D-15). */
    ALARM_TECH_COUNT
} alarmTech_t;

/** Os blocos de configuracao que se gravam, para alarmsReportConfigSave(). */
typedef enum {
    ALARM_CFG_LIMITS = 0,
    ALARM_CFG_SETTINGS,
    ALARM_CFG_CALIB
} alarmConfigBlock_t;

/** Tempo que o audio fica pausado antes de voltar sozinho.
 *
 *  A norma limita a 120 s justamente para que "silenciar" nao vire "desligar":
 *  o operador cala o som para conversar ou intervir, e o equipamento cobra de
 *  volta sem depender de ele lembrar. */
#define ALARM_SILENCE_MS  120000u

/**
 * Limite de partida sugerido para uma variavel.
 *
 * Mora aqui, e nao na tela, porque quem precisa deles primeiro e o
 * resetSettings(): DEFAULT_MAX_THRESHOLD e 120, que vem do capnografo e nao
 * significa nada em mL/min — um maximo de 120 para VO2 dispararia alarme com
 * qualquer paciente vivo. A tela le a mesma tabela, entao ha uma fonte so.
 *
 * **Nao sao limiares clinicos validados.** Derivam das faixas de
 * plausibilidade fisiologica que o codigo ja usa, e existem para o sistema
 * poder ser exercitado antes da planilha de ERU chegar.
 */
typedef struct {
    sensor_t var;
    int16_t  min;
    int16_t  max;
} alarmSuggestion_t;

/** @param n recebe quantas entradas ha. */
const alarmSuggestion_t * alarmsSuggestions(uint32_t * n);

/** Escreve os sugeridos em hmbl.settings.Alarms[].
 *  @param enable liga os limites; false so preenche os valores. */
void alarmsApplySuggestions(bool enable);

void alarmsInit(void);

/** De quanto em quanto o produto chama alarmsTick(). A bateria mede com este
 *  numero (AUD-CORE-APP-019). */
#define ALARM_TICK_MS 100u

/** Avalia as condicoes fisiologicas e conduz o padrao sonoro.
 *  @param dtMs tempo real desde a chamada anterior. A pausa do som desconta o
 *              tempo inteiro; o pisca e os pulsos, no maximo ALARM_TICK_MS
 *              por chamada (PEN-088). */
void alarmsTick(uint32_t dtMs);

/** Liga/desliga uma condicao tecnica. Chamada pelo driver, nao pela tela. */
void alarmsSetCondition(alarmTech_t id, bool active);

/**
 * Quem grava um bloco de configuracao diz se ele ficou por gravar (R16-13,
 * decisao D-13 de 16/10/2026).
 *
 * ALARM_TECH_CONFIG_SAVE fica acesa enquanto ALGUM bloco estiver com a ultima
 * gravacao falha: um bit por bloco, para que os ajustes gravando direito nao
 * apaguem a falha dos limites. `failed` falso (gravou, ou nada a gravar porque
 * o disco ja tem o que esta em uso) limpa o bit daquele bloco.
 */
void alarmsReportConfigSave(alarmConfigBlock_t block, bool failed);

/** Prioridade da condicao mais grave em curso, das duas familias. */
alarmPriority_t alarmsHighest(void);

/**
 * So as TECNICAS. Para quem precisa perguntar "o equipamento consegue medir?"
 * em vez de "ha algo errado?".
 *
 * As duas perguntas tem respostas diferentes: VO2 abaixo do minimo diz que o
 * PACIENTE saiu da faixa, e nao que o aparelho parou de servir. A tela inicial
 * usa esta, porque o cartao dela responde a primeira.
 *
 * NAO e redundante com a guarda de measuringPatient(). Hoje ela ja impede
 * fisiologico fora do exame, entao no ramo em repouso as duas devolveriam o
 * mesmo — mas ai a corretude da tela dependeria de uma regra que mora em outro
 * arquivo e que ninguem lembraria de conferir ao mexer nela.
 */
alarmPriority_t alarmsHighestTech(void);

/** Texto da condicao mais grave, ou NULL se nao ha alarme.
 *  Literal e acionavel, como o design system pede. */
const char * alarmsTopMessage(void);

/** Quantas condicoes estao ativas agora. */
uint32_t alarmsActiveCount(void);

/** Se UMA condicao tecnica especifica esta ativa.
 *
 *  Existe para o teste poder cobrar a condicao pelo nome. Conferir so a
 *  prioridade mais grave nao serve: duas condicoes de prioridade baixa sao
 *  indistinguiveis por ali, e um caso que exige "vencida" passaria verde com
 *  qualquer outra no lugar. */
bool alarmsTechActive(alarmTech_t id);

/** Pausa o audio. Sem efeito se nao ha alarme — silenciar o que nao toca
 *  esconderia do operador que a pausa nao esta armada. */
void alarmsSilence(void);

bool     alarmsAudioPaused(void);
uint32_t alarmsSilenceRemainingMs(void);

/** Estado do sinalizador visual neste instante, para quem desenha.
 *  Alterna conforme a prioridade: a norma pede taxas distintas por nivel. */
bool alarmsFlashOn(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_ALARMS_H_ */
