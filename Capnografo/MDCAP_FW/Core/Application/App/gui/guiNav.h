/**
 * @file guiNav.h
 * @brief Navegacao entre paginas, com transicao.
 *
 * Ate aqui cada tela so removia o proprio flag HIDDEN e esconder a anterior
 * era responsabilidade de quem navegava — o que significa que ninguem fazia,
 * e as telas se empilhavam. Este modulo centraliza a troca num lugar so.
 *
 * A transicao e curta e sem gracinha (180 ms, ease-out), como o design system
 * pede: movimento aqui serve para o operador perceber que a tela mudou, nao
 * para enfeitar. Em equipamento de beira de leito, animacao decorativa atrasa
 * leitura.
 *
 * No STM32U5 o NeoChrom acelera esse fade; no simulador ele roda em software,
 * que e mais caro mas continua imperceptivel a 60 fps.
 */

#ifndef APPLICATION_APP_GUI_GUINAV_H_
#define APPLICATION_APP_GUI_GUINAV_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/** Duracao da transicao. O design system especifica 150-200 ms. */
#define GUI_NAV_MS 180

/**
 * @brief Mostra uma pagina, escondendo as demais, com fade de entrada.
 *
 * A StatusBar nao entra na troca: e chrome permanente e pisca-la a cada
 * navegacao faria a tela inteira parecer instavel.
 *
 * @param page pagina a exibir; NULL apenas esconde todas.
 */
void guiShowPage(lv_obj_t * page);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_GUINAV_H_ */
