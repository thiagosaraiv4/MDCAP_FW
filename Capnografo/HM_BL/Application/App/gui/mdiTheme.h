/**
 * @file mdiTheme.h
 * @brief Tokens visuais das telas do calorimetro.
 *
 * Derivados do design system MDI Metabolix. Os valores foram escolhidos para
 * cair EXATOS na grade do RGB565 (R e B multiplos de 8, G multiplo de 4), entao
 * o que se ve no simulador e o que o painel de 16 bits mostra, sem desvio de
 * quantizacao. O preto do sistema (#0a0d0f) quantiza para #080c08 e perde o tom
 * frio de ardosia; por isso #080c10 no lugar.
 *
 * REGRA DE COR: vermelho e ambar sao exclusivos de alarme e fora-de-faixa.
 * Nunca uma cor por parametro — se um valor e sempre vermelho, vermelho deixa
 * de significar alguma coisa quando importa.
 */

#ifndef APPLICATION_APP_GUI_MDITHEME_H_
#define APPLICATION_APP_GUI_MDITHEME_H_

#define COL_BG_APP        lv_color_hex(0x080c10)
#define COL_BG_SURFACE    lv_color_hex(0x101418)
#define COL_BG_PANEL      lv_color_hex(0x182028)
#define COL_BORDER        lv_color_hex(0x283438)
#define COL_TEXT          lv_color_hex(0xf0f4f8)
#define COL_TEXT_SEC      lv_color_hex(0xa0b4b8)
#define COL_TEXT_TER      lv_color_hex(0x789098)
#define COL_ACCENT        lv_color_hex(0x18a898)
#define COL_ACCENT_2      lv_color_hex(0x387ca8)
#define COL_ALARM         lv_color_hex(0xd02c28)
#define COL_WARN          lv_color_hex(0xd09810)
#define COL_OK            lv_color_hex(0x289c58)

/** A StatusBar ocupa os 40px do topo; sobram 440 para as telas. */
#define SCR_Y0        40
#define SCR_H         440

/** Altura minima de alvo tocavel. 44px na tela de 7" = 8,4mm; os calorimetros
 *  de referencia usam ~9mm nas barras de comando. Abaixo disso fica ruim de
 *  acertar com luva. */
#define TOUCH_MIN     44

/** Quantos pixels o dedo pode escorregar antes de o LVGL classificar o toque
 *  como ROLAGEM. Passando disso, o clique nao e mais entregue: o lv_indev manda
 *  SCROLL_THROW_BEGIN no lugar de LV_EVENT_CLICKED (lv_indev.c:1526), e nao ha
 *  volta — o clique some ainda que o dedo retorne ao ponto de partida.
 *
 *  O padrao da LVGL e 10 px. Nos dois paineis 800x480 deste projeto isso da
 *  pouco espaco: 1,79 mm no 7" da Advantech da apresentacao (pitch 179 um) e
 *  1,36 mm no 5" RK050HR18 do DK2. E a mesma ordem do "touch slop" de um
 *  celular, so que celular se opera com o dedo nu e este aparelho com luva.
 *
 *  20 px = 3,6 mm no 7" e 2,7 mm no 5". Continua menos da metade de TOUCH_MIN,
 *  entao um deslize deliberado para rolar segue respondendo de imediato.
 *
 *  Aplicado em main_app() (app.cpp), a TODOS os indev de ponteiro. NAO no
 *  arranque de cada plataforma: o simulador e o firmware criam o indev em
 *  arquivos diferentes, e um dos dois esqueceria. */
#define TOUCH_SCROLL_LIMIT  20

#endif /* APPLICATION_APP_GUI_MDITHEME_H_ */
