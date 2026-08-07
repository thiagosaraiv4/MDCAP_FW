/**
 * @file lucide.h
 * @brief Icones Lucide como SVG embutido.
 *
 * O design system Metabolix especifica o Lucide (lucide.dev): traco de 1,5-2px,
 * sem preenchimento, pontas arredondadas — o desenho geometrico fino que os
 * instrumentos hospitalares usam.
 *
 * Ficam como SVG e nao como bitmap A8 porque o LVGL 9.5 traz parser SVG nativo
 * (LV_USE_SVG). Bitmap exigiria rasterizar cada icone em cada tamanho usado e
 * regerar tudo a cada ajuste de escala; em vetor, o mesmo dado serve 16px e
 * 32px, e no STM32U5 quem rasteriza e o NemaVG por hardware.
 *
 * A cor vem do atributo stroke do proprio SVG. Para recolorir por estado,
 * duplica-se a string com outro stroke — o parser nao aplica recolor do LVGL.
 */

#ifndef APPLICATION_APP_GUI_LUCIDE_H_
#define APPLICATION_APP_GUI_LUCIDE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern const lv_image_dsc_t lucide_info;
extern const lv_image_dsc_t lucide_flag;
extern const lv_image_dsc_t lucide_square;
extern const lv_image_dsc_t lucide_save;

/**
 * @brief Cria um icone Lucide dimensionado dentro de um pai.
 * @param parent  objeto pai
 * @param icon    um dos lucide_*
 * @param size    lado do quadrado, em px
 */
lv_obj_t * lucideIcon(lv_obj_t * parent, const lv_image_dsc_t * icon, lv_coord_t size);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_LUCIDE_H_ */
