/**
 * @file demo_backends.c
 * @brief Firmware de DEMONSTRACAO: dados sinteticos e memoria volatil.
 *
 * ============================================================================
 * ISTO NAO E O PRODUTO. E o firmware da PRIMEIRA GRAVACAO.
 * ============================================================================
 *
 * Existe por uma razao so: sem ele, o aparelho grava, acende a tela e mostra
 * uma interface VAZIA. Nao ha MAG4 para dar gas, e nao ha meio de armazenamento
 * para os exames -- entao a lista de exames fica vazia, a tela de resultado nao
 * abre, os graficos nao tem ponto e o enlace de sensores cai em alarme tecnico
 * em poucos segundos. Tudo isso e comportamento CORRETO diante da ausencia, e
 * mesmo assim torna impossivel julgar a interface no painel de verdade.
 *
 * O que ele instala:
 *
 *   SENSORES     Senoide em torno de VO2 250 e FiO2 40. Adulto ventilado
 *                tipico com deriva lenta. NAO e modelo fisiologico -- e
 *                cenografia para avaliar a interface. Ate 17/09/2026 era a
 *                mesma conta do simulador; desde entao o simulador reproduz
 *                um exame real em loop (f3858ca) e as duas fontes diferem
 *                (conferido em 02/12/2026, ver abaixo).
 *
 *   AJUSTES      Persistencia em RAM. Sobrevive a navegacao, NAO sobrevive ao
 *   CALIBRACAO   reinicio. E de proposito: o produto vai gravar em flash ou na
 *   ALARMES      Octo-SPI, e fingir que ja grava esconderia o trabalho que
 *                falta.
 *
 *   EXAMES       Piscina em RAM. Quatro exames de ate 80 KB, que dao 1.487
 *                amostras cada -- ~4 h a 10 s. Some no reinicio.
 *
 * COMO DESLIGAR:  make clean && make DEMO=0
 *                 (o `clean` NAO e opcional: a flag so vive em CFLAGS e nao
 *                  e pre-requisito de nada -- sem limpar, nada recompila e
 *                  voce grava o binario anterior, com a cenografia dentro)
 *
 * O QUE O DEMO=0 TAMBEM USA (26/11/2026). A memoria volatil (ajustes,
 * calibracao, alarmes e exames em RAM) e o tique dos sensores deixaram de ser
 * so da demonstracao: sem eles o build do produto nao gravava exame nenhum
 * (examStoreBegin recusa sem backend) e nunca rodava o sensorsTick, entao com
 * o MAG ligado a tela ficaria em "Sem comunicacao" com dado chegando. No
 * DEMO=0 o sensor e o MAG de verdade (magSensor.c); a cenografia e a semeadura
 * continuam so no DEMO=1. A RAM continua sendo RAM: some no reinicio, e o
 * armazenamento nao volatil segue em aberto.
 *
 * ⚠ E A PISCINA FOI DIMENSIONADA PARA A CENOGRAFIA (revisao de 26/11/2026).
 * No DEMO=0, com o MAG real: um exame continuo a 10 s PARA DE GRAVAR em ~4,1 h
 * (1.487 amostras), com ALARM_TECH_STORAGE_FAIL, contra o teto de 24 h do
 * produto; e o QUINTO exame apaga o mais antigo sem perguntar. Serve para a
 * bancada com o MAG, nao para uso clinico.
 *
 * E o que ele NAO resolve, porque nao da: alarme sonoro (o kit nao tem buzzer),
 * bateria, carga, brilho por PWM e exportacao para pendrive.
 */

#include "main.h"

#include <string.h>

#include <app.h>
#include <sensors.h>
#include <magSensor.h>
#include <mag.h>
#include <examStore.h>
#include <examFlow.h>
#include <settingsStore.h>
#include <calStore.h>
#include <alarmStore.h>
#include <gui/guiNav.h>
#include <gui/calHome.h>

#if HM_BL_DEMO

/* ==========================================================================
 * Sensores sinteticos
 *
 * Nasceu como a MESMA conta do simulador, de proposito: se a curva no painel
 * nao parecesse a do simulador, a diferenca estaria no desenho ou no painel, e
 * nao no dado.
 *
 * ISSO DEIXOU DE SER VERDADE EM 17/09/2026 (conferido em 02/12/2026). Desde o
 * f3858ca o simulador (Simulador/sim_stubs.cpp, simPoll) nao gera mais esta
 * senoide: reproduz em loop um exame real (Simulador/dados/simulador_loop.csv,
 * 56 amostras de 10 s) e, sem exame em curso, entrega o ar (VO2 e VCO2 zero).
 * Esta conta aqui ficou como era. Na bancada, curva diferente da do simulador
 * NAO aponta para o desenho nem para o painel: os dados ja sao outros.
 * ========================================================================== */

static uint32_t demoSeq;

static void demoSensorInit(void)
{
    demoSeq = 0u;
}

static bool demoSensorPoll(sensorReading_t * out)
{
    uint32_t k = ++demoSeq;

    /* lv_trigo_sin devolve -32767..32767 para um angulo em graus; dividindo
     * pela amplitude cheia temos -1..1, e dai a oscilacao em torno da linha de
     * base. */
    float osc    = (float)lv_trigo_sin((int16_t)((k * 3u) % 360u)) / 32767.0f;
    float wobble = (float)((k * 37u) % 100u) / 100.0f - 0.5f;

    /* NAO preenche RQ nem REE: eles sao derivados de VO2 e VCO2 pela camada de
     * sensores, como sera com o MAG4. Calcula-los aqui faria o aparelho
     * exercitar um caminho que ele nao tem. */
    out->VO2   = 250.0f + 15.0f * osc + wobble * 4.0f;
    out->VCO2  = out->VO2 * 0.85f + wobble * 3.0f;
    out->FiO2  = 40.0f + wobble * 0.6f;
    out->FeO2  = 34.5f + wobble * 0.5f;
    out->FeCO2 = 4.2f + wobble * 0.2f;
    out->VT    = (uint16_t)(480.0f + wobble * 20.0f);
    out->VE    = 7.8f + wobble * 0.4f;
    out->FR    = (uint16_t)(16u + (k % 3u));
    out->seq   = k;
    out->fault = false;
    return true;
}

static const sensorBackend_t demoSensorBackend = {
    demoSensorInit, demoSensorPoll, NULL,
};

#endif /* HM_BL_DEMO: cenografia dos sensores */

/* ==========================================================================
 * Ajustes, calibracao e limites de alarme: um bloco de RAM cada
 *
 * As tres interfaces sao identicas (load/save de um bloco opaco), entao uma
 * macro gera as tres. O tamanho e generoso e conferido na escrita: gravar mais
 * do que cabe RECUSA em vez de estourar o vizinho -- e um defeito que so
 * apareceria muito depois, como dado trocado.
 * ========================================================================== */

#define DEMO_BLOB_MAX 256u

#define DEMO_BLOB_BACKEND(nome)                                               \
    static uint8_t  nome##Buf[DEMO_BLOB_MAX];                                 \
    static uint32_t nome##Len;                                                \
    static bool nome##Load(void * buf, uint32_t size)                         \
    {                                                                         \
        if(nome##Len == 0u || size != nome##Len) return false;                \
        memcpy(buf, nome##Buf, size);                                         \
        return true;                                                          \
    }                                                                         \
    static bool nome##Save(const void * buf, uint32_t size)                   \
    {                                                                         \
        if(size > DEMO_BLOB_MAX) return false;                                \
        memcpy(nome##Buf, buf, size);                                         \
        nome##Len = size;                                                     \
        return true;                                                          \
    }

DEMO_BLOB_BACKEND(demoSettings)
DEMO_BLOB_BACKEND(demoCal)
DEMO_BLOB_BACKEND(demoAlarm)

static const settingsBackend_t demoSettingsBackend = { demoSettingsLoad, demoSettingsSave };
static const calBackend_t      demoCalBackend      = { demoCalLoad,      demoCalSave      };
static const alarmBackend_t    demoAlarmBackend    = { demoAlarmLoad,    demoAlarmSave    };

/* ==========================================================================
 * Exames: piscina em RAM
 *
 * Quatro por 80 KB -- a conta esta logo abaixo, e ela NAO e so cabecalho mais
 * amostras. Dao 1.487 amostras cada, cerca de 4 h a 10 s de intervalo: chega
 * para a lista ter varias linhas, o resultado abrir e os graficos terem ponto
 * em todas as janelas, que e o que se quer ver no painel.
 *
 * 320 KB de .bss, contra ~919 KB livres depois dos dois framebuffers e do pool
 * do LVGL. Cabe.
 * ========================================================================== */

#define DEMO_EXAM_MAX   4u
/* 80 KB, e a conta AGORA esta certa.
 *
 * Eu tinha calculado "104 de cabecalho + 720 amostras de 44 = 31.784, um KB
 * abaixo de 32 KB". Faltava a metade que importa: na VERSAO 2 do formato as
 * notas ficam numa AREA FIXA ANTES das amostras -- EXAM_NOTE_MAX (256) vezes
 * sizeof(examNote_t) (64) = 16.384 bytes (ver samplesOffset em examStore.c).
 *
 * A conta de verdade, com o cabecalho de HOJE. Desde a v3 do formato (D-20,
 * 27/10/2026) ele tem 108 bytes, e nao 104 (EXAM_HEADER_BYTES_V3, conferido
 * por static assert contra sizeof(examHeader_t) em examStore.h):
 *
 *     inicio das amostras = 108 + 16.384          = 16.492
 *     exame de 720 amostras = 16.492 + 720 x 44   = 48.172
 *
 * Ou seja: contra os 32 KB da primeira versao disto nao havia 1 KB de folga --
 * havia 15 KB de ESTOURO, e o exame teria sido truncado em ~370 amostras com
 * ALARM_TECH_STORAGE_FAIL. Os 48 KB que eu pus por precaucao salvaram por
 * acidente, deixando 980 bytes -- 22 amostras -- de folga (984 com o
 * cabecalho v2 da epoca).
 *
 * Com 80 KB cabem 1.487 amostras ((81.920 - 16.492) / 44 = 1.487, exato),
 * cerca de 4 h a 10 s. A folga de verdade e contra as 720 da semeadura; em
 * bytes, depois da 1.487a amostra, nao sobra nenhum.
 * Custo: 4 x 80 KB = 320 KB de .bss.
 *
 * Achado por revisao independente em 26/08/2026. Nenhuma compilacao pegaria:
 * o estouro e recusado em tempo de execucao pelo demoExamWrite, e o sintoma
 * seria um grafico que termina antes da hora.
 *
 * ⚠ QUEM MUDAR A DURACAO DA SEMEADURA refaz esta conta -- e ela comeca nos
 * 16.492 (cabecalho + area de notas), nao no cabecalho. Quem mudar o
 * cabecalho tambem. */
#define DEMO_EXAM_BYTES (80u * 1024u)

typedef struct {
    uint32_t id;                       /**< 0 = vaga livre */
    uint32_t len;
    uint8_t  data[DEMO_EXAM_BYTES];
} demoExam_t;

static demoExam_t demoExams[DEMO_EXAM_MAX];
static uint32_t   demoNextId = 1u;

static demoExam_t * demoFind(uint32_t id)
{
    if(id == 0u) return NULL;
    for(uint32_t i = 0u; i < DEMO_EXAM_MAX; i++)
        if(demoExams[i].id == id) return &demoExams[i];
    return NULL;
}

static bool demoExamInit(void)
{
    memset(demoExams, 0, sizeof(demoExams));
    demoNextId = 1u;
    return true;
}

/* Piscina cheia recicla o MAIS ANTIGO, e nao recusa.
 *
 * Recusar deixaria o aparelho parado depois do quarto exame, e quem estivesse
 * avaliando a interface leria isso como travamento. O id cresce sempre, entao o
 * mais antigo e o de menor id vivo. */
static uint32_t demoExamCreate(void)
{
    demoExam_t * vaga = NULL;
    for(uint32_t i = 0u; i < DEMO_EXAM_MAX; i++) {
        if(demoExams[i].id == 0u) { vaga = &demoExams[i]; break; }
        if(vaga == NULL || demoExams[i].id < vaga->id) vaga = &demoExams[i];
    }
    if(vaga == NULL) return 0u;

    vaga->id  = demoNextId++;
    vaga->len = 0u;
    return vaga->id;
}

static bool demoExamWrite(uint32_t id, uint32_t offset, const void * data, uint32_t len)
{
    demoExam_t * e = demoFind(id);
    if(e == NULL) return false;
    /* A soma em 64 bits porque offset+len de valores grandes daria a volta em
     * 32 e passaria na comparacao, escrevendo fora da piscina. */
    if((uint64_t)offset + len > DEMO_EXAM_BYTES) return false;

    memcpy(e->data + offset, data, len);
    if(offset + len > e->len) e->len = offset + len;
    return true;
}

static bool demoExamRead(uint32_t id, uint32_t offset, void * data, uint32_t len)
{
    demoExam_t * e = demoFind(id);
    if(e == NULL) return false;
    if((uint64_t)offset + len > e->len) return false;

    memcpy(data, e->data + offset, len);
    return true;
}

static uint32_t demoExamSize(uint32_t id)
{
    demoExam_t * e = demoFind(id);
    return e ? e->len : 0u;
}

static uint32_t demoExamCount(void)
{
    uint32_t n = 0u;
    for(uint32_t i = 0u; i < DEMO_EXAM_MAX; i++)
        if(demoExams[i].id != 0u) n++;
    return n;
}

/* Do MAIS RECENTE para o mais antigo, pulando os `skip` primeiros -- e o que a
 * tela de exames espera, e e o que a paginacao dela usa. */
static uint32_t demoExamList(uint32_t * ids, uint32_t max, uint32_t skip)
{
    uint32_t ordenados[DEMO_EXAM_MAX];
    uint32_t n = 0u;

    for(uint32_t i = 0u; i < DEMO_EXAM_MAX; i++)
        if(demoExams[i].id != 0u) ordenados[n++] = demoExams[i].id;

    /* Insercao: sao quatro elementos. */
    for(uint32_t i = 1u; i < n; i++) {
        uint32_t v = ordenados[i], j = i;
        while(j > 0u && ordenados[j - 1u] < v) { ordenados[j] = ordenados[j - 1u]; j--; }
        ordenados[j] = v;
    }

    if(skip >= n) return 0u;
    uint32_t k = 0u;
    for(uint32_t i = skip; i < n && k < max; i++) ids[k++] = ordenados[i];
    return k;
}

static bool demoExamRemove(uint32_t id)
{
    demoExam_t * e = demoFind(id);
    if(e == NULL) return false;
    e->id  = 0u;
    e->len = 0u;
    return true;
}

/* Exportacao CSV: recusa, e a tela ja sabe dizer isso.
 *
 * Nao ha pendrive no kit -- nem porta USB A, que e item de hardware ainda nao
 * feito. Devolver `false` faz a tela mostrar "Falha ao exportar - verifique o
 * pendrive", que e a mensagem certa para a situacao. Fingir sucesso seria pior:
 * o operador acharia que exportou. */
static bool demoExportOpen(const char * path)              { (void)path; return false; }
static bool demoExportWrite(const char * text, uint32_t n) { (void)text; (void)n; return false; }
static bool demoExportClose(void)                          { return false; }

static const examBackend_t demoExamBackend = {
    demoExamInit, demoExamCreate, demoExamWrite, demoExamRead, demoExamSize,
    demoExamList, demoExamCount, demoExamRemove,
    demoExportOpen, demoExportWrite, demoExportClose,
};

/* ==========================================================================
 * Instalacao e bombeamento
 * ========================================================================== */

/* Ajustes, calibracao, alarmes e exames em RAM. Nos dois builds. */
void ramStoreInstall(void)
{
    settingsStoreInstall(&demoSettingsBackend);
    calStoreInstall(&demoCalBackend);
    alarmStoreInstall(&demoAlarmBackend);
    examStoreSetBackend(&demoExamBackend);
    examStoreInit();
}

/* sensorsInit() nao era chamada em lugar nenhum do firmware -- so o simulador a
 * chamava, e no ELF o simbolo nem existia. Ela e quem chama be->init(): no
 * backend do MAG, e ela que zera o leitor do protocolo (magSensor.c).
 * Achado por revisao independente em 28/08/2026. */
#if HM_BL_DEMO
void demoInstallBackends(void)
{
    sensorsSetBackend(&demoSensorBackend);
    sensorsInit();
    ramStoreInstall();
}
#else
void produtoInstallBackends(void)
{
    sensorsSetBackend(magSensorBackend());
    sensorsInit();
    magEsperaConfirmacao(true);   /* so onde ha MAG: ver mag.h */
    ramStoreInstall();
}
#endif

/* Bomba a camada de sensores, nos dois builds.
 *
 * A CADA 500 ms DE RELOGIO, e nao na chegada de quadro (26/11/2026). Aqui o
 * comentario dizia "no produto quem chama sensorsTick() e a chegada de quadro
 * da serial do MAG4", e quem o seguisse desligaria a deteccao de cabo caido: o
 * silencio so e contado no tique SEM quadro (sensors.c), entao com o MAG mudo
 * o tique nunca viria, o enlace nunca cairia e a tela mostraria o ultimo
 * valor como se fosse de agora (P-44/N-7).
 *
 * E nao a cada volta do laco, que dependeria da velocidade do desenho e faria
 * a "frequencia respiratoria" da cenografia mudar conforme a tela aberta. */
void sensoresBomba(void)
{
    static uint32_t ultimo;
    uint32_t agora = HAL_GetTick();

    if(ultimo == 0u) ultimo = agora;
    if((uint32_t)(agora - ultimo) < 500u) return;

    ultimo += 500u;
    sensorsTick(500u);
}

#if HM_BL_DEMO

/* Grava dois exames antes de mostrar a tela.
 *
 * Sem isto a lista de exames abre vazia, a tela de resultado nao tem o que
 * abrir e os graficos de tendencia nao tem ponto -- tres telas que ficariam
 * impossiveis de avaliar no painel.
 *
 * Passa pelo examFlow, e nao escrevendo no examStore direto: e o MESMO caminho
 * que o operador percorre, entao o que aparecer na tela e o que apareceria de
 * verdade. Semear por baixo mostraria uma tela que o aparelho nao produz.
 *
 * Um pontual curto e um continuo longo, para a lista mostrar a distincao que a
 * coluna de tipo existe para dar. */
void demoSeedExams(void)
{
    examFlowAbort();

    /* OS SENSORES ANTES DE GRAVAR, e cada amostra com um quadro novo.
     *
     * Sem isto a semeadura grava 870 amostras de ZERO, porque hmbl.sensorData
     * so e preenchido pelo sensorsTick -- e nenhum rodou ainda.
     *
     * (O sensorsInit E chamado, em demoInstallBackends(), desde 28/08: ele
     * declara o enlace caido, e quem apaga ALARM_TECH_SENSOR_LINK e o
     * sensorsTick ao receber quadro. Ate a revisao de 24/11/2026, A9, este
     * paragrafo dizia que ele nem existia no ELF, o que deixou de ser verdade
     * quando a chamada entrou. A conclusao vale: sem tique, nao ha dado.) Todas as amostras sairiam marcadas como suspeitas
     * (VE < 1.0 => EXAM_WHY_NO_FLOW), e a lista teria duas linhas -- passando
     * no roteiro -- com o resultado e os graficos VAZIOS ao abrir. Quem
     * avaliasse reportaria "exame corrompido" e cacaria no examStore.
     *
     * O simulador nao mostra isso porque os cenarios anteriores da esteira ja
     * bombearam os sensores antes; e defeito de INTEGRACAO, que nenhum dos 547
     * casos ve. Achado por revisao independente em 26/08/2026.
     *
     * Alguns quadros antes de comecar, para o enlace subir e o alarme tecnico
     * cair -- senao a primeira amostra ainda nasceria suspeita. */
    for(uint32_t i = 0u; i < 5u; i++) sensorsTick(500u);

    hmbl.monitor.examType = EXAM_CONTINUOUS;
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "Leito 3 - demo");
    examFlowEnterMonitoring();
    if(examFlowStartRecording()) {
        for(uint32_t i = 0u; i < 720u; i++) { sensorsTick(10000u); examFlowTick(10000u); }  /* 2 h */
        examFlowFinish();
    }

    hmbl.monitor.examType = EXAM_SPOT;
    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", "Leito 7 - demo");
    examFlowEnterMonitoring();
    if(examFlowStartRecording()) {
        for(uint32_t i = 0u; i < 150u; i++) { sensorsTick(10000u); examFlowTick(10000u); }  /* 25 min */
        examFlowFinish();
    }

    examFlowAbort();
    hmbl.patient.name[0] = '\0';
    hmbl.monitor.examType = EXAM_SPOT;

    /* VOLTA PARA A TELA INICIAL, e isto nao e cosmetico.
     *
     * examFlowEnterMonitoring() NAVEGA -- ele chama loadCalorimeterScreen() la
     * dentro. Sem esta linha o aparelho ligaria ja DENTRO da monitoracao, com
     * um exame recem-abortado, e quem ligasse pela primeira vez veria a tela
     * errada sem nenhuma pista do motivo.
     *
     * SAO DUAS CHAMADAS, e nao uma. O guiEnterRoot NAO NAVEGA -- ele so zera a
     * profundidade e anota qual e a raiz (ver guiNav.c). Quem troca a tela e o
     * loadCalHomeScreen(). Todo o resto do codigo usa o par; esta funcao usava
     * so a primeira metade, e o comentario aqui afirmava que ela voltava para a
     * tela inicial. NAO VOLTAVA.
     *
     * O efeito: o aparelho ligava direto na tela de MONITORACAO, porque foi
     * para la que o examFlowEnterMonitoring navegou -- e com o exame abortado,
     * entao o botao "Iniciar gravacao" recusava com "falha ao gravar". Pessima
     * primeira tela, e nada obvio para quem visse.
     *
     * O guiEnterRoot vem antes por causa da pilha: a semeadura empilhou
     * navegacao, e sem zerar a profundidade o botao Voltar da tela inicial
     * levaria de volta ao calorimetro.
     *
     * Achado por revisao independente em 28/08/2026. */
    guiEnterRoot(loadCalHomeScreen);
    loadCalHomeScreen();
}

#endif /* HM_BL_DEMO: semeadura */
