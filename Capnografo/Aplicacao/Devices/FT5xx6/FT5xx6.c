/*
 * FT5xx6.c
 *
 *  Created on: May 30, 2024
 *      Author: Samuel
 */




/*
 * DEV_TOUCH.c
 *
 *  Created on: 27 de dez de 2021
 *      Author: Samuel
 */
#include "FT5xx6.h"
#include <stdbool.h>

uint8_t TouchBuffer[10];
HAL_StatusTypeDef res;
uint32_t debounce;

void dev_touch_init(void)
{
	/* Reset DEV */
	HAL_GPIO_WritePin(DEV_TOUCH_RST_GPIO, DEV_TOUCH_RST_PIN, GPIO_PIN_SET);
	HAL_Delay(10);
	HAL_GPIO_WritePin(DEV_TOUCH_RST_GPIO, DEV_TOUCH_RST_PIN, GPIO_PIN_RESET);
	HAL_Delay(10);
	HAL_GPIO_WritePin(DEV_TOUCH_RST_GPIO, DEV_TOUCH_RST_PIN, GPIO_PIN_SET);
}

void dev_touch_read(bool * click, int16_t * x, int16_t * y)
{
	if(HAL_GPIO_ReadPin(DEV_TOUCH_INT_GPIO, DEV_TOUCH_INT_PIN) == GPIO_PIN_RESET)
	{
		res = HAL_I2C_Mem_Read(&DEV_TOUCH_I2C_PORT, (0x38 << 1), 0, 1, TouchBuffer, 10, 10);
		if(res == HAL_OK)
		{
			*click = true;
			*x = (uint16_t)(TouchBuffer[3] & 0x0F)<< 8 | (uint16_t)TouchBuffer[4];
			*y = (uint16_t)(TouchBuffer[5] & 0x0F)<< 8 | (uint16_t)TouchBuffer[6];
			debounce = HAL_GetTick();
		}
		else if (res == HAL_ERROR)
		{
			dev_touch_init();
		}
	}
	else if(HAL_GetTick() - debounce > 50)
	{
		*click = false;
	}
}
