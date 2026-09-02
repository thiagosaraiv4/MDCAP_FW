/**
 * @file lucide.h
 * @brief Icones Lucide rasterizados em A8.
 *
 * O design system Metabolix especifica o Lucide (lucide.dev): traco fino,
 * geometrico, sem preenchimento — o desenho que instrumentos hospitalares usam.
 *
 * Os SVGs de origem ficam em C:/dev/icons/ e sao convertidos por script. Ver o
 * cabecalho de lucide.c para por que sao bitmaps e nao vetor em execucao.
 *
 * A cor NAO esta no dado: A8 guarda so o alfa, e o tom vem por parametro. O
 * mesmo icone serve texto secundario, alarme ou fundo de acento.
 */

#ifndef APPLICATION_APP_GUI_LUCIDE_H_
#define APPLICATION_APP_GUI_LUCIDE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern const lv_image_dsc_t * lucide_info;
extern const lv_image_dsc_t * lucide_flag;
extern const lv_image_dsc_t * lucide_square;
extern const lv_image_dsc_t * lucide_save;

/**
 * @brief Cria um icone Lucide de 18px com a cor pedida.
 * @param parent objeto pai
 * @param icon   um dos lucide_*
 * @param color  cor do traco
 */
lv_obj_t * lucideIcon(lv_obj_t * parent, const lv_image_dsc_t * icon, lv_color_t color);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_LUCIDE_H_ */
