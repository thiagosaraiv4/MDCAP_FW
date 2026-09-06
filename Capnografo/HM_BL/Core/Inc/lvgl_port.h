/**
 * @file lvgl_port.h
 * @brief Liga o LVGL ao LTDC deste kit, pelo driver oficial da propria LVGL.
 *
 * Origem: o port de referencia da LVGL para o STM32U5G9J-DK2
 * (lv_port_stm32u5g9j-dk2), recebido do Ricardo em 04/09/2026. Do arquivo dele
 * veio a metade de VIDEO. A metade de TOQUE nao veio, e isso e decisao:
 *
 *   O touch_read dele fala com o GT911 por HAL_I2C_Mem_Read(..., HAL_MAX_DELAY)
 *   DENTRO do callback do indev -- que roda dentro do lv_timer_handler(). Um
 *   barramento travado depois do IRQ congela a interface inteira, para sempre,
 *   sem log. O nosso caminho (BSP_TS, com a guarda s_toqueOk do main.c) degrada
 *   para "sem toque" em vez de travar, e ja roda na placa desde 28/08/2026.
 *
 * ⚠ ESTE MODULO AINDA NAO ESTA LIGADO. NINGUEM CHAMA lvgl_port_init().
 *
 * Quem entrega o quadro hoje continua sendo o flush_cb do Core/Src/main.c, que
 * faz na mao Reload(NONE) -> SetLayerAddress -> Reload(VBLANK) pelo BSP. Sem
 * chamador, o --gc-sections descarta este arquivo inteiro e o binario nao muda:
 * conferido com `nm`, zero simbolos de st_ltdc no ELF de 04/09/2026.
 *
 * ELE ESTA AQUI PRONTO porque a troca depende de QUATRO coisas que o projeto
 * nao tem, e nenhuma delas se valida sem a placa na bancada:
 *
 *   1. um global chamado `hltdc`. O BSP chama o dele de `hlcd_ltdc`, e dois
 *      handles para o mesmo periferico dariam estado divergente -- o callback
 *      de reload registrado num e disparado do outro.
 *   2. USE_HAL_LTDC_REGISTER_CALLBACKS=1. ⚠ ESTAVA FEITO e FOI REVERTIDO em
 *      05/09/2026: essa flag NAO e inerte -- ligada, ela muda a ordem de
 *      energizacao do painel dentro do BSP_LCD_InitEx. Ver o comentario dela em
 *      stm32u5xx_hal_conf.h. Sem ela o lv_st_ltdc.c nem compila, entao as duas
 *      sobem juntas, na bancada, e nunca uma sozinha.
 *   3. LTDC_IRQHandler + NVIC + interrupcao de reload. O handler NAO EXISTE.
 *      Esta e a pior, e o motivo NAO e o que este cabecalho dizia ate 05/09.
 *
 *      ⚠ A INTERRUPCAO DE RELOAD JA ESTA ARMADA, HOJE, A CADA QUADRO.
 *      HAL_LTDC_Reload() faz __HAL_LTDC_ENABLE_IT(hltdc, LTDC_IT_RR)
 *      INCONDICIONALMENTE (stm32u5xx_hal_ltdc.c:1530) e o main.c chama
 *      BSP_LCD_Reload(...VERTICAL_BLANKING) todo quadro. O RRIF fica pendente e
 *      ninguem limpa. Como LTDC_IRQHandler e weak e resolve para o
 *      Default_Handler -- laco infinito --, o EnableIRQ despacha uma
 *      interrupcao JA PENDENTE e o firmware trava ali, na hora.
 *
 *      Ou seja: a ISR tem de existir ANTES do HAL_NVIC_EnableIRQ, nao depois.
 *      O texto antigo aqui culpava o flush_wait_cb; ele chega depois, e o
 *      Default_Handler chega primeiro. Achado por auditoria independente.
 *   4. HAL_LTDC_MspInit, os ~57 blocos de GPIO que configuram os pinos do LTDC.
 *      Hoje quem faz e o LTDC_MspInit de DENTRO do BSP, chamado pelo
 *      BSP_LCD_InitEx -- que sairia junto.
 *
 * Trocar isso e reescrever a subida do display inteira, removendo um caminho
 * que roda na placa desde 28/08/2026. Build verde e mapa fechado nao provam
 * nada aqui: a tela pode ficar preta com os dois perfeitos. Fica para a
 * bancada, com SWD, onde o diagLcdPuro responde em dez segundos.
 *
 * O que o driver ganha, quando entrar: ele espera o EVENTO de reload do LTDC
 * antes de liberar o quadro seguinte, em vez de presumir que a troca ocorreu.
 */
#ifndef LVGL_PORT_H
#define LVGL_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * Sobe o LVGL e cria o display sobre o LTDC.
 *
 * Tem de rodar DEPOIS do MX_LTDC_Init(): o driver le a largura, a altura e o
 * formato de pixel de dentro do hltdc.LayerCfg[0], e nao de parametro. Chamado
 * antes, cria um display de 0 x 0 sem reclamar.
 */
void lvgl_port_init(void);

/**
 * Endereco do framebuffer 1 -- o que o LTDC varre.
 *
 * Existe para que o MX_LTDC_Init() nao precise repetir o endereco. No projeto
 * de origem ele era o literal 0x20000000 escrito a mao em dois arquivos, e
 * divergir os dois corromperia a tela sem erro de link. Aqui ha uma fonte so: o
 * simbolo que o linker resolve pela secao .fb1_section.
 */
void * lvgl_port_framebuffer1(void);

/**
 * Endereco do framebuffer 2, o de tras. So o diagnostico de tela usa.
 */
void * lvgl_port_framebuffer2(void);

#ifdef __cplusplus
}
#endif

#endif /* LVGL_PORT_H */
