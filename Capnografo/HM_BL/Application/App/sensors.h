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
     *  PERDIDO (buraco no sequencial, sensors.c). O sequencial REPETIDO --
     *  sensor vivo mas congelado -- NAO e detectado hoje (DOC-SW-05,
     *  conhecido); quem usar este campo nao conte com essa protecao. (Ate a
     *  revisao de 24/11/2026, A9, este texto a prometia.) */
    uint32_t seq;

    /** O proprio sensor acusou falha interna. Nao e a mesma coisa que valor
     *  implausivel: aqui e ele dizendo que nao confia no que mediu. */
    bool     fault;
} sensorReading_t;

typedef struct {
    void (*init)(void);

    /** Le o quadro mais recente.
     *  @return false quando nao ha quadro novo — o que e normal entre leituras
     *          e vira alarme so depois de SENSOR_TIMEOUT_MS. */
    bool (*poll)(sensorReading_t * out);

    void (*deinit)(void);
} sensorBackend_t;

/** Silencio tolerado antes de declarar o enlace caido.
 *
 *  3 s: o MAG4 publica bem mais rapido que isso, e um limite curto demais
 *  transformaria qualquer engasgo de barramento em alarme de alta prioridade
 *  na cara do operador. Alarme que dispara a toa e alarme que se aprende a
 *  ignorar. */
#define SENSOR_TIMEOUT_MS 3000u

void sensorsSetBackend(const sensorBackend_t * be);
void sensorsInit(void);

/** Puxa o que houver, atualiza hmbl.sensorData e vigia o enlace.
 *  @param dtMs tempo desde a chamada anterior. */
void sensorsTick(uint32_t dtMs);

/** O enlace entregou algo dentro de SENSOR_TIMEOUT_MS? */
bool sensorsLinkUp(void);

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
uint32_t sensorsMsSinceFrame(void);
void     sensorsResetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_SENSORS_H_ */
