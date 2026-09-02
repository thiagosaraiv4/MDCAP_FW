/**
 * @file drv_base.cpp
 * @author Wellington Passos (contact@email.com)
 * @brief Insert a brief description here
 * @date 2023-11-19
 *
 * @copyright Copyright (c) 2023
 *
 */


#include "drv_base.hpp"

/**
 * @brief Constructor for DrvBase
 */
DrvBase::DrvBase() : QThread(nullptr)
{
    (void) getID(&m_id);
    m_is_write_done = false;
    m_is_read_done = false;
    m_is_write_read_done = false;
    m_is_initialized = false;
}

/**
 * @brief Destructor for DrvBase
 */
DrvBase::~DrvBase()
{
    // Nothing is done here
}

/**
 * @brief Template for a method to read data synchronously
 * @param rx_buffer Buffer to store the data
 * @param size Number of bytes to read
 * @return True if successful
 */
returnCode_t DrvBase::read(uint8_t *rx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) rx_buffer;
    (void) size;
    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to write data synchronously
 * @param tx_buffer Buffer where data is stored
 * @param size Number of bytes to write
 * @return True if successful
 */
returnCode_t DrvBase::write(uint8_t *tx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) tx_buffer;
    (void) size;
    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to write and read data synchronously
 * @param tx_buffer Buffer where data is stored
 * @param rx_buffer Buffer to store the data
 * @param size Number of bytes to write
 * @return True if successful
 */
returnCode_t DrvBase::writeRead(uint8_t *tx_buffer, uint8_t *rx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) tx_buffer;
    (void) rx_buffer;
    (void) size;
    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to read data asynchronously using interruption
 * @param rx_buffer Buffer to store the data
 * @param size Number of bytes to read
 * @return True if successful
 */
returnCode_t DrvBase::readInterrupt(uint8_t *rx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) rx_buffer;
    (void) size;
    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to write data asynchronously using interruption
 * @param tx_buffer Buffer where data is stored
 * @param size Number of bytes to write
 * @return True if successful
 */
returnCode_t DrvBase::writeInterrupt(uint8_t *tx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) tx_buffer;
    (void) size;

    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to write and read data asynchronously using interruption
 * @param tx_buffer Buffer where data is stored
 * @param rx_buffer Buffer to store the data
 * @param size Number of bytes to write
 * @return True if successful
 */
returnCode_t DrvBase::writeReadInterrupt(uint8_t *tx_buffer, uint8_t *rx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) tx_buffer;
    (void) size;
    (void) rx_buffer;

    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to read data asynchronously using DMA
 * @param rx_buffer Buffer to store the data
 * @param size Number of bytes to read
 * @return True if successful
 */
returnCode_t DrvBase::readDMA(uint8_t *rx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) rx_buffer;
    (void) size;
    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to write data asynchronously using DMA
 * @param tx_buffer Buffer where data is stored
 * @param size Number of bytes to write
 * @return True if successful
 */
returnCode_t DrvBase::writeDMA(uint8_t *tx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) tx_buffer;
    (void) size;
    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template for a method to write and read data asynchronously using DMA
 * @param tx_buffer Buffer where data is stored
 * @param rx_buffer Buffer to store the data
 * @param size Number of bytes to write
 * @return True if successful
 */
returnCode_t DrvBase::writeReadDMA(uint8_t *tx_buffer, uint8_t *rx_buffer, uint16_t size)
{
    // Nothing is done here, override from child class
    (void) tx_buffer;
    (void) size;
    (void) rx_buffer;

    return ERR_PARAM_CONFIG;
}

/**
 * @brief Template method for verifying if an asynchronous read is done
 * @return True if successful
 */
bool DrvBase::isReadDone(void)
{
    return m_is_read_done;
}

/**
 * @brief Template method for verifying if an asynchronous write is done
 * @return True if successful
 */
bool DrvBase::isWriteDone(void)
{
    return m_is_write_done;
}

/**
 * @brief Template method for verifying if an asynchronous write and read is done
 * @return True if successful
 */
bool DrvBase::isReadWriteDone(void)
{
    return m_is_write_done;
}

/**
 * @brief Template method for verifying if an asynchronous operation is done
 * @return True if successful
 */
bool DrvBase::isOperationDone(void)
{
    return (m_is_read_done | m_is_write_done);
}

/**
 * @brief Template method for asynchronous reception callback
 */
void DrvBase::interruptRx(void)
{
    // Nothing is done here, override from child class
    m_is_read_done = true;
}

/**
 * @brief Template method for asynchronous transmission callback
 */
void DrvBase::interruptTx(void)
{
    // Nothing is done here, override from child class
    m_is_write_done = true;
}

/**
 * @brief Template method for asynchronous transmission and receive callback
 */
void DrvBase::interruptTxRx(void)
{
    // Nothing is done here, override from child class
    m_is_write_done = true;
}

/**
 * @brief Template method for asynchronous operation callback
 */
void DrvBase::interrupt(void)
{
    // Nothing is done here, override from child class
    m_is_read_done = true;
    m_is_write_done = true;
}


/**
 * @brief Generate a unique ID for a device
 * @param id Variable to store the ID
 * @return True if successful
 */
bool DrvBase::getID(uint8_t *id)
{
    static uint8_t id_generator = 1;

    if(id == nullptr) return false;
    *id = id_generator;

    if(id_generator > 0)
    {
        id_generator++;
        return true;
    }
    return false;
}
