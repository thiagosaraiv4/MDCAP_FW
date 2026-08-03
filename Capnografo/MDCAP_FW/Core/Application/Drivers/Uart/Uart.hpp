/*
 * Uart.hpp
 *
 *  Created on: May 19, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_DRIVERS_UART_UART_HPP_
#define APPLICATION_DRIVERS_UART_UART_HPP_

#include <commons.hpp>

#include HAL_PATH(TARGET(MCU))

#define NUM_UART 2

class Uart
{
public:
	Uart(void *handle);
	virtual ~Uart();

	returnCode_t read(uint8_t *pData, uint16_t Size, uint32_t Timeout);
	returnCode_t write(uint8_t *pData, uint16_t Size, uint32_t Timeout);

	returnCode_t readInterrupt(uint8_t* pData, uint16_t Size);
	returnCode_t writeInterrupt(uint8_t* pData, uint16_t Size);

	returnCode_t readDMA(uint8_t* pData, uint16_t Size);
	returnCode_t writeDMA(uint8_t* pData, uint16_t Size);


	returnCode_t stopDMA()
	{
		if(HAL_UART_DMAStop(m_handle) == HAL_OK)
		return ANSWERED_REQUEST;
		return ERR_FAILED;
	}

	static inline void _rxEventCallback(UART_HandleTypeDef *m_huart, uint16_t size)
	{
		for(uint8_t i = 0; i < NUM_UART; i++)
		{
			if(_UartList[i] != nullptr)
			{
				if(_UartList[i]->m_handle == m_huart)
				{
					_UartList[i]->rxEventCallback(size);
				}
			}
		}
	}

	static inline void _error(UART_HandleTypeDef *m_huart)
	{
		for(uint8_t i = 0; i < NUM_UART; i++)
		{
			if(_UartList[i] != nullptr)
			{
				if(_UartList[i]->m_handle == m_huart)
				{
					HAL_UARTEx_ReceiveToIdle_DMA(m_huart, _UartList[i]->pBuffer, _UartList[i]->bufferSize);
				}
			}
		}
	}

private:
	UART_HandleTypeDef *m_handle;
	static Uart* _UartList[NUM_UART];
	uint8_t *pBuffer;
	uint16_t bufferSize;


protected:
	virtual void rxEventCallback(uint16_t size);

};

#endif /* APPLICATION_DRIVERS_UART_UART_HPP_ */
