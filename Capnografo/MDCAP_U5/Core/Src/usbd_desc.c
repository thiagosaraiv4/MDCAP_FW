/**
 * @file usbd_desc.c
 * @brief Descritores USB do aparelho enquanto porta serial virtual.
 *
 * ⚠ ANDAIME DO KIT. Ver o cabecalho de usbd_conf.h.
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
#include "usbd_desc.h"

/* ⚠ VID/PID SAO DA ST, E ISSO SO VALE PARA O KIT.
 *
 * 0x0483/0x5740 e o par que a ST publica para exemplos CDC. Usar aqui faz o
 * Windows e o Linux carregarem o driver CDC padrao sem instalar nada, que e
 * exatamente o que se quer numa bancada.
 *
 * NAO PODE IR PARA O PRODUTO. Um equipamento medico que se apresenta com o
 * identificador de outro fabricante e problema regulatorio e de rastreio, nao
 * detalhe. Quando a placa definitiva existir, o par proprio entra aqui -- e
 * como este arquivo inteiro esta sob MDCAP_BOARD_DK2, ele nem sera compilado
 * la. */
#define USBD_VID          0x0483
#define USBD_PID          0x5740
#define USBD_LANGID       0x0409   /* ingles: o idioma dos descritores, nao o da tela */

#define USBD_MANUFACTURER "Metabolix"
#define USBD_PRODUCT      "Metabolix M1 (kit de avaliacao)"
#define USBD_CONFIG       "CDC Config"
#define USBD_INTERFACE    "CDC Interface"

static uint8_t * devDesc(USBD_SpeedTypeDef speed, uint16_t * len);
static uint8_t * langDesc(USBD_SpeedTypeDef speed, uint16_t * len);
static uint8_t * mfcDesc(USBD_SpeedTypeDef speed, uint16_t * len);
static uint8_t * prodDesc(USBD_SpeedTypeDef speed, uint16_t * len);
static uint8_t * serialDesc(USBD_SpeedTypeDef speed, uint16_t * len);
static uint8_t * cfgDesc(USBD_SpeedTypeDef speed, uint16_t * len);
static uint8_t * ifaceDesc(USBD_SpeedTypeDef speed, uint16_t * len);

USBD_DescriptorsTypeDef MDCAP_Desc = {
    devDesc, langDesc, mfcDesc, prodDesc, serialDesc, cfgDesc, ifaceDesc,
};

__ALIGN_BEGIN static uint8_t s_dev[USB_LEN_DEV_DESC] __ALIGN_END = {
    0x12,                       /* bLength                */
    USB_DESC_TYPE_DEVICE,       /* bDescriptorType        */
    0x00, 0x02,                 /* bcdUSB = 2.00          */
    0x02,                       /* bDeviceClass = CDC     */
    0x02,                       /* bDeviceSubClass        */
    0x00,                       /* bDeviceProtocol        */
    USB_MAX_EP0_SIZE,           /* bMaxPacketSize         */
    LOBYTE(USBD_VID), HIBYTE(USBD_VID),
    LOBYTE(USBD_PID), HIBYTE(USBD_PID),
    0x00, 0x02,                 /* bcdDevice = 2.00       */
    USBD_IDX_MFC_STR,
    USBD_IDX_PRODUCT_STR,
    USBD_IDX_SERIAL_STR,
    USBD_MAX_NUM_CONFIGURATION
};

__ALIGN_BEGIN static uint8_t s_lang[USB_LEN_LANGID_STR_DESC] __ALIGN_END = {
    USB_LEN_LANGID_STR_DESC, USB_DESC_TYPE_STRING,
    LOBYTE(USBD_LANGID), HIBYTE(USBD_LANGID)
};

__ALIGN_BEGIN static uint8_t s_str[USBD_MAX_STR_DESC_SIZ] __ALIGN_END;

static uint8_t * devDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    (void)speed;
    *len = sizeof(s_dev);
    return s_dev;
}

static uint8_t * langDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    (void)speed;
    *len = sizeof(s_lang);
    return s_lang;
}

static uint8_t * mfcDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    (void)speed;
    USBD_GetString((uint8_t *)USBD_MANUFACTURER, s_str, len);
    return s_str;
}

static uint8_t * prodDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    (void)speed;
    USBD_GetString((uint8_t *)USBD_PRODUCT, s_str, len);
    return s_str;
}

/**
 * Numero de serie derivado do UID do chip.
 *
 * Cada peca tem 96 bits gravados de fabrica. Sem isto todos os kits se
 * apresentariam com a MESMA serie, e ligar dois no mesmo computador daria
 * conflito de porta -- que aparece como "o segundo nao funciona".
 */
static uint8_t * serialDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    static char buf[25];
    uint32_t a = HAL_GetUIDw0(), b = HAL_GetUIDw1(), c = HAL_GetUIDw2();

    (void)speed;
    /* Sem printf de ponto flutuante nem %08lX do newlib-nano: montado a mao,
     * que e mais curto que arrastar a formatacao para dentro do arranque. */
    static const char hex[] = "0123456789ABCDEF";
    uint32_t w[3] = { a, b, c };
    int k = 0;
    for(int i = 0; i < 3; i++)
        for(int n = 28; n >= 0; n -= 4)
            buf[k++] = hex[(w[i] >> n) & 0xFu];
    buf[k] = '\0';

    USBD_GetString((uint8_t *)buf, s_str, len);
    return s_str;
}

static uint8_t * cfgDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    (void)speed;
    USBD_GetString((uint8_t *)USBD_CONFIG, s_str, len);
    return s_str;
}

static uint8_t * ifaceDesc(USBD_SpeedTypeDef speed, uint16_t * len)
{
    (void)speed;
    USBD_GetString((uint8_t *)USBD_INTERFACE, s_str, len);
    return s_str;
}

#endif /* MDCAP_BOARD_DK2 */
