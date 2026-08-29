/**
 * @file mag.h
 * @brief Protocolo de comunicacao com o modulo MAG I.
 *
 * O MAG I e o analisador metabolico. Ele fala com a placa por uma serial, em
 * bytes soltos terminados por CR (0x0D) -- no documento, "toda as informacoes
 * sao seguidas (Carriage Return) 0x0D".
 *
 * O documento chama os dois lados de RASP e MAG. Aqui a "RASP" somos nos: o
 * aparelho manda comandos e o MAG responde.
 *
 *   grupo             nos (RASP)    ele (MAG)
 *   ---------------   -----------   -----------
 *   reconhecimento    0xA0..0xA2    0xB0..0xB2
 *   estado            0xC0..0xCA    0xD0..0xDA
 *   comandos          0xE0..0xEF    0xF0..0xFF
 *
 * ⚠ O TRANSPORTE NAO ESTA DECIDIDO, e por isso ele e injetado.
 *
 * Na placa de avaliacao a porta serial virtual do ST-LINK e o UART4 em
 * PD1/PD0 -- e esses dois pinos sao LCD_B4 e LCD_B5, do barramento do painel.
 * Nao da para ter os dois. A saida e que o MESMO UART4 tambem sai em
 * PC10/PC11, que estao no CN1, o conector de pinos livres: com um conversor
 * USB-serial ali, fala-se o protocolo sem tocar no LCD e sem pilha USB.
 *
 * Este modulo nao sabe nada disso. Ele monta os bytes e entrega a quem foi
 * registrado por magSetTransport(). No simulador o transporte guarda os bytes
 * num vetor, e e assim que os casos conferem a sequencia.
 */

#ifndef APPLICATION_APP_MAG_H_
#define APPLICATION_APP_MAG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/* --- comandos que NOS enviamos (RASP -> MAG) ------------------------------
 *
 * ⚠ ESTES VALORES ESTAO EM CONFLITO COM O QUE FOI DITO DE VIVA VOZ.
 *
 * O documento "Protocolo da Comunicacao MAG I" diz o que esta abaixo. Mas em
 * 29/08/2026 veio, por mensagem: "pra calibrar envia 0xC1 -> aguarda 40seg e
 * depois pra iniciar exame 0xCB e pra encerrar 0xCF".
 *
 * Os dois nao podem estar certos: 0xC1, 0xCB e 0xCF caem na faixa de ESTADO
 * (0xC0..0xCA no documento), nao na de comando, e o proprio documento define
 * 0xC1 como "RASP PRONTA".
 *
 * Ficou o que esta ESCRITO, porque documento se confere e memoria nao. Se a
 * mensagem estiver certa, sao tres linhas para mudar -- e so aqui. Nenhum
 * outro arquivo repete estes numeros, de proposito.
 */
#define MAG_CMD_AUTOTESTE      0xE0u  /**< inicia autoteste                  */
#define MAG_CMD_AUTOTESTE_DAT  0xE1u  /**< pede o resultado do autoteste     */
#define MAG_CMD_AUTOCAL        0xE2u  /**< inicia autocalibracao             */
#define MAG_CMD_AUTOCAL_DAT    0xE3u  /**< pede o resultado da autocalibracao*/
#define MAG_CMD_GAS_CAL        0xE4u  /**< inicia calibracao de gas          */
#define MAG_CMD_FLOW_CAL       0xE6u  /**< inicia calibracao de fluxo        */
#define MAG_CMD_HEADER         0xE8u  /**< informa o cabecalho do exame      */
#define MAG_CMD_EXAM_START     0xEAu  /**< INICIA EXAME                      */
#define MAG_CMD_SAMPLE         0xEBu  /**< pede amostragem continua          */
#define MAG_CMD_EXAM_END       0xEDu  /**< ENCERRA EXAME                     */

/** Fim de mensagem. O documento e explicito: tudo e seguido de CR. */
#define MAG_EOM                0x0Du

/* --- respostas que ELE envia (MAG -> RASP), para quem for tratar depois --- */
#define MAG_RSP_EM_AUTOCAL     0xF2u
#define MAG_RSP_AUTOCAL_DAT    0xF3u
#define MAG_RSP_EXAM_ACEITO    0xFBu
#define MAG_RSP_EXAM_ENCERRADO 0xFEu

/**
 * Quanto tempo a autocalibracao leva antes de o exame poder comecar.
 *
 * Os 40 s nao sao escolha nossa: e o tempo que quem conhece o modulo informou
 * ("aguarda 40seg"). Enquanto nao houver o MAG de verdade para responder
 * 0xF3, e este relogio que segura o fluxo -- e segurar importa, porque comecar
 * um exame com o analisador ainda aquecendo produz numero que parece medida.
 */
#define MAG_AUTOCAL_MS         40000u

/** Em que ponto da conversa estamos. */
typedef enum {
    MAG_OCIOSO = 0,   /**< nada em andamento                                */
    MAG_CALIBRANDO,   /**< AUTOCAL enviado, esperando os 40 s               */
    MAG_PRONTO,       /**< calibrado, pode comecar exame                    */
    MAG_EM_EXAME      /**< INICIA EXAME enviado                             */
} magEstado_t;

/**
 * Por onde os bytes saem.
 *
 * Devolve true se conseguiu entregar tudo. Registrar NULL desliga o envio --
 * o modulo continua andando de estado, o que e o que permite exercitar o
 * fluxo sem nenhuma serial ligada.
 */
typedef bool (*magTransporte_t)(const uint8_t * dados, uint16_t n);

void        magSetTransport(magTransporte_t tx);
void        magReset(void);
magEstado_t magEstado(void);

/** Envia AUTOCAL e entra em MAG_CALIBRANDO. */
bool magAutoCal(void);

/** Envia INICIA EXAME. Recusa se a calibracao nao terminou. */
bool magIniciaExame(void);

/** Envia ENCERRA EXAME. */
bool magEncerraExame(void);

/** Pede uma amostra. So vale durante o exame. */
bool magPedeAmostra(void);

/**
 * Faz o tempo andar. Chamar do mesmo laco que ja bombeia os sensores.
 *
 * E aqui que a espera de 40 s termina e o estado vai para MAG_PRONTO.
 */
void magTick(uint32_t dtMs);

/**
 * Quantas mensagens o transporte NAO conseguiu entregar.
 *
 * O estado anda mesmo quando o envio falha -- ver enviaCmd. Este contador e o
 * unico jeito de saber que ninguem estava escutando: com o CDC registrado e o
 * cabo fora, ele sobe a cada comando. Zero significa que tudo saiu.
 */
uint32_t magFalhasEnvio(void);

/** Quanto falta da autocalibracao, em ms. Zero quando nao esta calibrando. */
uint32_t magFaltaCalibracaoMs(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_MAG_H_ */
