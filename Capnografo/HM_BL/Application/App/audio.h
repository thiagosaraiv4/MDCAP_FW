/**
 * @file audio.h
 * @brief Saida sonora do alarme, atras de um backend trocavel.
 *
 * O aparelho antigo tinha beep(bool): liga e desliga um PWM no TIM3. No calorimetro o
 * STM32 conversa com um DAC que aciona o alto-falante, e liga/desliga deixa de
 * servir por duas razoes concretas:
 *
 *  1. A IEC 60601-1-8 nao pede "um som". Ela especifica pulso com frequencia
 *     fundamental entre 150 e 1000 Hz, harmonicos, duracao de pulso e a
 *     sequencia de alturas que distingue prioridade alta de media. Onda
 *     quadrada de PWM nao atende isso.
 *  2. hmbl.settings.general.volume ja existe e vai de 10 a 100%, mas com PWM
 *     liga/desliga nao ha como honrar: o ajuste esta na tela sem efeito. Com
 *     DAC, amplitude e so um fator na amostra.
 *
 * O backend segue o mesmo padrao do examBackend_t, que ja provou funcionar
 * aqui: a aplicacao fala em pulsos, e quem sabe gerar amostra e DMA fica de um
 * lado so. No simulador nao ha som — o que importa validar antes da placa e a
 * SEQUENCIA (quantos pulsos, quando, em que altura), nao o timbre.
 */

#ifndef APPLICATION_APP_AUDIO_H_
#define APPLICATION_APP_AUDIO_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    void (*init)(void);

    /**
     * Inicia um pulso.
     * @param freqHz     fundamental, 150..1000 conforme a norma.
     * @param volumePct  10..100. Zero nao e oferecido: alarme silenciado por
     *                   configuracao contraria a norma.
     */
    void (*pulseOn)(uint16_t freqHz, uint8_t volumePct);

    void (*pulseOff)(void);
} audioBackend_t;

/** Instala o backend. Sem instalar, as chamadas nao fazem nada — o que
 *  permite rodar a logica de alarme em teste sem nenhum hardware. */
void audioSetBackend(const audioBackend_t * be);

void audioInit(void);
void audioPulseOn(uint16_t freqHz, uint8_t volumePct);
void audioPulseOff(void);

/** Quantos pulsos ja foram emitidos desde audioResetStats().
 *  Existe para o teste conferir a sequencia sem placa e sem som. */
uint32_t audioPulseCount(void);
uint16_t audioLastFreq(void);
uint8_t  audioLastVolume(void);
void     audioResetStats(void);
/** O pulso esta aceso agora? Para a bateria ver pulso esquecido aceso. */
bool     audioPulseIsOn(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_AUDIO_H_ */
