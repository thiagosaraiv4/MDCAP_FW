/**
 * @file main.h
 * @brief A costura de plataforma do alvo, para o STM32U5G9J-DK2.
 *
 * A camada de aplicacao inclui <main.h> e espera encontrar aqui a HAL e os
 * simbolos de placa. O simulador tem o seu (QtLvgl/main.h); este e o do alvo.
 *
 * A lista abaixo NAO e arbitraria: e o que sobrou de acoplamento de plataforma
 * na aplicacao, medido em 21/08/2026 com check-arm-u5.sh. Ver PORTE_U5.md.
 */
#ifndef MAIN_H
#define MAIN_H

#include "stm32u5xx_hal.h"
#include <lvgl.h>
#include "placa.h"   /* HM_BL_USB_ANDAIME, HM_BL_MAG_UART4 (PEN-112) */

#ifdef __cplusplus
extern "C" {
#endif

/* Resolucao do painel do kit (RK050HR18, 5", 800x480). E a mesma para a qual a
 * interface foi desenhada -- por isso este kit serve. */
#define MY_DISP_HOR_RES 800
#define MY_DISP_VER_RES 480

void Error_Handler(void);

extern lv_indev_t * indev_keypad;

/* ---------------------------------------------------------------------------
 * MARCADOR DE ARRANQUE
 *
 * Uma variavel so, escrita antes de cada etapa que pode travar. Existe para
 * responder, num kit com a tela apagada, a unica pergunta que importa: ATE ONDE
 * O FIRMWARE CHEGOU?
 *
 * Le-se pelo ST-LINK, com o alvo parado ou rodando, sem depurador:
 *
 *     STM32_Programmer_CLI -c port=SWD mode=hotplug -r32 <endereco> 1
 *
 * O endereco sai do mapa de link (build/HM_BL.map, simbolo g_bootStep) e
 * muda a cada compilacao -- por isso ele e informado junto com o binario.
 *
 * Sem isto, "a tela nao acendeu" cobre sete etapas diferentes e o diagnostico
 * vira adivinhacao. Com isto, vira um numero.
 * ------------------------------------------------------------------------- */
typedef enum {
    BOOT_INICIO   = 0,   /**< valor apos o zeramento do .bss */
    BOOT_CLOCK    = 1,   /**< entrando em SystemClock_Config (HSE, PLL) */
    BOOT_CACHE    = 2,   /**< clock OK; ligando ICACHE e SRAMCACHED */
    BOOT_SHIM     = 3,   /**< GPIO, temporizadores e RTC da placa */
    BOOT_LCD      = 4,   /**< entrando em BSP_LCD_InitEx -- PLL3 do LTDC */
    BOOT_TOUCH    = 5,   /**< LCD OK; inicializando o toque GT911 */
    BOOT_LVGL     = 6,   /**< toque resolvido; lv_init e fontes */
    BOOT_APP      = 7,   /**< LVGL OK; montando a aplicacao */
    BOOT_RODANDO  = 8,   /**< entrou no laco principal */
    BOOT_DIAG     = 9    /**< firmware de LCD PURO (make DIAG=1) -- nunca sai daqui */
} bootStep_t;

/* volatile: o valor tem de estar na memoria quando o ST-LINK o ler, e nao num
 * registrador que o otimizador achou suficiente. */
extern volatile uint32_t g_bootStep;

/* --- E SE ELE CAIU? -------------------------------------------------------
 *
 * O g_bootStep acima diz ATE ONDE o arranque foi. Nao diz se o firmware
 * MORREU depois -- e uma falha de memoria depois do LCD deixa exatamente a
 * mesma cara que "nao desenhou": tela preta, retroiluminador aceso, silencio.
 *
 * Os seis tratadores de falha do Cortex-M eram `while(1) { }` mudos. Agora
 * carimbam aqui e piscam os DOIS LEDs em alternancia -- padrao que nao se
 * confunde com o Error_Handler, que pisca so o vermelho.
 *
 * Achado por revisao independente em 28/08/2026: sem isto, uma classe inteira
 * de defeitos se disfarcava de "a tela nao ligou". */
typedef enum {
    FALTA_NENHUMA    = 0,   /**< nao caiu */
    FALTA_HARD       = 1,   /**< HardFault -- o caso comum: ponteiro invalido */
    FALTA_MEM        = 2,   /**< MemManage -- MPU */
    FALTA_BARRAMENTO = 3,   /**< BusFault -- periferico sem clock, endereco morto */
    FALTA_USO        = 4,   /**< UsageFault -- instrucao/alinhamento */
    FALTA_SEGURA     = 5,   /**< SecureFault -- TrustZone */
    FALTA_NMI        = 6,   /**< NMI */
    FALTA_ASSERT     = 7,   /**< LV_ASSERT do LVGL: heap esgotado ou ponteiro nulo */
    FALTA_HEAP_LIBC  = 8    /**< alguem pediu memoria ao malloc da newlib (_sbrk, syscalls.c) */
    /* O 8 estava proposto para o assert() da newlib (R16-16, revisao de
     * 23/09/2026, ainda aberto). Desde 26/11 ele e do _sbrk: o assert, quando
     * vier, fica com o proximo livre. */
} falta_t;

extern volatile uint32_t g_falta;

/* O _sbrk de syscalls.c chega aqui: carimba FALTA_HEAP_LIBC e para como as
 * outras quedas (tela vermelha, LEDs alternando). Em stm32u5xx_it.c. */
void HmblSbrkRecusado(void);

/* Prototipos num cabecalho so (MISRA 8.4, 07/12/2026): antes cada chamador
 * os declarava a mao, e o compilador nao conferia definicao contra uso.
 * board_shim.c: */
void BoardShim_GpioInit(void);
void BoardShim_TimersInit(void);
void BoardShim_RtcInit(void);
void HmblGpuNaoRespondeu(void);   /* chamada do driver NemaGFX do LVGL */
/* stm32u5xx_it.c: */
void HmblPainelDeFalta(void);

/* Quantas vezes a GPU2D reclamou de erro.
 *
 * Zero e o esperado. Diferente de zero com a tela congelada quer dizer que o
 * NeoChrom falhou -- ver HAL_GPU2D_ErrorCallback em board_shim.c, que ate
 * 28/08/2026 era um `for(;;)` dentro da propria interrupcao. So existe nos
 * binarios com a GPU ligada. */
extern volatile uint32_t g_gpu2dErro;

/* --- perifericos que a aplicacao referencia -------------------------------
 *
 * Definidos em board_shim.c. LEIA aquele arquivo antes de confiar neles: no
 * kit de avaliacao nem todos tem para onde ir, e alguns sao inertes de
 * proposito. */
extern TIM_HandleTypeDef  htim3;    /* PWM: buzzer no produto               */
extern TIM_HandleTypeDef  htim15;   /* PWM: brilho do painel no produto     */
extern I2C_HandleTypeDef  hi2c1;
extern I2C_HandleTypeDef  hi2c4;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart7;
extern RTC_HandleTypeDef  hrtc;

/* Memoria volatil e tique dos sensores, nos dois builds (demo_backends.c). */
void ramStoreInstall(void);
void sensoresBomba(void);

#if HM_BL_DEMO
/* Firmware de DEMONSTRACAO -- ver Core/Src/demo_backends.c. Dados sinteticos e
 * memoria volatil, para a primeira gravacao nao mostrar uma interface vazia.
 * Desliga com: make DEMO=0 */
void demoInstallBackends(void);
void demoSeedExams(void);
#else
/* Build do produto: o sensor e o MAG de verdade (magSensor.c), memoria em RAM. */
void produtoInstallBackends(void);
#endif

#if LV_USE_NEMA_GFX
/* O NeoChrom. A cola do LVGL declara este mesmo nome por conta propria; aqui
 * ele existe para stm32u5xx_it.c poder passar o handle aos tratadores. */
extern GPU2D_HandleTypeDef hgpu2d;
void BoardShim_Gpu2dInit(void);
#endif

/* Linhas de habilitacao do produto. No kit apontam para PD0 e PD1: ver abaixo e
 * o board_shim.c. */
#define PRH_EN_GPIO_Port   GPIOD
/* ⚠ PD0 e PD1 NAO sao pinos livres: o UM3223 diz que sao LCD_B4 e LCD_B5,
 * bits do canal azul do painel. Os defines ficam porque a aplicacao os usa,
 * mas o board_shim NAO os configura mais -- ver o comentario la.
 *
 * SE ALGUM DIA ALGUEM PRECISAR DE GPIO DE VERDADE NESTE KIT -- para instrumentar
 * um sinal com osciloscopio, por exemplo --, os pinos livres estao no conector
 * CN1, rotulado "Spare GPIO" na propria serigrafia da MB1918C: PG15, PG12, PG10,
 * PG9, PF2, PE3, PE1, PD5, PC12, PC11, PC10, PC0, PB8 e PB7. Esses sim estao
 * disponiveis; PD0 e PD1 nunca estiveram. */
#define PRH_EN_Pin         GPIO_PIN_0
#define LTDC_EN_GPIO_Port  GPIOD
#define LTDC_EN_Pin        GPIO_PIN_1

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
