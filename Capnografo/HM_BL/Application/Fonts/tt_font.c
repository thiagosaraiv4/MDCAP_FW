/*******************************************************************************
 * Custom TrueType font engine integration for LVGL 9
 ******************************************************************************/

#include "lvgl.h"
#include "gl_true_type.h"
#include <math.h>

extern const uint8_t System_Font[];
gl_font_t default_font;

typedef struct {
    gl_font_t * font;
    int size;
} tt_font_dsc_t;

static const tt_font_dsc_t dsc_tt        = { &default_font, 36 };
static const tt_font_dsc_t dsc_tt_12     = { &default_font, 14 };
static const tt_font_dsc_t dsc_tt_14     = { &default_font, 14 };
static const tt_font_dsc_t dsc_tt_16     = { &default_font, 16 };
/* Escala para as telas de calorimetria. Os tamanhos antigos (14/16/36/52/100)
 * nao davam a hierarquia que a tela de monitoramento pede: rotulo pequeno,
 * valor grande, unidade pequena, em tres pesos visuais diferentes. */
static const tt_font_dsc_t dsc_tt_20     = { &default_font, 20 };
static const tt_font_dsc_t dsc_tt_28     = { &default_font, 28 };
static const tt_font_dsc_t dsc_tt_44     = { &default_font, 44 };

static const tt_font_dsc_t dsc_ubuntu_16 = { &default_font, 52 };
static const tt_font_dsc_t dsc_ubuntu_60 = { &default_font, 100 };

void initTTfont(void)
{
    stbtt_InitFont(&default_font, System_Font, 0);
}

/**
 * Used as `get_glyph_dsc` callback in LVGL 9 native font format.
 */
bool TT_get_glyph_dsc_cb(const lv_font_t * font,
                         lv_font_glyph_dsc_t * dsc_out,
                         uint32_t unicode_letter,
                         uint32_t unicode_letter_next)
{
    if(unicode_letter < 0x20 ||
       unicode_letter == 0xf8ff || /*LV_SYMBOL_DUMMY*/
       unicode_letter == 0x200c) { /*ZERO WIDTH NON-JOINER*/
        dsc_out->box_w = 0;
        dsc_out->adv_w = 0;
        dsc_out->box_h = 0;
        dsc_out->ofs_x = 0;
        dsc_out->ofs_y = 0;
        dsc_out->format = LV_FONT_GLYPH_FORMAT_A8;
        dsc_out->is_placeholder = false;
        dsc_out->resolved_font = font;
        return true;
    }

    const tt_font_dsc_t * tt_dsc = (const tt_font_dsc_t *)font->dsc;
    float scale = stbtt_ScaleForPixelHeight(tt_dsc->font, tt_dsc->size);
    int g1 = stbtt_FindGlyphIndex(tt_dsc->font, (int)unicode_letter);

    /* Indice 0 e o .notdef do TrueType — o retangulo vazio. Antes seguiamos em
     * frente e o desenhavamos, e essa e a origem do tofu nos widgets do LVGL:
     * teclado, dropdown e afins usam constantes LV_SYMBOL_*, cujos codepoints
     * nao existem no nosso icon font.
     *
     * Devolvendo false, o LVGL passa a consultar font->fallback (a Montserrat,
     * que tem esses simbolos) em vez de aceitar o .notdef. O fallback SO e
     * consultado quando este callback falha. */
    if(g1 == 0) return false;

    int x1, y1, x2, y2;

    stbtt_GetGlyphBitmapBoxSubpixel(tt_dsc->font, g1, scale, &x1, &y1, &x2, &y2);
    int g2 = 0;
    if(unicode_letter_next != 0) {
        g2 = stbtt_FindGlyphIndex(tt_dsc->font, (int)unicode_letter_next);
    }
    int advw, lsb;
    stbtt_GetGlyphHMetrics(tt_dsc->font, g1, &advw, &lsb);
    int k = stbtt_GetGlyphKernAdvance(tt_dsc->font, g1, g2);
    dsc_out->adv_w = (uint16_t)floor((((float)advw + (float)k) * scale) + 0.5f);
    dsc_out->box_w = (x2 - x1 + 1);
    dsc_out->box_h = (y2 - y1 + 1);
    dsc_out->ofs_x = x1;
    dsc_out->ofs_y = -y2;
    dsc_out->format = LV_FONT_GLYPH_FORMAT_A8;
    dsc_out->is_placeholder = false;
    dsc_out->resolved_font = font;
    dsc_out->gid.index = unicode_letter;

    return true;
}

/**
 * Used as `get_glyph_bitmap` callback in LVGL 9 native font format.
 */
#include "perf_measure.h"

const void * TT_get_bitmap_fmt_txt(lv_font_glyph_dsc_t * g_dsc, lv_draw_buf_t * draw_buf)
{
    uint32_t t_start = perf_start();
    uint32_t unicode_letter = g_dsc->gid.index;

    /* CONTRATO DA v9.2:
     *
     * A v8 esperava um uint8_t* cru com os pixels. A v9 espera um lv_draw_buf_t*:
     * em lv_draw_sw_letter.c ela faz
     *     lv_draw_buf_t * db = glyph_draw_dsc->glyph_data;
     *     blend_dsc.mask_buf    = db->data;
     *     blend_dsc.mask_stride = db->header.stride;
     *
     * O correto e rasterizar DENTRO do draw_buf que a propria v9 fornece e devolver
     * esse draw_buf. Tambem e obrigatorio respeitar o stride do LVGL. */

    const lv_font_t * font = g_dsc->resolved_font;
    const tt_font_dsc_t * tt_dsc = (const tt_font_dsc_t *)font->dsc;

    float scale = stbtt_ScaleForPixelHeight(tt_dsc->font, tt_dsc->size);
    int g1 = stbtt_FindGlyphIndex(tt_dsc->font, (int)unicode_letter);
    int x1, y1, x2, y2;
    stbtt_GetGlyphBitmapBoxSubpixel(tt_dsc->font, g1, scale, &x1, &y1, &x2, &y2);

    int w = x2 - x1 + 1;
    int h = y2 - y1 + 1;
    if(w <= 0 || h <= 0 || draw_buf == NULL || draw_buf->data == NULL) return NULL;

    uint32_t stride = lv_draw_buf_width_to_stride(w, LV_COLOR_FORMAT_A8);

    /* O rasterizador so escreve os pixels cobertos pelo contorno; o resto do buffer
     * (inclusive o preenchimento do stride) precisa comecar zerado, senao aparecem
     * restos do glifo anterior. */
    lv_memzero(draw_buf->data, stride * (uint32_t)h);

    stbtt__bitmap bitmap;
    bitmap.w      = w;
    bitmap.h      = h;
    bitmap.stride = (int)stride;
    bitmap.pixels = draw_buf->data;

    stbtt_MakeGlyphBitmapSubpixel(tt_dsc->font, &bitmap, w, h, (int)stride, scale, g1);

    g_perf.font_us = perf_stop_us(t_start);
    /* A soma e a contagem dizem quanto do quadro e rasterizacao (o roteiro da
     * bancada): o font_us sozinho e so a ultima letra. */
    g_perf.glyphs++;
    g_perf.font_us_sum += g_perf.font_us;
    return draw_buf;
}

const lv_font_t lv_font_tt = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 36,
    .base_line = 3,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &dsc_tt
};

const lv_font_t lv_font_tt_12 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 14,
    .base_line = 3,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &dsc_tt_12
};

/* Substituto do lv_font_montserrat_14 como fonte padrao da interface.
 *
 * O montserrat_14 de fabrica do LVGL 9 so traz 32..126 e uma lista esparsa a
 * partir de 176 (os LV_SYMBOL_*). Os icones do aparelho estao em U+00FD..U+0130 e
 * os acentos do portugues em U+00E0..U+00FC - nada disso existe naquela fonte,
 * por isso saiam todos como tofu. O System_Font[] embutido no firmware tem os
 * 243 glifos, entao rasterizar por aqui resolve icones e acentos de uma vez.
 *
 * line_height 16 / base_line 3 sao copiados do montserrat_14 de proposito: as
 * telas foram diagramadas com essa caixa de linha, e mudar a altura empurraria
 * todos os textos. O desenho sai um tico menor que o montserrat porque o
 * stbtt_ScaleForPixelHeight normaliza por ascent-descent e o lv_font_conv
 * normaliza pelo quadrado em - se ficar pequeno demais, subir dsc_tt_14 para 15
 * ou 16 corrige sem mexer no resto.
 *
 * Custo: nao ha cache nenhum de glifo. Cada letra e rasterizada de novo a cada
 * redesenho. Na 9.1 o LV_CACHE_DEF_SIZE NAO ajuda nisso - ele so alimenta o
 * decodificador de imagens; o unico cache de glifo da biblioteca esta dentro do
 * binding do FreeType. Se um dia isto pesar, o caminho e montar um lv_cache_t
 * aqui mesmo (lv_cache_create com lv_cache_class_lru_rb_count), do jeito que o
 * lv_freetype_glyph.c faz. Medido em 03/08/2026: custo pequeno, nao compensou. */
/* Esta e a LV_FONT_DEFAULT. O fallback para a Montserrat existe como rede de
 * seguranca: widgets do proprio LVGL usam constantes LV_SYMBOL_* (o dropdown,
 * por exemplo, usa LV_SYMBOL_DOWN na setinha), e esses codepoints vivem na
 * fonte de simbolos embutida da biblioteca, nao no nosso icon font. Sem
 * fallback eles saem como tofu. Onde a aparencia importa, definimos o simbolo
 * explicitamente com um ICON_* nosso; o fallback cobre o que passar batido. */
const lv_font_t lv_font_tt_14 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 16,
    .base_line = 3,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &dsc_tt_14,
    .fallback = &lv_font_montserrat_14
};

const lv_font_t lv_font_tt_16 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 16,
    .base_line = 3,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &dsc_tt_16
};

/* line_height ~1.25x o corpo e base_line ~0.22x (a descida real da fonte), para
 * que cedilha, 'g' e 'p' nao sejam cortados como acontece nos tamanhos antigos,
 * que usam base_line fixo de 3 px. */
const lv_font_t lv_font_tt_20 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 25,
    .base_line = 5,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -2,
    .underline_thickness = 1,
    .dsc = &dsc_tt_20,
    .fallback = &lv_font_montserrat_14
};

const lv_font_t lv_font_tt_28 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 35,
    .base_line = 6,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -2,
    .underline_thickness = 2,
    .dsc = &dsc_tt_28,
    .fallback = &lv_font_montserrat_14
};

const lv_font_t lv_font_tt_44 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 55,
    .base_line = 10,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -3,
    .underline_thickness = 2,
    .dsc = &dsc_tt_44,
    .fallback = &lv_font_montserrat_14
};

const lv_font_t ubuntu_16 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 52,
    .base_line = 3,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &dsc_ubuntu_16
};

const lv_font_t ubuntu_60 = {
    .get_glyph_dsc = TT_get_glyph_dsc_cb,
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,
    .line_height = 100,
    .base_line = 3,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &dsc_ubuntu_60
};
