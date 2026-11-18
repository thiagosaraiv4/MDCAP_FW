/**
 * @file examResults.c
 * @brief Media de intervalo e melhores N minutos (ver examResults.h).
 */

#include "app.h"
#include "examResults.h"
#include "calibration.h"   /* calFactorsIsMeasurable: o predicado de nao-finito do projeto */
#include "perf_measure.h"  /* a duracao da busca, para a bancada 2 */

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
        /* A que nao foi lida conta como descartada (auditoria de 16/11/2026):
         * fora da media e fora da contagem, o laudo dizia "0 descartadas"
         * sobre um trecho com buraco de leitura. */
        if(!sampleAt(i, &s)) { susp++; continue; }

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

static examBestResult_t bestScan(uint32_t minutes, bool lento, double * notas,
                                 uint32_t nNotas, uint32_t * outStart);

examBestResult_t examResultsFindBestWindow(uint32_t minutes)
{
    /* A busca roda no toque, na tarefa da interface: o tempo dela e tempo de
     * tela parada. Medido para a bancada 2 (g_perf.best_us). */
    const uint32_t perfInicio = perf_start();
    const examBestResult_t r = bestScan(minutes, false, NULL, 0u, NULL);
    perf_note(&g_perf.best_us, &g_perf.best_max_us, perf_stop_us(perfInicio));
    return r;
}

/* ----- a busca rapida (bancada 2, 11/11/2026) -----
 *
 * A busca roda no toque: ao abrir o resultado de um exame pontual e no botao
 * dos melhores minutos. Do jeito lento ela e O(n x janela): cada posicao rele
 * as `need` amostras, copia 44 bytes de cada uma, pergunta de novo se ela e
 * medida e refaz as conversoes para double -- e o Cortex-M33 so tem ponto
 * flutuante de precisao simples, entao cada conta em double e uma chamada de
 * biblioteca. O comentario que morava aqui dizia "no MCU sao alguns
 * milissegundos"; a bancada de 10/11 mediu 246 ms de laco parado ao abrir
 * exame, com a tela e a aquisicao esperando (AUD-020).
 *
 * O que muda: cada amostra e lida e convertida UMA vez, e os termos dela
 * (VO2, VO2 ao quadrado, VCO2, VCO2 ao quadrado, ja em double, e se entra na
 * soma) ficam num anel do tamanho da janela. A nota de cada posicao soma os
 * termos do anel NA MESMA ORDEM em que o computeRange() soma as amostras, e
 * termina com a mesma conta: o resultado e identico bit a bit, e a bateria
 * confere isso posicao por posicao ("melhores minutos: ...").
 *
 * NAO e soma deslizante (tirar o termo que sai, por o que entra): ela seria
 * mais rapida ainda, mas arredonda diferente, e num empate poderia escolher
 * outro trecho para o laudo. Mudar o trecho escolhido e decisao clinica; isto
 * aqui so deixa de refazer trabalho.
 *
 * O anel cobre 10 min a 1 s por amostra, a maior janela que os ajustes
 * permitem. Janela maior que ele cai no jeito lento, que continua valendo.
 */
#define BEST_RING 600u

typedef struct {
    double  v, qv;      /**< VO2 e VO2 ao quadrado */
    double  c, qc;      /**< VCO2 e VCO2 ao quadrado */
    uint8_t st;         /**< BEST_SOMA, BEST_SUSPEITA ou BEST_ILEGIVEL */
} bestTerm_t;

enum { BEST_SOMA = 0, BEST_SUSPEITA = 1, BEST_ILEGIVEL = 2 };

static bestTerm_t bestRing[BEST_RING];

/* Os termos da amostra i, com os mesmos destinos que o computeRange() da a
 * ela: nao leu, suspeita ou nao-medida (as tres contam como suspeita, fora da
 * soma -- a ilegivel desde a auditoria de 16/11/2026), ou entra na soma.
 * BEST_ILEGIVEL fica separado de BEST_SUSPEITA so para quem depurar ver o
 * motivo; o peso e o mesmo. */
static void bestTermOf(uint32_t i, bestTerm_t * t)
{
    examSample_t s;
    if(!sampleAt(i, &s)) { t->st = BEST_ILEGIVEL; return; }
    if((s.flags & EXAM_FLAG_SUSPECT) || !examSampleMeasurable(&s)) { t->st = BEST_SUSPEITA; return; }

    t->st = BEST_SOMA;
    t->v  = s.VO2;
    t->qv = (double)s.VO2 * s.VO2;
    t->c  = s.VCO2;
    t->qc = (double)s.VCO2 * s.VCO2;
}

/* A nota da janela que comeca na casa `first` do anel. TEM DE SER A MESMA CONTA
 * do computeRange() seguida da nota do laco de bestScan(): mesmas somas, na
 * mesma ordem, mesmas expressoes. Quem mexer la mexe aqui; a bateria acusa a
 * diferenca no ultimo bit.
 * @return false se a janela nao tem amostra que entre na soma. */
static bool bestWindowScore(uint32_t first, uint32_t need, double * score)
{
    double sVO2 = 0, sVCO2 = 0;
    double qVO2 = 0, qVCO2 = 0;
    uint32_t n = 0, susp = 0;

    uint32_t idx = first;
    for(uint32_t k = 0; k < need; k++) {
        const bestTerm_t * t = &bestRing[idx];
        if(++idx == need) idx = 0;

        /* Ilegivel pesa como suspeita, igual ao computeRange(). */
        if(t->st == BEST_ILEGIVEL) { susp++; continue; }
        if(t->st == BEST_SUSPEITA) { susp++; continue; }

        sVO2  += t->v;   qVO2  += t->qv;
        sVCO2 += t->c;   qVCO2 += t->qc;
        n++;
    }
    if(n == 0) return false;

    float cvVO2 = EXAM_CV_NO_DATA, cvVCO2 = EXAM_CV_NO_DATA;
    if(n >= 2) {
        double mVO2  = sVO2  / n;
        double mVCO2 = sVCO2 / n;
        double vVO2  = (qVO2  - n * mVO2  * mVO2)  / (n - 1);
        double vVCO2 = (qVCO2 - n * mVCO2 * mVCO2) / (n - 1);
        if(vVO2  < 0.0) vVO2  = 0.0;
        if(vVCO2 < 0.0) vVCO2 = 0.0;

        cvVO2  = (mVO2  > 0.0) ? (float)(100.0 * sqrt(vVO2)  / mVO2)  : EXAM_CV_NO_DATA;
        cvVCO2 = (mVCO2 > 0.0) ? (float)(100.0 * sqrt(vVCO2) / mVCO2) : EXAM_CV_NO_DATA;
    }

    *score = (double)(cvVO2  > 0.0f ? cvVO2  : 0.0f)
           + (double)(cvVCO2 > 0.0f ? cvVCO2 : 0.0f)
           + 10.0 * (double)susp;
    return true;
}

/**
 * A busca. `lento` forca o jeito antigo; `notas`, se dado, recebe a nota de
 * cada posicao (-1 onde nao ha amostra valida); `outStart`, se dado, recebe a
 * posicao escolhida e a janela NAO e mexida.
 */
static examBestResult_t bestScan(uint32_t minutes, bool lento, double * notas,
                                 uint32_t nNotas, uint32_t * outStart)
{
    if(nSamples == 0 || intervalSec == 0) return EXAM_BEST_TOO_SHORT;

    uint32_t need = (minutes * 60u) / intervalSec;
    /* NO MINIMO DUAS AMOSTRAS (auditoria de 16/11/2026). A 60 s por amostra,
     * "1 min" dava need = 1: com uma amostra nao ha CV, o "sem dado" conta
     * zero na nota, toda posicao empatava em zero e vencia a primeira, que e
     * a amostra de t = 0, gravada no toque em "Iniciar". O laudo saia com o
     * REE de um instante, o do comeco, chamado de melhor minuto. Com duas, a
     * busca compara de verdade: duas leituras a um minuto uma da outra, como
     * ja era a 30 s por amostra. */
    if(need < 2u) need = 2u;
    /* Exame mais curto que a janela pedida: nao ha "melhores 5 minutos" nele.
     * Devolver um trecho menor chamando-o de 5 minutos seria mentir no laudo. */
    if(need > nSamples) return EXAM_BEST_TOO_SHORT;

    uint32_t bestA = 0;
    double   bestScore = -1.0;

    /* DOIS JEITOS DE DAR NOTA A UMA POSICAO, e um laco so para escolher.
     *
     * O lento e o de sempre: computeRange() na janela, que rele e resoma as
     * `need` amostras a cada posicao. O rapido soma os termos guardados no
     * anel (ver bestTerm_t, acima). A escolha -- menor nota, a primeira no
     * empate -- e uma so, aqui embaixo, para os dois nao poderem divergir
     * nela. O lento fica para a janela que nao cabe no anel e como referencia
     * da bateria, que compara as duas notas posicao a posicao. */
    const bool rapido = !lento && need <= BEST_RING;
    if(rapido)
        for(uint32_t i = 0; i < need; i++) bestTermOf(i, &bestRing[i]);

    for(uint32_t a = 0; a + need <= nSamples; a++) {
        double score = 0.0;
        bool   tem;

        if(rapido) {
            /* Sai a amostra a-1 e entra a a+need-1, na MESMA casa do anel: a
             * amostra j mora em j % need. */
            if(a > 0u) bestTermOf(a + need - 1u, &bestRing[(a - 1u) % need]);
            tem = bestWindowScore(a % need, need, &score);
        }
        else {
            examAverage_t t;
            computeRange(a, a + need - 1, &t);
            tem = (t.samples != 0);
            /* Menor soma dos dois CVs vence. Amostra marcada como suspeita pesa
             * contra: sinal comprometido nao entra num laudo so porque estava
             * estavelmente errado. */
            /* "Sem dado" conta como zero AQUI, como sempre contou: a busca nao
             * muda com o R-5. Trecho sem dado e trecho de amostras suspeitas, e o
             * peso delas, logo abaixo, e que o tira da disputa. */
            if(tem) score = (double)(t.cvVO2  > 0.0f ? t.cvVO2  : 0.0f)
                          + (double)(t.cvVCO2 > 0.0f ? t.cvVCO2 : 0.0f)
                          + 10.0 * (double)t.suspect;
        }

        if(notas != NULL && a < nNotas) notas[a] = tem ? score : -1.0;
        if(!tem) continue;

        if(bestScore < 0.0 || score < bestScore) {
            bestScore = score;
            bestA     = a;
        }
    }

    /* Nenhuma posicao com amostra valida: o exame nao e curto, e todo trecho
     * dele esta suspeito. Ate 16/10/2026 isto saia igual ao exame curto, e a
     * tela dizia "Exame curto demais" sobre um exame de horas (R16-12). */
    if(bestScore < 0.0) return EXAM_BEST_NO_VALID;

    if(outStart != NULL) *outStart = bestA;
    else                 examResultsSetWindow(bestA, bestA + need - 1);
    return EXAM_BEST_OK;
}

examBestResult_t examResultsBestScanForTest(uint32_t minutes, bool lento, double * notas,
                                            uint32_t nNotas, uint32_t * outStart)
{
    uint32_t descarta = 0;
    return bestScan(minutes, lento, notas, nNotas, outStart ? outStart : &descarta);
}
