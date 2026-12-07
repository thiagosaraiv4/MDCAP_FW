/**
 * @file splash.c
 * @brief Implementation file for Splash Screen module.
 *
 * This file provides the implementation for initializing and managing
 * the Splash Screen functionalities using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#include "app.h"
#include "i18n.h"


/**
 * @brief LVGL object representing the main application page.
 */
lv_obj_t * wd_powerPage;
lv_timer_t * powerTimer;

static void PowerTask(lv_timer_t * timer);
extern void SystemClock_Config(void);
/**
 * @brief Initializes the Splash Screen module.
 *
 * This function initializes the Splash Screen by creating and setting up
 * the progress bar and logo display. It also starts an LVGL timer to periodically
 * update the Splash Screen.
 *
 * @note This function should be called once before showing the Splash Screen.
 */
void PowerInit(void)
{
	// Create and configure main page
	wd_powerPage = lv_obj_create(lv_screen_active());
	lv_obj_set_size(wd_powerPage, 800, 480);
	lv_obj_set_pos(wd_powerPage,  0, 0);
	lv_obj_set_style_bg_opa(wd_powerPage, LV_OPA_100, 0);
	lv_obj_add_flag(wd_powerPage, LV_OBJ_FLAG_HIDDEN);

	/* Sem ponteiro guardado de proposito: esta tela aparece uma vez, no
	 * caminho de desligar, e nao sobrevive a uma troca de idioma. */
	lv_label_set_text(lv_label_create(wd_powerPage), TXT(STR_SHUTTING_DOWN));

	powerTimer = lv_timer_create(PowerTask, 2000, NULL);
	lv_timer_pause(powerTimer);
}

void powerOff(void)
{
	PowerDown();
	lv_obj_add_flag(StatusBar, LV_OBJ_FLAG_HIDDEN);
	lv_obj_remove_flag(wd_powerPage, LV_OBJ_FLAG_HIDDEN);
	lv_timer_reset(powerTimer);
	lv_timer_resume(powerTimer);
}

void powerOn(void)
{
	//hmbl.powerOn = true;
	//	lv_obj_add_flag(wd_powerPage, LV_OBJ_FLAG_HIDDEN);
	//	lv_obj_clear_flag(StatusBar, LV_OBJ_FLAG_HIDDEN);
	//
	//	HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
	//	HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET);
}

/**
 * @brief Task function for the Splash Screen.
 *
 * This function is called periodically by an LVGL timer.
 * It updates the progress bar and checks if the progress bar value
 * has reached 100%. If so, it stops the timer, deletes the Splash Screen objects,
 * and sends a close event to indicate that the Splash Screen is done.
 *
 * @param timer Pointer to the LVGL timer that triggered the task.
 */
void PowerTask(lv_timer_t * timer)
{
	if(hmbl.powerOn)
	{
#ifdef QT_SIM
		/* No simulador nao ha standby de hardware: so registra o desligamento. */
		hmbl.powerOn = false;
#else
		HAL_TIM_PWM_Stop(&htim15, TIM_CHANNEL_1);
		HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_RESET);
		hmbl.powerOn = false;

		HAL_EnableDBGStandbyMode();
		HAL_SuspendTick();

		/* O caminho de standby e a UNICA parte desta tela que depende da
		 * familia do MCU: a API de pino de despertar mudou entre o STM32H7 e o
		 * STM32U5. No H7 e uma struct (PWREx_WakeupPinTypeDef) passada a
		 * HAL_PWREx_EnableWakeUpPin; no U5 e um unico define que ja carrega
		 * pino, polaridade e selecao de fonte.
		 *
		 * Guardado por familia, e nao reescrito: o H7 saiu do projeto mas o
		 * codigo dele e o unico que ja foi exercitado, e apagar isso perderia a
		 * referencia sem ganhar nada. */
#if defined(STM32U5G9xx) || defined(STM32U5xx)

		/* PWR_WAKEUP_PIN2_LOW_1 = PC13 com polaridade baixa, que e o botao de
		 * usuario do kit. NO PRODUTO ISTO TEM DE SER REVISTO: o pino de
		 * despertar da placa nao e o mesmo do kit de avaliacao. */
		HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN2);
		HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN2_LOW_1);

#else /* STM32H7 */

/* Numa linha so: a continuacao por barra invertida ja foi comida uma vez
 * pela ferramenta que escreveu este arquivo, e virou 'n' literal no meio do
 * define -- armadilha 5 do ESTADO_DO_PROJETO.md. */
#define PWR_WAKEUP_PIN_FLAGS  (PWR_WAKEUP_FLAG1 | PWR_WAKEUP_FLAG2 | PWR_WAKEUP_FLAG3 | PWR_WAKEUP_FLAG4 | PWR_WAKEUP_FLAG5 | PWR_WAKEUP_FLAG6)

		PWREx_WakeupPinTypeDef sPinParams;
		HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN2);
		HAL_PWREx_ClearWakeupFlag(PWR_WAKEUP_PIN_FLAGS);

		sPinParams.WakeUpPin    = PWR_WAKEUP_PIN2;
		sPinParams.PinPolarity  = PWR_PIN_POLARITY_LOW;
		sPinParams.PinPull      = PWR_PIN_NO_PULL;
		HAL_PWREx_EnableWakeUpPin(&sPinParams);

#endif

		HAL_PWR_EnterSTANDBYMode();

		NVIC_SystemReset();
#endif /* QT_SIM */
	}
	//	else
	//	{
	//		hmbl.powerOn = true;
	//		HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
	//		HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET);
	//		lv_obj_add_flag(wd_powerPage, LV_OBJ_FLAG_HIDDEN);
	//		lv_obj_clear_flag(StatusBar, LV_OBJ_FLAG_HIDDEN);
	//		lv_timer_pause(powerTimer);
	//	}



	// while(hmbl.powerOn == false);
	// HAL_Delay(500);

	//	HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
	//	HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET);
	//
	//	lv_obj_add_flag(wd_powerPage, LV_OBJ_FLAG_HIDDEN);
	//	lv_obj_clear_flag(StatusBar, LV_OBJ_FLAG_HIDDEN);
	//	lv_timer_pause(powerTimer);
	//NVIC_SystemReset();

	//	HAL_I2C_MspDeInit(&hi2c1);
	//	HAL_I2C_MspDeInit(&hi2c4);
	//	HAL_LTDC_MspDeInit(&hltdc);
	//	HAL_TIM_PWM_MspDeInit(&htim3);
	//	HAL_TIM_Base_MspDeInit(&htim15);
	//	HAL_DMA2D_MspDeInit(&hdma2d);
	//	HAL_SDRAM_MspDeInit(&hsdram1);
	//	HAL_UART_MspDeInit(&huart4);
	//	HAL_UART_MspDeInit(&huart7);


}
