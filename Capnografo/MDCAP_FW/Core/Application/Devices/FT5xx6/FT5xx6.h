/*
 * DEV_TOUCH.h
 *
 *  Created on: 27 de dez de 2021
 *      Author: Samuel
 */

#ifndef DEV_TOUCH_H_
#define DEV_TOUCH_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "main.h"

#define DEV_TOUCH_I2C_PORT					DEV_TOUCH_I2C
#define DEV_TOUCH_INT_GPIO					CTP_INT_GPIO_Port
#define DEV_TOUCH_INT_PIN					CTP_INT_Pin
#define DEV_TOUCH_RST_GPIO					CTP_RESET_GPIO_Port
#define DEV_TOUCH_RST_PIN					CTP_RESET_Pin

void dev_touch_init(void);

void dev_touch_read(bool * click, int16_t * x, int16_t * y);


#ifdef __cplusplus
}
#endif

#endif /* HW_DEV_TOUCH_DEV_TOUCH_H_ */
