/*
 * sim_stubs.cpp
 *
 * Substitui, no simulador Qt, o codigo do firmware que fala direto com
 * hardware I2C. Core/Application/App/powerManager.cpp nao entra na build do
 * simulador (depende dos CIs BQ24295/BQ27441 via hi2c4); estes stubs ocupam
 * o lugar dele, com valores fixos plausiveis para a barra de status.
 */

#include <app.h>
#include <stdio.h>
#include <time.h>
#include <examStore.h>
#include <examResults.h>
#include <sensors.h>

#include <QFile>
#include <QStringList>
#include <QVector>
#include <cmath>

extern void examStoreInstallSimBackend();

void initPowerManager()
{
    /* Sem PMIC no simulador. */
}

/* ---------------------------------------------------------------------------
 * DADOS DE SENSOR: um exame real, reproduzido em loop
 *
 * Ate 17/09/2026 isto era um gerador: senoide em torno de VO2 250 e FiO2 40,
 * "cenografia para avaliar a interface". Servia para diagramar a tela e nao
 * para julgar se ela conta direito a historia de um exame -- uma senoide
 * suave nunca tira o paciente do estado estacionario nem leva o RQ acima de 1.
 *
 * Agora sao as 106 amostras de um exame real do HandyMET, em modo espontaneo e
 * ar ambiente, uma a cada 10 s: 17 min 40 s, e recomeca. As seis ultimas foram
 * ajustadas na origem para a volta ao inicio nao dar degrau. Arquivo em
 * dados/simulador_loop.csv, compilado para dentro do executavel (dados.qrc).
 *
 * O ARQUIVO TRAZ MAIS DO QUE O APARELHO RECEBE, e o que sobra fica de fora de
 * proposito. Entram so as grandezas que o MAG4 entrega no quadro: FR, VE, VO2,
 * VCO2, FiO2, FeO2 e FeCO2. RQ, REE e substratos o CSV tambem traz, ja
 * calculados pela planilha -- e NAO entram: no aparelho quem os calcula e a
 * aplicacao (sensors.c e calorimeter.c). Copia-los daqui faria o simulador
 * exibir a conta da planilha no lugar da conta do aparelho, e a diferenca entre
 * as duas deixaria de ser visivel justamente onde ela existe (os substratos).
 *
 * VT nao existe no arquivo. Sai como VE/FR, que e o volume corrente MEDIO por
 * definicao, e nao um chute -- mas e medio, nao respiracao a respiracao.
 *
 * O TEMPO e o das chamadas, e nao o do relogio: cada poll vale 500 ms, que e o
 * dt que todo chamador de sensorsTick() passa; 20 polls = 1 linha = 10 s. Com
 * isso a gravacao de demonstracao, que chama sensorsTick() em laco apertado,
 * anda pelos dados na mesma cadencia que a tela ao vivo. A coluna t_s do
 * arquivo tem um passo de 11 s (da linha 69 para a 70): ignorado, a propria
 * origem declara 106 x 10 s.
 * ------------------------------------------------------------------------- */
static uint32_t simSeq;

namespace {

struct LoopRow {
    float FR, VE, VO2, VCO2, FiO2, FeO2, FeCO2;
};

QVector<LoopRow> loopRows;

const uint32_t LOOP_POLL_MS  = 500u;
const uint32_t LOOP_ROW_MS   = 10000u;
const uint32_t POLLS_PER_ROW = LOOP_ROW_MS / LOOP_POLL_MS;

/* Carrega e CONFERE o arquivo. Qualquer coisa fora do lugar para o simulador
 * com mensagem, em vez de seguir com zeros: leitura de sensor errada e calada
 * e justamente o que este simulador existe para nao mostrar. Como o arquivo
 * esta dentro do executavel, se falhar aqui falha em toda maquina, e a bateria
 * pega antes de qualquer pacote sair. */
void loadLoop()
{
    if(!loopRows.isEmpty()) return;

    QFile f(QStringLiteral(":/dados/simulador_loop.csv"));
    if(!f.open(QIODevice::ReadOnly))
        qFatal("simulador_loop.csv nao esta no executavel -- dados.qrc fora do .pro?");

    /* SkipEmptyParts + trimmed(): o arquivo sai do git com CRLF nesta maquina
     * e LF em outras, e a ultima linha termina em quebra. */
    const QStringList linhas = QString::fromUtf8(f.readAll())
                                   .split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if(linhas.size() < 3)
        qFatal("simulador_loop.csv: menos de duas linhas de dados");

    /* Colunas pelo NOME, e nao pela posicao: a planilha de origem tem outra
     * ordem (la o VI vem depois do VCO2), e uma exportacao nova que trocasse a
     * ordem faria VE virar VI sem erro nenhum. */
    const QStringList cab = linhas[0].trimmed().split(QLatin1Char(';'));
    static const char * const NOMES[7] = {
        "FR_rpm", "VE_Lmin", "VO2_mLmin", "VCO2_mLmin",
        "FiO2_pct", "FeO2_pct", "FeCO2_pct",
    };
    int col[7];
    for(int i = 0; i < 7; i++) {
        col[i] = (int)cab.indexOf(QLatin1String(NOMES[i]));
        if(col[i] < 0) qFatal("simulador_loop.csv: falta a coluna %s", NOMES[i]);
    }

    for(int n = 1; n < linhas.size(); n++) {
        const QStringList c = linhas[n].trimmed().split(QLatin1Char(';'));
        if(c.size() != cab.size())
            qFatal("simulador_loop.csv linha %d: %d campos, o cabecalho tem %d",
                   n + 1, (int)c.size(), (int)cab.size());
        float v[7];
        for(int i = 0; i < 7; i++) {
            bool ok = false;
            /* QString::toFloat nao depende de locale: ponto decimal, que e o
             * que o arquivo usa. Um "8,32" viria !ok e pararia aqui. */
            v[i] = c[col[i]].toFloat(&ok);
            if(!ok || !std::isfinite(v[i]) || v[i] < 0.0f)
                qFatal("simulador_loop.csv linha %d: %s invalido (\"%s\")",
                       n + 1, NOMES[i], qPrintable(c[col[i]]));
        }
        loopRows.append(LoopRow{ v[0], v[1], v[2], v[3], v[4], v[5], v[6] });
    }
}

} // namespace

/* Enlace mudo, para a captura conseguir fotografar um alarme tecnico.
 *
 * Calar o BACKEND, e nao levantar a condicao por fora com
 * alarmsSetCondition(): assim o alarme aparece pelo caminho de verdade — o
 * sensors.c conta o silencio e declara o enlace caido —, e a foto mostra o que
 * o aparelho mostraria. Forcar a condicao daria uma imagem bonita e um teste
 * que nao exercita nada.
 *
 * Mudo, o tempo continua andando: o sensor de verdade nao para de medir porque
 * o cabo soltou, e ao voltar a leitura e a do instante, nao a de quando caiu. */
static bool simMuted = false;

void simSensorsSetMute(bool on) { simMuted = on; }

static bool simPoll(sensorReading_t * out)
{
    loadLoop();
    uint32_t k = ++simSeq;
    const LoopRow & r =
        loopRows[(int)(((k - 1u) / POLLS_PER_ROW) % (uint32_t)loopRows.size())];

    out->VO2   = r.VO2;
    out->VCO2  = r.VCO2;
    out->FiO2  = r.FiO2;
    out->FeO2  = r.FeO2;
    out->FeCO2 = r.FeCO2;
    out->VE    = r.VE;
    out->FR    = (uint16_t)std::lround(r.FR);
    out->VT    = (r.FR > 0.0f) ? (uint16_t)std::lround(r.VE * 1000.0f / r.FR) : 0u;
    out->seq   = k;
    out->fault = false;
    return !simMuted;
}

static void simSensorInit(void)
{
    loadLoop();
    simSeq = 0;   /* reiniciar a camada de sensores recomeca o exame do inicio */
}

static const sensorBackend_t simSensorBackend = {
    simSensorInit, simPoll, nullptr,
};

/* Para a bateria: volta a este backend e recomeca a reproducao da linha 1.
 * Existe porque, no meio da bateria, um caso anterior pode ter instalado o
 * backend falso -- e testar "o loop entrega o arquivo" sobre outro backend
 * passaria ou falharia por motivo nenhum que tenha a ver com o loop. */
void simSensorsUseLoop(void)
{
    sensorsSetBackend(&simSensorBackend);
    sensorsInit();
}

uint32_t simLoopRowCount(void)
{
    loadLoop();
    return (uint32_t)loopRows.size();
}

/* CV populacional em %, a mesma conta de coefVariation() em calorimeter.c. */
static float simCvPct(const float * v, uint32_t n)
{
    if(n < 2) return 0.0f;
    float m = 0.0f;
    for(uint32_t i = 0; i < n; i++) m += v[i];
    m /= (float)n;
    if(m <= 0.0f) return 0.0f;
    float acc = 0.0f;
    for(uint32_t i = 0; i < n; i++) { float d = v[i] - m; acc += d * d; }
    return std::sqrt(acc / (float)n) / m * 100.0f;
}

/* Bomba a camada de sensores. No aparelho quem chama sensorsTick() e o laco
 * principal ou a interrupcao da serial; aqui, um timer do LVGL. */
static void sensorPump(lv_timer_t * t)
{
    LV_UNUSED(t);
    sensorsTick(500);
}

/* Grava um exame completo e exporta o CSV, exercitando FW04 e FW05 de ponta a
 * ponta sem hardware. Roda uma vez no arranque do simulador, com HM_BL_EXAMS
 * apontando para onde os arquivos devem sair. */
void simulateExamRecording(const char * csvPath)
{
    examStoreInstallSimBackend();

    /* 30 minutos a uma amostra por 10 s = 180 amostras, que e a ordem de
     * grandeza de um exame real de calorimetria de beira de leito. */
    const uint32_t N = 180;
    if(!examStoreBegin((uint32_t)time(NULL), 10000)) return;

    /* Janela de estado estacionario em AMOSTRAS DO EXAME: 5 min a 10 s = 30.
     * Na tela sao 600 leituras a 500 ms (VAR_WINDOW em calorimeter.c); com o
     * valor segurado 10 s por linha, o CV das duas janelas e o mesmo. */
    enum { JANELA = 30 };
    float hVO2[JANELA] = {}, hVCO2[JANELA] = {};

    for(uint32_t i = 0; i < N; i++) {
        /* Uma amostra do exame = 10 s = 20 quadros de 500 ms. Chamar uma vez so
         * por amostra andaria um vigesimo de linha por amostra, e o exame de
         * demonstracao sairia com a mesma linha repetida vinte vezes. */
        for(uint32_t q = 0; q < POLLS_PER_ROW; q++) sensorsTick(LOOP_POLL_MS);

        examSample_t s = {};
        s.t_s   = i * 10;
        s.REE   = hmbl.sensorData.REE;
        s.RQ    = hmbl.sensorData.RQ;
        s.VO2   = hmbl.sensorData.VO2;
        s.VCO2  = hmbl.sensorData.VCO2;
        s.FiO2  = hmbl.sensorData.FiO2;
        s.FeO2  = hmbl.sensorData.FeO2;
        s.FeCO2 = hmbl.sensorData.FeCO2;
        s.VE    = hmbl.sensorData.VE;
        s.VT    = hmbl.sensorData.VT;
        s.FR    = hmbl.sensorData.FR;
        /* Estado estacionario pela MESMA regra da tela (calorimeterIsSteady):
         * janela cheia de 5 min, CV de VO2 e de VCO2 ate 10% (VAR_STEADY_PCT).
         *
         * Ate 17/09/2026 isto era "estavel a partir da 19a amostra" -- escrito
         * a mao. Com o gerador senoidal nao contradizia nada; com o exame real
         * contradiz: pela regra do aparelho, NENHUMA janela de 5 min dele e
         * estavel (a melhor tem CV 11,9%), e o CSV de demonstracao diria o
         * contrario da tela. Duplica a conta de calorimeter.c, porque a de la
         * vive presa ao estado da tela e nao se chama daqui. */
        hVO2[i % JANELA]  = s.VO2;
        hVCO2[i % JANELA] = s.VCO2;
        bool estavel = (i + 1 >= JANELA) &&
                       simCvPct(hVO2,  JANELA) <= 10.0f &&
                       simCvPct(hVCO2, JANELA) <= 10.0f;
        s.flags = estavel ? EXAM_FLAG_STEADY : 0;
        if(i == 60) s.flags |= EXAM_FLAG_MARKER;

        examStoreAppend(&s);
    }

    examStoreEnd();

    examInfo_t info[8];
    uint32_t n = examStoreList(info, 8, 0);
    /* Pelo examResults: assim a exportacao de demonstracao exercita o caminho
     * COMPLETO, com o bloco do intervalo de media, e o arquivo que sai daqui e
     * igual ao que o operador leva. Com NULL saia sem o resumo, e quem
     * inspecionasse este CSV veria um export que nao e o de verdade. */
    if(n > 0) examResultsExportCsv(info[0].id, csvPath);
}

void simulateSensorsStart()
{
    /* Paciente de demonstracao, para o cabecalho e o predito nao ficarem vazios. */
    snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Demo Ventilador");
    hmbl.patient.gender   = MALE;
    hmbl.patient.weightKg = 80;
    hmbl.patient.heightCm = 170;

    sensorsSetBackend(&simSensorBackend);
    sensorsInit();
    lv_timer_create(sensorPump, 500, NULL);
}

void BatteryStats()
{
    /* Bateria ficticia: 76%, descarregando, para a barra de status ter o que
     * mostrar. Corrente negativa = descarga (positiva acionaria o icone de
     * carregamento em app.cpp). */
    hmbl.batt.soc          = 76;
    hmbl.batt.volts        = 3900;
    hmbl.batt.current      = -250;
    hmbl.batt.fullCapacity = 2200;
    hmbl.batt.capacity     = 1672;
    hmbl.batt.power        = -975;
    hmbl.batt.health       = 98;

    /* O simulador TEM medidor de bateria, por definicao: os numeros acima sao
     * a cenografia. Sem esta linha o app.cpp -- que e compartilhado -- cairia
     * no ramo "sem medidor" e o simulador mostraria "--%" para sempre.
     *
     * Este stub existe justamente porque o powerManager.cpp real NAO e
     * compilado aqui; entao todo campo novo daquele lado precisa aparecer
     * deste. Acrescentado em 29/08/2026 junto com batt.valido. */
    hmbl.batt.valido       = true;
}
