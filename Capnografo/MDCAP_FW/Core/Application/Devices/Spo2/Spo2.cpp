/*
 * Spo2.cpp
 *
 *  Created on: Jun 15, 2024
 *      Author: Samuel
 */

#include "Spo2.h"

uint8_t SensorSpo2::buffer[];

#define BEGIN_PACKAGE 0x55
#define BEGIN_CMD 0x02
#define CMD_WAVEBLIP 0x7E


SensorSpo2::SensorSpo2(void * huart, uint16_t *spo2_wave, uint16_t *spo2_value, uint16_t *pr_value) : Uart(huart)
{
	m_spo2_wave 	= spo2_wave;
	m_spo2_value 	= spo2_value;
	m_pr_value		= pr_value;
}

SensorSpo2::~SensorSpo2()
{

}

void SensorSpo2::rxEventCallback(uint16_t size)
{
	for (uint16_t count_spo2 = 0; count_spo2 < size; count_spo2++)
	{
		if (buffer[count_spo2] == BEGIN_PACKAGE)
		{
			if (buffer[count_spo2 + 1] == BEGIN_CMD)
			{
				if (buffer[count_spo2 + 2] <= 4)
				{
					if (buffer[count_spo2 + 3] == CMD_WAVEBLIP)
					{
						*m_spo2_wave = (uint16_t)buffer[count_spo2 + 6];
						m_spo2_status = (buffer[count_spo2 + 6] == 0x7F) ? 1 : 0;
						break;
					}
				}
				else
				{
					if (buffer[count_spo2 + 9] == 0x6A)
					{
						*m_spo2_value = buffer[count_spo2 + 12];
						*m_pr_value = buffer[count_spo2 + 14];
						break;
					}
					else if (buffer[count_spo2 + 3] == 0x21)
					{
						*m_spo2_value = buffer[count_spo2 + 5];
						break;
					}
				}
			}
		}
	}

	start();
}
