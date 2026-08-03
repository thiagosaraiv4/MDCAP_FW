/*
 * Uart.cpp
 *
 *  Created on: May 19, 2024
 *      Author: Samuel
 */
#include <Drivers.hpp>

#define NUM_UART 2

Uart* Uart::_UartList[NUM_UART] = {nullptr};

Uart::Uart(void *handle) : m_handle(nullptr)
{
	if(handle == nullptr)
		return;

	static uint8_t port = 0;

	if(port == NUM_UART)
		return;

	_UartList[port++] = this;

	m_handle = static_cast<UART_HandleTypeDef *>(handle);

}

Uart::~Uart()
{
	// TODO Auto-generated destructor stub
}

returnCode_t Uart::read(uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
	if(pData == nullptr || Size == 0 || Timeout == 0)
		return ERR_PARAM_CONDITION;

	if(HAL_UART_Receive(m_handle, pData, Size, Timeout) != HAL_OK)
		return ERR_FAILED;

	return ANSWERED_REQUEST;
}

returnCode_t Uart::write(uint8_t *pData, uint16_t Size, uint32_t Timeout)
{

	if(pData == nullptr || Size == 0 || Timeout == 0)
		return ERR_PARAM_CONDITION;

	if(HAL_UART_Transmit(m_handle, pData, Size, Timeout) != HAL_OK)
		return ERR_FAILED;

	return ANSWERED_REQUEST;
}

returnCode_t Uart::readInterrupt(uint8_t* pData, uint16_t Size)
{


	return ANSWERED_REQUEST;
}

returnCode_t Uart::writeInterrupt(uint8_t* pData, uint16_t Size)
{

	return ANSWERED_REQUEST;
}

returnCode_t Uart::readDMA(uint8_t* pData, uint16_t Size)
{
	if(pData == nullptr || Size == 0)
		return ERR_PARAM_CONDITION;

	pBuffer = pData;
	bufferSize = Size;

	if(HAL_UARTEx_ReceiveToIdle_DMA(m_handle, pData, Size) != HAL_OK)
		return ERR_FAILED;

	return ANSWERED_REQUEST;
}


returnCode_t Uart::writeDMA(uint8_t* pData, uint16_t Size)
{
	return ANSWERED_REQUEST;
}

/**
 * @brief  UART Rx Transfer completed callback.
 * @param size Size of the buffer to be received (bytes)
 */
void Uart::rxEventCallback(uint16_t size)
{
	(void)size;
}

/**
 * @brief  UART Rx Transfer completed callback.
 * @param  rx_buffer Pointer to data buffer
 * @param size Size of the buffer to be received (bytes)
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *m_huart, uint16_t size)
{
	Uart::_rxEventCallback(m_huart, size);
}

/**
 * @brief  UART error callback.
 * @param  huart UART handle.
 * @retval None
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	__HAL_UART_CLEAR_PEFLAG(huart);
	__HAL_UART_CLEAR_OREFLAG(huart);
	__HAL_UART_CLEAR_FEFLAG(huart);
	__HAL_UART_CLEAR_NEFLAG(huart);
	__HAL_UART_CLEAR_IDLEFLAG(huart);
	__HAL_UART_CLEAR_TXFECF(huart);
	huart->ErrorCode = 0;

	Uart::_error(huart);
}

