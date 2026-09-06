/**
 * @file lvgl_port.c
 * @brief Display do LVGL sobre o LTDC, pelo driver oficial lv_st_ltdc.
 *
 * Ver lvgl_port.h para a origem deste arquivo e para por que a metade de toque
 * do original NAO veio junto.
 */
#include "lvgl_port.h"

#include "main.h"
#include "lvgl.h"

/* ⚠ ESTE ARQUIVO INTEIRO COMPILA VAZIO HOJE, e isso e deliberado.
 *
 * LV_USE_ST_LTDC esta em 0 no lv_conf.h desde 05/09/2026, entao
 * lv_st_ltdc_create_direct() nem existe e este modulo nao poderia se ligar. A
 * chave sai de 0 na BANCADA, junto com as outras tres coisas que ela habilita
 * (USE_HAL_LTDC_REGISTER_CALLBACKS, o handler do LTDC e a troca do main.c).
 *
 * Por que a guarda e necessaria em vez de so nao chamar: ligar
 * USE_HAL_LTDC_REGISTER_CALLBACKS sozinho MUDA O BSP -- ver o comentario dessa
 * flag em Core/Inc/stm32u5xx_hal_conf.h. As quatro coisas sobem juntas ou
 * nenhuma sobe. */
#if LV_USE_ST_LTDC

/* ---------------------------------------------------------------- buffers
 *
 * DOIS framebuffers inteiros, em modo direto: o LVGL desenha no que o LTDC nao
 * esta varrendo e a troca acontece no apagamento vertical. Nao ha rasgo, e nao
 * ha copia de quadro.
 *
 * RGB565, 2 bytes por pixel: 800*480*2 = 768.000 bytes = 750K exatos, cada um.
 *
 * O port de origem usa RGB888 e gasta 1125K por buffer. Ficamos em 16 bpp por
 * duas razoes: e o que ja roda nesta placa desde 28/08/2026, e os 375K de
 * diferenca por buffer sao o que permite o DEMO=1 caber. Ver lv_conf.h,
 * LV_COLOR_DEPTH, e o cabecalho de MEMORY no .ld.
 *
 * FB1 vai para a secao .fb1_section. Ele precisa de endereco fixo porque o LTDC
 * comeca a varrer antes de o codigo C poder dizer qualquer coisa; no .bss,
 * andaria a cada variavel nova.
 *
 * ⚠ A SECAO .fb1_section AINDA NAO EXISTE NO .ld DE PRODUCAO. O linker script
 * que a define -- com RAM2 de 750K em 0x20000000 e RAM de 2258K em 0x200BB800
 * -- esta guardado em:
 *
 *     HM_BL/Docs/hardware/PASSO2-linker-RAM2-750K.ld.proposto
 *
 * Ele entra junto com a troca do main.c, e os dois sao INSEPARAVEIS: com RAM2
 * levando 750K e o main.c ainda declarando os seus proprios FB1/FB2 na .bss,
 * sao tres framebuffers para a memoria de dois e o link estoura em 161.640
 * bytes. Foi assim que o acoplamento foi confirmado, em 04/09/2026 -- trocando
 * so o .ld e lendo o erro.
 *
 * Ate la, .fb1_section e uma secao orfa que o linker acomoda sozinho -- e como
 * ninguem chama lvgl_port_init(), o --gc-sections descarta os dois vetores
 * antes de isso importar.
 *
 * FB2 e .bss comum: ninguem de fora precisa saber onde ele esta.
 *
 * O alinhamento de 32 e a linha de cache. O LTDC le por DMA, sem passar pelo
 * cache do nucleo.
 */
#define LVGL_PORT_FB_PIXELS  (MY_DISP_HOR_RES * MY_DISP_VER_RES)

static uint16_t fb1[LVGL_PORT_FB_PIXELS]
    __attribute__((section(".fb1_section"), aligned(32)));

static uint16_t fb2[LVGL_PORT_FB_PIXELS] __attribute__((aligned(32)));

/* Conferencia em tempo de compilacao: o .ld preparado reserva 750K para a RAM2,
 * e essa conta so fecha em RGB565. Trocar LV_COLOR_DEPTH para 24 sem mexer no
 * .ld passaria pelo compilador e estouraria a regiao no link -- com mensagem
 * sobre regiao cheia, que nao aponta para a causa. Aqui a mensagem aponta. */
_Static_assert(sizeof(fb1) == 800u * 480u * 2u,
               "framebuffer nao esta em RGB565: reveja LV_COLOR_DEPTH e o LENGTH de RAM2 no .ld");

void * lvgl_port_framebuffer1(void) { return fb1; }
void * lvgl_port_framebuffer2(void) { return fb2; }

void lvgl_port_init(void)
{
    /* O driver le largura, altura e formato de pixel de hltdc.LayerCfg[0].
     * Por isso o MX_LTDC_Init() tem de ter rodado antes -- ver lvgl_port.h. */
    lv_st_ltdc_create_direct(fb1, fb2, 0);
}

#endif /* LV_USE_ST_LTDC */
