/**
 * @file mag.h
 * @brief Protocolo de comunicacao com o modulo MAG I.
 *
 * O MAG I e o analisador metabolico. Ele fala com a placa por uma serial, e
 * desde 26/11/2026 ha o documento do protocolo de verdade: "Protocolo de
 * Comunicacao Serial MAG - EVOG1", firmware B01.40 (copia em
 * D:\arquivo-capnografo\mag4\, fora do repositorio; resumo em
 * ESPEC_INTERFACE_MAG4.md, secao "Protocolo B01.40"). Nele nos somos a "DFI"
 * (o host) e o MAG e escravo: so responde a comando de um byte e, em exame,
 * publica quadros sozinho.
 *
 *   faixa          nos -> MAG                MAG -> nos
 *   ------------   -----------------------   ---------------------------
 *   consulta       0xA0..0xAF                cmd + 0x10, campo ASCII, CR
 *   mudanca        0xC0..0xCF                cmd + 0x10, digito, CR
 *                                            ("0" aceito, "1" ocupado)
 *   eventos        --                        0xF1 "0" CR = voltei a IDLE
 *                                            0xE0 CR     = cmd desconhecido
 *   telemetria     --                        0x03 quadro de exame, 0x02 VVM
 *
 * Quem LE o que o MAG manda e magProto.c; este modulo monta o que nos
 * mandamos e acompanha as respostas (magProcessaRespostas).
 *
 * ⚠ NUNCA MANDE TEXTO PELO FIO. As letras 'a' a 'f' e 's' sao comandos de
 * fabrica, e 'X' (0x58) poe o MAG no bootloader, de onde so se sai regravando
 * ou desligando (secao 9 do documento). Nome de paciente, JSON ou eco de
 * teclado nunca passam por aqui.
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

/* --- comandos que NOS enviamos -------------------------------------------
 *
 * Os tres de 31/08/2026 ("comandos sao so 3") estao CONFIRMADOS pelo documento
 * B01.40 de 26/11/2026, com o mesmo significado (secao 5). O CR que mandamos
 * depois de cada um e inofensivo: "um CR isolado recebido e ignorado".
 *
 * O documento antigo (faixa 0xE0, "RASP PRONTA") estava errado; o B01.40 e o
 * que vale.
 */
#define MAG_CMD_AUTOCAL        0xC1u  /**< INICIA CALIBRACAO, e aguarda 40 s */
#define MAG_CMD_EXAM_START     0xCBu  /**< INICIA EXAME                      */
#define MAG_CMD_EXAM_END       0xCFu  /**< FINALIZA EXAME                    */

/* Os outros do B01.40 que o fluxo vai usar. NENHUM E EMITIDO AINDA: a
 * sequencia completa (aquecer, Autocal, faixa de VE, exame) e a espera pelo
 * 0xF1 no lugar do relogio de 40 s sao o passo seguinte, e a faixa de VE por
 * paciente e decisao clinica. Ficam aqui para a bateria e para quem fizer.
 *
 * Nao ha mais "pedir amostra" (0xEB do documento antigo): no B01.40 o MAG
 * publica um quadro por respiracao sem que se peca, e 0xEB responderia 0xE0. */
#define MAG_CMD_ESTADO         0xA0u  /**< consulta o estado (0 = IDLE, 5 = exame) */
#define MAG_CMD_VERSAO         0xAEu  /**< modelo e versao, 5 caracteres          */
#define MAG_CMD_AQUECE         0xC0u  /**< aquecimento, ~20 s, termina em 0xF1     */
#define MAG_CMD_VE_ALTA        0xC4u  /**< faixa de VE alta; NAO RESPONDE          */
#define MAG_CMD_VE_BAIXA       0xC5u  /**< faixa de VE baixa; NAO RESPONDE         */

/** Fim de mensagem. O documento e explicito: tudo e seguido de CR. */
#define MAG_EOM                0x0Du

/* --- o que ELE manda (B01.40, secoes 3 e 8) --------------------------------
 *
 * As respostas F2/F3/FB/FE do documento antigo NAO EXISTEM no B01.40 e sairam
 * daqui em 26/11/2026 (nunca foram usadas). */
#define MAG_ECO(cmd)           ((uint8_t)((cmd) + 0x10u))  /**< resposta a cmd */
#define MAG_EVT_LIVRE          0xF1u  /**< "0": voltei a IDLE (fim de exame, de
                                           Autocal, de aquecimento)           */
#define MAG_RSP_DESCONHECIDO   0xE0u  /**< comando que ele nao conhece          */

/**
 * Quanto tempo a autocalibracao leva antes de o exame poder comecar.
 *
 * Os 40 s nao sao escolha nossa: e o tempo que quem conhece o modulo informou
 * ("aguarda 40seg"). Enquanto nao houver o MAG de verdade para responder
 * 0xF3, e este relogio que segura o fluxo -- e segurar importa, porque comecar
 * um exame com o analisador ainda aquecendo produz numero que parece medida.
 */
#define MAG_AUTOCAL_MS         40000u

/** Teto da espera pelo 0xF1 "0" depois do 0xCF (decisao do RT, 01/12/2026). O
 *  MAG zera a camara ao encerrar e recusa o 0xCB enquanto isso; o documento
 *  nao diz quanto dura. Passado o teto libera-se assim mesmo, com aviso, para
 *  um MAG mudo nao travar o aparelho. */
#define MAG_ZERAMENTO_MAX_MS   60000u

/** Ate quando depois do 0xCB um 0xDB "1" e a recusa DELE. Depois disso e lixo
 *  na linha (o protocolo nao tem checksum), e derrubar um exame de horas por
 *  um byte torto seria pior que o defeito. */
#define MAG_RECUSA_JANELA_MS   5000u

/** Quadro de exame com o kit FORA de exame: o MAG ficou em exame (0xCF perdido
 *  no fio, ou nos reiniciamos no meio de um) e recusaria todo inicio, e so um
 *  0xCF o tira de la. Esta folga e para o quadro que ja vinha quando o 0xCF
 *  saiu. */
#define MAG_REENVIA_FIM_MS     2000u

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

/**
 * Le as respostas e eventos que o magProto juntou e atualiza os contadores
 * abaixo. magTick() ja chama; exposto para a bateria.
 *
 * Com magEsperaConfirmacao(true), duas respostas mexem no fluxo: o 0xF1 "0"
 * libera o exame seguinte, e o 0xDB "1" logo depois do 0xCB desfaz o inicio.
 * E o quadro de exame fora de exame reenvia o 0xCF (MAG_REENVIA_FIM_MS).
 * O resto so e contado (o 0xF1 no lugar dos 40 s ainda nao foi feito).
 */
void     magProcessaRespostas(void);

/**
 * Liga a espera pelas respostas do MAG (produto, DEMO=0). Desligada de
 * fabrica: na demonstracao e no simulador nao ha MAG para responder, e cada
 * exame esperaria o teto inteiro.
 */
void magEsperaConfirmacao(bool liga);

/** Pode mandar INICIA EXAME? Falso enquanto o MAG zera (ou ate o teto). */
bool magPodeIniciar(void);

/** O MAG recusou o ultimo 0xCB? Le e apaga. Quem chama desfaz o exame. */
bool magTomaInicioRecusado(void);

/** A espera acabou pelo teto, sem o 0xF1 "0"? Le e apaga. */
bool magTomaSemResposta(void);

/** Comandos recusados pelo MAG ("1" = ocupado, em 0xD0/0xD1/0xDA..0xDD, e
 *  0xF1 "1" = encerrar sem nada em curso). */
uint32_t magRecusas(void);

/** Vezes que o MAG disse "voltei a IDLE" (0xF1 "0"). */
uint32_t magLivres(void);

/** Comandos que o MAG nao conhece (0xE0). Diferente de zero e defeito nosso. */
uint32_t magDesconhecidos(void);

/** Ultimo estado informado pela consulta 0xA0 (resposta 0xB0), ou -1 se
 *  nunca veio. 0 = IDLE, 5 = exame, tabela na secao 6 do documento. */
int32_t  magEstadoRemoto(void);

/**
 * Faz o tempo andar. Chamar do mesmo laco que ja bombeia os sensores.
 *
 * E aqui que a espera de 40 s termina e o estado vai para MAG_PRONTO. Tambem
 * le as respostas do MAG (magProcessaRespostas).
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
