/*
 * Spo2.h
 *
 *  Created on: Jun 15, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_DEVICES_SPO2_SPO2_H_
#define APPLICATION_DEVICES_SPO2_SPO2_H_

#include <Drivers.hpp>

#define SPO2_BUFFER_SIZE 32

class SensorSpo2 : public Uart
{
public:
	SensorSpo2(void * huart, uint16_t *spo2_wave, uint16_t *spo2_value, uint16_t *pr_value);
	virtual ~SensorSpo2();

	returnCode_t start()
	{
		return readDMA(buffer, SPO2_BUFFER_SIZE);
	}

	returnCode_t stop()
	{
		return stopDMA();
	}

private:
	void rxEventCallback(uint16_t size) override;
	static uint8_t buffer[SPO2_BUFFER_SIZE];

	uint16_t *m_spo2_wave;
	uint16_t *m_spo2_value;
	uint16_t *m_pr_value;
	uint16_t m_spo2_status;
};

#endif /* APPLICATION_DEVICES_SPO2_SPO2_H_ */
