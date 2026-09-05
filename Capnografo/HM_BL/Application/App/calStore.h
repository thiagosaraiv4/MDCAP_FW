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
 * Nao bloqueia exame com calibracao vencida -- e nao e por falta de alarme.
 *
 * ⚠ ATE 18/08/2026 esta frase dizia que ALARM_TECH_CALIB_EXPIRED "existe em
 * alarms.h e ninguem o levanta". Deixou de ser verdade naquele dia e o
 * comentario ficou. Em 04/09/2026 eu li ESTE PARAGRAFO como se fosse o codigo e
 * conclui, errado, que o alarme era morto -- comentario velho nao e so ruido:
 * ele responde perguntas com informacao falsa.
 *
 * O que vale hoje: alarms.c:317 e :321 levantam e baixam a condicao, e
 * examFlow.c:302 a consome -- `alarmsTechActive(ALARM_TECH_CALIB_EXPIRED)` acende
 * EXAM_WHY_CALIB, que aparece na tela como motivo de o exame nao comecar.
 *
 * O que continua faltando e a FONTE do vencimento: quem sabe a validade e o
 * driver, e isso ainda depende do protocolo do MAG4 (FW06). O caminho existe
 * inteiro; falta o dado entrar nele.
 *
 * Nao escolhe o meio fisico. No MCU a calibracao deveria sobreviver a troca da
 * bateria de celula, e isso e requisito do backend — nao deste formato.
 *
 * ---------------------------------------------------------------------------
 * EXCECAO CONHECIDA DO INVARIANTE I-3, na fronteira do backend
 * ---------------------------------------------------------------------------
 *
 * I-3 manda distinguir "nunca gravou" de "gravou e corrompeu". Dentro deste
 * arquivo a distincao e feita e chega a tela. Ela PARA na interface do
 * backend: calBackend_t.load devolve bool, entao "nao ha bloco" e "havia bloco
 * e nao deu para ler" chegam aqui iguais, e os dois viram CAL_STORE_EMPTY.
 *
 * O backend de demonstracao ja exibe o caso: devolve false tanto quando nunca
 * gravou quanto quando o bloco gravado tem tamanho diferente -- o segundo e
 * bloco existente e inutilizavel, que I-3 manda mostrar. Um backend de Flash
 * herda a mesma ambiguidade entre pagina apagada e falha de leitura.
 *
 * DECIDIDO EM 04/09/2026: fica assim por enquanto. Consertar exige dar um
 * motivo ao load, e essa forma e deliberadamente igual a do settingsBackend_t
 * e do examBackend_t -- mudar as tres antes de existir o driver de Flash real
 * seria mexer em tres interfaces para atender um caso que ainda nao acontece.
 * Revisar quando o backend de Flash entrar.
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

/**
 * Desfecho da ULTIMA gravacao.
 *
 * Existe porque calStoreSaveIfChanged() devolvia false por tres motivos
 * diferentes — nao ha backend, nada mudou, a gravacao falhou — e os tres
 * chamadores descartam o retorno. Em DEMO=0 nao ha backend nenhum, entao toda
 * calibracao terminava com a tela se comportando normalmente e NADA, em lugar
 * nenhum, podendo observar que nao houve gravacao.
 *
 * A leitura ja tinha desfecho tipado e ja chegava a tela de Servico. A escrita
 * nao tinha. Esta simetria e o conserto.
 *
 * CAL_SAVE_NEVER e o zero de proposito: estatico nasce zerado, e se OK fosse
 * zero este getter afirmaria "gravou" antes da primeira gravacao.
 */
typedef enum
{
    CAL_SAVE_NEVER = 0,  /**< Ainda nao se tentou gravar. */
    CAL_SAVE_OK,         /**< Gravou. */
    CAL_SAVE_NO_BACKEND, /**< Nao ha onde gravar. O produto em DEMO=0, hoje. */
    CAL_SAVE_NO_CHANGE,  /**< Nada mudou desde a ultima. Nao e falha. */
    CAL_SAVE_FAILED      /**< Havia backend e a gravacao nao completou. */
} calSaveResult_t;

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
 *         gravacao falhou — para SABER QUAL, use calStoreLastSaveResult().
 *
 * O retorno continua bool de proposito. Devolver o enum criaria armadilha de
 * veracidade: com CAL_SAVE_OK valendo 1, um if(calStoreSaveIfChanged()) leria
 * CAL_SAVE_NO_BACKEND (2) como sucesso. O bool e derivado do enum, entao ha
 * uma fonte da verdade so.
 */
bool calStoreSaveIfChanged(void);

/** Desfecho da ultima gravacao, para a tela de Servico. */
calSaveResult_t calStoreLastSaveResult(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_CALSTORE_H_ */
