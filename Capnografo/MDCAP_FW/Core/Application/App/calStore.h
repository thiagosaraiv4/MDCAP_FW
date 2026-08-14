/**
 * @file calStore.h
 * @brief Persistencia da CALIBRACAO entre reinicios.
 *
 * ESCOPO — o que este arquivo guarda:
 *
 *   - os 12 fatores de calibracao dos analisadores (calibration.c);
 *   - a data da ultima calibracao (calFactorsLastEpoch);
 *   - as referencias do cilindro de gas, digitadas do certificado do lote;
 *   - o registro da ultima verificacao pre-exame (data e PASS/FAIL), que e a
 *     linha "ultima calibracao" da tela de Servico.
 *
 * NAO cobre os limites de alarme nem os ajustes de conforto: cada um tem store
 * proprio, alarmStore.h e settingsStore.h. Tres arquivos e nao um so porque a
 * regra de recusa e "recusa tudo em vez de aplicar metade" — num bloco unico,
 * um brilho invalido deixaria o aparelho descalibrado e sem limites.
 *
 * ---------------------------------------------------------------------------
 * POR QUE ESTE NAO E UM settingsStore COM OUTRO NOME
 * ---------------------------------------------------------------------------
 *
 * Sao tres diferencas de comportamento, e todas nascem do mesmo ponto: brilho
 * errado o operador ve na hora, fator de calibracao errado ele nao ve nunca.
 *
 * 1. FATOR FORA DA FAIXA E DADO VALIDO, NAO CORRUPCAO. O settingsStore recusa
 *    o bloco quando um campo esta fora das opcoes da interface. Aqui isso
 *    seria o contrario de seguro: uma calibracao REPROVADA e exatamente um
 *    conjunto de fatores fora da faixa, e apagar isso na leitura esconderia o
 *    defeito que o aparelho acabou de registrar. A validacao de leitura so
 *    recusa o que nao pode ser medida nenhuma — NaN, infinito, magnitude
 *    absurda — e deixa a faixa para quem exibe.
 *
 * 2. RECUSAR NAO PODE SER SILENCIOSO. Perder brilho custa um ajuste. Perder a
 *    calibracao e voltar aos fatores de fabrica sem avisar faria o aparelho
 *    medir com valores que ninguem conferiu. Por isso calStoreLoad() devolve
 *    o motivo, calStoreLastResult() o mantem disponivel, e a tela de Servico
 *    diz "registro corrompido" em vez de "sem registro". O estado de fabrica
 *    ja e, por si, a defesa: calFactorsRestoreDefaults() zera a data junto, e
 *    a tela passa a dizer "nunca calibrado" — que e verdade.
 *
 * 3. GRAVA NO EVENTO, NAO AO SAIR DA TELA. O settingsStore grava na saida
 *    porque o slider de brilho dispara a cada passo do arraste. Aqui os
 *    eventos sao raros e cada um e o registro de um fato: calibrou, restaurou
 *    padroes, rodou a verificacao pre-exame. Gravar no instante em que o fato
 *    acontece e o que faz o registro sobreviver a uma queda de energia logo
 *    depois da calibracao.
 *
 * ---------------------------------------------------------------------------
 * O QUE ISTO **NAO** RESOLVE
 * ---------------------------------------------------------------------------
 *
 * Nao decide quem pode calibrar. A pergunta de produto — calibracao regravavel
 * pelo operador ou so por servico — continua aberta (6-sexies, pergunta 2), e
 * a resposta muda a TELA, nao este arquivo: o meio de gravacao e o mesmo.
 *
 * Nao bloqueia exame com calibracao vencida. ALARM_TECH_CALIB_EXPIRED existe
 * em alarms.h e ninguem o levanta; quem sabe do vencimento e o driver, que
 * ainda depende do protocolo do MAG4 (FW06).
 *
 * Nao escolhe o meio fisico. No MCU a calibracao deveria sobreviver a troca da
 * bateria de celula, e isso e requisito do backend — nao deste formato.
 */

#ifndef APP_CALSTORE_H_
#define APP_CALSTORE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Mesma forma do settingsBackend_t e do examBackend_t. */
typedef struct
{
    bool (*load)(void * buf, uint32_t size);
    bool (*save)(const void * buf, uint32_t size);
} calBackend_t;

/**
 * Desfecho da leitura no arranque.
 *
 * "Nunca gravou" e "gravou e o bloco esta corrompido" acabam no MESMO estado —
 * fatores de fabrica, sem data — e e por isso que precisam de nomes
 * diferentes: o primeiro e um aparelho novo, o segundo e um aparelho que
 * perdeu a calibracao e ninguem viu.
 */
typedef enum
{
    CAL_STORE_NO_BACKEND = 0, /**< Nao ha meio de gravacao. O MCU hoje. */
    CAL_STORE_EMPTY,          /**< Nunca foi gravado. Aparelho novo. */
    CAL_STORE_REJECTED,       /**< Havia bloco e ele nao passou. Mostrar. */
    CAL_STORE_OK
} calStoreResult_t;

/** Sem chamar isto, o store vira no-op — que e o estado do MCU hoje. */
void calStoreInstall(const calBackend_t * backend);

/**
 * Le o bloco gravado e aplica em calibration.c e no registro pre-exame.
 *
 * Chamar DEPOIS de calFactorsInit(), no arranque. Em qualquer desfecho que
 * nao seja CAL_STORE_OK o modelo fica como calFactorsInit() deixou: fatores
 * de fabrica e data zerada, ou seja, "nunca calibrado".
 */
calStoreResult_t calStoreLoad(void);

/** Ultimo desfecho de calStoreLoad(), para a tela de Servico. */
calStoreResult_t calStoreLastResult(void);

/**
 * Grava se algo mudou desde a ultima gravacao.
 *
 * Chamar no INSTANTE do fato: ao terminar uma calibracao
 * (calFactorsMarkDone), ao restaurar padroes, ao terminar a verificacao
 * pre-exame e ao sair da tela de fatores (as referencias do cilindro).
 *
 * @return true se gravou. False se nada mudou, se nao ha backend, ou se a
 *         gravacao falhou.
 */
bool calStoreSaveIfChanged(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_CALSTORE_H_ */
