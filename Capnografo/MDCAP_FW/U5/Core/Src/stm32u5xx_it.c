/**
 * @file stm32u5xx_it.c
 * @brief Tratadores de interrupcao.
 *
 * ⚠ NAO CHAME O LVGL DE DENTRO DAQUI. Foi um dos dois achados de corrupcao de
 * memoria da revisao do H743 (secao 6-bis do ESTADO_DO_PROJETO.md): o LVGL nao
 * e reentrante, e chama-lo de uma ISR corrompe o heap dele. O sintoma e
 * travamento aleatorio sem log, que se procura em qualquer lugar menos aqui.
 *
 * Estado partilhado com o laco principal: `volatile`, sempre.
 */
#include "main.h"
#include "stm32u5xx_it.h"

void NMI_Handler(void)         { while(1) { } }
void HardFault_Handler(void)   { while(1) { } }
void MemManage_Handler(void)   { while(1) { } }
void BusFault_Handler(void)    { while(1) { } }
void UsageFault_Handler(void)  { while(1) { } }
void SecureFault_Handler(void) { while(1) { } }
void DebugMon_Handler(void)    { }
void SVC_Handler(void)         { }
void PendSV_Handler(void)      { }

void SysTick_Handler(void)
{
    HAL_IncTick();
}
