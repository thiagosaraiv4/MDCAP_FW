/**
 * @file examResults.c
 * @brief Media de intervalo e melhores N minutos (ver examResults.h).
 */

#include "app.h"
#include "examResults.h"
#include "calibration.h"   /* calFactorsIsMeasurable: o predicado de nao-finito do projeto */

#include <math.h>

static uint32_t      curId;
static uint32_t      nSamples;
static uint32_t      intervalSec;
static uint32_t      winStart;
static uint32_t      winEnd;
static examAverage_t avg;
static bool          avgValid;

/* ---------------------------------------------------------------------------
 * Leitura
 * ------------------------------------------------------------------------- */

/* ----- cache de um bloco de amostras -----
 *
 * `examStoreReadSample` abre o arquivo UMA VEZ POR AMOSTRA, e ainda le o
 * cabecalho junto para saber a versao do formato: sao duas aberturas por
 * amostra. Medido em 19/08/2026: 3,2 s para varrer 3000 amostras, ou ~1,08 ms
 * cada. Um exame de quatro dias tem 34.560 — 37 segundos so para abrir a tela
 * de resultado, e ela abre com o exame inteiro selecionado quando o exame e
 * continuo. A funcao travava justamente o caso para o qual foi feita.
 *
 * Pior ainda em examResultsBestWindow, que e O(n x janela): com 34.560 amostras
 * e janela de 30, um milhao de leituras — dezoito minutos.
 *
 * O cache resolve os dois de uma vez porque TODO acesso passa por aqui, e todos
 * os varredores andam para a frente: a busca da melhor janela avanca de uma
 * amostra por vez sobre janelas que se sobrepoem quase inteiras, entao a taxa de
 * acerto e altissima. Um bloco de 64 troca 64 aberturas por uma.
 */
#define CACHE_N 64
static examSample_t cacheBuf[CACHE_N];
static uint32_t     cacheFirst;
static uint32_t     cacheCount;   /**< 0 = vazio */
static uint32_t     cacheId;

static void cacheDrop(void)
{
    cacheCount = 0;
    cacheId    = 0;
}

static bool sampleAt(uint32_t i, examSample_t * s)
{
    if(cacheId == curId && cacheCount > 0u &&
       i >= cacheFirst && i < cacheFirst + cacheCount) {
        *s = cacheBuf[i - cacheFirst];
        return true;
    }

    /* Recarrega COMECANDO em `i` e nao centrado nele: quem varre exame anda
     * para a frente, e um bloco centrado jogaria metade fora antes de usar. */
    uint32_t got = examStoreReadSamples(curId, i, CACHE_N, cacheBuf);
    if(got == 0u) {
        cacheDrop();
        /* Ultimo recurso: pode ser leitura de uma amostra que o bloco nao
         * alcanca. Melhor devolver o dado devagar que nao devolver. */
        return examStoreReadSample(curId, i, s);
    }

    cacheId    = curId;
    cacheFirst = i;
    cacheCount = got;
    *s = cacheBuf[0];
    return true;
}

bool examResultsLoad(uint32_t id)
{
    examHeader_t h;
    if(!examStoreReadHeader(id, &h) || h.sampleCount == 0) {
        curId = 0;
        nSamples = 0;
        winStart = 0;      /* a janela do exame de antes nao e deste (AUD-CORE-APP-007) */
        winEnd   = 0;
        avgValid = false;
        return false;
    }

    /* O cache guarda amostras de um exame; trocar de exame sem esvazia-lo
     * serviria o dado do anterior enquanto o indice coincidisse. */
    cacheDrop();

    curId       = id;
    nSamples    = h.sampleCount;
    /* Intervalo vem do cabecalho e nao de uma constante: exames gravados com
     * outro ajuste de amostragem continuam legiveis, e a janela de 5 min tem de
     * valer 5 min neles tambem. */
    intervalSec = h.sampleIntervalMs / 1000u;
    if(intervalSec == 0) intervalSec = 10u;

    winStart = 0;
    winEnd   = nSamples - 1;
    avgValid = false;
    return true;
}

uint32_t examResultsId(void)          { return curId; }
uint32_t examResultsSampleCount(void) { return nSamples; }
uint32_t examResultsWindowStart(void) { return winStart; }
uint32_t examResultsWindowEnd(void)   { return winEnd; }
uint32_t examResultsIntervalSec(void) { return intervalSec; }

uint32_t examResultsSampleSec(uint32_t i)
{
    /* O instante GRAVADO (R16-21): ver o header. */
    examSample_t s;
    if(i < nSamples && sampleAt(i, &s)) return s.t_s;
    return i * intervalSec;
}

bool examResultsSampleREE(uint32_t i, float * out)
{
    examSample_t s;
    if(!out || !sampleAt(i, &s)) return false;
    /* Valor relido do disco que nao e medida (R16-28): a curva tem um buraco
     * ali, em vez de um (int32_t) de NaN. */
    if(!examSampleMeasurable(&s)) return false;
    *out = s.REE;
    return true;
}

/* ---------------------------------------------------------------------------
 * Media
 * ------------------------------------------------------------------------- */

/** Media e CV de um intervalo, numa passada so pelo arquivo. */
static void computeRange(uint32_t a, uint32_t b, examAverage_t * out)
{
    examSample_t s;
    double sVO2 = 0, sVCO2 = 0, sREE = 0;
    double qVO2 = 0, qVCO2 = 0;
    uint32_t n = 0, susp = 0;

    /* AMOSTRA INVALIDA NAO ENTRA NA MEDIA — mudou em 18/08/2026.
     *
     * Antes ela era contada em `susp` e somada assim mesmo. Num exame de
     * bancada isso passava: o trecho ruim era curto e o operador escolhia a
     * janela olhando a curva. Numa internacao de dias nao passa — uma aspiracao
     * de vinte minutos, uma desconexao para transporte, um periodo de FiO2 alta
     * entram no total de 24 h e o puxam, e o numero vira prescricao.
     *
     * O que se descarta continua sendo CONTADO e vai para o CSV: media sobre
     * menos amostras que o operador escolheu, sem dizer quantas sairam, seria
     * trocar um erro visivel por um invisivel. */
    for(uint32_t i = a; i <= b && i < nSamples; i++) {
        if(!sampleAt(i, &s)) continue;

        if(s.flags & EXAM_FLAG_SUSPECT) { susp++; continue; }

        /* Amostra relida do disco com valor que nao e medida (R16-28, revisao
         * de 16/10/2026): conta como suspeita, em vez de levar NaN ou infinito
         * para a media. A entrada ja recusa o nao-finito do sensor (R16-01);
         * o disco e outra porta. */
        if(!examSampleMeasurable(&s)) { susp++; continue; }

        sVO2  += s.VO2;   qVO2  += (double)s.VO2  * s.VO2;
        sVCO2 += s.VCO2;  qVCO2 += (double)s.VCO2 * s.VCO2;
        sREE  += s.REE;
        n++;
    }

    out->samples = n;
    out->suspect = susp;
    if(n == 0) {
        out->VO2 = out->VCO2 = out->RQ = out->REE = 0.0f;
        out->cvVO2 = out->cvVCO2 = EXAM_CV_NO_DATA;
        return;
    }

    double mVO2  = sVO2  / n;
    double mVCO2 = sVCO2 / n;

    out->VO2  = (float)mVO2;
    out->VCO2 = (float)mVCO2;
    out->REE  = (float)(sREE / n);
    out->RQ   = (mVO2 > 0.0) ? (float)(mVCO2 / mVO2) : 0.0f;

    /* CV em porcento. Com uma amostra so nao ha dispersao a medir: devolve o
     * sentinela de "sem dado" em vez de dividir por zero e produzir NaN. Ate
     * 08/10/2026 devolvia 0, e a tela de resultado escrevia "CV 0,0 % estavel"
     * em verde sobre um trecho sem dado nenhum (R-5). */
    if(n < 2) {
        out->cvVO2 = out->cvVCO2 = EXAM_CV_NO_DATA;
        return;
    }

    double vVO2  = (qVO2  - n * mVO2  * mVO2)  / (n - 1);
    double vVCO2 = (qVCO2 - n * mVCO2 * mVCO2) / (n - 1);
    if(vVO2  < 0.0) vVO2  = 0.0;   /* erro de arredondamento perto de zero */
    if(vVCO2 < 0.0) vVCO2 = 0.0;

    out->cvVO2  = (mVO2  > 0.0) ? (float)(100.0 * sqrt(vVO2)  / mVO2)  : EXAM_CV_NO_DATA;
    out->cvVCO2 = (mVCO2 > 0.0) ? (float)(100.0 * sqrt(vVCO2) / mVCO2) : EXAM_CV_NO_DATA;
}

void examResultsSetWindow(uint32_t start, uint32_t end)
{
    if(nSamples == 0) return;

    if(start >= nSamples) start = nSamples - 1;
    if(end   >= nSamples) end   = nSamples - 1;
    /* Limites invertidos viram um ponto so, em vez de intervalo vazio: a tela
     * chama isto de botoes de mais e menos, e nao pode chegar a um estado sem
     * media nenhuma. */
    if(start > end) start = end;

    winStart = start;
    winEnd   = end;
    avgValid = false;
}

const examAverage_t * examResultsAverage(void)
{
    if(!avgValid) {
        computeRange(winStart, winEnd, &avg);
        avgValid = true;
    }
    return &avg;
}

/* ---------------------------------------------------------------------------
 * Melhores N minutos
 * ------------------------------------------------------------------------- */

bool examResultsExportCsv(uint32_t id, const char * destPath)
{
    /* Guarda o que estava carregado para devolver no fim: exportar da lista nao
     * pode trocar por baixo o exame que a tela de resultado esta mostrando. */
    uint32_t antesId    = curId;
    uint32_t antesStart = winStart;
    uint32_t antesEnd   = winEnd;

    bool proprio = (curId == id && nSamples > 0);
    if(!proprio) {
        if(!examResultsLoad(id)) {
            /* A exportacao que falha ao abrir o exame pedido nao leva junto o
             * que a tela mostrava (R16-36, revisao de 16/10/2026): o
             * examResultsLoad ja o tinha descarregado. */
            if(antesId != 0 && examResultsLoad(antesId))
                examResultsSetWindow(antesStart, antesEnd);
            return false;
        }
        /* Exame que nao esta aberto na tela sai com a janela com que a tela o
         * abriria, pela MESMA funcao (R16-04, 16/10/2026). O comentario dizia
         * isso desde sempre, mas a regra era outra: aqui os melhores minutos,
         * qualquer que fosse o tipo, e la o exame inteiro no continuo. O CSV
         * de um exame de 24 h mudava conforme ele tivesse sido aberto antes. */
        examResultsDefaultWindow();
    }

    const examAverage_t * m = examResultsAverage();
    examCsvSummary_t sum;
    /* Os instantes gravados, e nao indice vezes intervalo (R16-21). */
    sum.startSec = examResultsSampleSec(winStart);
    sum.endSec   = examResultsSampleSec(winEnd);
    sum.samples  = m->samples;
    sum.suspect  = m->suspect;
    sum.REE      = m->REE;
    sum.RQ       = m->RQ;
    sum.VO2      = m->VO2;
    sum.VCO2     = m->VCO2;
    sum.cvVO2    = m->cvVO2;
    sum.cvVCO2   = m->cvVCO2;

    bool ok = examStoreExportCsv(id, destPath, &sum);

    if(!proprio && antesId != 0 && examResultsLoad(antesId))
        examResultsSetWindow(antesStart, antesEnd);

    return ok;
}

uint32_t examResultsWindowMinutes(void)
{
    uint32_t m = hmbl.settings.general.averageIntervalMin;
    /* As opcoes do dropdown. Valor fora delas so chega aqui por modelo nao
     * inicializado; 5 e o padrao de fabrica e o que o aparelho fazia antes. */
    if(m != 1u && m != 5u && m != 10u) m = 5u;
    return m;
}

bool examResultsBestWindow(uint32_t minutes)
{
    return examResultsFindBestWindow(minutes) == EXAM_BEST_OK;
}

void examResultsDefaultWindow(void)
{
    if(nSamples == 0) return;

    /* CONTINUO abre com o exame inteiro; PONTUAL procura o melhor trecho.
     *
     * "Melhores 5 minutos" responde a pergunta de uma medida pontual: qual o
     * trecho estavel que representa o metabolismo. Num exame de quatro dias a
     * pergunta e outra -- o que aconteceu ao longo deles --, e a busca ainda
     * varreria 34.560 amostras para devolver cinco minutos que nao resumem
     * nada.
     *
     * O tipo vem do CABECALHO do exame e nao do ajuste corrente: quem abre um
     * exame de ontem tem de ver o que ele era, nao o que o aparelho esta
     * configurado para fazer agora. Sem trecho dos minutos pedidos (exame
     * curto, ou sem amostra valida), fica o exame inteiro, que e o unico que
     * existe. A regra morava na tela de resultado ate 16/10/2026 (R16-04). */
    examHeader_t hh;
    const bool continuo = examStoreReadHeader(curId, &hh) &&
                          hh.examType == (uint16_t)EXAM_CONTINUOUS;

    if(continuo || !examResultsBestWindow(examResultsWindowMinutes()))
        examResultsSetWindow(0, nSamples - 1);
}

examBestResult_t examResultsFindBestWindow(uint32_t minutes)
{
    if(nSamples == 0 || intervalSec == 0) return EXAM_BEST_TOO_SHORT;

    uint32_t need = (minutes * 60u) / intervalSec;
    if(need == 0) need = 1;
    /* Exame mais curto que a janela pedida: nao ha "melhores 5 minutos" nele.
     * Devolver um trecho menor chamando-o de 5 minutos seria mentir no laudo. */
    if(need > nSamples) return EXAM_BEST_TOO_SHORT;

    uint32_t bestA = 0;
    double   bestScore = -1.0;

    /* Varredura simples, sem janela deslizante incremental.
     *
     * Um exame de uma hora a 10 s tem 360 amostras; com janela de 30, sao 331
     * posicoes vezes 30 leituras = ~10 mil leituras de 44 bytes. No PC e
     * instantaneo e no MCU sao alguns milissegundos de flash — nao vale a
     * complexidade de somas incrementais, que precisariam de cuidado extra com
     * precisao ao subtrair termos quadraticos. */
    for(uint32_t a = 0; a + need <= nSamples; a++) {
        examAverage_t t;
        computeRange(a, a + need - 1, &t);
        if(t.samples == 0) continue;

        /* Menor soma dos dois CVs vence. Amostra marcada como suspeita pesa
         * contra: sinal comprometido nao entra num laudo so porque estava
         * estavelmente errado. */
        /* "Sem dado" conta como zero AQUI, como sempre contou: a busca nao
         * muda com o R-5. Trecho sem dado e trecho de amostras suspeitas, e o
         * peso delas, logo abaixo, e que o tira da disputa. */
        double score = (double)(t.cvVO2  > 0.0f ? t.cvVO2  : 0.0f)
                     + (double)(t.cvVCO2 > 0.0f ? t.cvVCO2 : 0.0f)
                     + 10.0 * (double)t.suspect;

        if(bestScore < 0.0 || score < bestScore) {
            bestScore = score;
            bestA     = a;
        }
    }

    /* Nenhuma posicao com amostra valida: o exame nao e curto, e todo trecho
     * dele esta suspeito. Ate 16/10/2026 isto saia igual ao exame curto, e a
     * tela dizia "Exame curto demais" sobre um exame de horas (R16-12). */
    if(bestScore < 0.0) return EXAM_BEST_NO_VALID;

    examResultsSetWindow(bestA, bestA + need - 1);
    return EXAM_BEST_OK;
}
