/*
 * EtCO2.cpp
 *
 *  Created on: Jun 15, 2024
 *      Author: Samuel
 */

#include "EtCO2.hpp"

uint8_t SensorEtCO2::buffer[];

#define CO2_WAVEFORM   0x80

SensorEtCO2::SensorEtCO2(void * huart, uint16_t *EtCO2_wave, uint16_t *EtCO2_value, uint16_t *pr_value) : Uart(huart)
{
	m_EtCO2_wave 	= EtCO2_wave;
	m_EtCO2_value 	= EtCO2_value;
	m_fr_value		= pr_value;
}

SensorEtCO2::~SensorEtCO2()
{

}

/**
 * @brief Calcula o checksum de um buffer
 *
 * @param bufferCheckSum O buffer a ser verificado
 * @param sizeBuffer O tamanho do buffer
 * @return O checksum calculado
 */
uint8_t Checksum(uint8_t bufferCheckSum[], uint8_t sizeBuffer)
{
    uint8_t CKS = 0;

    for (uint8_t countTemp = 0; countTemp < sizeBuffer; countTemp++)
    {
        CKS += bufferCheckSum[countTemp];
    }

    return (-CKS) & 0x7F;
}

/**
 * @brief Verifica se o checksum é válido
 *
 * @param bufferCheckSum O buffer a ser verificado
 * @param sizeBuffer O tamanho do buffer
 * @param checksum O checksum recebido
 * @return 1 se o checksum é válido, 0 caso contrário
 */
uint8_t IsCheckSumValid(uint8_t bufferCheckSum[], uint8_t sizeBuffer, uint8_t checksum)
{
    return Checksum(bufferCheckSum, sizeBuffer) == checksum;
}

void SensorEtCO2::rxEventCallback(uint16_t size)
{
    volatile static uint8_t responseCheckSumValid;
    volatile static uint8_t cksum;
    volatile static uint8_t numByte;

    for (uint16_t count = 0; count < size; count++)
    {
        if (buffer[count] == CO2_WAVEFORM)
        {
            numByte = buffer[count + 1];
            cksum = buffer[numByte + 1];
            responseCheckSumValid = IsCheckSumValid(buffer, numByte + 1, cksum);

            if (responseCheckSumValid)
            {
                *m_EtCO2_wave = ((uint16_t)(((128 * buffer[3]) + buffer[4]) - 1000) / 10);
                if(*m_EtCO2_wave > 500)
                	*m_EtCO2_wave = 0;

                if (buffer[1] > 4)
                {
                    switch (buffer[5])
                    {
                        case 2:
                        	*m_EtCO2_value = (uint16_t)((128 * buffer[6]) + buffer[7]) / 10;
                            break;
                        case 3:
                        	*m_fr_value = (uint16_t)((128 * buffer[6]) + buffer[7]);
                            break;
                        case 4:
                            //m_INCO2 = (uint16_t)((128 * buffer[6]) + buffer[7]) / 10;
                            break;
                    }
                }
            }
        }
    }

	start();
}
