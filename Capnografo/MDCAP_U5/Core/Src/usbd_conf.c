/**
 * @file usbd_conf.c
 * @brief Cola entre a pilha USB Device da ST e o HAL_PCD do U5.
 *
 * ⚠ ANDAIME DO KIT. Ver o cabecalho de usbd_conf.h.
 *
 * Este arquivo faz duas coisas e nada mais:
 *   - traduz as chamadas de retorno do HAL_PCD para a pilha (HAL -> USBD);
 *   - implementa as operacoes de baixo nivel que a pilha pede (USBD -> HAL).
 *
 * A sequencia de ligar o USB no U5G9 NAO foi inventada: saiu do
 * HAL_PCD_MspInit do exemplo Ux_Device_CDC_ACM que a propria ST publica para
 * esta placa, no STM32Cube_FW_U5 1.9.0. O que muda deste para aquele e o que
 * fica em cima -- la a USBX, aqui a pilha classica.
 */

#include "main.h"

/* ⚠ FORA TAMBEM DO BINARIO DE DIAGNOSTICO.
 *
 * O DIAG=1 existe para ser o MENOR firmware possivel que ainda acende a tela:
 * sem LVGL, sem toque, sem GPU. Sem esta segunda condicao a pilha USB entrava
 * nele assim mesmo -- 33 simbolos USBD_ e 6 KB a mais --, porque a cola aqui
 * SOBREPOE simbolos fracos da HAL (HAL_PCD_MspInit e as callbacks), e o
 * --gc-sections nao descarta secao que resolve um simbolo fraco.
 *
 * O tamanho do binario 0 e o que prova o isolamento dele, e esta escrito na
 * pagina de gravacao. Deixar crescer por causa de andaime tiraria o valor da
 * unica medida que aquele binario oferece. */
#if defined(MDCAP_BOARD_DK2) && !MDCAP_DIAG_LCD

#include "usbd_core.h"

PCD_HandleTypeDef hpcd_USB_OTG_HS;

/* ---------------------------------------------------------------------------
 * Alocacao estatica para a classe
 *
 * A pilha pede um alocador para o bloco de dados da classe. CDC pede um so, e
 * o tamanho e conhecido em tempo de compilacao -- entao um vetor resolve, e o
 * consumo aparece no mapa de link em vez de no heap.
 * ------------------------------------------------------------------------ */
#include "usbd_cdc.h"

static uint32_t s_classData[(sizeof(USBD_CDC_HandleTypeDef) / 4U) + 1U];

void * USBD_static_malloc(uint32_t size)
{
    (void)size;   /* um so cliente, e o tamanho ja esta reservado acima */
    return s_classData;
}

void USBD_static_free(void * p) { (void)p; }

/* ---------------------------------------------------------------------------
 * Ligar o periferico -- a parte especifica do U5G9
 * ------------------------------------------------------------------------ */
void HAL_PCD_MspInit(PCD_HandleTypeDef * hpcd)
{
    RCC_PeriphCLKInitTypeDef clk = {0};

    if(hpcd->Instance != USB_OTG_HS) return;

    __HAL_RCC_SYSCFG_CLK_ENABLE();

    /* O PHY do USB e alimentado pelo HSE -- o MESMO cristal de 16 MHz que o
     * PLL3 do LTDC usa. Ele ja esta ligado desde a correcao de 26/08; se um
     * dia alguem o desligar, o painel e o USB caem juntos. */
    clk.PeriphClockSelection = RCC_PERIPHCLK_USBPHY;
    clk.UsbPhyClockSelection = RCC_USBPHYCLKSOURCE_HSE;
    if(HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) return;

    HAL_SYSCFG_SetOTGPHYReferenceClockSelection(SYSCFG_OTG_HS_PHY_CLK_SELECT_1);

    __HAL_RCC_USB_OTG_HS_CLK_ENABLE();
    __HAL_RCC_USBPHYC_CLK_ENABLE();

    /* VDDUSB e a alimentacao do transceptor: sem ela o periferico responde aos
     * registradores e nao aparece nenhum dispositivo no computador. */
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWREx_EnableVddUSB();
    HAL_PWREx_EnableUSBHSTranceiverSupply();

    HAL_SYSCFG_EnableOTGPHY(SYSCFG_OTG_HS_PHY_ENABLE);

    /* Prioridade 7. No Cortex-M o numero MENOR e mais urgente, entao isto fica
     * entre o GPU2D (5, mais urgente) e o SysTick (15, menos urgente).
     *
     * ⚠ O COMENTARIO ANTERIOR AQUI ESTAVA INVERTIDO. Ele dizia que a
     * prioridade nao podia ser "pior que a do SysTick, senao o HAL_Delay
     * dentro da pilha nao andaria" -- e a verdade e o contrario: com 7 o
     * SysTick NAO preempta esta interrupcao, entao um HAL_Delay chamado de
     * dentro dela giraria para sempre, com a tela acesa e o desenho parado.
     *
     * Hoje nao trava porque nenhum HAL_Delay e alcancavel a partir da ISR --
     * os da HAL de USB estao todos no HAL_PCD_Init, que roda em modo thread.
     * Mas quem lesse o comentario antigo e acrescentasse um travaria o
     * aparelho, achando que estava seguindo a regra.
     *
     * A regra de verdade: NADA que bloqueie pode ser chamado daqui.
     *
     * Achado por revisao independente. */
    HAL_NVIC_SetPriority(OTG_HS_IRQn, 7, 0);
    HAL_NVIC_EnableIRQ(OTG_HS_IRQn);
}

void HAL_PCD_MspDeInit(PCD_HandleTypeDef * hpcd)
{
    if(hpcd->Instance != USB_OTG_HS) return;
    __HAL_RCC_USB_OTG_HS_CLK_DISABLE();
    __HAL_RCC_USBPHYC_CLK_DISABLE();
    HAL_NVIC_DisableIRQ(OTG_HS_IRQn);
}

/* ---------------------------------------------------------------------------
 * HAL -> pilha
 * ------------------------------------------------------------------------ */
void HAL_PCD_SetupStageCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_LL_SetupStage((USBD_HandleTypeDef *)hpcd->pData,
                       (uint8_t *)hpcd->Setup);
}

void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef * hpcd, uint8_t epnum)
{
    USBD_LL_DataOutStage((USBD_HandleTypeDef *)hpcd->pData, epnum,
                         hpcd->OUT_ep[epnum].xfer_buff);
}

void HAL_PCD_DataInStageCallback(PCD_HandleTypeDef * hpcd, uint8_t epnum)
{
    USBD_LL_DataInStage((USBD_HandleTypeDef *)hpcd->pData, epnum,
                        hpcd->IN_ep[epnum].xfer_buff);
}

void HAL_PCD_SOFCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_LL_SOF((USBD_HandleTypeDef *)hpcd->pData);
}

void HAL_PCD_ResetCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_SpeedTypeDef speed = USBD_SPEED_FULL;

    if(hpcd->Init.speed == PCD_SPEED_HIGH) speed = USBD_SPEED_HIGH;

    USBD_LL_SetSpeed((USBD_HandleTypeDef *)hpcd->pData, speed);
    USBD_LL_Reset((USBD_HandleTypeDef *)hpcd->pData);
}

void HAL_PCD_SuspendCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_LL_Suspend((USBD_HandleTypeDef *)hpcd->pData);
    /* NAO entra em modo de baixo consumo aqui, de proposito: o aparelho pode
     * estar gravando um exame com o cabo desconectado, e dormir por causa do
     * USB interromperia a medida. */
}

void HAL_PCD_ResumeCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_LL_Resume((USBD_HandleTypeDef *)hpcd->pData);
}

void HAL_PCD_ISOOUTIncompleteCallback(PCD_HandleTypeDef * hpcd, uint8_t epnum)
{
    USBD_LL_IsoOUTIncomplete((USBD_HandleTypeDef *)hpcd->pData, epnum);
}

void HAL_PCD_ISOINIncompleteCallback(PCD_HandleTypeDef * hpcd, uint8_t epnum)
{
    USBD_LL_IsoINIncomplete((USBD_HandleTypeDef *)hpcd->pData, epnum);
}

void HAL_PCD_ConnectCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_LL_DevConnected((USBD_HandleTypeDef *)hpcd->pData);
}

void HAL_PCD_DisconnectCallback(PCD_HandleTypeDef * hpcd)
{
    USBD_LL_DevDisconnected((USBD_HandleTypeDef *)hpcd->pData);
}

/* ---------------------------------------------------------------------------
 * pilha -> HAL
 * ------------------------------------------------------------------------ */
USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef * pdev)
{
    hpcd_USB_OTG_HS.pData     = pdev;
    pdev->pData               = &hpcd_USB_OTG_HS;

    hpcd_USB_OTG_HS.Instance                 = USB_OTG_HS;
    hpcd_USB_OTG_HS.Init.dev_endpoints       = 9;
    hpcd_USB_OTG_HS.Init.speed               = PCD_SPEED_HIGH;
    hpcd_USB_OTG_HS.Init.phy_itface          = USB_OTG_HS_EMBEDDED_PHY;
    hpcd_USB_OTG_HS.Init.Sof_enable          = DISABLE;
    hpcd_USB_OTG_HS.Init.low_power_enable    = DISABLE;
    hpcd_USB_OTG_HS.Init.lpm_enable          = DISABLE;
    hpcd_USB_OTG_HS.Init.use_dedicated_ep1   = DISABLE;
    hpcd_USB_OTG_HS.Init.vbus_sensing_enable = DISABLE;
    hpcd_USB_OTG_HS.Init.dma_enable          = DISABLE;

    if(HAL_PCD_Init(&hpcd_USB_OTG_HS) != HAL_OK) return USBD_FAIL;

    /* Reparticao da FIFO, em palavras de 32 bits.
     *
     * 512 + 128 + 372 + 2 = 1014, e o USB_OTG_HS deste chip tem 1024 palavras.
     *
     * ⚠ A TERCEIRA LINHA FALTAVA ate 29/08/2026, e a falta era uma armadilha
     * armada. O CDC_CMD_EP e 0x82 -- endpoint IN numero 2, portanto DIEPTXF[1]
     * --, e o usbd_cdc.c ABRE esse endpoint. O USB_DevInit zera todos os
     * DIEPTXF, entao sem esta linha ele ficava com endereco 0 e profundidade 0,
     * sobreposto a RxFIFO.
     *
     * Nao quebrava nada HOJE porque a pilha classica nunca transmite pelo
     * CMD_EP. Mas no dia em que alguem mandar um SERIAL_STATE -- avisar o
     * computador que a porta abriu, que e o uso natural desse endpoint -- a
     * escrita cairia em cima da RxFIFO. O exemplo da ST para esta placa
     * configura as tres.
     *
     * CDC_CMD_PACKET_SIZE e 8 bytes = 2 palavras.
     *
     * Achado por revisao independente. */
    HAL_PCDEx_SetRxFiFo(&hpcd_USB_OTG_HS, 0x200);
    HAL_PCDEx_SetTxFiFo(&hpcd_USB_OTG_HS, 0, 0x80);
    HAL_PCDEx_SetTxFiFo(&hpcd_USB_OTG_HS, 1, 0x174);
    HAL_PCDEx_SetTxFiFo(&hpcd_USB_OTG_HS, 2, 0x02);

    return USBD_OK;
}

USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef * pdev)
{
    return (HAL_PCD_DeInit(pdev->pData) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_Start(USBD_HandleTypeDef * pdev)
{
    return (HAL_PCD_Start(pdev->pData) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef * pdev)
{
    return (HAL_PCD_Stop(pdev->pData) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_OpenEP(USBD_HandleTypeDef * pdev, uint8_t ep_addr,
                                  uint8_t ep_type, uint16_t ep_mps)
{
    return (HAL_PCD_EP_Open(pdev->pData, ep_addr, ep_mps, ep_type) == HAL_OK)
           ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_CloseEP(USBD_HandleTypeDef * pdev, uint8_t ep_addr)
{
    return (HAL_PCD_EP_Close(pdev->pData, ep_addr) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_FlushEP(USBD_HandleTypeDef * pdev, uint8_t ep_addr)
{
    return (HAL_PCD_EP_Flush(pdev->pData, ep_addr) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_StallEP(USBD_HandleTypeDef * pdev, uint8_t ep_addr)
{
    return (HAL_PCD_EP_SetStall(pdev->pData, ep_addr) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_ClearStallEP(USBD_HandleTypeDef * pdev, uint8_t ep_addr)
{
    return (HAL_PCD_EP_ClrStall(pdev->pData, ep_addr) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

uint8_t USBD_LL_IsStallEP(USBD_HandleTypeDef * pdev, uint8_t ep_addr)
{
    PCD_HandleTypeDef * hpcd = (PCD_HandleTypeDef *)pdev->pData;

    if((ep_addr & 0x80U) == 0x80U) return hpcd->IN_ep[ep_addr & 0x7FU].is_stall;
    return hpcd->OUT_ep[ep_addr & 0x7FU].is_stall;
}

USBD_StatusTypeDef USBD_LL_SetUSBAddress(USBD_HandleTypeDef * pdev, uint8_t dev_addr)
{
    return (HAL_PCD_SetAddress(pdev->pData, dev_addr) == HAL_OK) ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_Transmit(USBD_HandleTypeDef * pdev, uint8_t ep_addr,
                                    uint8_t * pbuf, uint32_t size)
{
    return (HAL_PCD_EP_Transmit(pdev->pData, ep_addr, pbuf, size) == HAL_OK)
           ? USBD_OK : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_PrepareReceive(USBD_HandleTypeDef * pdev, uint8_t ep_addr,
                                          uint8_t * pbuf, uint32_t size)
{
    return (HAL_PCD_EP_Receive(pdev->pData, ep_addr, pbuf, size) == HAL_OK)
           ? USBD_OK : USBD_FAIL;
}

uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef * pdev, uint8_t ep_addr)
{
    return HAL_PCD_EP_GetRxCount(pdev->pData, ep_addr);
}

#endif /* MDCAP_BOARD_DK2 */
