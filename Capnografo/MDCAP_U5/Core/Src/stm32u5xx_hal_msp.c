/**
 * @file stm32u5xx_hal_msp.c
 * @brief Inicializacao de baixo nivel da HAL.
 *
 * Enxuto de proposito: quem configura os pinos do painel e do toque e o BSP da
 * ST (stm32u5g9j_discovery_lcd.c e _ts.c), que sabe a fiacao do kit. Duplicar
 * aquilo aqui seria escrever a mesma coisa duas vezes e divergir na primeira
 * correcao.
 */
#include "main.h"

void HAL_MspInit(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();
}
