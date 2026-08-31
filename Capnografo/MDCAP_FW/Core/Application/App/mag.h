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
 * ✅ RESOLVIDO EM 31/08/2026. Valem os TRES abaixo, e so eles.
 *
 * Havia conflito entre o documento e o que veio por mensagem. Quem conhece o
 * modulo decidiu: "comandos sao so 3 ... vamos arrumar assim ate arrumarem o
 * documento do protocolo". Ou seja, o documento esta ERRADO e sera corrigido;
 * ate la a fonte da verdade e esta.
 *
 * ⚠ NAO "CONSERTE" ISTO DE VOLTA PARA A FAIXA 0xE0. Os numeros abaixo parecem
 * errados a quem so leu o documento -- 0xC1 esta na faixa que ele chama de
 * ESTADO (0xC0..0xCA) e la significa "RASP PRONTA", e 0xCB e 0xCF nem caem em
 * faixa nenhuma dele, ficam no vao entre 0xCA e 0xD0. Essa estranheza esta
 * anotada de proposito: ela e a razao pela qual o documento vai ser corrigido,
 * nao um erro de transcricao daqui.
 */
#define MAG_CMD_AUTOCAL        0xC1u  /**< INICIA CALIBRACAO, e aguarda 40 s */
#define MAG_CMD_EXAM_START     0xCBu  /**< INICIA EXAME                      */
#define MAG_CMD_EXAM_END       0xCFu  /**< FINALIZA EXAME                    */

/* --- o que o DOCUMENTO diz, guardado para a hora em que ele for corrigido --
 *
 * Nada aqui e emitido. Fica porque, quando a versao nova do protocolo chegar,
 * o trabalho vai ser conferir estes contra aqueles -- e sem este registro a
 * comparacao viraria memoria de novo.
 *
 *   0xE0 autoteste        0xE1 resultado do autoteste
 *   0xE2 autocalibracao   0xE3 resultado da autocalibracao
 *   0xE4 calibracao de gas
 *   0xE6 calibracao de fluxo
 *   0xE8 cabecalho do exame
 *   0xEA inicia exame     0xEB amostragem continua     0xED encerra exame
 */

/* Amostragem continua. NAO esta entre os tres acordados -- "comandos sao so 3"
 * --, entao segue com o numero do documento e continua sem ser emitido. Se o
 * MAG mandar dados sozinho, este comando nao precisa existir. */
#define MAG_CMD_SAMPLE         0xEBu  /**< pede amostragem continua (inativo) */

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
