/**
 * @file drv_pit.hpp
 * @author Josias da Silva Alves Souza (josias.souza@fieb.org.br)
 * @brief
 * @version 0.1
 * @date 2023-10-24
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef _DRV_PIT_HPP_
#define _DRV_PIT_HPP_

#include <stdbool.h>
#include <stdint.h>
#include <QElapsedTimer>


/**
 * @brief  Timer units enumeration
 */
typedef enum
{
  MiliSec, /*!< Specifies the unit of milliseconds to the counter. */
} ValidUnitsOfPIT;

/**
 * @brief  Software timer control structure.
 */
typedef struct
{
  ValidUnitsOfPIT usedUnit; /*!< Specifies the unit of the counter to be
                            configured. This parameter can be any value
                            of @ref PIT_Units                         */
  uint32_t countLimit;      /*!< Specifies the time to count.
                            This parameter can be any uint32_t value  */
  uint32_t countAtRequest;  /*!< Specifies the actual time count.     */
  bool waitOverflow;        /*!< Specifies if the time count is done. */
  uint32_t status;          /*!< Specifies the time to count.
                            This parameter can be any uint32_t value  */
} PIT_TimerParam;

class DrvPIT
{
public:
  DrvPIT(void);
  virtual ~DrvPIT();

  bool set(uint32_t CountsToPerform, ValidUnitsOfPIT Unit = MiliSec);
  bool get(void);
  bool halt(void);
  bool resume(void);
  uint32_t getCounter(void);

  /**
   *
   */
  static inline void delay(uint32_t ms)
  {
     qint64 d = systick.elapsed() + ms;
     while (d > systick.elapsed()) { asm("nop"); }
  }

  /**
   * Return the actual tick counter in miliseconds
   * @return uint32_t Tick in miliseconds
   */
  static inline uint32_t getPITCount(void)
  {
    return (uint32_t)systick.elapsed();
  }

  inline void setAutoReload(bool) {m_autoReload = true;}

private:

  void configurePeripheral(void);

  PIT_TimerParam m_timer;

  /**
   * PIT configuration flag.
   */
  bool m_isPeripheralConfigured;

  /**
   * PIT Enabled flag.
   */
  bool m_isPeripheralEnabled;
  uint32_t m_CountsToPerform;
  bool m_autoReload;
  static bool m_runing;
  static QElapsedTimer systick;


};

#endif /* _DRV_PIT_HPP_ */
