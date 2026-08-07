/**
 * @file lucide.c
 * @brief Icones Lucide como SVG embutido.
 */

#include "app.h"
#include "lucide.h"
#include "mdiTheme.h"

#include <string.h>

/* Traco de 2px e pontas arredondadas, como o design system pede. O viewBox de
 * 24 e o padrao do Lucide; a escala real vem do tamanho do objeto LVGL. */
#define LUCIDE_HEAD(stroke) \
    "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' " \
    "stroke='" stroke "' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'>"

#define ICON_STROKE   "#a0b4b8"   /* COL_TEXT_SEC */
#define ICON_DANGER   "#d02c28"   /* COL_ALARM    */
#define ICON_ON_ACCENT "#080c10"  /* COL_BG_APP, para uso sobre o botao teal */

static const char svg_info[] =
    LUCIDE_HEAD(ICON_STROKE)
    "<circle cx='12' cy='12' r='10'/><path d='M12 16v-4'/><path d='M12 8h.01'/>"
    "</svg>";

static const char svg_flag[] =
    LUCIDE_HEAD(ICON_STROKE)
    "<path d='M4 15s1-1 4-1 5 2 8 2 4-1 4-1V3s-1 1-4 1-5-2-8-2-4 1-4 1z'/>"
    "<line x1='4' y1='22' x2='4' y2='15'/>"
    "</svg>";

/* Quadrado cheio: convencao universal de "parar/abortar" em equipamento. */
static const char svg_square[] =
    LUCIDE_HEAD(ICON_DANGER)
    "<rect x='6' y='6' width='12' height='12' rx='1'/>"
    "</svg>";

static const char svg_save[] =
    LUCIDE_HEAD(ICON_ON_ACCENT)
    "<path d='M19 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h11l5 5v11a2 2 0 0 1-2 2z'/>"
    "<polyline points='17 21 17 13 7 13 7 21'/>"
    "<polyline points='7 3 7 8 15 8'/>"
    "</svg>";

/* O decodificador de SVG do LVGL aceita a fonte como LV_IMAGE_SRC_VARIABLE e
 * identifica o formato pelo conteudo, entao o color format fica RAW. */
/* O parametro NAO pode se chamar "data": o pre-processador o substituiria
 * tambem dentro de ".data =", gerando ".svg_info =" e um erro obscuro de
 * membro inexistente. */
#define LUCIDE_DSC(name, src)                        \
    const lv_image_dsc_t name = {                    \
        .header = {                                  \
            .cf = LV_COLOR_FORMAT_RAW,               \
            .w = 24,                                 \
            .h = 24,                                 \
        },                                           \
        .data_size = sizeof(src) - 1,                \
        .data = (const uint8_t *)src,                \
    }

LUCIDE_DSC(lucide_info,   svg_info);
LUCIDE_DSC(lucide_flag,   svg_flag);
LUCIDE_DSC(lucide_square, svg_square);
LUCIDE_DSC(lucide_save,   svg_save);

lv_obj_t * lucideIcon(lv_obj_t * parent, const lv_image_dsc_t * icon, lv_coord_t size)
{
    lv_obj_t * img = lv_image_create(parent);
    lv_image_set_src(img, icon);
    lv_obj_set_size(img, size, size);
    /* O SVG e desenhado no viewBox de 24; escalar por aqui evita gerar uma
     * copia do dado para cada tamanho usado na interface. */
    lv_image_set_scale(img, (uint32_t)(256 * size / 24));
    return img;
}
