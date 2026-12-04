/* LVGL de mentira para os testes de unidade (PEN-065, 03/12/2026).
 *
 * Os modulos de perigo nao desenham nada, mas incluem app.h e headers da
 * GUI, que citam tipos do LVGL so em declaracoes. Quatro tipos opacos bastam;
 * nenhum simbolo do LVGL e ligado. Se um teste precisar de mais do que isto,
 * o modulo testado esta misturando conta com tela -- e isso e o defeito. */
#ifndef LVGL_H_STUB_UNIDADE
#define LVGL_H_STUB_UNIDADE
/* O lvgl.h de verdade traz estes, e o app.h conta com eles. */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef struct _lv_obj_t   lv_obj_t;
typedef struct _lv_indev_t lv_indev_t;
typedef struct _lv_style_t lv_style_t;
typedef struct _lv_font_t  lv_font_t;
#endif
