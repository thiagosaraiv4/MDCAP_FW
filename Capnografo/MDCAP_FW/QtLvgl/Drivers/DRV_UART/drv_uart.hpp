/*                                                                                       bjbbbjb                                                   jbjj b j bj kjkk,,k,jjk     ,j  ,j jk v /**
 * @file drv_uart.hpp
 * @author
 * @brief Insert a brief description here
 * @date 2023-11-17
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef DRV_UART_HPP
#define DRV_UART_HPP


/* Includes */
#include <commons.hpp>
#include <stdbool.h>
#include <stdint.h>
#include "../DRV_BASE/drv_base.hpp"

#include <QSerialPort>
#include <QThread>

/**
 * @brief Class that implements UART communication
 */
class DrvUART : public DrvBase
{
public:

    DrvUART(void *port_handle);
    virtual ~DrvUART();

    returnCode_t read(uint8_t* rx_buffer, uint16_t size);
    returnCode_t write( uint8_t* tx_buffer, uint16_t size);

    returnCode_t readInterrupt(uint8_t* rx_buffer, uint16_t size);
    returnCode_t writeInterrupt(uint8_t* tx_buffer, uint16_t size);

    returnCode_t readDMA(uint8_t* rx_buffer, uint16_t size);
    returnCode_t writeDMA(uint8_t* tx_buffer, uint16_t size);

    bool isReadDone(){return m_is_Rx_DMA_Done;}

    bool isWriteDone(){return m_is_Tx_DMA_Done;}

    uint16_t bytesRead(){return (uint16_t)m_rx_received_size;}

    virtual void interruptRx();
    virtual void interruptTx();

    void *m_handle;
    uint16_t m_rx_requested_size;
    int m_rx_received_size;

    returnCode_t lockTX(void);
    returnCode_t lockRX(void);
    returnCode_t unlockTX(void);
    returnCode_t unlockRX(void);
private:
    void initialize();
    bool m_is_Tx_DMA_Done;
    bool m_is_Rx_DMA_Done;
    bool m_is_initialized;

    uint8_t* m_rx_buffer;

    QSerialPort m_serialPort;

    void run();

    virtual void rxEventCallback(uint16_t size);
};

#endif /* DRV_UART_HPP */
