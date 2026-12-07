#ifndef STM32U5XX_IT_H
#define STM32U5XX_IT_H

#ifdef __cplusplus
extern "C" {
#endif

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SecureFault_Handler(void);
void DebugMon_Handler(void);
void SVC_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);
/* Os tratadores que o HM_BL acrescentou (MISRA 8.4, 07/12/2026). */
void GPU2D_IRQHandler(void);
void GPU2D_ER_IRQHandler(void);
void OTG_HS_IRQHandler(void);
void DMA2D_IRQHandler(void);
void UART4_IRQHandler(void);      /* mag_uart.c */

#ifdef __cplusplus
}
#endif

#endif /* STM32U5XX_IT_H */
