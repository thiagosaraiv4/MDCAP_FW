/*
 * EtCO2.hpp
 *
 *  Created on: Jun 15, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_DEVICES_ETCO2_ETCO2_HPP_
#define APPLICATION_DEVICES_ETCO2_ETCO2_HPP_

#include <Drivers.hpp>

#define ETCO2_BUFFER_SIZE 32

class SensorEtCO2 : public DrvUART
{
public:
    SensorEtCO2(void * huart, uint16_t *EtCO2_wave, uint16_t *EtCO2_value, uint16_t *pr_value);
    virtual ~SensorEtCO2();

    returnCode_t startDma()
    {
        return readDMA(buffer, ETCO2_BUFFER_SIZE);
    }

private:
    void rxEventCallback(uint16_t size) override;
    static uint8_t buffer[ETCO2_BUFFER_SIZE];

    uint16_t *m_EtCO2_wave;
    uint16_t *m_EtCO2_value;
    uint16_t *m_fr_value;
    uint8_t m_EtCO2_status;
};

#endif /* APPLICATION_DEVICES_ETCO2_ETCO2_HPP_ */
