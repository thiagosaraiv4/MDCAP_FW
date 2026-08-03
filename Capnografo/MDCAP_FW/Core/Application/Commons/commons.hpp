/*
 * commons.hpp
 *
 *  Created on: May 19, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_COMMONS_HPP_
#define APPLICATION_COMMONS_HPP_

#include <stdalign.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <types.hpp>
#include <time.h>

#define CONCAT(a, b) a##b
#define TARGET(_HAL) CONCAT(_HAL, _hal.h)
#define XSTR(x) #x
#define HAL_PATH(NAME) XSTR(NAME)

#ifndef QT_SIM
#include HAL_PATH(TARGET(MCU))
#endif

#endif /* APPLICATION_COMMONS_HPP_ */
