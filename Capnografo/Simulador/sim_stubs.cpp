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
#include <examFlow.h>

#include <QDate>
#include <QFile>
#include <QStringList>
#include <QVector>
#include <cmath>

#include "exames_usb.h"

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
 * Desde 22/09/2026 sao as 56 amostras de um exame real do fim de semana de
 * 19-20/09 (antes eram 106, de outro exame), em ar ambiente, uma a cada 10 s:
 * 9 min 20 s, e recomeca. Arquivo em dados/simulador_loop.csv, compilado para
 * dentro do executavel (dados.qrc). Este arquivo NAO traz FR (coluna em zero),
 * e VT sai zero junto: ver o calculo de VT abaixo.
 *
 * SEM EXAME, SEM PACIENTE (22/09/2026). Ate aqui o loop mandava o gas expirado
 * o tempo todo, e a tela inicial mostrava CO2 3,9 % e fluxo 6,2 L/min com
 * "nenhum exame em andamento". O que o sensor le sem paciente e o ar: O2 do
 * ar, CO2 0,03 % e o fluxo de repouso, 0,5 L/min — valores da revisao de
 * 22/09. O paciente entra quando um exame COMECA (do cadastro ao finalizado),
 * que e o que a propria tela inicial chama de exame em curso.
 * A tela do aparelho nao mudou: ela mostra a leitura corrente, e o que mudou
 * foi o que o simulador diz que o sensor esta lendo.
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
 * dt que todo chamador de sensorsTick() passa; com amostras de 10 s, 20 polls =
 * 1 amostra. Com isso a gravacao de demonstracao, que chama sensorsTick() em
 * laco apertado, anda pelos dados na mesma cadencia que a tela ao vivo. O passo
 * sai do proprio arquivo (a mediana da coluna t_s: um passo de 11 s entre 105
 * de 10 s nao estica o exame).
 *
 * DESDE 17/09/2026 A FONTE E TROCAVEL: um exame em CSV escolhido num pendrive
 * (exames_usb.cpp) toma o lugar deste, e o seletor pode voltar a ele. A leitura
 * e a conferencia do arquivo moram la, e o embutido passa pelo MESMO leitor --
 * dois leitores para o mesmo formato divergiriam no primeiro ajuste.
 * ------------------------------------------------------------------------- */
static uint32_t simSeq;

/* Sequencial em que a fonte corrente comecou. Trocar de exame recomeca a
 * reproducao da amostra 1 SEM voltar o sequencial: o sensor de verdade nao
 * reinicia a contagem porque o paciente mudou, e o sensors.c contaria um
 * sequencial que anda para tras como enlace esquisito. */
static uint32_t simSeqInicio;

namespace {

const uint32_t LOOP_POLL_MS = 500u;

ExameCsv fonte;
bool     fonteEmbutida = true;

/* Carrega o embutido, se ainda nao ha fonte. Aqui, e so aqui, falha PARA o
 * simulador: o arquivo esta dentro do executavel, entao se falhar falha em toda
 * maquina, e a bateria pega antes de qualquer pacote sair. Arquivo de pendrive
 * nunca chega aqui -- o dele volta com ok=false e vira mensagem no seletor. */
void garanteFonte()
{
    if(fonte.ok) return;

    QFile f(QStringLiteral(":/dados/simulador_loop.csv"));
    if(!f.open(QIODevice::ReadOnly))
        qFatal("simulador_loop.csv nao esta no executavel -- dados.qrc fora do .pro?");

    fonte = exameCsvLer(f.readAll(), QStringLiteral("simulador_loop.csv"));
    if(!fonte.ok)
        qFatal("simulador_loop.csv embutido recusado: %s", qPrintable(fonte.erro));
    fonteEmbutida = true;
}

uint32_t quadrosPorAmostra()
{
    return qMax<uint32_t>(1u, fonte.passoMs / LOOP_POLL_MS);
}

} // namespace

bool simLoopUsar(const ExameCsv & e)
{
    if(!e.ok || e.linhas.isEmpty()) return false;
    fonte = e;
    fonteEmbutida = false;
    simSeqInicio = simSeq;
    return true;
}

void simLoopUsarEmbutido(void)
{
    fonte = ExameCsv();
    garanteFonte();
    simSeqInicio = simSeq;
}

QString  simLoopNome(void)       { garanteFonte(); return fonte.nome; }
QString  simLoopOrigem(void)     { garanteFonte(); return fonteEmbutida ? QString() : fonte.origem; }
bool     simLoopEhEmbutido(void) { garanteFonte(); return fonteEmbutida; }
uint32_t simLoopPassoMs(void)    { garanteFonte(); return fonte.passoMs; }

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

/* Paciente ligado = exame AO VIVO (pronto ou gravando), ou encerrado pelo teto
 * de 24 h (D-10). Fora disso o sensor le o ar: sem exame, no cadastro, na
 * calibracao e depois de o operador finalizar.
 *
 * A regra ja foi esta, e foi alargada para "do cadastro ao finalizado" porque
 * a captura do grafico ampliado, tirada depois de finalizar, mostrava as duas
 * curvas despencando no ultimo ponto, e o historico da monitoracao nao era
 * zerado entre exames. Voltou a ser esta em 25/09/2026, com o R-2 e o R-3: o
 * contexto do exame passou a ser um so, e a gravacao zera o historico.
 *
 * QUEM GRAVA EM LACO FECHADO TEM DE PEDIR A LEITURA: o roteiro de captura entra
 * em gravacao e avanca o exame sem rodar o sensor, e por onze dias gravou o ar
 * que a tela anterior deixou (ver leituraDoPaciente em lvglsimulator.cpp).
 *
 * A bateria pode pedir o paciente sempre, para conferir o arquivo sem montar um
 * exame (ver simLoopPacienteSempre) -- e confere a regra de verdade a parte. */
static bool simPacienteSempre = false;
void simLoopPacienteSempre(bool on) { simPacienteSempre = on; }

static bool simPacienteLigado(void)
{
    if(simPacienteSempre) return true;
    /* Pelo contexto unico (R-2): no cadastro e na calibracao o analisador le ar
     * ou gas de referencia, e depois de finalizar a mascara sai. So com o exame
     * ao vivo o simulador entrega o paciente -- e depois do teto de 24 h, que
     * encerra o exame sem ninguem tirar a mascara (D-10, 16/10/2026). Pela
     * mesma pergunta que os alarmes fazem, para os dois nao divergirem. */
    return examFlowPatientConnected();
}

static const float SIM_CO2_AR_PCT      = 0.03f;   /* revisao de 22/09/2026 */
static const float SIM_FLUXO_REPOUSO_L = 0.5f;    /* idem, L/min */

static bool simPoll(sensorReading_t * out)
{
    garanteFonte();
    uint32_t k = ++simSeq;
    const uint32_t amostra = ((k - simSeqInicio - 1u) / quadrosPorAmostra())
                             % (uint32_t)fonte.linhas.size();
    const ExameLinha & r = fonte.linhas[(int)amostra];

    if(!simPacienteLigado()) {
        /* O ar, e nao o paciente: sem consumo, sem producao de CO2. */
        out->VO2   = 0.0f;
        out->VCO2  = 0.0f;
        out->FiO2  = r.FiO2;
        out->FeO2  = r.FiO2;
        out->FeCO2 = SIM_CO2_AR_PCT;
        out->VE    = SIM_FLUXO_REPOUSO_L;
        out->FR    = 0u;
        out->VT    = 0u;
        out->seq   = k;
        out->fault = false;
        return !simMuted;
    }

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
    garanteFonte();
    /* reiniciar a camada de sensores recomeca o exame corrente do inicio */
    simSeq = 0;
    simSeqInicio = 0;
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
    garanteFonte();
    return (uint32_t)fonte.linhas.size();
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

    /* PEN-142: quem grava em laco fechado tem de PEDIR a leitura do paciente
     * (ver simPacienteLigado). Isto roda no arranque, sem exame ao vivo, e
     * gravava o ar: VO2 e VCO2 zero o exame inteiro -- e o simCvPct devolve 0
     * com media zero, entao as amostras de ar da 30a em diante saiam marcadas
     * "estavel". O valor anterior volta no fim: o resto do simulador segue a
     * regra real. */
    const bool pacienteAntes = simPacienteSempre;
    simPacienteSempre = true;

    for(uint32_t i = 0; i < N; i++) {
        /* Uma amostra do exame = 10 s = 20 quadros de 500 ms. Chamar uma vez so
         * por amostra andaria um vigesimo de linha por amostra, e o exame de
         * demonstracao sairia com a mesma linha repetida vinte vezes. */
        for(uint32_t q = 0; q < quadrosPorAmostra(); q++) sensorsTick(LOOP_POLL_MS);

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
        /* PEN-142: e amostra sem consumo nao e estado estacionario. O simCvPct
         * da 0 com media zero; sem esta guarda, se a leitura voltar a ser o
         * ar por qualquer caminho, ela sai "estavel" de novo, calada. */
        bool janelaComPaciente = true;
        for(uint32_t k = 0; k < JANELA; k++)
            if(!(hVO2[k] > 0.0f) || !(hVCO2[k] > 0.0f)) janelaComPaciente = false;
        bool estavel = (i + 1 >= JANELA) && janelaComPaciente &&
                       simCvPct(hVO2,  JANELA) <= 10.0f &&
                       simCvPct(hVCO2, JANELA) <= 10.0f;
        s.flags = estavel ? EXAM_FLAG_STEADY : 0;
        if(i == 60) s.flags |= EXAM_FLAG_MARKER;

        examStoreAppend(&s);
    }
    simPacienteSempre = pacienteAntes;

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
    /* Paciente de demonstracao, para o cabecalho e o predito nao ficarem vazios.
     *
     * Desde 22/09/2026 (decisao do Thiago): masculino, 42 anos, 170 cm, 80 kg,
     * com o predito valido. Antes nao havia nascimento, e a tela dizia
     * "predito indisponivel". O nascimento sai do ANO CORRENTE (1o de janeiro,
     * 42 anos antes), e nao de uma data fixa: com data fixa o paciente faria 43
     * sozinho no ano que vem, e a bateria que confere os 42 passaria hoje e
     * quebraria depois. O nome deixou de ser "Demo Ventilador": o simulador
     * abre em Espontaneo, e o nome contradizia a tela. */
    snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "Demo Espont\u00e2neo");
    snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth), "01/01/%04d",
             QDate::currentDate().year() - 42);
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
