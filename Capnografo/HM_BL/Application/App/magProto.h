/**
 * @file magProto.h
 * @brief Leitura do que o MAG manda, pelo protocolo B01.40 (26/11/2026).
 *
 * Fonte: "Protocolo de Comunicacao Serial MAG - EVOG1", firmware B01.40, de
 * 26/11/2026 (copia em D:\arquivo-capnografo\mag4\, fora do repositorio).
 * Resumo em ESPEC_INTERFACE_MAG4.md, secao "Protocolo B01.40".
 *
 * O que chega pela serial, e como se reconhece pelo PRIMEIRO byte (secao 7 do
 * documento: "um parser que descarta o que nao reconhece pode sincronizar por
 * esses tres casos"):
 *
 *   0x03  quadro de exame, um por ciclo respiratorio, 9 campos ASCII com ';'
 *         0x03 "<t>;<FC>;<VEcic>;<VO2>;<VCO2>;<VE>;<O2>;<CO2>;<FR>" CR LF
 *   0x02  quadro de VVM (manobra ventilatoria); aqui so e contado
 *   0x80..0xFF  resposta ou evento: o byte, um campo ASCII e CR
 *         (0xD1 "0" = Autocal aceito, 0xF1 "0" = voltei a IDLE, 0xE0 =
 *          comando desconhecido)
 *
 * Todo o resto e descartado sem tentar aproveitar: as linhas de texto da
 * calibracao ("Rep: 3", "Counts: ..."), o LF depois do CR, o espaco que a
 * resposta do 0xAB deixa depois do CR. E o que o documento manda fazer.
 *
 * NAO HA CHECKSUM NO PROTOCOLO. As unicas defesas sao o formato estrito (nove
 * campos, so digitos, ponto e sinal, no maximo tres casas) e a marca de corte
 * que a fila poe no lugar de byte estragado (magRx.h). Campo que nao casa
 * recusa o quadro inteiro: um numero lido pela metade e pior que nenhum.
 *
 * Sem strtod/atof/sscanf, de proposito: a conversao da newlib pode pedir
 * memoria ao malloc, e desde 26/11/2026 o _sbrk do firmware para o aparelho
 * (syscalls.c). Os numeros sao lidos em milesimos, em inteiro.
 */
#ifndef APPLICATION_APP_MAGPROTO_H_
#define APPLICATION_APP_MAGPROTO_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/** Byte de inicio do quadro de exame. */
#define MAG_QUADRO_EXAME   0x03u
/** Byte de inicio do quadro de VVM. */
#define MAG_QUADRO_VVM     0x02u

/** Maior quadro aceito, sem o byte de inicio e o CR: o MAG usa buffer de 80. */
#define MAG_PROTO_MAX      80u

/**
 * Um quadro de exame, nas unidades do PROTOCOLO, em milesimos inteiros.
 *
 * Milesimos e nao float: "0.31" vira 310 exato, e a conversao para mL/min e
 * so trocar o nome da unidade. Quem converte para o que a tela consome e o
 * backend (magSensor.c), nao este modulo.
 */
typedef struct {
    uint32_t t_s;          /**< 1 tempo desde o inicio do exame, s            */
    uint32_t fc_bpm;       /**< 2 frequencia cardiaca (0 sem cinta)            */
    int32_t  veCiclo_mL;   /**< 3 volume do ciclo: L x 1000 = mL               */
    int32_t  vo2_mLmin;    /**< 4 VO2: L/min x 1000 = mL/min                   */
    int32_t  vco2_mLmin;   /**< 5 VCO2: L/min x 1000 = mL/min                  */
    int32_t  ve_mLmin;     /**< 6 VE: L/min x 1000                             */
    int32_t  o2_mpct;      /**< 7 O2 expirado: % x 1000                        */
    int32_t  co2_mpct;     /**< 8 CO2 expirado: % x 1000 (0 = indisponivel)    */
    uint32_t fr_rpm;       /**< 9 frequencia respiratoria, resp/min            */
} magQuadroExame_t;

/** Uma resposta ou evento: o byte com o bit alto e o campo ASCII. */
typedef struct {
    uint8_t codigo;        /**< 0x80..0xFF, como veio                          */
    uint8_t n;             /**< caracteres em texto                            */
    char    texto[16];     /**< terminado em zero                              */
} magResposta_t;

/** Contadores, para a tela de servico e para a bancada. Saturam. */
typedef struct {
    uint32_t quadrosExame;   /**< aceitos                                      */
    uint32_t quadrosVvm;     /**< reconhecidos e ignorados                     */
    uint32_t recusados;      /**< comecaram certo e nao fecharam o formato     */
    uint32_t cortados;       /**< em curso quando chegou corte ou outro inicio */
    uint32_t respostas;      /**< respostas e eventos completos                */
    uint32_t descartados;    /**< bytes fora de quadro (texto, LF, lixo)       */
} magProtoContagem_t;

void magProtoReset(void);

/** Entrega posicoes tiradas da fila (bytes ou MAG_RX_CORTE). */
void magProtoRecebe(const uint16_t * e, uint16_t n);

/** O quadro de exame mais recente que ainda nao foi lido. Devolve false se
 *  nao chegou nenhum desde a ultima chamada. Quadros que chegam mais rapido do
 *  que se le ficam so com o ultimo (o MAG manda um por respiracao). */
bool magProtoQuadro(magQuadroExame_t * out);

/** A proxima resposta ou evento, em ordem de chegada (fila de 8; cheia, a
 *  mais antiga sai). Devolve false se nao ha. */
bool magProtoResposta(magResposta_t * out);

const magProtoContagem_t * magProtoContagem(void);

/** Le um numero decimal ASCII em milesimos: "0.31" -> 310, "-87.01" ->
 *  -87010, "042" -> 42000. No maximo 3 casas e 6 digitos inteiros (cabe em
 *  int32 com folga); qualquer outro caractere recusa. Exposto para a bateria. */
bool magProtoLeMilesimos(const char * s, uint8_t n, int32_t * out);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_MAGPROTO_H_ */
