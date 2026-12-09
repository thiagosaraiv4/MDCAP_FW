/**
 * @file calResults.c
 * @brief Resultado do exame: escolha do intervalo de media.
 *
 * Entra depois de "Salvar / Finalizar teste", antes da lista de exames. Era
 * dali que se ia direto para a listagem, e o REE que o operador levava era o
 * instantaneo do ultimo segundo do exame — um paciente que tossiu no fim
 * levava a tosse para o laudo.
 *
 * A curva mostra o exame inteiro; a serie destacada mostra o trecho escolhido.
 * Sao duas series sobre o mesmo grafico, e nao um sombreado: destaque por
 * segunda serie e escalado e recortado pelo proprio grafico, e continua no
 * lugar se o eixo mudar.
 */

#include "app.h"
#include "calResults.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "examResults.h"
#include "examStore.h"
#include "examList.h"
#include "calCharts.h"
#include "examFlow.h"
#include "predicted.h"
#include "i18n.h"
#include "substrates.h"
#include "nitroPanel.h"

lv_obj_t * wd_calResultsPage;

#define PLOT_POINTS 60
#define PLOT_H      150

static lv_obj_t * lb_title;
static lv_obj_t * lb_back;
static lv_obj_t * lb_best;
static lv_obj_t * bt_best;
static lv_obj_t * lb_window;
static lv_obj_t * lb_quality;
static lv_obj_t * lb_export;
static lv_obj_t * lb_trends;
/* De quem e o exame e quando foi (R16-06, 16/10/2026): o resultado de um exame
 * aberto pela lista nao dizia nem o nome nem a data. */
static lv_obj_t * lb_who;

static lv_obj_t * chart;
static lv_chart_series_t * srAll;
static lv_chart_series_t * srWin;

static lv_obj_t * bt_sMinus, * bt_sPlus, * bt_eMinus, * bt_ePlus;
static lv_obj_t * lb_sCap,  * lb_eCap;

/* Celulas de valor: REE, RQ, VO2, VCO2. */
#define CELL_N 4
static lv_obj_t * cellCap[CELL_N];
static lv_obj_t * cellVal[CELL_N];
static lv_obj_t * lb_reeSub;
/* De onde veio a energia, pela media do intervalo (D-19 e D-20), e o botao
 * que abre o painel do nitrogenio urinario deste exame. */
static lv_obj_t * lb_comp;
static lv_obj_t * lb_nitro;
static lv_obj_t * bt_nitro;
static lv_obj_t * bt_trends;
/* O exame pedido que nao abriu por nao ter amostras (AUD-CORE-APP-007). 0 no
 * caso normal. */
static uint32_t    semAmostrasId;

/* ---------------------------------------------------------------------------
 * Formatacao
 * ------------------------------------------------------------------------- */

static void fmt1(char * buf, size_t n, float v, uint8_t dec)
{
    if(dec == 0) {
        lv_snprintf(buf, n, "%d", (int)(v + 0.5f));
        return;
    }
    int32_t mult = 1;
    for(uint8_t i = 0; i < dec; i++) mult *= 10;
    int32_t scaled = (int32_t)(v * (float)mult + 0.5f);
    lv_snprintf(buf, n, "%d,%0*d", (int)(scaled / mult), (int)dec,
                (int)(scaled % mult));
}

/** mm:ss da amostra `idx`: o instante gravado nela, e nao o indice vezes o
 *  intervalo, que se descola depois de um atraso (R16-21). Passa de 99 min
 *  como minutos, "125:00", como antes. */
static void fmtTime(char * buf, size_t n, uint32_t idx)
{
    uint32_t sec = examResultsSampleSec(idx);
    lv_snprintf(buf, n, "%02u:%02u", (unsigned)(sec / 60), (unsigned)(sec % 60));
}

/* ---------------------------------------------------------------------------
 * Atualizacao
 * ------------------------------------------------------------------------- */

/**
 * Duas linhas verticais nas bordas da janela escolhida.
 *
 * A janela ja tinha destaque: uma segunda serie, em cor de acento, sobre a
 * curva inteira em cinza. Nao bastava. Com 32 amostras e uma janela de 30, um
 * toque no "+" muda um trigesimo do traco — quem aperta nao ve nada acontecer e
 * conclui que o botao esta morto. Reportado por uso em 18/08/2026.
 *
 * Duas linhas resolvem porque elas SALTAM: cada toque as move um passo inteiro
 * do grafico, num contraste que nao depende de comparar dois tons de uma curva
 * fina. E dizem o que o destaque nao dizia — ONDE a janela comeca e termina,
 * mesmo quando ela cobre quase tudo.
 *
 * Nao sao a mesma coisa que as barras verdes do marcador de evento, e por isso
 * usam a cor de acento e nao o verde: aquelas marcam um instante que o operador
 * registrou, estas marcam a selecao que ele esta ajustando agora.
 */
static void windowEdgesEvent(lv_event_t * e)
{
    lv_obj_t * ch = (lv_obj_t *)lv_event_get_target(e);
    lv_layer_t * layer = lv_event_get_layer(e);
    if(!layer) return;

    uint32_t n = examResultsSampleCount();
    if(n == 0) return;
    uint32_t pts = (uint32_t)lv_chart_get_point_count(ch);
    if(pts < 2u) return;

    lv_area_t co;
    lv_obj_get_content_coords(ch, &co);
    int32_t w = lv_area_get_width(&co);
    if(w <= 0) return;

    /* Amostra -> ponto do grafico, a MESMA conta da reamostragem em
     * refreshChart(), so que ao contrario. Duplicar a formula com outro
     * arredondamento poria a linha ao lado do ponto que ela delimita. */
    uint32_t idx[2] = { examResultsWindowStart(), examResultsWindowEnd() };
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.color = COL_ACCENT;
    dsc.width = 2;

    for(int k = 0; k < 2; k++) {
        uint32_t i = idx[k];
        if(i >= n) i = n - 1u;
        uint32_t p = (n <= pts) ? i : (i * (pts - 1u)) / (n - 1u);
        int32_t x = co.x1 + (w * (int32_t)p) / (int32_t)(pts - 1u);

        dsc.p1.x = x;
        dsc.p1.y = co.y1;
        dsc.p2.x = x;
        dsc.p2.y = co.y2;
        lv_draw_line(layer, &dsc);
    }
}

static void trendsEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* A fonte vai junto: sem isto os graficos abririam lendo o exame EM
     * GRAVACAO, e quem veio da lista veria a tendencia de outro paciente. */
    calChartsSetSource(examResultsId());
    loadCalChartsScreen(CAL_CHART_GASES);
}

static void refreshChart(void)
{
    uint32_t n = examResultsSampleCount();
    if(n == 0) {
        /* Sem isto ficava a curva do exame anterior (AUD-CORE-APP-007). */
        lv_chart_set_all_value(chart, srAll, LV_CHART_POINT_NONE);
        lv_chart_set_all_value(chart, srWin, LV_CHART_POINT_NONE);
        lv_chart_refresh(chart);
        return;
    }

    /* O grafico se ajusta ao exame quando ele tem menos amostras que pontos.
     *
     * Com 60 pontos fixos e um exame de 40 amostras, o ultimo terco ficava
     * vazio — a captura mostrou a curva parando no meio do quadro, como se o
     * exame tivesse sido interrompido. */
    uint32_t pts = (n < PLOT_POINTS) ? n : PLOT_POINTS;
    if((uint32_t)lv_chart_get_point_count(chart) != pts) {
        lv_chart_set_point_count(chart, pts);
        /* Os ponteiros dos arrays mudam com a contagem: reler depois disto. */
    }

    uint32_t a = examResultsWindowStart();
    uint32_t b = examResultsWindowEnd();

    int32_t * all = lv_chart_get_y_array(chart, srAll);
    int32_t * win = lv_chart_get_y_array(chart, srWin);

    int32_t lo = INT32_MAX, hi = 0;

    for(uint32_t p = 0; p < pts; p++) {
        /* Reamostra o exame inteiro nos pontos do grafico: exame de uma hora
         * tem 360 amostras e a tela nao tem 360 pixels uteis. */
        uint32_t i = (n <= pts) ? p
                   : (pts > 1 ? (p * (n - 1)) / (pts - 1) : 0);

        float ree;
        if(i >= n || !examResultsSampleREE(i, &ree)) {
            all[p] = LV_CHART_POINT_NONE;
            win[p] = LV_CHART_POINT_NONE;
            continue;
        }

        all[p] = (int32_t)ree;
        /* A serie destacada so tem ponto dentro da janela; fora dela e
         * POINT_NONE, e o grafico simplesmente nao desenha. */
        win[p] = (i >= a && i <= b) ? (int32_t)ree : LV_CHART_POINT_NONE;

        if(all[p] < lo) lo = all[p];
        if(all[p] > hi) hi = all[p];
    }

    /* Eixo com 10% de folga dos dois lados: curva encostada na moldura nao
     * deixa ver se ela ainda estava subindo. */
    if(lo == INT32_MAX) { lo = 0; hi = 100; }
    int32_t pad = (hi - lo) / 10;
    if(pad < 50) pad = 50;
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, lo - pad, hi + pad);
    lv_chart_refresh(chart);
}

/**
 * O predito DO EXAME (R16-06, 16/10/2026): peso, altura, sexo e nascimento do
 * cabecalho, e a idade na DATA DO EXAME.
 *
 * Era predictedREE(), que le o paciente cadastrado AGORA (hmbl.patient): o
 * exame de ontem, aberto pela lista, saia com o "% do predito" de quem estiver
 * no leito hoje, e o laudo levava a razao entre o REE de um e o predito de
 * outro. A equacao continua sendo a dos Ajustes. Exame sem data valida nao tem
 * idade conhecida, e as equacoes que a pedem dao "predito indisponivel".
 */
/** O nitrogenio urinario gravado no exame aberto (D-20); 0 = nao informado,
 *  que e tambem o que um exame v1 ou v2 le. */
static uint16_t nitroDoExame(void)
{
    examHeader_t h;
    return examStoreReadHeader(examResultsId(), &h) ? h.urineN_dg : 0u;
}

static float preditoDoExame(void)
{
    examHeader_t h;
    if(!examStoreReadHeader(examResultsId(), &h)) return 0.0f;

    /* A data de nascimento vem de arquivo: copia terminada, como o nome. */
    char dob[EXAM_DOB_LEN];
    lv_memcpy(dob, h.patientDob, sizeof(dob));
    dob[sizeof(dob) - 1] = '\0';

    predictedSubject_t s;
    s.weightKg = h.weightKg;
    s.heightCm = h.heightCm;
    s.gender   = h.gender;
    struct tm quando;
    s.ageYears = appLocalTimeFromEpoch(h.startEpoch, &quando)
               ? predictedSubjectAgeAt(dob, &quando) : 0u;
    return predictedREEFor(&s);
}

/* Nome e inicio do exame, em duas partes: o nome, que pode ser encurtado, e o
 * resto (" · data hora" ou " · sem data"), que nunca e. */
static bool whoParts(uint32_t id, char * nomeOut, size_t nNome, char * resto, size_t nResto)
{
    examHeader_t h;
    if(id == 0u || !examStoreReadHeader(id, &h)) return false;
    /* O nome vem de arquivo: terminar a copia, como o examStore faz com a
     * nota, e nao confiar no terminador gravado. */
    char nome[EXAM_NAME_LEN];
    lv_memcpy(nome, h.patientName, sizeof(nome));
    nome[sizeof(nome) - 1] = '\0';

    lv_snprintf(nomeOut, nNome, "%s", nome[0] ? nome : TXT(STR_UNIDENTIFIED));

    struct tm tmv;
    if(appLocalTimeFromEpoch(h.startEpoch, &tmv)) {
        char hora[16];
        appFormatClock(&tmv, hora, sizeof(hora), false);
        lv_snprintf(resto, nResto, " \xC2\xB7 %02d/%02d/%04d %s",
                    tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900, hora);
    }
    else {
        /* Comecado com o relogio sem hora (D-15): diz que nao tem data, como a
         * lista, em vez de so calar a data. */
        lv_snprintf(resto, nResto, " \xC2\xB7 %s", TXT(STR_NO_DATE));
    }
    return true;
}

bool calResultsWhoFit(uint32_t id, char * out, size_t n, const lv_font_t * font, int32_t width)
{
    char nome[EXAM_NAME_LEN];
    char resto[40];
    if(!whoParts(id, nome, sizeof(nome), resto, sizeof(resto))) return false;
    guiFitTail(out, n, nome, resto, font, width);
    return true;
}

static void refreshWho(void)
{
    char buf[EXAM_NAME_LEN + 40];
    const uint32_t id = examResultsId() != 0u ? examResultsId() : semAmostrasId;
    /* Encurta o nome e deixa a data inteira: com 49 letras o nome empurrava a
     * data para uma segunda linha, escondida atras do grafico (kit, 08/12). */
    lv_label_set_text(lb_who, calResultsWhoFit(id, buf, sizeof(buf), &lv_font_tt_20,
                                               lv_obj_get_width(lb_who)) ? buf : "");
}

static void refreshValues(void)
{
    const examAverage_t * m = examResultsAverage();
    char buf[64], t1[16], t2[16];

    fmtTime(t1, sizeof(t1), examResultsWindowStart());
    fmtTime(t2, sizeof(t2), examResultsWindowEnd());
    lv_snprintf(buf, sizeof(buf), "%s - %s   (%u %s)", t1, t2,
                (unsigned)m->samples, TXT(STR_SAMPLES));
    lv_label_set_text(lb_window, buf);

    /* SEM AMOSTRA VALIDA, "--" (R16-12, 16/10/2026). A media de nada sai zero
     * de computeRange(), e a tela escrevia REE 0, RQ 0,00 e "0% do predito":
     * numeros que parecem medidos. O R-5 ja tinha tirado o zero do CV; faltava
     * o resto. */
    const bool semMedia = (m->samples == 0u);
    if(semMedia) {
        for(uint32_t i = 0; i < CELL_N; i++) lv_label_set_text(cellVal[i], "--");
    }
    else {
    fmt1(buf, sizeof(buf), m->REE,  0); lv_label_set_text(cellVal[0], buf);
    fmt1(buf, sizeof(buf), m->RQ,   2); lv_label_set_text(cellVal[1], buf);
    fmt1(buf, sizeof(buf), m->VO2,  0); lv_label_set_text(cellVal[2], buf);
    fmt1(buf, sizeof(buf), m->VCO2, 0); lv_label_set_text(cellVal[3], buf);
    }

    /* Qualidade do trecho: os dois CVs e quantas amostras vieram marcadas como
     * suspeitas. E o que decide se este intervalo pode virar laudo. */
    /* "--" quando o trecho nao sustenta um CV (R-5): sem amostra valida, com
     * uma so, ou com media zero. Ate 08/10/2026 saia "0,0%", e sem suspeitas
     * ainda vinha "estavel" em verde. */
    const bool semCv = (m->cvVO2 < 0.0f || m->cvVCO2 < 0.0f);
    char num[12], cv1[16], cv2[16];
    if(m->cvVO2 < 0.0f)  lv_snprintf(cv1, sizeof(cv1), "--");
    else { fmt1(num, sizeof(num), m->cvVO2, 1);  lv_snprintf(cv1, sizeof(cv1), "%s%%", num); }
    if(m->cvVCO2 < 0.0f) lv_snprintf(cv2, sizeof(cv2), "--");
    else { fmt1(num, sizeof(num), m->cvVCO2, 1); lv_snprintf(cv2, sizeof(cv2), "%s%%", num); }
    if(m->suspect > 0) {
        lv_snprintf(buf, sizeof(buf), "CV %s / %s   %u %s",
                    cv1, cv2, (unsigned)m->suspect, TXT(STR_SUSPECT_SAMPLES));
        lv_obj_set_style_text_color(lb_quality, COL_ALARM, 0);
    }
    else {
        /* A regra da monitoracao (R16-09, decisao D-11 de 16/10/2026): "estavel"
         * so com pelo menos 5 min de amostras validas e CV ate 10 % nos dois.
         * Ate aqui bastava CV abaixo de 10 % num trecho de qualquer tamanho, e
         * tres amostras de 10 s saiam "estavel" em verde. Trecho mais curto nao
         * se diz estavel nem instavel, e fica na cor neutra. */
        const bool curto = (uint64_t)m->samples * examResultsIntervalSec() < APP_STEADY_MIN_S;
        const bool estavel = !curto && !semCv &&
                             m->cvVO2 <= APP_STEADY_CV_PCT && m->cvVCO2 <= APP_STEADY_CV_PCT;
        lv_snprintf(buf, sizeof(buf), "CV %s / %s   %s", cv1, cv2,
                    TXT(curto ? STR_STEADY_SHORT : estavel ? STR_STEADY_YES : STR_STEADY_NO));
        lv_obj_set_style_text_color(lb_quality,
                                    curto ? COL_TEXT_SEC : estavel ? COL_OK : COL_WARN, 0);
    }
    lv_label_set_text(lb_quality, buf);

    /* Percentual do predito com a equacao escolhida nos ajustes, e com o
     * paciente DO EXAME (ver preditoDoExame). */
    float pred = preditoDoExame();
    /* Percentual absurdo vira "--", como sem media (R16-26, decisao D-18). */
    const int pct = predictedPercent(m->REE, pred);
    /* COM A EQUACAO (decisao 5 do RT, 18/11/2026, AUD-CORE-APP-012): o
     * percentual de uma equacao e outro numero que o de outra, e a escolha
     * e dos ajustes, nao do exame. Levar a equacao ao cabecalho do exame
     * fica para a proxima mudanca de formato do arquivo. */
    const char * eq = predictedShortName(predictedSelected());
    if(pred > 0.0f && (semMedia || pct < 0)) {
        lv_snprintf(buf, sizeof(buf), "--%% %s (%s)", TXT(STR_PRED_PCT_RES), eq);
        lv_label_set_text(lb_reeSub, buf);
    }
    else if(pred > 0.0f) {
        lv_snprintf(buf, sizeof(buf), "%d%% %s (%s)", pct, TXT(STR_PRED_PCT_RES), eq);
        lv_label_set_text(lb_reeSub, buf);
    }
    else {
        lv_label_set_text(lb_reeSub, TXT(STR_PRED_NA));
    }

    /* COMPOSICAO, pela media do intervalo e com o nitrogenio DESTE exame
     * (D-20): a mesma conta dos arcos da monitoracao e do CSV. Sem media,
     * "--" nos tres; sem o nitrogenio, o PROT fica "--" e GORD + CARB somam
     * 100, como na monitoracao. Com o nitrogenio, ele vem no fim da linha:
     * o PROT do laudo tem de dizer de que numero saiu. */
    {
        const uint16_t n = nitroDoExame();
        const substrates_t c = semMedia
            ? substratesCompute(0.0f, 0.0f, 0.0f, 0u)
            : substratesCompute(m->RQ, m->VO2, m->VCO2, n);
        char g[8], k[8], p[8];
        if(c.ok) {
            lv_snprintf(g, sizeof(g), "%d%%", c.fat);
            lv_snprintf(k, sizeof(k), "%d%%", c.cho);
        }
        else {
            lv_snprintf(g, sizeof(g), "--");
            lv_snprintf(k, sizeof(k), "--");
        }
        if(c.ok && c.hasProt) lv_snprintf(p, sizeof(p), "%d%%", c.prot);
        else                  lv_snprintf(p, sizeof(p), "--");
        if(n != 0u) {
            char nb[12];
            nitroFormat(n, nb, sizeof(nb));
            lv_label_set_text_fmt(lb_comp, "%s %s \xC2\xB7 %s %s \xC2\xB7 %s %s \xC2\xB7 N %s %s",
                                  TXT(STR_FAT), g, TXT(STR_CARB), k, TXT(STR_PROT), p,
                                  nb, TXT(STR_UREN_UNIT));
        }
        else {
            lv_label_set_text_fmt(lb_comp, "%s %s \xC2\xB7 %s %s \xC2\xB7 %s %s",
                                  TXT(STR_FAT), g, TXT(STR_CARB), k, TXT(STR_PROT), p);
        }
    }
}

/** Rotulo do botao de melhor janela: "Melhores N min", N vindo dos Ajustes.
 *
 * Fica em funcao propria porque tem DOIS gatilhos: a troca de idioma, como
 * qualquer rotulo, e a entrada na tela — o operador pode ter mudado o ajuste
 * entre um exame e outro. Escrito so na retraducao, ele ficava dizendo 5
 * depois de o ajuste virar 10, que e a mesma mentira que a legenda da
 * tendencia contava antes de passar a ser calculada. */
static void refreshBestLabel(void)
{
    lv_label_set_text_fmt(lb_best, "%s %u %s", TXT(STR_BEST_WINDOW),
                          (unsigned)examResultsWindowMinutes(),
                          TXT(STR_MIN_SHORT));
}

static void refreshStepCaptions(void);

static void refreshAll(void)
{
    refreshBestLabel();
    refreshWho();
    refreshChart();
    refreshValues();
    /* O passo do mais/menos depende do exame carregado: sem isto o rotulo
     * ficaria com o do exame anterior. */
    refreshStepCaptions();
}

/* ---------------------------------------------------------------------------
 * Eventos
 * ------------------------------------------------------------------------- */

/* user_data: 1 inicio-, 2 inicio+, 3 fim-, 4 fim+. Um callback so, pela mesma
 * razao dos botoes de referencia da calibracao: quatro funcoes quase iguais sao
 * quatro lugares para esquecer o mesmo limite. */
/**
 * De quantas amostras anda um toque no mais ou no menos.
 *
 * Era SEMPRE UMA. Num exame de bancada, uma amostra e dez segundos e isso e o
 * ajuste fino que se quer. Numa internacao de quatro dias sao 34.560 amostras:
 * o toque move um trigesimo-milesimo do exame, e atravessa-lo exigiria trinta e
 * quatro mil toques. O botao existia e nao levava a lugar nenhum.
 *
 * O passo passa a ser um TEMPO REDONDO escolhido pelo tamanho do exame — o menor
 * da lista que atravesse o exame em ate ~200 toques. Tempo redondo e nao "1 % do
 * exame" porque o operador raciocina em minutos: mover "cinco minutos" e uma
 * decisao, mover "347 amostras" nao e.
 *
 * Alcance longo continua vindo do toque MANTIDO, que o LVGL repete — o passo
 * grande e para o toque unico deixar de ser inutil, nao para substituir isso.
 */
static uint32_t windowStep(void)
{
    uint32_t ivl = examResultsIntervalSec();
    uint32_t n   = examResultsSampleCount();
    if(ivl == 0u) ivl = 10u;

    /* Segundos por passo, do mais fino para o mais grosso. */
    static const uint32_t escala[] = { 60u, 300u, 900u, 3600u };

    uint32_t passo = 1u;

    if(n > 200u) {
        passo = (n / 200u) ? (n / 200u) : 1u;   /* se nenhuma escala servir */
        for(uint32_t i = 0; i < sizeof(escala) / sizeof(escala[0]); i++) {
            uint32_t p = escala[i] / ivl;
            if(p == 0u) continue;
            if(n / p <= 200u) { passo = p; break; }
        }
    }

    /* O passo sai do EXAME e nao da janela, e isso e deliberado.
     *
     * A primeira versao limitava o passo a um quarto da janela selecionada, para
     * um toque nunca colapsa-la. Parecia melhor e era pior: a janela muda a cada
     * toque, entao o passo mudava junto — apertar menos e depois mais NAO
     * voltava ao lugar. Controle que nao desfaz o proprio efeito e pior que
     * controle grosseiro.
     *
     * Quem impede o colapso e o piso da janela, em windowEvent. */
    return passo;
}

/** Janela nunca menor que isto: duas amostras ainda sao uma media. */
#define WINDOW_MIN_SAMPLES 2u

/**
 * Escreve o passo NO ROTULO dos botoes: "Inicio (1 h)".
 *
 * Sem isso, dois exames de duracoes diferentes tem o mesmo par de botoes andando
 * quantidades diferentes e nada na tela diz qual. O operador descobriria por
 * tentativa — e num exame de dias a tentativa custa oito toques ate perceber que
 * anda de hora em hora.
 *
 * Chamada na retraducao E ao carregar o exame: o passo depende do exame, nao do
 * idioma, e ficar so na retraducao deixaria o rotulo do exame anterior.
 */
static void refreshStepCaptions(void)
{
    uint32_t seg = windowStep() * examResultsIntervalSec();
    char cap[40];
    const char * unidade;
    unsigned qtd;

    if(seg < 60u)        { qtd = (unsigned)seg;          unidade = "s"; }
    else if(seg < 3600u) { qtd = (unsigned)(seg / 60u);  unidade = TXT(STR_MIN_SHORT); }
    else                 { qtd = (unsigned)(seg / 3600u); unidade = "h"; }

    lv_snprintf(cap, sizeof(cap), "%s (%u %s)", TXT(STR_WINDOW_START), qtd, unidade);
    lv_label_set_text(lb_sCap, cap);
    lv_snprintf(cap, sizeof(cap), "%s (%u %s)", TXT(STR_WINDOW_END), qtd, unidade);
    lv_label_set_text(lb_eCap, cap);
}

static void windowEvent(lv_event_t * e)
{
    int code = (int)(intptr_t)lv_event_get_user_data(e);
    uint32_t a = examResultsWindowStart();
    uint32_t b = examResultsWindowEnd();
    uint32_t p = windowStep();

    switch(code) {
    case 1: a = (a > p) ? (a - p) : 0u; break;
    case 2: a += p;                     break;
    case 3: b = (b > p) ? (b - p) : 0u; break;
    case 4: b += p;                     break;
    default: break;
    }

    /* PISO DA JANELA. Com passo de horas e a janela dos "melhores 5 min", um
     * toque no "Inicio +" passaria o inicio do fim e a selecao viraria nada —
     * o operador perderia o trecho que a busca acabou de achar, e a media
     * viraria a de uma amostra so.
     *
     * Encostar aqui e como encostar no fim do exame: o botao para, e o proximo
     * toque no sentido contrario anda de novo. */
    if(a + WINDOW_MIN_SAMPLES > b) {
        if(code == 2)      a = (b >= WINDOW_MIN_SAMPLES) ? b - WINDOW_MIN_SAMPLES : 0u;
        else if(code == 3) b = a + WINDOW_MIN_SAMPLES;
    }

    examResultsSetWindow(a, b);
    refreshAll();
}

static void bestEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* A janela vem dos Ajustes. Exame mais curto que ela nao tem "melhores N
     * minutos", e o rotulo diz COM O NUMERO ESCOLHIDO — em vez de devolver um
     * trecho menor com o nome errado, ou de acusar 5 quando o operador pediu
     * 10. */
    uint32_t win = examResultsWindowMinutes();
    const examBestResult_t r = examResultsFindBestWindow(win);
    if(r != EXAM_BEST_OK) {
        /* Curto e sem trecho valido sao coisas diferentes (R16-12, 16/10/2026):
         * um exame de horas com tudo suspeito ouvia "Exame curto demais". */
        lv_label_set_text_fmt(lb_quality, "%s %u %s",
                              TXT(r == EXAM_BEST_TOO_SHORT ? STR_EXAM_TOO_SHORT
                                                           : STR_NO_VALID_WINDOW),
                              (unsigned)win, TXT(STR_MIN_SHORT));
        lv_obj_set_style_text_color(lb_quality, COL_WARN, 0);
        return;
    }
    refreshAll();
}

static void exportEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    /* A exportacao vive na lista de exames, que e onde ela ja estava testada.
     * Duplica-la aqui seria dois caminhos para o mesmo arquivo. */
    loadExamListScreen();
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(guiCanGoBack()) guiBack();
    else               loadExamListScreen();
}

/* ---------------------------------------------------------------------------
 * Init
 * ------------------------------------------------------------------------- */

/** Grava o nitrogenio digitado no painel no exame aberto (D-20). */
static bool resNitroSave(uint16_t dg)
{
    if(!examFlowSetUrineNOf(examResultsId(), dg)) return false;
    refreshValues();
    return true;
}

static void nitroEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    const uint32_t id = examResultsId();
    if(id == 0u) return;
    nitroPanelOpen(wd_calResultsPage, SCR_H, nitroDoExame(),
                   examStoreHasUrineN(id), resNitroSave);
}

static lv_obj_t * smallButton(lv_coord_t x, lv_coord_t y, const char * txt, int code)
{
    lv_obj_t * b = lv_button_create(wd_calResultsPage);
    lv_obj_set_size(b, TOUCH_MIN, TOUCH_MIN);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_bg_color(b, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(b, COL_BORDER, 0);
    lv_obj_set_style_border_width(b, 1, 0);

    lv_obj_t * l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(l, COL_TEXT, 0);
    lv_obj_center(l);

    lv_obj_add_event_cb(b, windowEvent, LV_EVENT_CLICKED, (void *)(intptr_t)code);
    lv_obj_add_event_cb(b, windowEvent, LV_EVENT_LONG_PRESSED_REPEAT,
                        (void *)(intptr_t)code);
    return b;
}

void calResultsInit(void)
{
    wd_calResultsPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calResultsPage, 800, SCR_H);
    lv_obj_set_pos(wd_calResultsPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calResultsPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calResultsPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calResultsPage, 0, 0);
    lv_obj_set_style_radius(wd_calResultsPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calResultsPage, 0, 0);
    lv_obj_add_flag(wd_calResultsPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 10);

    /* Na mesma linha do titulo, a direita, onde nada mais mora: o titulo mais
     * longo ("Resultado del examen") termina antes de x = 336. Nome longo vira
     * reticencia dentro da faixa, sem invadir o titulo. */
    lb_who = lv_label_create(wd_calResultsPage);
    lv_obj_set_width(lb_who, 440);
    /* Uma linha: com altura automatica o LONG_DOT quebra em vez de cortar. */
    lv_obj_set_height(lb_who, lv_font_get_line_height(&lv_font_tt_20));
    lv_label_set_long_mode(lb_who, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_who, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_who, COL_TEXT_SEC, 0);
    lv_obj_set_style_text_align(lb_who, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(lb_who, LV_ALIGN_TOP_RIGHT, -24, 16);
    lv_label_set_text(lb_who, "");

    /* ----- grafico do exame inteiro ----- */
    chart = lv_chart_create(wd_calResultsPage);
    lv_obj_set_size(chart, 752, PLOT_H);
    lv_obj_set_pos(chart, 24, 48);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, PLOT_POINTS);
    lv_chart_set_update_mode(chart, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_div_line_count(chart, 5, 6);
    lv_obj_set_style_bg_color(chart, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(chart, COL_BORDER, 0);
    lv_obj_set_style_border_width(chart, 1, 0);
    lv_obj_set_style_radius(chart, 6, 0);
    lv_obj_set_style_line_color(chart, COL_BORDER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(chart, 8, 0);
    lv_obj_set_style_line_width(chart, 2, LV_PART_ITEMS);
    lv_obj_set_style_size(chart, 0, 0, LV_PART_INDICATOR);

    srAll = lv_chart_add_series(chart, COL_TEXT_TER, LV_CHART_AXIS_PRIMARY_Y);
    srWin = lv_chart_add_series(chart, COL_ACCENT,   LV_CHART_AXIS_PRIMARY_Y);

    /* DRAW_POST_END: depois das duas series, para a linha nao ficar por baixo
     * da curva justamente onde ela precisa ser vista. */
    lv_obj_add_event_cb(chart, windowEdgesEvent, LV_EVENT_DRAW_POST_END, NULL);

    /* ----- faixa do intervalo ----- */
    lb_sCap = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_sCap, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_sCap, COL_TEXT_TER, 0);
    lv_obj_set_pos(lb_sCap, 24, 208);

    bt_sMinus = smallButton(24,  228, "-", 1);
    bt_sPlus  = smallButton(76,  228, "+", 2);

    lb_eCap = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_eCap, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_eCap, COL_TEXT_TER, 0);
    lv_obj_set_pos(lb_eCap, 140, 208);

    bt_eMinus = smallButton(140, 228, "-", 3);
    bt_ePlus  = smallButton(192, 228, "+", 4);

    bt_best = lv_button_create(wd_calResultsPage);
    lv_obj_set_size(bt_best, 250, TOUCH_MIN);
    lv_obj_set_pos(bt_best, 260, 228);
    lv_obj_set_style_radius(bt_best, 6, 0);
    lv_obj_set_style_bg_color(bt_best, COL_ACCENT, 0);
    lb_best = lv_label_create(bt_best);
    lv_obj_set_style_text_font(lb_best, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_best, COL_ON_ACCENT, 0);
    lv_obj_center(lb_best);
    lv_obj_add_event_cb(bt_best, bestEvent, LV_EVENT_CLICKED, NULL);

    lb_window = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_window, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_window, COL_TEXT, 0);
    lv_obj_set_pos(lb_window, 528, 214);

    lb_quality = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_quality, &lv_font_tt_16, 0);
    lv_obj_set_pos(lb_quality, 528, 244);

    /* ----- celulas de valor ----- */
    static const lv_coord_t cx[CELL_N] = { 24, 214, 404, 594 };
    for(uint32_t i = 0; i < CELL_N; i++) {
        cellCap[i] = lv_label_create(wd_calResultsPage);
        lv_obj_set_style_text_font(cellCap[i], &lv_font_tt_16, 0);
        lv_obj_set_style_text_color(cellCap[i], COL_TEXT_TER, 0);
        lv_obj_set_pos(cellCap[i], cx[i], 290);

        cellVal[i] = lv_label_create(wd_calResultsPage);
        lv_obj_set_style_text_font(cellVal[i], &lv_font_tt_44, 0);
        lv_obj_set_style_text_color(cellVal[i], COL_TEXT, 0);
        lv_obj_set_pos(cellVal[i], cx[i], 310);
    }

    lb_reeSub = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_reeSub, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_reeSub, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_reeSub, 24, 362);

    /* Na mesma linha do "% do predito", embaixo do RQ, VO2 e VCO2: ali nao
     * ha nada, e a composicao fica perto do RQ de que sai. */
    lb_comp = lv_label_create(wd_calResultsPage);
    lv_obj_set_style_text_font(lb_comp, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_comp, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_comp, 214, 362);
    lv_label_set_text(lb_comp, "");

    /* ----- rodape ----- */
    lv_obj_t * bt_back = lv_button_create(wd_calResultsPage);
    /* QUATRO BOTOES desde a D-20 (27/10/2026): 150, 170, 170 e 211 px, com
     * 17 px entre eles, de 24 a 776. Eram tres (160, 200 e 250). */
    lv_obj_set_size(bt_back, 150, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -12);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    lv_obj_t * bt_exp = lv_button_create(wd_calResultsPage);
    lv_obj_set_size(bt_exp, 211, TOUCH_MIN);
    lv_obj_align(bt_exp, LV_ALIGN_BOTTOM_RIGHT, -24, -12);
    lv_obj_set_style_radius(bt_exp, 6, 0);
    lv_obj_set_style_bg_color(bt_exp, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_exp, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_exp, 1, 0);
    lb_export = lv_label_create(bt_exp);
    lv_obj_set_style_text_font(lb_export, &lv_font_tt_20, 0);
    lv_obj_center(lb_export);
    lv_obj_add_event_cb(bt_exp, exportEvent, LV_EVENT_CLICKED, NULL);

    /* Abre as tendencias DESTE exame, arrastaveis.
     *
     * O grafico aqui em cima mostra o exame inteiro reamostrado em 60 pontos:
     * numa internacao de quatro dias, cada ponto vale 576 amostras — da para
     * ver a forma, nao o instante. Quem precisa do instante vai para as
     * tendencias e arrasta ate ele. Sem este botao, o arrasto so existiria
     * durante a gravacao, e rever depois e justamente o uso principal de um
     * exame de dias. */
    lv_obj_t * bt_tr = bt_trends = lv_button_create(wd_calResultsPage);
    lv_obj_set_size(bt_tr, 170, TOUCH_MIN);
    lv_obj_align(bt_tr, LV_ALIGN_BOTTOM_LEFT, 191, -12);
    lv_obj_set_style_radius(bt_tr, 6, 0);
    lv_obj_set_style_bg_color(bt_tr, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_tr, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_tr, 1, 0);
    lb_trends = lv_label_create(bt_tr);
    lv_obj_set_style_text_font(lb_trends, &lv_font_tt_20, 0);
    lv_obj_center(lb_trends);
    lv_obj_add_event_cb(bt_tr, trendsEvent, LV_EVENT_CLICKED, NULL);

    /* O nitrogenio urinario deste exame (D-20): o resultado da urina de 24 h
     * costuma chegar depois do exame, e e aqui que se volta a ele. */
    bt_nitro = lv_button_create(wd_calResultsPage);
    lv_obj_set_size(bt_nitro, 170, TOUCH_MIN);
    lv_obj_align(bt_nitro, LV_ALIGN_BOTTOM_LEFT, 378, -12);
    lv_obj_set_style_radius(bt_nitro, 6, 0);
    lv_obj_set_style_bg_color(bt_nitro, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_nitro, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_nitro, 1, 0);
    lb_nitro = lv_label_create(bt_nitro);
    lv_obj_set_style_text_font(lb_nitro, &lv_font_tt_20, 0);
    lv_obj_center(lb_nitro);
    lv_obj_add_event_cb(bt_nitro, nitroEvent, LV_EVENT_CLICKED, NULL);

    calResultsTranslateWidgets();
}

void calResultsTranslateWidgets(void)
{
    lv_label_set_text(lb_title,  TXT(STR_RESULT_TITLE));
    lv_label_set_text(lb_back,   TXT(STR_BACK));
    refreshBestLabel();
    lv_label_set_text(lb_export, TXT(STR_GO_TO_EXAMS));
    lv_label_set_text(lb_trends, TXT(STR_TRENDS));
    lv_label_set_text(lb_nitro,  TXT(STR_UREN_BTN));
    refreshStepCaptions();

    lv_label_set_text(cellCap[0], TXT(STR_INFO_ENERGY));
    lv_label_set_text(cellCap[1], "RQ");
    lv_label_set_text(cellCap[2], "VO2");
    lv_label_set_text(cellCap[3], "VCO2");

    if(examResultsId() != 0) { refreshWho(); refreshValues(); }
}

void loadCalResultsScreenFor(uint32_t id)
{
    /* O painel aberto e do exame que estava na tela (AUD-CORE-APP-005). */
    nitroPanelClose();

    /* Sem amostras nao ha o que abrir, e a tela NAO fica como estava
     * (AUD-CORE-APP-007): mostrava o REE e o nome do exame de antes, sob o
     * resultado pedido. Exame assim nasce de queda de energia antes da primeira
     * amostra, ou de memoria recusando. refreshAll() diz "--" e "0 amostras". */
    const bool abriu = examResultsLoad(id);
    semAmostrasId = abriu ? 0u : id;
    /* Abre ja nos melhores N minutos, N vindo dos Ajustes. E o que o
     * operador quer em quase todo exame, e deixar a janela no exame inteiro
     * faria a media incluir o periodo em que o paciente ainda se acomodava.
     * O exame continuo abre inteiro. A regra mora em examResults.c desde
     * 16/10/2026, para a exportacao usar a mesma (R16-04). */
    if(abriu) examResultsDefaultWindow();
    refreshAll();
    if(abriu) {
        lv_obj_remove_flag(bt_trends, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(bt_nitro,  LV_OBJ_FLAG_HIDDEN);
    }
    else {
        lv_obj_add_flag(bt_trends, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(bt_nitro,  LV_OBJ_FLAG_HIDDEN);
    }

    guiEnter(loadCalResultsScreen);
    guiShowPage(wd_calResultsPage);
}

void loadCalResultsScreen(void)
{
    uint32_t id = examResultsId();
    if(id == 0) id = examFlowLastExamId();
    loadCalResultsScreenFor(id);
}

lv_obj_t * calResultsBestButton(void)  { return bt_best; }
void refreshResultsForTest(void) { refreshAll(); }

lv_obj_t * calResultsStartCaption(void) { return lb_sCap; }
lv_obj_t * calResultsStartMinus(void)  { return bt_sMinus; }
lv_obj_t * calResultsStartPlus(void)   { return bt_sPlus; }
lv_obj_t * calResultsEndMinus(void)    { return bt_eMinus; }
lv_obj_t * calResultsEndPlus(void)     { return bt_ePlus; }
lv_obj_t * calResultsReeLabel(void)    { return cellVal[0]; }
lv_obj_t * calResultsBestLabel(void)    { return lb_best; }
lv_obj_t * calResultsQualityLabel(void) { return lb_quality; }
lv_obj_t * calResultsWhoLabel(void)     { return lb_who; }
lv_obj_t * calResultsCompLabel(void)    { return lb_comp; }
lv_obj_t * calResultsNitroButton(void)  { return bt_nitro; }
lv_obj_t * calResultsTrendsButton(void) { return bt_trends; }

bool calResultsChartEmpty(void)
{
    const int32_t * all = lv_chart_get_y_array(chart, srAll);
    const uint32_t  pts = (uint32_t)lv_chart_get_point_count(chart);
    for(uint32_t p = 0; p < pts; p++) if(all[p] != LV_CHART_POINT_NONE) return false;
    return true;
}
lv_obj_t * calResultsCellValue(uint32_t i) { return (i < CELL_N) ? cellVal[i] : NULL; }
lv_obj_t * calResultsPredLabel(void)    { return lb_reeSub; }

lv_obj_t * calResultsWindowLabel(void) { return lb_window; }
