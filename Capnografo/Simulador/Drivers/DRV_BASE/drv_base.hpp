/**
 * @file drv_base.hpp
 * @author Wellington Passos (contact@email.com)
 * @brief Base class for drivers
 * @date 2023-10-14
 *
 * @copyright Copyright (c) 2023
 *
 * * This repository has dependency(ies):
 *   -  COM_ID_MANAGER (common.h)
 *
 */

#ifndef DRV_BASE_HPP_
#define DRV_BASE_HPP_


#include <commons.hpp>
#include <stdio.h>
#include <stdint.h>
#include <QThread>


/**
 * @brief Base class for all device communication.
 *
 * This class provides a base interface for all device communication.
 * It defines the methods to be implemented by the derived classes.
 *
 */
class DrvBase : public QThread
{
    Q_OBJECT
public:
  DrvBase();
  virtual ~DrvBase();

  // Synchronous operations
  virtual returnCode_t read(uint8_t *rx_buffer, uint16_t size);
  virtual returnCode_t write(uint8_t *tx_buffer, uint16_t size);
  virtual returnCode_t writeRead(uint8_t *tx_buffer, uint8_t *rx_buffer,uint16_t size);

  // Asynchronous operations using interruption
  virtual returnCode_t readInterrupt(uint8_t *rx_buffer, uint16_t size);
  virtual returnCode_t writeInterrupt(uint8_t *tx_buffer, uint16_t size);
  virtual returnCode_t writeReadInterrupt(uint8_t *tx_buffer, uint8_t *rx_buffer, uint16_t size);

  // Asynchronous operations using DMA
  virtual returnCode_t readDMA(uint8_t *rx_buffer, uint16_t size);
  virtual returnCode_t writeDMA(uint8_t *tx_buffer, uint16_t size);
  virtual returnCode_t writeReadDMA(uint8_t *tx_buffer, uint8_t *rx_buffer,uint16_t size);

  // Polling of asynchronous operations
  virtual bool isReadDone(void);
  virtual bool isWriteDone(void);
  virtual bool isReadWriteDone(void);
  virtual bool isOperationDone(void);

  // Callback routines for asynchronous operations
  virtual void interruptRx(void);
  virtual void interruptTx(void);
  virtual void interruptTxRx(void);
  virtual void interrupt(void);

protected:
  uint8_t m_id;
  bool m_is_read_done;
  bool m_is_write_done;
  bool m_is_write_read_done;
  bool m_is_operational_done;
  bool m_is_initialized;

private:
  static bool getID(uint8_t *id);
};

#endif /* DRV_BASE_HPP_ */
