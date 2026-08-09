/**
 * @file audio.c
 * @brief Saida sonora do alarme.
 */

#include "app.h"
#include "audio.h"

static const audioBackend_t * be;

/* Contadores de verificacao. Nao custam nada em execucao e sao a unica forma
 * de conferir a sequencia sonora sem placa: no simulador nao ha som, entao sem
 * isto o padrao de pulsos seria escrito e nunca conferido. */
static uint32_t pulseCount;
static uint16_t lastFreq;
static uint8_t  lastVol;

void audioSetBackend(const audioBackend_t * b)
{
    be = b;
}

void audioInit(void)
{
    pulseCount = 0;
    lastFreq   = 0;
    lastVol    = 0;
    if(be && be->init) be->init();
}

void audioPulseOn(uint16_t freqHz, uint8_t volumePct)
{
    pulseCount++;
    lastFreq = freqHz;
    lastVol  = volumePct;
    if(be && be->pulseOn) be->pulseOn(freqHz, volumePct);
}

void audioPulseOff(void)
{
    if(be && be->pulseOff) be->pulseOff();
}

uint32_t audioPulseCount(void) { return pulseCount; }
uint16_t audioLastFreq(void)   { return lastFreq;   }
uint8_t  audioLastVolume(void) { return lastVol;    }

void audioResetStats(void)
{
    pulseCount = 0;
    lastFreq   = 0;
    lastVol    = 0;
}
