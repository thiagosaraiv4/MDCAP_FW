/**
 * @file drv_uart.cpp
 * @author Daniel Januario (daniel.rocha@fieb.org.br)
 * @brief Insert a brief description here
 * @date 2023-11-17
 *
 * @copyright Copyright (c) 2023
 *
 */


#include "drv_uart.hpp"


/**
 * @brief Constructor
 * @param port_handle A handle supplied by the code generator tool from Silabs
 */
DrvUART::DrvUART(void *port_handle)
{
    m_serialPort.setBaudRate(QSerialPort::Baud19200);
    m_serialPort.setPortName((const char*)port_handle);
    m_serialPort.setDataBits(QSerialPort::Data8);
    m_serialPort.setParity(QSerialPort::NoParity);
    m_serialPort.setStopBits(QSerialPort::OneStop);
    m_serialPort.setFlowControl(QSerialPort::NoFlowControl);
    m_serialPort.open(QSerialPort::ReadWrite);

    m_handle = port_handle;
    m_is_Rx_DMA_Done = false;
    m_is_Tx_DMA_Done = false;
    m_rx_received_size = 0;
    m_rx_requested_size = 0;
    m_is_initialized = false;
}

/**
 * @brief Destructor.
 */
DrvUART::~DrvUART()
{
    if(m_serialPort.isOpen())
        m_serialPort.close();

    // Nothing done here
}

/**
 * @brief Initialize variables and configure uart idle line
 */
void DrvUART::initialize()
{
    if(m_handle == nullptr)
        return;

    m_is_Rx_DMA_Done = false;
    m_is_Tx_DMA_Done = false;
    m_rx_received_size = 0;
    m_rx_requested_size = 0;
    m_is_initialized = true;

}

void DrvUART::run()
{
    for(;;)
    {
        if(m_serialPort.bytesAvailable())
        {
            // read request
            QString requestData = m_serialPort.readAll();

            while (m_serialPort.waitForReadyRead(4))
                requestData += m_serialPort.readAll();

            if(requestData.size() > 20)
            {
                //readInterrupt((uint8_t*)requestData.toStdString().c_str(), requestData.size());
                memcpy(m_rx_buffer, requestData.toStdString().c_str(), requestData.size());
                rxEventCallback(requestData.size());
                //quit();
            }
        }
    }
}

void DrvUART::rxEventCallback(uint16_t size)
{
    Q_UNUSED(size);
}

/**
 * @brief Read an amount of data in blocking mode
 *
 * @param rx_buffer Pointer to data buffer
 * @param size Number of bytes to read
 * @return ANSWERED_REQUEST when success, anything else is a error
 */
returnCode_t DrvUART::read(uint8_t* rx_buffer, uint16_t size)
{

    return UART_STATUS_BUS_NOT_OWNED;
}

/**
 * @brief Write an amount of data in blocking mode
 *
 * @param tx_buffer Pointer to data buffer
 * @param size Number of bytes to write-
 * @return ANSWERED_REQUEST when success, anything else is a error
 */
returnCode_t DrvUART::write( uint8_t* tx_buffer, uint16_t size)
{
    if(m_serialPort.write((const char*)tx_buffer, size) > 0)
        return ANSWERED_REQUEST;

    return UART_STATUS_BUS_NOT_OWNED;
}

/**
 * @brief Start reception using interruption
 *
 * @param rx_buffer Pointer to data buffer
 * @param size Number of bytes to read
 * @return ANSWERED_REQUEST when success, anything else is a error
 */
returnCode_t DrvUART::readInterrupt(uint8_t* rx_buffer, uint16_t size)
{

    return UART_STATUS_BUS_NOT_OWNED;
}

/**
 * @brief Start transmission using interruption
 *
 * @param tx_buffer Pointer to data buffer
 * @param size Number of bytes to write
 * @return ANSWERED_REQUEST when success, anything else is a error
 */
returnCode_t DrvUART::writeInterrupt(uint8_t* tx_buffer, uint16_t size)
{

    return UART_STATUS_BUS_NOT_OWNED;
}

/**
 * @brief Start reception using DMA
 *
 * @param rx_buffer Pointer to data buffer
 * @param size Number of bytes to read
 * @return ANSWERED_REQUEST when success, anything else is a error
 */
returnCode_t DrvUART::readDMA(uint8_t* rx_buffer, uint16_t size)
{    
    if (!isRunning())
        start();

    m_rx_buffer = rx_buffer;

    //    if(m_serialPort.waitForReadyRead(5000))
    //    {
    //       QString data = m_serialPort.readAll();

    //       while (m_serialPort.waitForReadyRead(10))
    //           data += m_serialPort.readAll();

    //       memcpy(rx_buffer, data.toStdString().c_str(), (data.size() > size ? size : data.size()));

    //       return ANSWERED_REQUEST;
    //    }

    return UART_STATUS_BUS_NOT_OWNED;
}

/**
 * @brief Start transmission using DMA
 *
 * @param tx_buffer Pointer to data buffer
 * @param size Number of bytes to write
 * @return ANSWERED_REQUEST when success, anything else is a error
 */
returnCode_t DrvUART::writeDMA(uint8_t* tx_buffer, uint16_t size)
{


    return UART_STATUS_BUS_NOT_OWNED;
}

/**
 * @brief Interruption callback method, override on child class
 */
void DrvUART::interruptRx(void)
{
    m_is_Rx_DMA_Done = true; // Set for polling
}

/**
 * @brief Interruption callback method, override on child class
 */
void DrvUART::interruptTx(void)
{
    m_is_Tx_DMA_Done = true; // Set for polling
}


/**
 * @brief Lock the UART TX access for any device with a different ID
 * @return false if it wasn't able to lock the UART TX for the given ID
 */
returnCode_t DrvUART::lockTX(void)
{

    return ANSWERED_REQUEST;
}


/**
 * @brief Lock the UART RX access for any device with a different ID
 * @return false if it wasn't able to lock the UART RX for the given ID
 */
returnCode_t DrvUART::lockRX(void)
{

    return ANSWERED_REQUEST;
}


/**
 * @brief Unlock the UART TX access for any device with a different ID
 * @return false if it wasn't able to unlock the UART TX for the given ID
 */
returnCode_t DrvUART::unlockTX(void)
{

    return UART_STATUS_BUS_NOT_OWNED;
}


/**
 * @brief Unlock the UART RX access for any device with a different ID
 * @return false if it wasn't able to unlock the UART RX for the given ID
 */
returnCode_t DrvUART::unlockRX(void)
{


    return UART_STATUS_BUS_NOT_OWNED;
}


