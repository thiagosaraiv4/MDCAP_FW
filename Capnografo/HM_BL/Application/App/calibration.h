/**
 * @file calibration.h
 * @brief Fatores de calibracao dos analisadores de gases e suas faixas.
 *
 * TUDO AQUI SE CHAMA calFactors*, e nao calibration*, por um motivo concreto:
 * o testFlow.c ja tem calibrationLastEpoch() para a verificacao pre-exame, e
 * a primeira versao deste arquivo colidiu com ele no link. Dois conceitos
 * diferentes com o mesmo nome nao sao um problema de compilacao, sao um
 * problema de alguem chamar o errado.
 *
 * NAO e a tela de calibracao pre-exame do testFlow.c. Aquela verifica os tres
 * sensores antes de comecar um exame; esta guarda os FATORES resultantes da
 * calibracao periodica com gas de referencia, que valem por semanas.
 *
 * A tabela de fatores, as faixas aceitaveis e os valores de referencia vem do
 * manual do COSMED Q-NRG (edicao 4.2, "Calibration Results and References
 * values", pag. 54-55), que e o equipamento de referencia do projeto. Adotar a
 * mesma tabela nao e copia por conveniencia: sao os fatores que um analisador
 * de O2 e CO2 por celula tem de expor para o tecnico decidir se o aparelho
 * ainda mede, e faixas inventadas nao teriam com que ser comparadas em campo.
 *
 * O que NAO foi trazido do Q-NRG, de proposito:
 *
 *  - Pneumotacografo, soprador e turbina. Sao tres calibracoes de FLUXO, e o
 *    hardware de fluxo do Metabolix M1 ainda nao esta definido. Trazer ganhos
 *    de um flumetro que nao existe seria inventar faixa para conferir.
 *  - Seringa de 3 L e vazao de calibracao do pneumotacografo, pela mesma razao.
 *
 * O MAG4 le a parte de gases, entao os fatores de gases sao os que este
 * projeto tem como preencher. Quem os escreveria e o driver do MAG, por
 * calFactorsSet(). O driver existe (mag.c, magSensor.c), mas NAO escreve os
 * fatores: o unico chamador de calFactorsSet() e o calStore, ao restaurar o
 * que foi gravado. Esta camada so guarda, confere faixa e diz PASS/FAIL, e
 * nenhuma conta os le (AUD-CORE-APP-026).
 *
 * A MEMORIA NAO VOLATIL ENTROU EM 14/08/2026, e mora no calStore.c — este
 * arquivo continua sem saber que ela existe. O que mudou: os valores param de
 * voltar ao padrao a cada arranque QUANDO ha backend instalado. Sem backend —
 * o MCU hoje — o comportamento e exatamente o de antes.
 *
 * O que NAO mudou, e continua sendo a regra desta camada: a tela mostra "nunca
 * calibrado" enquanto ninguem chamar calFactorsMarkDone(). Dizer "calibrado"
 * sobre valores de fabrica seria a pior mentira que uma tela de servico pode
 * contar, e um bloco recusado na leitura cai justamente aqui — de fabrica, sem
 * data, dizendo a verdade.
 */

#ifndef APPLICATION_APP_CALIBRATION_H_
#define APPLICATION_APP_CALIBRATION_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "i18n.h"

typedef enum {
    /* ----- ambiente e estado no momento da calibracao ----- */
    CAL_F_WARMUP,          /**< min desde o arranque; o Q-NRG exige > 20 */
    CAL_F_AMB_PRESS,       /**< mmHg */
    CAL_F_ANALYZER_PRESS,  /**< mmHg */

    /* ----- analisador de O2 ----- */
    CAL_F_O2_TRIMMER,      /**< span de hardware */
    CAL_F_O2_GAIN,         /**< span de software */
    CAL_F_O2_BASE_SPONT,   /**< linha de base, modo espontaneo (0-22%) */
    CAL_F_O2_BASE_VENT,    /**< linha de base, modo ventilador (0-75%) */

    /* ----- analisador de CO2 ----- */
    CAL_F_CO2_TRIMMER,     /**< fator de hardware */
    CAL_F_CO2_GAIN,        /**< span de software */
    CAL_F_CO2_BASELINE,

    /* ----- ar ambiente lido na ultima calibracao ----- */
    CAL_F_FIO2,            /**< % */
    CAL_F_FICO2,           /**< % */

    CAL_F_COUNT
} calFactorId_t;

/** Definicao imutavel de um fator. */
typedef struct {
    const char * name;      /**< "O2 Gain" — nome tecnico, igual em qualquer idioma */
    strId_t      note;      /**< o que ele significa, este sim traduzido */
    const char * unit;      /**< "" quando adimensional */
    float        min;       /**< faixa aceitavel */
    float        max;
    float        dflt;      /**< valor de partida */
    uint8_t      decimals;
    bool         hasRange;  /**< false: registrado, mas sem faixa para conferir */
} calFactorDef_t;

void calFactorsInit(void);

const calFactorDef_t * calFactorsDef(calFactorId_t id);
float calFactorsValue(calFactorId_t id);

/**
 * Maior magnitude que ainda pode ser uma medida de analisador.
 *
 * NAO e faixa aceitavel de fator -- e o limite entre "medida ruim" e "isto nao
 * e medida nenhuma". A diferenca importa: pelo invariante I-1, fator fora da
 * faixa e uma calibracao REPROVADA, informacao a preservar. Por isso o limite
 * e frouxo o bastante para deixar passar 99999 (que o simulador grava de
 * proposito) e apertado o bastante para barrar 1e30.
 */
#define CAL_MEASURABLE_ABS_MAX 1.0e6f

/**
 * O valor pode ter sido medido por um analisador?
 *
 * Recusa NaN, os dois infinitos e magnitude absurda. Nao olha faixa.
 *
 * Mora aqui, e nao no calStore.c, para haver UM predicado so: o calStore
 * confere o bloco lido do disco com este mesmo criterio, e duas definicoes de
 * "float valido" no mesmo bloco divergem na primeira manutencao.
 */
bool calFactorsIsMeasurable(float v);

/**
 * Escreve um fator. Quem chama e o driver do MAG.
 *
 * @return false, e NAO escreve, se o id for invalido ou se o valor nao puder
 *         ser medida (calFactorsIsMeasurable). Fora da faixa aceitavel E
 *         gravado -- ver I-1.
 *
 * Recusar aqui protege duas coisas. A imediata: um NaN vindo da serial nao
 * entra no modelo. A que custava caro: sem esta guarda, o NaN era gravado pelo
 * calStore e o bloco INTEIRO era recusado no arranque seguinte, com a tela de
 * Servico culpando "registro corrompido" -- diagnostico apontando para o meio
 * de gravacao quando a causa foi uma amostra ruim.
 */
bool  calFactorsSet(calFactorId_t id, float v);

/**
 * Quantos valores foram recusados por nao serem medida.
 *
 * O driver do MAG (mag.c, magSensor.c) existe, mas ainda nao escreve os
 * fatores (AUD-CORE-APP-026). Quando escrever, vai chamar calFactorsSet()
 * num laco sobre os doze fatores -- provavelmente sem olhar o retorno. Sem este contador, um analisador entregando lixo seria um fator que
 * simplesmente nao muda, sem nada em lugar nenhum dizendo por que.
 *
 * Nao satura, ao contrario dos contadores do mag_uart: la a 115200 sem
 * drenagem o uint16_t dava a volta em 5,7 s; aqui sao doze escritas por
 * calibracao, e uint32_t nao vira em vida util nenhuma. Saturar seria repetir
 * o gesto sem repetir o motivo.
 */
uint32_t calFactorsRecusados(void);

/** Fator dentro da faixa? Fator sem faixa devolve true — nao ha o que reprovar. */
bool calFactorsInRange(calFactorId_t id);

/** PASS global: todos os fatores com faixa estao dentro dela.
 *
 *  E a mesma pergunta que a coluna "Note" do manual do Q-NRG faz em cada
 *  bloco: "are all factors within range?". Um so fora reprova o conjunto,
 *  porque o resultado do exame depende de todos. */
bool calFactorsAllInRange(void);

/** Quantos fatores estao fora da faixa. */
uint32_t calFactorsOutOfRangeCount(void);

/**
 * Por quantas horas uma calibracao vale.
 *
 * ⚠️ NUMERO PROVISORIO. Ele NAO saiu de especificacao de sensor nenhuma — saiu
 * da necessidade de o modo continuo ter alguma validade em vez de nenhuma. O
 * valor definitivo e a deriva declarada dos analisadores do MAG4, e a pergunta
 * esta na ESPEC_INTERFACE_MAG4.md, com o fornecedor.
 *
 * Enquanto nao volta preenchida, 24 h e a escolha conservadora: cobre um turno
 * inteiro com folga e obriga a reverificacao uma vez por dia numa internacao de
 * quatro dias. Errar para menos custa uma recalibracao a mais; errar para mais
 * custa dados de validade desconhecida indo para o prontuario.
 */
#define CAL_VALIDITY_H 24u

/** Epoch da ultima calibracao, 0 se nunca. */
uint32_t calFactorsLastEpoch(void);

/** Marca calibracao concluida agora. Chamada pelo driver ao terminar o
 *  procedimento, nao pela tela.
 *
 *  CONTRATO: quem chama isto deve chamar calStoreSaveIfChanged() em seguida.
 *  Esta camada nao grava sozinha de proposito — o calStore depende dela, e a
 *  dependencia inversa fecharia um ciclo. Sem a gravacao, a calibracao vale
 *  ate o proximo reinicio e some sem aviso. */
void calFactorsMarkDone(uint32_t epoch);

/** Volta tudo ao padrao de fabrica e APAGA a data — restaurar padroes nao
 *  calibra nada, e deixar a data anterior faria a tela dizer que o aparelho
 *  foi calibrado com valores que ninguem mediu.
 *
 *  Mesmo contrato do markDone, e aqui ele e mais urgente: sem gravar, o
 *  aparelho volta do reinicio com a calibracao que o operador acabou de
 *  descartar. */
void calFactorsRestoreDefaults(void);

/* ----- referencias do cilindro de gas -----
 *
 * Vem impressos no certificado do cilindro e precisam ser digitados: a mistura
 * nominal e 16% O2 / 5% CO2, mas o valor certificado de cada lote difere, e
 * calibrar contra o nominal joga esse erro dentro de toda medida seguinte. */
#define CAL_REF_O2_MIN   12.00f
#define CAL_REF_O2_MAX   20.50f
#define CAL_REF_O2_DFLT  16.00f
#define CAL_REF_CO2_MIN   0.50f
#define CAL_REF_CO2_MAX   6.00f
#define CAL_REF_CO2_DFLT  5.00f

float calFactorsRefO2(void);
float calFactorsRefCO2(void);

/** @return false e nao aplica se estiver fora da faixa admissivel. */
bool calFactorsSetRefO2(float pct);
bool calFactorsSetRefCO2(float pct);

/** Aquecimento minimo antes de calibrar analisador de gas, em minutos.
 *  O Q-NRG pede 20 min a partir do arranque para a calibracao com cilindro. */
#define CAL_WARMUP_MIN_MINUTES 20u

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_CALIBRATION_H_ */
