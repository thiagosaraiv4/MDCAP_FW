/*
 * Drivers.hpp
 *
 *  Created on: May 19, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_DEVICES_DRIVERS_HPP_
#define APPLICATION_DEVICES_DRIVERS_HPP_

#if defined __has_include
#  if __has_include (<Uart/Uart.hpp>)
#    include <Uart/Uart.hpp>
#  endif
#endif

#if defined __has_include
#  if __has_include (<Pit/Pit.hpp>)
#    include <Pit/Pit.hpp>
#  endif
#endif

#if defined __has_include
#  if __has_include (<Rtc/Rtc.hpp>)
#    include <Rtc/Rtc.hpp>
#  endif
#endif

#endif /* APPLICATION_DEVICES_DRIVERS_HPP_ */
