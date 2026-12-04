/**
 * @file sensors.h
 * @brief Entrada de dados dos sensores, atras de um backend trocavel (FW06).
 *
 * Ate aqui o gerador do simulador escrevia direto em hmbl.sensorData, e o
 * driver do MAG4 teria de fazer o mesmo — dois escritores no mesmo destino,
 * sem ninguem responsavel por vigiar o enlace. Ja custou caro uma vez: o
 * monitor.c antigo tinha o proprio gerador e disputava esse campo com o do
 * simulador, e dois CSVs seguidos sairam com FiO2 diferente sem nada ter
 * mudado.
 *
 * Aqui a aplicacao passa a ter um dono unico da leitura. O backend so entrega
 * quadros; quem escreve em hmbl.sensorData, conta quadro perdido e decide que
 * o enlace caiu e esta camada.
 *
 * O MAG4 faz a leitura da parte de gases e conversa por serial assincrona no
 * nivel logico do microcontrolador (UART4, 115200, 3,3 V; ESPEC_INTERFACE_MAG4
 * §6.1). NAO e RS-232: +-5 a +-15 V num pino destes o mata (ver mag_uart.c).
 * O backend do dispositivo vai ser o parser desse quadro serial — e o resto do
 * firmware nao fica sabendo. (Ate a revisao de 24/11/2026, A9, este texto dizia
 * "RS-232", o que induz a ligacao errada.)
 */

#ifndef APPLICATION_APP_SENSORS_H_
#define APPLICATION_APP_SENSORS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/**
 * Um quadro de leitura.
 *
 * Espelha o que a tela consome, e nao o que o MAG4 por acaso mandar: se o
 * quadro serial vier com outro layout ou outra unidade, a conversao e do
 * backend. Trocar de sensor nao pode mexer na aplicacao.
 */
typedef struct {
    float    VO2;    /**< mL/min */
    float    VCO2;   /**< mL/min */
    float    FiO2;   /**< %      */
    float    FeO2;   /**< %      */
    float    FeCO2;  /**< %      */
    float    VE;     /**< L/min  */
    uint16_t VT;     /**< mL     */
    uint16_t FR;     /**< irpm   */

    /** Sequencial do quadro, como veio do sensor. Serve para contar quadro
     *  PERDIDO (buraco no sequencial) e, desde 03/12/2026 (PEN-109), para
     *  recusar o quadro REPETIDO -- sensor vivo mas congelado: ele nao renova
     *  o enlace e so conta em sensorsRepeatCount (sensors.c). O backend do MAG
     *  numera os proprios quadros, entao la isto nunca dispara. */
    uint32_t seq;

    /** O proprio sensor acusou falha interna. Nao e a mesma coisa que valor
     *  implausivel: aqui e ele dizendo que nao confia no que mediu. */
    bool     fault;

    /** Por quanto tempo este quadro vale sem outro atras, em ms. 0 =
     *  SENSOR_TIMEOUT_MS, o caso de quem publica em ritmo fixo. O MAG manda um
     *  quadro por RESPIRACAO, e o ritmo depende da FR (magSensor.c). O
     *  sensors.c segura o valor entre SENSOR_TIMEOUT_MS e
     *  SENSOR_VALIDADE_MAX_MS, venha o que vier. */
    uint32_t validoMs;
} sensorReading_t;

typedef struct {
    void (*init)(void);

    /** Le o quadro mais recente.
     *  @return false quando nao ha quadro novo — o que e normal entre leituras
     *          e vira alarme so depois da validade do ultimo quadro. */
    bool (*poll)(sensorReading_t * out);

    void (*deinit)(void);
} sensorBackend_t;

/** Silencio tolerado antes de declarar o enlace caido, quando o quadro nao diz
 *  a propria validade, e o PISO quando diz.
 *
 *  3 s: um limite curto demais transformaria qualquer engasgo de barramento em
 *  alarme de alta prioridade na cara do operador. Alarme que dispara a toa e
 *  alarme que se aprende a ignorar. */
#define SENSOR_TIMEOUT_MS 3000u

/** O TETO (decisao do RT, 30/11/2026): nenhum quadro vale mais que 15 s, por
 *  mais lenta que seja a respiracao. E o tempo maximo com o ultimo valor na
 *  tela, e sem alarme de comunicacao, depois que o MAG para. */
#define SENSOR_VALIDADE_MAX_MS 15000u

/** Maior buraco no sequencial que ainda conta como quadros perdidos (PEN-109).
 *  Acima disto, ou com o sequencial voltando, e o sensor recomecando ou um
 *  sequencial corrompido: ressincroniza (sensorsResyncCount) sem somar nada a
 *  sensorsLostCount. 1000 quadros sao mais de 8 min a 2 quadros por segundo. */
#define SENSOR_SALTO_MAX 1000u

void sensorsSetBackend(const sensorBackend_t * be);
void sensorsInit(void);

/** Puxa o que houver, atualiza hmbl.sensorData e vigia o enlace.
 *  @param dtMs tempo desde a chamada anterior. */
void sensorsTick(uint32_t dtMs);

/** O ultimo quadro ainda esta na validade dele? */
bool sensorsLinkUp(void);

/** Comeca um registro: o quadro de antes nao entra nele.
 *
 *  Com a validade longa (um quadro por respiracao), o ultimo valor do exame
 *  anterior -- talvez de outro paciente -- ainda valeria por ate 15 s, e as
 *  primeiras amostras do exame novo sairiam com ele, sem motivo. So faz efeito
 *  quando a validade passa de SENSOR_TIMEOUT_MS: quem publica em ritmo fixo
 *  ja tem quadro novo a cada tique. */
void sensorsDescartaAnterior(void);

/** Ha medida de AGORA: enlace de pe e o ultimo quadro aceito (R16-01, R16-02).
 *
 *  Falso, o que esta em hmbl.sensorData e o ultimo valor ACEITO, e nao uma
 *  leitura: a monitoracao mostra "--", a amostra sai suspeita, e nada disso
 *  entra na janela de variabilidade, na energia nem nas curvas. */
bool sensorsReadingCurrent(void);

/** O ultimo quadro chegou e foi RECUSADO (nao-finito ou fora de modulo), com o
 *  enlace de pe. E o caso de sensorsReadingCurrent() falso que o enlace caido
 *  nao explica -- menos o quadro com fault (decisao 6), que tambem deixa
 *  sensorsReadingCurrent() falso mas nao e recusa por valor: tem alarme
 *  proprio, o de falha do sensor, e nao conta como sinal ruim. */
bool sensorsFrameRejected(void);

/* Estatisticas do enlace. Existem para a tela de servico (SW06) poder mostrar
 * que o cabo esta ruim antes de ele parar de funcionar de vez. */
uint32_t sensorsFrameCount(void);
uint32_t sensorsLostCount(void);
/** Quadros recusados por repetir o sequencial do anterior (PEN-109). */
uint32_t sensorsRepeatCount(void);
/** Sequencial que voltou ou pulou mais que SENSOR_SALTO_MAX (PEN-109). */
uint32_t sensorsResyncCount(void);
uint32_t sensorsMsSinceFrame(void);
void     sensorsResetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_SENSORS_H_ */
