/**
 * @file examDaily.h
 * @brief O exame em curso, dia a dia: o que o "Resumo diario" mostra.
 *
 * POR QUE EXISTE. O desenho do William para o painel de informacoes (21/09/2026,
 * HM_BL/Docs/desenho-william/04-resumo-diario.jpg) tem um seletor de DATA. Num
 * exame continuo de UTI isso e o numero que importa: a prescricao nutricional e
 * diaria, e "quanto este paciente gastou ontem" e a pergunta de todo dia. Um
 * seletor de data sem dado por dia seria controle de enfeite.
 *
 * COMO. Acumula cada amostra no MESMO instante em que ela e gravada no arquivo
 * (examFlowTick), e so quando a gravacao deu certo — assim o resumo e o CSV
 * contam a mesma historia, que e a regra do projeto desde a tela de tendencias.
 * Nao rele o arquivo: um exame de quatro dias a 10 s sao 34.560 amostras, e ler
 * 1,5 MB do cartao para abrir um painel seria segundos de tela parada na placa.
 *
 * O QUE E "DIA". A data LOCAL (appLocalTimeFromEpoch) de inicio + t_s. Com o
 * relogio sem hora valida o exame nao tem data: os dias viram "Dia 1", "Dia 2",
 * contados em blocos de 24 h desde o inicio. Nunca se inventa data.
 *
 * O QUE NAO E. Nao sobrevive a um reinicio, e nao le exame antigo: e o exame
 * que esta gravando, ou o ultimo que terminou nesta sessao.
 */

#ifndef APPLICATION_APP_EXAMDAILY_H_
#define APPLICATION_APP_EXAMDAILY_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "examStore.h"

/** Um mes de exame continuo. Passando disso, os dias seguintes se somam no
 *  ultimo e examDailyOverflow() diz que isso aconteceu. */
#define EXAM_DAILY_MAX 31

typedef struct
{
    uint16_t year;       /**< 0 quando o exame nao tem data (relogio sem hora). */
    uint8_t  month;      /**< 1..12 */
    uint8_t  mday;       /**< 1..31 */
    uint16_t dayNumber;  /**< 1 = o dia em que o exame comecou. */
    uint32_t samples;    /**< Todas as amostras gravadas no dia. */
    uint32_t valid;      /**< As sem motivo de invalidez. */
    uint32_t steady;     /**< Validas E em estado estacionario. */
    uint32_t markers;    /**< Marcadores de evento do dia. */
    /** Soma do REE das VALIDAS, em double: um dia a 10 s sao 8.640 amostras
     *  de ~2.000 kcal/d, e a soma (~17 milhoes) ja passa dos 24 bits de
     *  mantissa do float — a media perderia a casa das unidades. */
    double   sumREE;
} examDay_t;

/** Comeca um exame novo. startEpoch 0 = sem data. */
void examDailyReset(uint32_t startEpoch, uint32_t intervalMs);

/** Guarda o resumo do exame encerrado e o devolve: o "Repetir" que o MAG
 *  recusou ja o tinha zerado (01/12/2026). */
void examDailyGuarda(void);
void examDailyDevolve(void);

/** Soma uma amostra JA GRAVADA. Fora de ordem no tempo nao e esperado. */
void examDailyAdd(const examSample_t * s);

/** Quantos dias ha, e o i-esimo (0 = o mais antigo). NULL fora da faixa. */
uint16_t          examDailyCount(void);
const examDay_t * examDailyDay(uint16_t i);

/** Media do REE das amostras validas do dia. false quando nao ha nenhuma —
 *  e a tela escreve "--", porque media de zero amostras nao e zero. */
bool examDailyMeanREE(const examDay_t * d, float * out);

/** Tempo coberto pelas amostras do dia, em segundos. */
uint32_t examDailyCoveredSec(const examDay_t * d);

/** Intervalo de amostra do exame acumulado, em ms. */
uint32_t examDailyIntervalMs(void);

/** true se o exame passou de EXAM_DAILY_MAX dias. */
bool examDailyOverflow(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_EXAMDAILY_H_ */
