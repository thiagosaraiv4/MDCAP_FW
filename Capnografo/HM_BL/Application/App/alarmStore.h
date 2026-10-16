/**
 * @file alarmStore.h
 * @brief Persistencia dos LIMITES DE ALARME entre reinicios.
 *
 * A terceira e ultima das frentes separadas em 14/08/2026 — as outras duas sao
 * settingsStore.h (conforto) e calStore.h (calibracao).
 *
 * ESCOPO: as seis variaveis que a tela de limites edita — FiO2, VO2, VCO2,
 * REE, RQ e FR — com os dois limiares e os dois interruptores de cada uma.
 *
 * As outras cinco entradas de hmbl.settings.Alarms[] ficam de fora de
 * proposito: sao sobra do capnografo (EtCO2, SpO2, PR, FeO2, FeCO2), ninguem
 * as edita, e o motor de alarmes nao vigia nenhuma delas. Persistir valor que
 * nao muda seria gravar o padrao de fabrica todo boot e dar a impressao, a
 * quem ler o arquivo, de que existe ajuste onde nao existe.
 *
 * ---------------------------------------------------------------------------
 * A PLANILHA DE ERU NAO BLOQUEIA ISTO
 * ---------------------------------------------------------------------------
 *
 * O que falta da planilha sao os NUMEROS validados clinicamente, que entram
 * como valor de partida em alarms.c. O mecanismo de guardar o que o servico
 * clinico ajustou nao depende deles: quando a planilha chegar, muda a tabela
 * de sugestoes, e este arquivo continua igual.
 *
 * ---------------------------------------------------------------------------
 * POR QUE UM TERCEIRO ARQUIVO
 * ---------------------------------------------------------------------------
 *
 * Limite de alarme e o unico dos tres cuja perda tem consequencia IMEDIATA no
 * leito: brilho errado o operador ve, calibracao perdida o tecnico ve na tela
 * de servico, mas limite que voltou ao padrao de fabrica so aparece no dia em
 * que o alarme deixa de tocar. Dai duas diferencas:
 *
 *  - a recusa levanta ALARM_TECH_LIMITS_LOST, e nao so escreve numa tela. O
 *    publico aqui e quem esta no leito, nao quem foi chamado para consertar;
 *  - "nunca gravou" NAO levanta alarme. Aparelho novo com limites de fabrica e
 *    o estado normal de fabrica, e alarme que nasce ligado ensina a ignorar
 *    alarme — a regra que este projeto ja aplica na tela de fatores.
 *
 * Alem disso: um bloco de conforto corrompido nao pode derrubar os limites
 * junto. A regra de recusa e "recusa tudo em vez de aplicar metade", e num
 * arquivo unico ela transformaria brilho invalido em aparelho sem alarme.
 *
 * ---------------------------------------------------------------------------
 * O QUE ISTO **NAO** RESOLVE
 * ---------------------------------------------------------------------------
 *
 * Nao valida limiar nenhum clinicamente. A faixa conferida na leitura e a
 * mesma que a tela oferece — serve para recusar bloco corrompido, nao para
 * dizer que o numero e seguro para o paciente.
 *
 * Nao protege contra quem pode ajustar. Se o ajuste de limites tiver de ficar
 * atras de senha de servico, isso e tela, como na calibracao.
 */

#ifndef APP_ALARMSTORE_H_
#define APP_ALARMSTORE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Mesma forma dos outros dois stores e do examBackend_t. */
typedef struct
{
    bool (*load)(void * buf, uint32_t size);
    bool (*save)(const void * buf, uint32_t size);
} alarmBackend_t;

/** Desfecho da leitura. Ver calStore.h: "novo" e "perdeu" caem no mesmo
 *  estado e por isso precisam de nomes diferentes. */
typedef enum
{
    ALARM_STORE_NO_BACKEND = 0, /**< Nao ha meio de gravacao. O MCU hoje. */
    ALARM_STORE_EMPTY,          /**< Nunca foi gravado. Aparelho novo. */
    ALARM_STORE_REJECTED,       /**< Havia bloco e ele nao passou. Alarma. */
    ALARM_STORE_OK
} alarmStoreResult_t;

/** Sem chamar isto, o store vira no-op — que e o estado do MCU hoje. */
void alarmStoreInstall(const alarmBackend_t * backend);

/**
 * Le o bloco gravado e aplica em hmbl.settings.Alarms[].
 *
 * Chamar DEPOIS de resetSettings(), que ja poe os valores de partida. Em
 * qualquer desfecho que nao seja ALARM_STORE_OK o modelo fica como
 * resetSettings() deixou.
 *
 * NAO levanta o alarme sozinho: quem decide isso e o arranque, que tem o
 * contexto para nao alarmar um aparelho novo. Ver splash.c.
 */
alarmStoreResult_t alarmStoreLoad(void);

/** Ultimo desfecho de alarmStoreLoad(). */
alarmStoreResult_t alarmStoreLastResult(void);

/**
 * Grava se algo mudou desde a ultima gravacao.
 *
 * Chamar ao SAIR da tela de limites, e nao a cada toque: os botoes de passo
 * disparam por toque, e um ajuste de 100 para 500 sao quarenta eventos.
 *
 * @return true se gravou. False se nada mudou, se nao ha backend, ou se a
 *         gravacao falhou -- para SABER QUAL, alarmStoreLastSaveResult().
 *
 * A falha nao fica so no retorno (R16-13, 16/10/2026): ela acende
 * ALARM_TECH_CONFIG_SAVE, que so apaga quando os limites gravarem.
 */
bool alarmStoreSaveIfChanged(void);

/** Desfecho da ultima alarmStoreSaveIfChanged(), como o do calStore. */
typedef enum
{
    ALARM_SAVE_NEVER = 0,  /**< Ainda nao se tentou gravar. */
    ALARM_SAVE_OK,         /**< Gravou. */
    ALARM_SAVE_NO_BACKEND, /**< Nao ha onde gravar. */
    ALARM_SAVE_NO_CHANGE,  /**< Nada mudou desde a ultima. Nao e falha. */
    ALARM_SAVE_FAILED      /**< Havia backend e a gravacao nao completou. */
} alarmSaveResult_t;

alarmSaveResult_t alarmStoreLastSaveResult(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_ALARMSTORE_H_ */
