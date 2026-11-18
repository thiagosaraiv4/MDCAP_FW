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
/* Se o pulso esta aceso agora. Nao e estatistica (audioResetStats nao o
 * zera): e o que deixa a bateria ver um pulso esquecido aceso, que o
 * contador de pulsos ligados nao mostra (revisao de 18/11/2026, A-M1). */
static bool     pulseIsOn;

void audioSetBackend(const audioBackend_t * b)
{
    be = b;
}

void audioInit(void)
{
    pulseCount = 0;
    lastFreq   = 0;
    lastVol    = 0;
    pulseIsOn  = false;
    if(be && be->init) be->init();
}

void audioPulseOn(uint16_t freqHz, uint8_t volumePct)
{
    pulseCount++;
    pulseIsOn = true;
    lastFreq = freqHz;
    lastVol  = volumePct;
    if(be && be->pulseOn) be->pulseOn(freqHz, volumePct);
}

void audioPulseOff(void)
{
    pulseIsOn = false;
    if(be && be->pulseOff) be->pulseOff();
}

uint32_t audioPulseCount(void) { return pulseCount; }
uint16_t audioLastFreq(void)   { return lastFreq;   }
uint8_t  audioLastVolume(void) { return lastVol;    }
bool     audioPulseIsOn(void)  { return pulseIsOn;  }

void audioResetStats(void)
{
    pulseCount = 0;
    lastFreq   = 0;
    lastVol    = 0;
}
