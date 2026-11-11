/**
 * @file examResults.h
 * @brief Media de um intervalo do exame, e a busca dos melhores 5 minutos.
 *
 * O REE que vai para a prescricao NAO e o valor do instante em que o operador
 * apertou "Finalizar". Calorimetria indireta mede um paciente que se mexe,
 * tosse, e e aspirado; o numero util e a MEDIA de um trecho estavel.
 *
 * O equipamento de referencia (COSMED Q-NRG) resolve isso na tela de resultado:
 * o operador ajusta inicio e fim do intervalo de media, ou pede "Best 5
 * minutes" e o aparelho acha o trecho mais estavel sozinho.
 *
 * Ate aqui o M1 ia da monitoracao direto para a lista de exames, e o REE
 * exibido era o instantaneo do fim. Um paciente que tossiu no ultimo minuto
 * levava a tosse para o laudo.
 *
 * CRITERIO DE ESTABILIDADE
 * ------------------------
 * O mesmo ja usado na tela de monitoracao: coeficiente de variacao de VO2 e
 * VCO2. A janela mais estavel e a que minimiza a SOMA dos dois CVs. Nao e o
 * unico criterio publicado — ha quem use so VCO2, ou inclua o RQ — mas e o que
 * o resto do aparelho ja aplica, e ter dois criterios de estabilidade no mesmo
 * equipamento seria pior que ter um discutivel.
 */

#ifndef APPLICATION_APP_EXAMRESULTS_H_
#define APPLICATION_APP_EXAMRESULTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "examStore.h"

/** CV que o trecho nao sustenta: sem amostra valida, com uma so, ou com media
 *  zero. Negativo porque nenhum CV de verdade e; zero diria "estavel" (R-5). */
#define EXAM_CV_NO_DATA (-1.0f)

/** Media de um intervalo. Zeros quando o intervalo esta vazio. */
typedef struct {
    float    VO2;      /**< mL/min */
    float    VCO2;     /**< mL/min */
    float    RQ;
    float    REE;      /**< kcal/dia */
    float    cvVO2;    /**< coeficiente de variacao, %; EXAM_CV_NO_DATA sem dado */
    float    cvVCO2;   /**< %       */
    /** Quantas amostras VALIDAS entraram na media.
     *
     *  Desde 18/08/2026 isto e menor que o tamanho da janela quando ha trecho
     *  invalido: as descartadas estao em `suspect`. Janela de 30 com 6
     *  descartadas da samples=24 e suspect=6, e a soma e que fecha a janela. */
    uint32_t samples;
    /** Quantas foram DESCARTADAS por terem motivo de invalidez. */
    uint32_t suspect;
} examAverage_t;

/** Carrega um exame para analise. @return false se nao der para ler. */
bool examResultsLoad(uint32_t id);

/** Id carregado, 0 se nenhum. */
uint32_t examResultsId(void);

uint32_t examResultsSampleCount(void);

/** Intervalo de amostras da janela corrente, inclusivo. */
uint32_t examResultsWindowStart(void);
uint32_t examResultsWindowEnd(void);

/** Ajusta a janela. Corrige limites invertidos e fora de faixa em vez de
 *  recusar: a tela chama isto de botao de mais e menos, e recusar calado seria
 *  botao morto. */
void examResultsSetWindow(uint32_t start, uint32_t end);

/** Media da janela corrente. */
const examAverage_t * examResultsAverage(void);

/**
 * Acha o trecho mais estavel de `minutes` minutos e o seleciona.
 *
 * @return false quando o exame e mais curto que a janela pedida — e a tela diz
 *         isso, em vez de devolver um trecho menor fingindo que atendeu —, ou
 *         quando nenhum trecho desse tamanho tem amostra valida.
 */
bool examResultsBestWindow(uint32_t minutes);

/** Por que a busca dos melhores minutos nao achou trecho (R16-12). */
typedef enum {
    EXAM_BEST_OK = 0,      /**< achou, e o trecho esta selecionado */
    EXAM_BEST_TOO_SHORT,   /**< o exame e mais curto que a janela pedida */
    EXAM_BEST_NO_VALID     /**< nenhum trecho desse tamanho tem amostra valida */
} examBestResult_t;

/**
 * A mesma busca, dizendo por que falhou (16/10/2026). "Exame curto demais" so
 * quando e curto: um exame de horas com todas as amostras suspeitas nao e
 * curto, e a tela de resultado dizia que era.
 */
examBestResult_t examResultsFindBestWindow(uint32_t minutes);

/**
 * A janela com que um exame abre e sai no CSV quando ninguem escolheu outra
 * (R16-04, 16/10/2026): o exame inteiro, se for CONTINUO; os melhores N
 * minutos dos Ajustes, se for PONTUAL, ou o exame inteiro quando nao houver
 * trecho desses. O tipo vem do cabecalho do exame carregado.
 *
 * Uma funcao so para a tela de resultado e para a exportacao: eram duas
 * regras, e o CSV de um exame continuo mudava conforme ele tivesse sido
 * aberto antes ou nao.
 */
void examResultsDefaultWindow(void);

/**
 * A busca dos melhores minutos sem mexer na janela, para a bateria comparar o
 * jeito rapido com o de referencia (bancada 2, 11/11/2026).
 *
 * @param lento    true = a conta antiga, janela por janela (a referencia)
 * @param notas    recebe a nota de cada posicao, ou -1 sem amostra valida
 * @param nNotas   quantas cabem em `notas`
 * @param outStart recebe a primeira amostra do trecho escolhido
 */
examBestResult_t examResultsBestScanForTest(uint32_t minutes, bool lento, double * notas,
                                            uint32_t nNotas, uint32_t * outStart);

/**
 * Janela de media escolhida nos Ajustes, em minutos.
 *
 * Fonte unica para as tres chamadas de examResultsBestWindow() e para os
 * rotulos que exibem o numero. Antes de 14/08/2026 as tres passavam 5 fixo e
 * o ajuste "Intervalo de media" (1, 5 ou 10 min) nao chegava a lugar nenhum.
 *
 * NAO e congelada por exame, ao contrario do intervalo de amostra. Aquele e
 * propriedade da GRAVACAO — vai no cabecalho do arquivo e um exame antigo
 * mantem o seu. Este e um recorte de VISUALIZACAO sobre um exame ja gravado:
 * mudar o ajuste e reabrir deve recalcular, e nada precisa ser gravado.
 *
 * @return 1, 5 ou 10. Cai em 5 se o modelo trouxer valor fora das opcoes.
 */
uint32_t examResultsWindowMinutes(void);

/** Intervalo entre amostras do exame carregado, em segundos. */
uint32_t examResultsIntervalSec(void);

/** O instante gravado na amostra `i` do exame carregado, em segundos desde o
 *  inicio (R16-21, revisao de 16/10/2026). O indice vezes o intervalo se
 *  descola dele depois de um atraso do laco, que grava uma amostra so e segue
 *  a cadencia dali (R-4). Sem a amostra, o indice vezes o intervalo. */
uint32_t examResultsSampleSec(uint32_t i);

/**
 * Exporta o exame `id` em CSV, com o bloco do intervalo de media.
 *
 * Qual janela vai no arquivo:
 *  - se `id` e o exame carregado, a janela ESCOLHIDA pelo operador;
 *  - se nao, carrega o exame e usa a janela padrao dele
 *    (examResultsDefaultWindow), a mesma com que a tela o abriria.
 *
 * A distincao nao e detalhe. Exportar da lista de exames um exame diferente do
 * que esta aberto na tela de resultado nao pode carimbar nele a janela do
 * outro — seria um numero errado com cara de escolhido.
 */
bool examResultsExportCsv(uint32_t id, const char * destPath);

/** REE de uma amostra, para a tela desenhar a curva sem reabrir o arquivo. */
bool examResultsSampleREE(uint32_t i, float * out);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_EXAMRESULTS_H_ */
