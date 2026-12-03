/**
 * @file alarms.c
 * @brief Motor de alarmes (FW03).
 */

#include "app.h"
#include "alarms.h"
#include "audio.h"
#include "examFlow.h"
#include "calibration.h"
#include "i18n.h"
#include "sensors.h"

/* ---------------------------------------------------------------------------
 * Tabela de condicoes fisiologicas
 *
 * Quais variaveis viram alarme e com que prioridade. A prioridade e do
 * PARAMETRO e nao do limite: FiO2 fora da faixa e alta porque significa
 * mistura errada chegando ao paciente; RQ fora da faixa e media porque quase
 * sempre e problema de medida ou de dieta, nao risco imediato.
 *
 * Os LIMIARES nao estao aqui — vem de hmbl.settings.Alarms[], preenchidos
 * pela planilha de ERU quando ela chegar. Esta tabela diz o que e grave; a
 * configuracao diz onde a fronteira fica.
 * ------------------------------------------------------------------------- */
/* As mensagens sao IDS da tabela de traducao, nao literais.
 *
 * Antes eram literais em portugues aqui dentro — e as MESMAS frases ja
 * existiam traduzidas em i18n.c, sem ninguem usar. A faixa de alarme da barra
 * de status ficava em portugues com a interface em ingles ou espanhol. Duas
 * copias do mesmo texto e uma so em uso e o jeito mais confiavel de manter uma
 * delas errada. */
typedef struct {
    sensor_t        var;
    alarmPriority_t prio;
    strId_t         lowMsg;
    strId_t         highMsg;
} physRule_t;

static const physRule_t physRule[] = {
    { FiO2,  ALARM_PRIO_HIGH,   STR_AL_FIO2_LOW, STR_AL_FIO2_HIGH },
    { VO2,   ALARM_PRIO_MEDIUM, STR_AL_VO2_LOW,  STR_AL_VO2_HIGH  },
    { VCO2,  ALARM_PRIO_MEDIUM, STR_AL_VCO2_LOW, STR_AL_VCO2_HIGH },
    { REE,   ALARM_PRIO_MEDIUM, STR_AL_REE_LOW,  STR_AL_REE_HIGH  },
    { RQ,    ALARM_PRIO_MEDIUM, STR_AL_RQ_LOW,   STR_AL_RQ_HIGH   },
    { FR,    ALARM_PRIO_MEDIUM, STR_AL_FR_LOW,   STR_AL_FR_HIGH   },
};
#define PHYS_RULE_N (sizeof(physRule) / sizeof(physRule[0]))

/* Condicoes tecnicas: prioridade fixa e mensagem fixa. */
static const struct {
    alarmPriority_t prio;
    strId_t         msg;
} techRule[ALARM_TECH_COUNT] = {
    [ALARM_TECH_SENSOR_LINK]   = { ALARM_PRIO_HIGH,   STR_AL_SENSOR_LINK },
    [ALARM_TECH_SENSOR_FAIL]   = { ALARM_PRIO_HIGH,   STR_AL_SENSOR_FAIL },
    [ALARM_TECH_SIGNAL_BAD]    = { ALARM_PRIO_MEDIUM, STR_AL_SIGNAL_BAD },
    [ALARM_TECH_CALIB_EXPIRED] = { ALARM_PRIO_LOW,    STR_AL_CALIB_EXPIRED },
    /* MEDIA e nao ALTA, ainda que perder exame doa.
     *
     * A prioridade da norma mede consequencia do ATRASO em responder, e o
     * paciente nao corre risco aqui: quem corre e o dado. Media pede resposta
     * pronta, que e o certo — cada minuto sem responder e mais amostra
     * perdida. A atribuicao definitiva pertence a analise de risco, nao a
     * este arquivo; mudar e uma linha. */
    [ALARM_TECH_STORAGE_FAIL]  = { ALARM_PRIO_MEDIUM, STR_AL_STORAGE_FAIL },
    /* BAIXA, e a razao e a mesma que faz esta condicao existir.
     *
     * O equipamento continua medindo e continua alarmando — so que pelos
     * limites de fabrica, e nao pelos que alguem ajustou para este paciente.
     * Nao ha nada a fazer em segundos, ha o que conferir antes do proximo
     * exame: e a definicao de "ciente" da norma, a mesma da calibracao
     * vencida.
     *
     * O que ela NAO pode ser e ausente. Limite que voltou ao padrao so
     * apareceria no dia em que o alarme deixasse de tocar, e ai a informacao
     * chega tarde. */
    [ALARM_TECH_LIMITS_LOST]   = { ALARM_PRIO_LOW,    STR_AL_LIMITS_LOST },
    /* BAIXA, pela mesma razao da de cima (R16-13, decisao D-13 de 16/10/2026).
     * O aparelho segue medindo e alarmando com o que o operador ajustou; o que
     * se perde e o ajuste, no proximo arranque, quando voltariam os valores
     * antigos sem aviso nenhum. Ate 16/10 a falha de gravacao de limites,
     * ajustes e calibracao so existia no retorno, que ninguem lia. */
    [ALARM_TECH_CONFIG_SAVE]   = { ALARM_PRIO_LOW,    STR_AL_CONFIG_SAVE },
    /* BAIXA (R16-11, decisao D-15 de 16/10/2026). O aparelho mede e alarma do
     * mesmo jeito; o que falta e a data: o exame sai sem data, o predito que
     * pede idade fica indisponivel e a idade da calibracao nao e julgada. Nada
     * a fazer em segundos, e sim acertar a data e a hora antes de seguir. */
    [ALARM_TECH_CLOCK_UNSET]   = { ALARM_PRIO_LOW,    STR_AL_CLOCK_UNSET },
};

/* Blocos de configuracao cuja ultima gravacao falhou: um bit por
 * alarmConfigBlock_t. Ver alarmsReportConfigSave(). */
static uint8_t cfgSaveFailed;

/* Valores de partida. Mesmas variaveis do physRule, pela mesma razao: oferecer
 * limite para o que o motor nao vigia seria oferecer um ajuste que nao faz
 * nada.
 *
 * O teto de 60% na FiO2 tem motivo tecnico alem do clinico: acima disso a
 * calorimetria indireta perde confiabilidade, porque a transformacao de
 * Haldane amplifica o erro quando a fracao de O2 e alta. */
static const alarmSuggestion_t suggestion[] = {
    { FiO2,  18,   60 },
    { VO2,  100,  500 },
    { VCO2,  80,  450 },
    { REE,  800, 3000 },
    { RQ,    65,  130 },   /* centesimos: 0,65 a 1,30 */
    { FR,     8,   35 },
};
#define SUGGESTION_N (sizeof(suggestion) / sizeof(suggestion[0]))

const alarmSuggestion_t * alarmsSuggestions(uint32_t * n)
{
    if(n) *n = SUGGESTION_N;
    return suggestion;
}

void alarmsApplySuggestions(bool enable)
{
    for(uint32_t i = 0; i < SUGGESTION_N; i++) {
        sensor_t v = suggestion[i].var;
        hmbl.settings.Alarms[v].min = suggestion[i].min;
        hmbl.settings.Alarms[v].max = suggestion[i].max;
        if(enable) {
            hmbl.settings.Alarms[v].minEnable = true;
            hmbl.settings.Alarms[v].maxEnable = true;
        }
    }
}

/* ---------------------------------------------------------------------------
 * Estado
 * ------------------------------------------------------------------------- */

static bool techActive[ALARM_TECH_COUNT];

static alarmPriority_t topPrio;
static strId_t         topMsg;
static bool            topMsgValid;
static uint32_t        activeCount;

static uint32_t silenceLeftMs;
static uint32_t flashAccMs;
static bool     flashState;

/* Padrao sonoro: rajada de N pulsos, pausa, repete. */
static uint32_t toneAccMs;
static uint8_t  tonePulse;
static bool     toneOn;

/** Meio periodo do pisca, por prioridade.
 *
 *  A norma pede taxas distintas para que o nivel seja reconhecivel sem ler o
 *  texto: alta pisca depressa (~2 Hz), media devagar (~0,6 Hz), baixa fica
 *  acesa sem piscar. */
static uint32_t flashHalfPeriod(alarmPriority_t p)
{
    switch(p) {
    case ALARM_PRIO_HIGH:   return 250;
    case ALARM_PRIO_MEDIUM: return 800;
    default:                return 0;   /* aceso continuo */
    }
}

/** Pulsos por rajada, por prioridade. */
static uint8_t burstPulses(alarmPriority_t p)
{
    switch(p) {
    case ALARM_PRIO_HIGH:   return 10;
    case ALARM_PRIO_MEDIUM: return 3;
    case ALARM_PRIO_LOW:    return 1;
    default:                return 0;
    }
}

/** Intervalo entre rajadas. Alta repete rapido; baixa avisa uma vez e cala. */
static uint32_t burstGapMs(alarmPriority_t p)
{
    switch(p) {
    case ALARM_PRIO_HIGH:   return 4000;
    case ALARM_PRIO_MEDIUM: return 12000;
    default:                return 0;   /* nao repete */
    }
}

#define PULSE_ON_MS   150
#define PULSE_OFF_MS  120

/* Alturas dos pulsos.
 *
 * A norma distingue prioridade tambem pela ALTURA, nao so pelo numero de
 * pulsos: com o alto-falante longe ou o ambiente ruidoso, contar pulsos falha
 * e reconhecer o timbre nao. Alta usa um padrao descendente-ascendente que
 * chama mais atencao; media, tres notas iguais mais graves; baixa, uma nota.
 *
 * Isto so passou a fazer sentido agora: com o DAC do STM32 no lugar do PWM do
 * capnografo, da para escolher a frequencia de cada pulso. */
#define FREQ_HIGH_A   880
#define FREQ_HIGH_B   660
#define FREQ_MEDIUM   523
#define FREQ_LOW      440

static uint16_t pulseFreq(alarmPriority_t p, uint8_t idx)
{
    switch(p) {
    /* C-C-C--C-C: as duas ultimas notas do padrao alto sobem de novo. */
    case ALARM_PRIO_HIGH:   return (idx >= 3) ? FREQ_HIGH_A : FREQ_HIGH_B;
    case ALARM_PRIO_MEDIUM: return FREQ_MEDIUM;
    default:                return FREQ_LOW;
    }
}

/** Volume efetivo. O minimo de 10% vem do slider e existe porque silenciar o
 *  alarme por configuracao contraria a IEC 60601-1-8. */
static uint8_t effectiveVolume(void)
{
    uint8_t v = hmbl.settings.general.volume;
    return (v < 10) ? 10 : v;
}

void alarmsInit(void)
{
    for(uint32_t i = 0; i < ALARM_TECH_COUNT; i++) techActive[i] = false;
    cfgSaveFailed = 0u;
    topPrio       = ALARM_PRIO_NONE;
    topMsg        = STR_COUNT;
    topMsgValid   = false;
    activeCount   = 0;
    silenceLeftMs = 0;
    flashAccMs    = 0;
    flashState    = false;
    toneAccMs     = 0;
    tonePulse     = 0;
    toneOn        = false;
    audioInit();
}

void alarmsSetCondition(alarmTech_t id, bool active)
{
    if(id < ALARM_TECH_COUNT) techActive[id] = active;
}

void alarmsReportConfigSave(alarmConfigBlock_t block, bool failed)
{
    if((uint32_t)block >= 8u) return;
    const uint8_t bit = (uint8_t)(1u << (uint32_t)block);
    if(failed) cfgSaveFailed = (uint8_t)(cfgSaveFailed | bit);
    else       cfgSaveFailed = (uint8_t)(cfgSaveFailed & (uint8_t)~bit);
    techActive[ALARM_TECH_CONFIG_SAVE] = (cfgSaveFailed != 0u);
}

/** Valor atual da variavel, na mesma unidade em que o limite e guardado. */
static float readVar(sensor_t v)
{
    switch(v) {
    case FiO2:  return hmbl.sensorData.FiO2;
    case VO2:   return hmbl.sensorData.VO2;
    case VCO2:  return hmbl.sensorData.VCO2;
    case REE:   return hmbl.sensorData.REE;
    /* RQ e adimensional e os limites sao inteiros; guarda-se em centesimos,
     * como ja se faz no grafico. */
    case RQ:    return hmbl.sensorData.RQ * 100.0f;
    case FR:    return (float)hmbl.sensorData.FR;
    default:    return 0.0f;
    }
}

/**
 * O aparelho esta medindo um paciente agora?
 *
 * So nesses casos hmbl.sensorData representa alguem: em READY a tela de
 * monitoracao mostra os valores ao vivo, em RECORDING eles estao sendo
 * gravados, e no exame encerrado pelo teto de 24 h o paciente segue ligado
 * (D-10). No FINISHED pelo operador a mascara saiu (D-1); ate 16/10/2026 este
 * paragrafo ainda dizia que o FINISHED contava, desde antes da D-1.
 *
 * Os outros tres nao: em IDLE nao ha paciente, em SETUP se preenche o
 * cadastro, e em CALIBRATING os analisadores estao lendo AR AMBIENTE ou gas de
 * referencia — julgar isso contra limite de paciente e o caso mais claro de
 * alarme falso que este aparelho pode produzir.
 *
 * Nao ha risco de calar alarme com a tela de monitoracao a frente:
 * examFlowEnterMonitoring() move o estado para READY ao abrir a tela, entao
 * dado ao vivo na tela e estado IDLE nao coexistem. A excecao e o exame
 * encerrado, que desde a decisao D-12 (16/10/2026) continua encerrado ao
 * "Retomar": ali a D-1 vale de proposito, e o encerrado pelo teto segue com o
 * paciente ligado (D-10).
 *
 * PUXADO e nao empurrado, ao contrario das condicoes tecnicas. Empurrar por
 * alarmsSetPhysiologicalEnabled() em cada transicao seria mais coerente com o
 * resto deste arquivo, e bastaria esquecer UMA das seis transicoes do
 * examFlow para o aparelho ficar sem alarme fisiologico sem que nada acuse.
 * Perguntar nao se esquece.
 */
static bool measuringPatient(void)
{
    /* Pelo contexto unico do examFlow (R-2). FINISHED saiu em 25/09/2026, pela
     * decisao D-1: exame finalizado, mascara retirada, e o ar ambiente dispararia
     * VO2, VCO2 e REE baixos sem motivo clinico.
     *
     * O ENCERRADO PELO TETO DE 24 H VOLTOU (R16-03, decisao D-10 de 16/10/2026).
     * Ali ninguem tirou a mascara: o teto finaliza sozinho, e com o paciente
     * ventilado um alarme de FiO2 ativo apagava na 24a hora. Quem diz se ha
     * paciente e examFlowPatientConnected(). */
    return examFlowPatientConnected();
}

alarmPriority_t alarmsHighestTech(void)
{
    alarmPriority_t best = ALARM_PRIO_NONE;

    /* Calculado na hora, e nao guardado junto do topPrio: sao dois estados para
     * manter em sincronia e um so tem dono claro. O laco e de seis entradas. */
    for(uint32_t i = 0; i < ALARM_TECH_COUNT; i++)
        if(techActive[i] && techRule[i].prio > best) best = techRule[i].prio;

    return best;
}

/**
 * Calibracao vencida: condicao DERIVADA, e nao evento.
 *
 * Ate 18/08/2026 `ALARM_TECH_CALIB_EXPIRED` existia na tabela, tinha texto nos
 * tres idiomas e aparecia numa captura — e NINGUEM o levantava. So o simulador
 * o acionava, nas telas de demonstracao. Num exame de bancada isso era lacuna;
 * no modo continuo e o problema central, porque a deriva do sensor ao longo de
 * dias e certa e ninguem seria avisado.
 *
 * Fica aqui e nao num driver porque nao ha evento nenhum a comunicar: a
 * condicao e "o relogio andou". Quem depende de alguem lembrar de avisar volta
 * a nao avisar.
 *
 * NUNCA CALIBRADO nao levanta este alarme. "Vencida" afirma que houve
 * calibracao e que ela expirou; para quem nunca calibrou, a tela de Servico ja
 * diz "nunca calibrado" e o cartao da tela inicial ja segura o exame. Alarme
 * com texto errado e pior que alarme ausente — ensina a desconfiar do painel.
 */
static void evaluateCalibrationAge(void)
{
    uint32_t feita = calFactorsLastEpoch();
    uint32_t agora = appNowEpoch();

    /* Sem relogio valido (RTC nao acertado) nao da para julgar idade nenhuma;
     * inventar "vencida" a partir de epoch zero acusaria o aparelho de algo que
     * ele nao fez. */
    if(feita == 0u || agora == 0u || agora < feita) {
        alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED, false);
        return;
    }

    alarmsSetCondition(ALARM_TECH_CALIB_EXPIRED,
                       (agora - feita) > (CAL_VALIDITY_H * 3600u));
}

/**
 * Relogio sem hora valida (R16-11, decisao D-15 de 16/10/2026).
 *
 * appNowEpoch() devolve 0 com o dominio de backup perdido e com ano antes de
 * APP_CLOCK_YEAR_MIN, que e o 01/01/2000 a que o RTC volta. Sem o alarme, o
 * aparelho seguia gravando exames sem data e calculando predito sem idade, e
 * nada dizia por que. PUXADO, como a idade da calibracao: a condicao e "o
 * relogio esta assim", nenhum evento a anuncia, e acertar a hora a apaga no
 * tique seguinte.
 */
static void evaluateClock(void)
{
    alarmsSetCondition(ALARM_TECH_CLOCK_UNSET, appNowEpoch() == 0u);
}

/** Percorre tecnicas e fisiologicas e guarda a mais grave. */
static void evaluate(void)
{
    alarmPriority_t best  = ALARM_PRIO_NONE;
    strId_t         msg   = STR_COUNT;
    bool            valid = false;
    uint32_t        n     = 0;

    for(uint32_t i = 0; i < ALARM_TECH_COUNT; i++) {
        if(!techActive[i]) continue;
        n++;
        if(techRule[i].prio > best) {
            best = techRule[i].prio; msg = techRule[i].msg; valid = true;
        }
    }

    /* As tecnicas acima valem sempre — sensor mudo e sensor mudo com ou sem
     * exame. As fisiologicas nao: comparar limite de paciente contra numero que
     * nao veio de paciente nenhum produz alarme permanente em repouso, e alarme
     * permanente e o que ensina a ignorar alarme. */
    const uint32_t physN = measuringPatient() ? PHYS_RULE_N : 0u;

    for(uint32_t i = 0; i < physN; i++) {
        const physRule_t * r = &physRule[i];
        /* FR so com ventilador (decisao D-2 de 25/09/2026). O modo Espontaneo
         * nao mede nem mostra FR: julgar um limite sobre ela dava alarme de FR
         * baixa continuo, de um numero que nao esta na tela. */
        if(r->var == FR && hmbl.monitor.testMode != MODE_VENTILATOR) continue;
        float v = readVar(r->var);

        if(hmbl.settings.Alarms[r->var].minEnable &&
           v < (float)hmbl.settings.Alarms[r->var].min) {
            n++;
            if(r->prio > best) { best = r->prio; msg = r->lowMsg; valid = true; }
        }
        if(hmbl.settings.Alarms[r->var].maxEnable &&
           v > (float)hmbl.settings.Alarms[r->var].max) {
            n++;
            if(r->prio > best) { best = r->prio; msg = r->highMsg; valid = true; }
        }
    }

    /* SEM MEDIDA DE AGORA, A TECNICA VAI A FRENTE DA FAIXA (decisao 7 do RT,
     * 18/11/2026, DOC-SW-15, AUD-CORE-APP-029, P-05).
     *
     * Sem leitura de agora, hmbl.sensorData guarda o ultimo valor ACEITO, e o
     * fisiologico segue comparando o limite com ele: a faixa dizia "FiO2 ..."
     * de um valor que nao existe mais, e o sinal ruim (medio) ficava atras
     * da FiO2 (alta). O operador reagia ao parametro, e nao ao sinal.
     *
     * O fisiologico continua ligado e contado, para nenhum alarme sumir; a
     * prioridade (cor e som) continua a mais alta de todas. Muda o TEXTO da
     * faixa: a condicao tecnica que diz por que nao ha medida. */
    if(!sensorsReadingCurrent()) {
        static const uint8_t semMedida[] = {
            ALARM_TECH_SENSOR_LINK, ALARM_TECH_SENSOR_FAIL, ALARM_TECH_SIGNAL_BAD,
        };
        alarmPriority_t pTec = ALARM_PRIO_NONE;
        for(uint32_t k = 0; k < sizeof(semMedida); k++) {
            const uint8_t id = semMedida[k];
            if(techActive[id] && techRule[id].prio > pTec) {
                pTec = techRule[id].prio;
                msg = techRule[id].msg;
                valid = true;
            }
        }
    }

    /* Subida de prioridade rearma o audio.
     *
     * Sem isto, silenciar um alarme medio calaria tambem o alarme alto que
     * surgisse nos dois minutos seguintes — o operador teria pausado uma coisa
     * e, sem saber, pausado outra mais grave. */
    if(best > topPrio) silenceLeftMs = 0;

    /* QUALQUER TROCA DE PRIORIDADE RECOMECA A RAJADA DO PRIMEIRO PULSO (achado
     * D5, 17/11/2026, para a subida; achado A-M1 da revisao de 18/11/2026,
     * para a descida). tonePulse vinha da prioridade de antes: a alta que
     * subia de uma baixa saia com 9 pulsos. Na descida era pior: com a alta
     * no 4o pulso e so uma baixa (1 pulso, sem repeticao) restando, driveTone
     * via a rajada "terminada" e voltava sem apagar o pulso aceso -- tom
     * continuo com um buzzer de verdade; restando uma media, a primeira rajada
     * dela era pulada e ela so soava 12 s depois. Pulso aceso da prioridade
     * velha e apagado aqui, para nao contar como o primeiro da nova. So a
     * SUBIDA rearma o audio pausado (acima). */
    if(best != topPrio) {
        if(toneOn) { audioPulseOff(); toneOn = false; }
        toneAccMs = 0;
        tonePulse = 0;
    }

    topPrio     = best;
    topMsg      = msg;
    topMsgValid = valid;
    activeCount = n;
}

/** Conduz a rajada sonora. */
static void driveTone(uint32_t dtMs)
{
    /* UMA porta para o mudo, e so uma: silenceLeftMs, que decai no tick.
     *
     * Ate 04/09/2026 havia um segundo termo aqui, `|| hmbl.monitor.silent` --
     * um sinalizador sem prazo, que alarmsAudioPaused() nao reportava, que a
     * subida de prioridade nao rearmava e que a guarda de "so arma com alarme
     * em curso" nao alcancava. Contornava AL-1, AL-2, AL-3 e AL-4 de uma vez,
     * dentro desta funcao.
     *
     * Nao chegou a fazer estrago: quem o punha em true era silent(), que nunca
     * teve chamador -- o sino da barra de status sempre apontou para
     * silenceEvent(), que chama alarmsSilence(). Era arma carregada, nao tiro
     * dado: bastava alguem amarrar um botao a silent(), coisa razoavel dado o
     * nome, e o mudo perpetuo voltava sem nada acusar.
     *
     * Saiu inteiro -- leitura, funcao, declaracao no cabecalho, campo e
     * inicializacao. Meia remocao deixaria a proxima pessoa reconstruindo o
     * caminho a partir do que sobrou. */
    if(topPrio == ALARM_PRIO_NONE || silenceLeftMs > 0) {
        if(toneOn) { audioPulseOff(); toneOn = false; }
        toneAccMs = 0;
        tonePulse = 0;
        return;
    }

    toneAccMs += dtMs;

    if(tonePulse >= burstPulses(topPrio)) {
        /* Rajada terminou: espera o intervalo e recomeca. Gap zero significa
         * "avisa uma vez", que e o caso da prioridade baixa. */
        uint32_t gap = burstGapMs(topPrio);
        if(gap == 0) return;
        if(toneAccMs >= gap) { toneAccMs = 0; tonePulse = 0; }
        return;
    }

    uint32_t step = toneOn ? PULSE_ON_MS : PULSE_OFF_MS;
    if(toneAccMs < step) return;

    /* Tira o passo, e nao zera (AUD-CORE-APP-019): com o tique de 100 ms do
     * produto, zerar arredondava 150 e 120 para 200 ms, e a rajada alta durava
     * 4 s, e nao 2,7. Assim cada pulso oscila um tique, e a media e a do projeto. */
    toneAccMs -= step;
    toneOn    = !toneOn;
    if(toneOn) audioPulseOn(pulseFreq(topPrio, tonePulse), effectiveVolume());
    else       audioPulseOff();
    if(!toneOn) tonePulse++;   /* pulso conta ao terminar */
}

void alarmsTick(uint32_t dtMs)
{
    evaluateClock();
    evaluateCalibrationAge();
    evaluate();

    if(silenceLeftMs > 0) {
        silenceLeftMs = (silenceLeftMs > dtMs) ? (silenceLeftMs - dtMs) : 0;
    }

    /* A pausa conta o tempo inteiro (PEN-088): com o laco atrasado, o produto
     * passa o tempo real, e os 120 s sao 120 s de relogio. O pisca e os pulsos
     * andam no maximo um tique por chamada. Depois de uma parada do laco, o
     * atraso inteiro sairia numa rajada de trocas: e melhor o padrao se
     * esticar do que o painel piscar no dobro da velocidade. */
    if(dtMs > ALARM_TICK_MS) dtMs = ALARM_TICK_MS;

    uint32_t half = flashHalfPeriod(topPrio);
    if(topPrio == ALARM_PRIO_NONE) {
        flashState = false;
        flashAccMs = 0;
    }
    else if(half == 0) {
        flashState = true;      /* baixa: aceso continuo */
    }
    else {
        flashAccMs += dtMs;
        /* Tira o meio periodo, e nao zera: ver driveTone (AUD-CORE-APP-019). */
        if(flashAccMs >= half) { flashAccMs -= half; flashState = !flashState; }
    }

    driveTone(dtMs);
}

void alarmsSilence(void)
{
    /* So arma com alarme em curso. Deixar armar no silencio daria ao operador
     * a impressao de ter blindado os proximos dois minutos, o que a norma nao
     * permite e o codigo nao faz. */
    if(topPrio == ALARM_PRIO_NONE) return;
    silenceLeftMs = ALARM_SILENCE_MS;
}

alarmPriority_t alarmsHighest(void)        { return topPrio; }
const char *    alarmsTopMessage(void)     { return topMsgValid ? TXT(topMsg) : NULL; }
uint32_t        alarmsActiveCount(void)    { return activeCount; }

bool alarmsTechActive(alarmTech_t id)
{
    return (id < ALARM_TECH_COUNT) ? techActive[id] : false;
}
bool            alarmsAudioPaused(void)    { return silenceLeftMs > 0; }
uint32_t        alarmsSilenceRemainingMs(void) { return silenceLeftMs; }
bool            alarmsFlashOn(void)        { return flashState; }
