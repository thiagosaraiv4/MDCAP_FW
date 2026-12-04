/**
 * @file sensors.c
 * @brief Entrada de dados dos sensores (FW06).
 */

#include "app.h"
#include "sensors.h"
#include "alarms.h"
#include "gui/calorimeter.h"
#include "calibration.h"   /* calFactorsIsMeasurable */

static const sensorBackend_t * be;

static bool     linkUp;

/* A ultima leitura recebida era finita?
 *
 * Comeca TRUE, e isso e escolha: antes do primeiro quadro nao ha leitura para
 * acusar, e nascer false somaria um alarme de sinal ruim ao de enlace caido,
 * que ja diz o que houve. O ALARM_TECH_SIGNAL_BAD so e avaliado com linkUp. */
static bool     ultimaLeituraFinita = true;
/* Finita E sem fault: o que conta como medida (decisao 6 do RT). */
static bool     ultimaLeituraAceita = true;

static uint32_t sinceFrameMs;
static uint32_t validadeMs = SENSOR_TIMEOUT_MS;   /* do ultimo quadro */
static uint32_t frameCount;
static uint32_t lostCount;
static uint32_t repeatCount;   /* PEN-109 */
static uint32_t resyncCount;   /* PEN-109 */
static uint32_t lastSeq;
static bool     haveSeq;

void sensorsSetBackend(const sensorBackend_t * b)
{
    be = b;
}

void sensorsInit(void)
{
    linkUp       = false;
    sinceFrameMs = 0;
    validadeMs   = SENSOR_TIMEOUT_MS;
    frameCount   = 0;
    lostCount    = 0;
    repeatCount  = 0;
    resyncCount  = 0;
    lastSeq      = 0;
    haveSeq      = false;

    /* Volta a true junto com o resto: reiniciar o modulo nao pode herdar a
     * acusacao de uma leitura ruim de antes do reinicio. */
    ultimaLeituraFinita = true;
    ultimaLeituraAceita = true;

    if(be && be->init) be->init();

    /* Comeca com o enlace declarado caido, e nao "ok ate prova em contrario":
     * antes do primeiro quadro nao ha nada que sustente dizer que o sensor
     * responde. */
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
}

/* Limite numerico da derivacao (R-5). Nao e limite clinico: e a fronteira do
 * que a conta aguenta. */
#define DERIVE_VO2_MIN  1.0f     /* mL/min: abaixo disso VCO2/VO2 nao significa nada */

/** Deriva o que a aplicacao usa mas o sensor nao entrega.
 *
 *  RQ e REE nao vem do MAG4: sao calculados a partir de VO2 e VCO2. Ficam aqui
 *  e nao na tela para que exista uma resposta so — a tela, o arquivo do exame
 *  e o CSV precisam concordar sobre qual REE foi medido em cada instante. */
static void derive(void)
{
    const float vo2  = hmbl.sensorData.VO2;
    const float vco2 = hmbl.sensorData.VCO2;

    /* SO COM CONSUMO MEDIDO (R-5, 08/10/2026).
     *
     * A guarda era "VO2 > 0": um VO2 positivo e minusculo passava, o RQ ia a
     * +Inf, e de la saiam conversoes de float para inteiro fora da faixa, que
     * em C sao comportamento indefinido. E com VO2 = 0 o REE continuava
     * diferente de zero (1,59 x VCO2): gasto energetico sem consumo de
     * oxigenio, somado na energia acumulada do exame.
     *
     * Abaixo de DERIVE_VO2_MIN, ou com VCO2 negativo, nao ha quociente nem
     * gasto a mostrar: os dois valem zero, que a plausibilidade recusa durante
     * o exame (RQ < 0,60). A entrada ja chega limitada em modulo (ver
     * leituraFinita, abaixo), entao o que sai daqui e sempre finito: RQ <= 1e6
     * e REE <= 7,3e6. */
    if(vo2 >= DERIVE_VO2_MIN && vco2 >= 0.0f) {
        hmbl.sensorData.RQ = vco2 / vo2;
        /* Weir abreviada, sem o termo de nitrogenio urinario: o erro fica
         * abaixo de 2%. O nitrogenio digitado (D-20) entra so nos substratos;
         * usa-lo aqui e decisao aberta (DOC-SW-10). O 1,44 converte mL/min em
         * L/dia. */
        hmbl.sensorData.REE = (3.941f * vo2 + 1.106f * vco2) * 1.44f;
    }
    else {
        hmbl.sensorData.RQ  = 0.0f;
        hmbl.sensorData.REE = 0.0f;
    }
}

/**
 * A leitura inteira e finita?
 *
 * BARREIRA DA RAIZ. Ate 06/09/2026 o apply() copiava os oito campos sem olhar,
 * e um NaN vindo do sensor entrava direto no hmbl.sensorData -- de onde
 * contaminava o RQ e o REE no derive(), o registro do exame e a tela, e, o que
 * e pior, DESLIGAVA o alarme: `v < min` e `v > max` sao ambos falsos com NaN.
 *
 * Predicado compartilhado, e nao um isfinite() solto: calFactorsIsMeasurable()
 * vive atras de um #error contra -ffast-math, que podaria a checagem calada.
 */
static bool leituraFinita(const sensorReading_t * r)
{
    /* SO OS SEIS FLOATS. VT e FR sao uint16_t (ver sensorReading_t): passa-los
     * por aqui converteria para float, daria sempre finito, e faria o leitor
     * acreditar numa checagem que nao existe. Inteiro nao tem NaN. */
    /* FINITA E DE MODULO POSSIVEL: calFactorsIsMeasurable() recusa tambem o que
     * passa de CAL_MEASURABLE_ABS_MAX (1e6). "Finito" so nao bastaria: 3e38 e
     * finito, e (int32_t)3e38 e tao indefinido quanto (int32_t)NaN. A bateria
     * so ganhou caso para isto no sensor em 08/10/2026 (R-5).
     *
     * O SINAL NAO E COBRADO AQUI, de proposito (R-5). Um analisador lendo o ar
     * pode entregar VO2 ou fluxo um pouco abaixo de zero, por ruido; recusar o
     * quadro inteiro congelaria a tela nos ultimos valores e acenderia alarme
     * tecnico na tela inicial. Durante o exame quem julga o sinal e a
     * plausibilidade (calorimeter.c: VO2 >= 30, RQ >= 0,60), e fora dele o
     * derive() ja nao faz conta com valor negativo. Fechar isto pede o contrato
     * do MAG4 (R-6). */
    return calFactorsIsMeasurable(r->VO2)   && calFactorsIsMeasurable(r->VCO2)  &&
           calFactorsIsMeasurable(r->FiO2)  && calFactorsIsMeasurable(r->FeO2)  &&
           calFactorsIsMeasurable(r->FeCO2) && calFactorsIsMeasurable(r->VE);
}

static void apply(const sensorReading_t * r)
{
    hmbl.sensorData.VO2   = r->VO2;
    hmbl.sensorData.VCO2  = r->VCO2;
    hmbl.sensorData.FiO2  = r->FiO2;
    hmbl.sensorData.FeO2  = r->FeO2;
    hmbl.sensorData.FeCO2 = r->FeCO2;
    hmbl.sensorData.VE    = r->VE;
    hmbl.sensorData.VT    = r->VT;
    hmbl.sensorData.FR    = r->FR;
    derive();
}

/* Sinal ruim so com o enlace de pe (ver o comentario no fim de sensorsTick).
 * Chamada tambem pelo caminho do sequencial repetido, que sai antes. */
static void reavaliaSinalRuim(void)
{
    alarmsSetCondition(ALARM_TECH_SIGNAL_BAD,
                       linkUp && (!ultimaLeituraFinita || !calorimeterSignalOk()));
}

void sensorsTick(uint32_t dtMs)
{

    /* Zerado: quem nao preenche validoMs tem de valer o padrao, e nao lixo. */
    sensorReading_t r = {0};

    if(be && be->poll && be->poll(&r)) {
        /* Buraco no sequencial e quadro perdido no caminho. Nao derruba o
         * enlace — perder um quadro entre dezenas e normal em serial; o que
         * interessa e a contagem subindo, que a tela de servico mostra. */
        /* SEQUENCIAL REPETIDO (PEN-109): o backend devolveu o MESMO quadro.
         * Sensor vivo mas congelado nao e quadro novo: nao renova o enlace,
         * nao e aplicado e so e contado. Se so vier repetido, a validade do
         * ultimo quadro bom vence e o SENSOR_LINK acende, como no enlace
         * caido. O MAG nao cai aqui: o sequencial dele e nosso, um por quadro
         * (magSensor.c). */
        if(haveSeq && r.seq == lastSeq) {
            repeatCount++;
            sinceFrameMs += dtMs;
            if(sinceFrameMs >= validadeMs) linkUp = false;
            alarmsSetCondition(ALARM_TECH_SENSOR_LINK, !linkUp);
            /* Revisao de 03/12/2026: sem isto o sinal ruim de um quadro nao
             * finito anterior ficava aceso depois da queda do enlace, e eram
             * dois alarmes tecnicos para uma causa so. */
            reavaliaSinalRuim();
            return;
        }

        /* Buraco pequeno e quadro perdido no caminho. Sequencial que volta ou
         * pula mais que SENSOR_SALTO_MAX e o sensor recomecando (ou um
         * sequencial corrompido): ressincroniza sem somar perdidos -- antes um
         * so quadro corrompido somava ate ~4e9 a contagem (PEN-109). */
        if(haveSeq) {
            if(r.seq > lastSeq && r.seq - lastSeq - 1u <= SENSOR_SALTO_MAX)
                lostCount += (r.seq - lastSeq - 1u);
            else
                resyncCount++;
        }
        lastSeq = r.seq;
        haveSeq = true;

        frameCount++;
        sinceFrameMs = 0;
        linkUp       = true;

        /* Vale tambem para o quadro com fault ou recusado: ele prova que o MAG
         * esta vivo, e quem diz que nao ha medida e ultimaLeituraAceita. */
        validadeMs = r.validoMs;
        if(validadeMs < SENSOR_TIMEOUT_MS)      validadeMs = SENSOR_TIMEOUT_MS;
        if(validadeMs > SENSOR_VALIDADE_MAX_MS) validadeMs = SENSOR_VALIDADE_MAX_MS;

        /* NAO APLICA leitura com valor nao-finito: hmbl.sensorData fica com os
         * ultimos valores aceitos -- mesma politica do enlace caido, logo
         * abaixo. Aplicar e depois acusar deixaria o NaN gravado no exame e nos
         * graficos antes de qualquer alarme subir.
         *
         * Os ultimos aceitos NAO SAO LEITURA (R16-01, 16/10/2026). Ate aqui
         * eles seguiam na tela como se fossem de agora, e a amostra do exame
         * saia sem motivo de invalidez: a plausibilidade julgava os valores
         * congelados, que sao plausiveis. Quem pergunta agora e
         * sensorsReadingCurrent(). */
        ultimaLeituraFinita = leituraFinita(&r);
        /* QUADRO COM FAULT NAO E MEDIDA (decisao 6 do RT, 18/11/2026,
         * DOC-SW-15, AUD-CORE-APP-016, RS-MED-11). O sensor dizendo que nao
         * confia no que mediu so acendia ALARM_TECH_SENSOR_FAIL: os numeros
         * seguiam em cor normal, a energia somava, e a amostra saia "estavel"
         * com o motivo "sensor". Agora vale a regra do quadro recusado: nao e
         * aplicado, e sensorsReadingCurrent() fica falso. O alarme continua o
         * de falha do sensor, e nao o de sinal ruim, que diria outra causa.
         * A confirmar com o contrato do MAG4. */
        ultimaLeituraAceita = ultimaLeituraFinita && !r.fault;
        if(ultimaLeituraAceita) apply(&r);

        alarmsSetCondition(ALARM_TECH_SENSOR_FAIL, r.fault);
    }
    else {
        sinceFrameMs += dtMs;
        if(sinceFrameMs >= validadeMs) linkUp = false;
    }

    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, !linkUp);

    /* Plausibilidade e a segunda barreira, depois do que o sensor diz de si.
     * Vale mesmo com o enlace saudavel: sensor pode responder bonito e estar
     * medindo ar ambiente por circuito desconectado.
     *
     * Com o enlace caido nao se avalia: o que esta em hmbl.sensorData sao os
     * ultimos valores aceitos, e acusa-los de implausiveis somaria um alarme
     * redundante ao de comunicacao, que ja diz o que houve. */
    /* A leitura recusada por nao-finita TEM de acender o sinal ruim por conta
     * propria: como ela nao foi aplicada, o calorimeterSignalOk() continuaria
     * julgando os valores ANTIGOS, que sao plausiveis, e o alarme nunca subiria.
     * Foi exatamente esse buraco que a auditoria de 06/09/2026 achou. */
    reavaliaSinalRuim();
}

void sensorsDescartaAnterior(void)
{
    if(validadeMs <= SENSOR_TIMEOUT_MS) return;

    linkUp     = false;
    validadeMs = SENSOR_TIMEOUT_MS;
    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true);
}

bool     sensorsLinkUp(void)       { return linkUp; }
bool     sensorsReadingCurrent(void) { return linkUp && ultimaLeituraAceita; }
/* So o nao-finito (R16-01). O quadro com fault tambem nao e medida, mas
 * nao e "sinal ruim": tem alarme proprio (ALARM_TECH_SENSOR_FAIL) e motivo
 * proprio na amostra (EXAM_WHY_SENSOR). Com o Aceita aqui, a monitoracao o
 * julgava sinal comprometido, a amostra saia "implausivel" e o SIGNAL_BAD
 * acendia junto (revisao de 18/11/2026, achado M1 do E-decisoes-rt). */
bool     sensorsFrameRejected(void)  { return linkUp && !ultimaLeituraFinita; }
uint32_t sensorsFrameCount(void)   { return frameCount; }
uint32_t sensorsLostCount(void)    { return lostCount; }
uint32_t sensorsRepeatCount(void)  { return repeatCount; }
uint32_t sensorsResyncCount(void)  { return resyncCount; }
uint32_t sensorsMsSinceFrame(void) { return sinceFrameMs; }

void sensorsResetStats(void)
{
    /* Nao mexe em lastSeq/haveSeq: contador e estatistica, sequencial e estado
     * do enlace. Zerando os dois juntos, o primeiro quadro depois de "zerar
     * contadores" na tela de servico nunca contava perda — justamente o quadro
     * em que o tecnico esta olhando. */
    frameCount  = 0;
    lostCount   = 0;
    repeatCount = 0;
    resyncCount = 0;
}
