/*
 * SensorSpo2.cpp — stub de simulacao
 */

#include "SensorSpo2.hpp"

SensorSpo2::SensorSpo2(void * huart, uint16_t *spo2_wave, uint16_t *spo2_value, uint16_t *pr_value)
    : DrvUART(huart)
{
    m_spo2_wave  = spo2_wave;
    m_spo2_value = spo2_value;
    m_pr_value   = pr_value;
}

SensorSpo2::~SensorSpo2()
{
}

void SensorSpo2::rxEventCallback(uint16_t size)
{
    /* Sem sensor fisico no simulador. */
    (void)size;
}
