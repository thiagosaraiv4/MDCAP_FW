/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "dma2d.h"
#include "i2c.h"
#include "ltdc.h"
#include "rtc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <lvgl.h>
#include <app.h>
#include "FT5xx6/FT5xx6.h"  /* dev_touch_init() / dev_touch_read() */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
lv_color_t * FB1 = (lv_color_t*) ((uint32_t)0xC0000000);
lv_color_t * FB2 = (lv_color_t*) ((uint32_t)0xC00BB800);

lv_disp_drv_t lv_display_driver;
lv_indev_t * indev_keypad;

uint8_t keypad = 0;
static bool bt_powerOff = false;
static uint32_t bt_power_timer = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);
void touchpad_read_cb(lv_indev_drv_t *indev_drv, lv_indev_data_t *indev_data);
void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* NOTA: I-Cache e D-Cache permanecem DESLIGADAS, como no projeto original.
   * Habilitar a I-Cache acelerou o desenho, mas fez surgir falhas pretas intermitentes
   * na tela — provavelmente underrun da FIFO do LTDC por disputa de banda na SDRAM.
   * Revertido por precaução: as caches podem ter sido desligadas de propósito. */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  HAL_Delay(500);
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_I2C4_Init();
  MX_LTDC_Init();
  MX_TIM3_Init();
  MX_TIM15_Init();
  MX_DMA2D_Init();
  MX_FMC_Init();
  MX_UART7_Init();
  MX_UART4_Init();
  MX_RTC_Init();
  /* USER CODE BEGIN 2 */

	lv_init();

	// Initialize frame buffer draw buffers
	static lv_disp_draw_buf_t draw_buf;
	lv_disp_draw_buf_init(&draw_buf, FB1, FB2, (MY_DISP_HOR_RES * MY_DISP_VER_RES));

	// Initialize display driver
	lv_disp_drv_init(&lv_display_driver);
	lv_display_driver.direct_mode = true;
	lv_display_driver.hor_res = MY_DISP_HOR_RES;
	lv_display_driver.ver_res = MY_DISP_VER_RES;
	lv_display_driver.flush_cb = flush_cb;
	lv_display_driver.draw_buf = &draw_buf;

	// Register display driver
	lv_disp_drv_register(&lv_display_driver);

	static lv_indev_drv_t indev_drv;
	lv_indev_drv_init(&indev_drv);
	indev_drv.type = LV_INDEV_TYPE_POINTER;
	indev_drv.read_cb = touchpad_read_cb;
	lv_indev_drv_register(&indev_drv);

	/*Register a keypad input device*/
	static lv_indev_drv_t indev_drv_keypad;
	lv_indev_drv_init(&indev_drv_keypad);
	indev_drv_keypad.type = LV_INDEV_TYPE_ENCODER;
	indev_drv_keypad.read_cb = keypad_read;
	indev_keypad = lv_indev_drv_register(&indev_drv_keypad);
	dev_touch_init();

	main_app();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{
		lv_timer_handler();

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  __HAL_RCC_SYSCFG_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 120;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 8;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */



/**
 * @brief Custom flush callback for STM32.
 *
 * This weakly defined function is called by LVGL to flush the frame buffer to the display.
 *
 * @param disp_drv Pointer to the display driver structure.
 * @param area Pointer to the area to flush.
 * @param color_p Pointer to the colors to flush.
 */
void flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{

	HAL_LTDC_SetAddress(&hltdc, (uint32_t)color_p, 0);
	/*IMPORTANT!!!
	 *Inform the graphics library that you are ready with the flushing*/
	lv_disp_flush_ready(disp_drv);
}

void touchpad_read_cb(lv_indev_drv_t *indev_drv, lv_indev_data_t *indev_data)
{

	static bool click = false;
	static int16_t x = 0, y = 0;

	dev_touch_read(&click, &x, &y);

	if(click)
	{
		indev_data->state = LV_INDEV_STATE_PRESSED;
	}
	else {
		indev_data->state = LV_INDEV_STATE_RELEASED;
	}

	/*Set the last pressed coordinates*/
	indev_data->point.x = x;
	indev_data->point.y = y;
}


void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
	static uint32_t last_key = 0;

	/*Get whether the a key is pressed and save the pressed key*/
	if(keypad != 0)
	{
		data->state = LV_INDEV_STATE_PRESSED;
		last_key = keypad;
		keypad = 0;
	}
	else
	{
		data->state = LV_INDEV_STATE_RELEASED;
	}

	data->key = last_key;
}

/**
 * @brief  EXTI line detection callback.
 * @param  GPIO_Pin: Specifies the port pin connected to corresponding EXTI line.
 * @retval None
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	/* Prevent unused argument(s) compilation warning */
	switch (GPIO_Pin)
	{
	case BT_DOWN_Pin: 	keypad = LV_KEY_DOWN;		break;
	case BT_UP_Pin: 	keypad = LV_KEY_UP;		 	break;
	case BT_LEFT_Pin: 	keypad = LV_KEY_LEFT;		break;
	case BT_RIGHT_Pin: 	keypad = LV_KEY_RIGHT; 		break;
	case BT_ENTER_Pin: 	keypad = LV_KEY_ENTER; 		break;
	case BT_MENU_Pin: 	keypad = LV_KEY_ESC; 		break;
	case BT_SILENT_Pin: silent(); break;

	case BT_POWER_Pin:
	{
		if(mdcap.powerOn == true)
		{
			if(HAL_GPIO_ReadPin(BT_POWER_GPIO_Port, BT_POWER_Pin) == GPIO_PIN_RESET)
			{
				bt_power_timer = HAL_GetTick() + 2000;
			}
			else if(HAL_GetTick() > bt_power_timer)
			{
				powerOff();
			}
		}
		else
		{
			if(HAL_GPIO_ReadPin(BT_POWER_GPIO_Port, BT_POWER_Pin) == GPIO_PIN_RESET)
			{
				bt_power_timer = HAL_GetTick() + 1000;
			}
			else if(HAL_GetTick() > bt_power_timer)
			{
				powerOn();
			}
		}
	}break;

	default: keypad = 0; break;
	}
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1)
	{
	}
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
	/* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
