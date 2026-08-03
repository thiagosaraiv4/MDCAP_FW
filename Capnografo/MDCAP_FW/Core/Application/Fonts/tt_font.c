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
static const tt_font_dsc_t dsc_tt_16     = { &default_font, 16 };
static const tt_font_dsc_t dsc_ubuntu_16 = { &default_font, 52 };
static const tt_font_dsc_t dsc_ubuntu_60 = { &default_font, 100 };

void initTTfont()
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

    return true;
}

/**
 * Used as `get_glyph_bitmap` callback in LVGL 9 native font format.
 */
const void * TT_get_bitmap_fmt_txt(lv_font_glyph_dsc_t * g_dsc, uint32_t unicode_letter, lv_draw_buf_t * draw_buf)
{
    LV_UNUSED(draw_buf);
    const lv_font_t * font = g_dsc->resolved_font;
    const tt_font_dsc_t * tt_dsc = (const tt_font_dsc_t *)font->dsc;
    static uint8_t buffer[130*130];
    static stbtt__bitmap bitmap;
    bitmap.pixels = buffer;

    float scale = stbtt_ScaleForPixelHeight(tt_dsc->font, tt_dsc->size);
    int g1 = stbtt_FindGlyphIndex(tt_dsc->font, (int)unicode_letter);
    int x1, y1, x2, y2;
    stbtt_GetGlyphBitmapBoxSubpixel(tt_dsc->font, g1, scale, &x1, &y1, &x2, &y2);
    int w = x2 - x1 + 1;
    int h = y2 - y1 + 1;
    stbtt_MakeGlyphBitmapSubpixel(tt_dsc->font, &bitmap, w, h, w, scale, g1);

    return buffer;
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
