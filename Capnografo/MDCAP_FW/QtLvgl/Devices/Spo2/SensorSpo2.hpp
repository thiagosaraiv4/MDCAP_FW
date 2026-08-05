/*
 * SensorSpo2.hpp — stub de simulacao
 *
 * Espelha a interface de Core/Application/Devices/Spo2/Spo2.h, mas sem
 * comunicacao real: o simulador Qt nao tem o sensor conectado. Os ponteiros
 * recebidos apontam para mdcap.sensorData e podem ser alimentados por
 * simulateSensors() em sim_stubs.cpp.
 */

#ifndef APPLICATION_DEVICES_SPO2_SENSORSPO2_HPP_
#define APPLICATION_DEVICES_SPO2_SENSORSPO2_HPP_

#include <Drivers.hpp>

class SensorSpo2 : public DrvUART
{
public:
    SensorSpo2(void * huart, uint16_t *spo2_wave, uint16_t *spo2_value, uint16_t *pr_value);
    virtual ~SensorSpo2();

    returnCode_t start() { return ANSWERED_REQUEST; }

private:
    void rxEventCallback(uint16_t size) override;

    uint16_t *m_spo2_wave;
    uint16_t *m_spo2_value;
    uint16_t *m_pr_value;
};

#endif /* APPLICATION_DEVICES_SPO2_SENSORSPO2_HPP_ */
