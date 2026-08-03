/*******************************************************************************
 * Size: 14 px
 * Bpp: 4
 * Opts: --no-compress --no-prefilter --bpp 4 --size 14 --font Montserrat-Medium.ttf -r 0x20-0x7F,0xB0,0x2022 --font FontAwesome5-Solid+Brands+Regular.woff -r 61441,61448,61451,61452,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650 --format lvgl -o lv_font_montserrat_14.c --force-fast-kern-format
 ******************************************************************************/

#include "lvgl.h"
#include "gl_true_type.h"

extern const uint8_t System_Font[];
gl_font_t default_font;

const lv_font_t lv_font_tt;

void initTTfont()
{
    stbtt_InitFont(&default_font, System_Font, 0);
}

/**
 * Used as `get_glyph_dsc` callback in LittelvGL's native font format if the font is uncompressed.
 * @param font_p pointer to font
 * @param dsc_out store the result descriptor here
 * @param letter a UNICODE letter code
 * @return true: descriptor is successfully loaded into `dsc_out`.
 *         false: the letter was not found, no data is loaded to `dsc_out`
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
        dsc_out->box_h = 0;                                /*height of the bitmap in [px]*/
        dsc_out->ofs_x = 0;                                           /*X offset of the bitmap in [pf]*/
        dsc_out->ofs_y = 0;                                           /*Y offset of the bitmap in [pf]*/
        dsc_out->bpp   = 8;
        dsc_out->is_placeholder = false;
        return true;
    }


    float scale = stbtt_ScaleForPixelHeight((gl_font_t*)font->dsc, font->size);
    int g1 = stbtt_FindGlyphIndex((gl_font_t*)font->dsc, (int)unicode_letter);
    int x1, y1, x2, y2;

    stbtt_GetGlyphBitmapBoxSubpixel((gl_font_t*)font->dsc, g1, scale, &x1, &y1, &x2, &y2);
    int g2 = 0;
    if(unicode_letter_next != 0) {
        g2 = stbtt_FindGlyphIndex((gl_font_t*)font->dsc, (int)unicode_letter_next);
    }
    int advw, lsb;
    stbtt_GetGlyphHMetrics((gl_font_t*)font->dsc, g1, &advw, &lsb);
    int k = stbtt_GetGlyphKernAdvance((gl_font_t*)font->dsc, g1, g2);
    dsc_out->adv_w = (uint16_t)floor((((float)advw + (float)k) * scale) +
                                      0.5f); /*Horizontal space required by the glyph in [px]*/

    dsc_out->adv_w = (uint16_t)floor((((float)advw + (float)k) * scale) +
                                      0.5f); /*Horizontal space required by the glyph in [px]*/
    dsc_out->box_w = (x2 - x1 + 1);                                /*width of the bitmap in [px]*/
    dsc_out->box_h = (y2 - y1 + 1);                                /*height of the bitmap in [px]*/
    dsc_out->ofs_x = x1;                                           /*X offset of the bitmap in [pf]*/
    dsc_out->ofs_y = -y2; /*Y offset of the bitmap measured from the as line*/
    dsc_out->bpp = 8;     /*Bits per pixel: 1/2/4/8*/
    dsc_out->is_placeholder = false;
    /* O glifo foi encontrado NA FONTE RECEBIDA, não numa fonte de fallback. Apontar para
     * &lv_font_tt fixo fazia lv_draw_sw_letter() buscar o bitmap sempre com font->size = 36,
     * então lv_font_tt_12, lv_font_tt_16, ubuntu_16 e ubuntu_60 tinham métrica do tamanho
     * pedido mas bitmap de 36px. */
    dsc_out->resolved_font = font;

    return true;          /*true: glyph found; false: glyph was not found*/
}

/**
 * Used as `get_glyph_bitmap` callback in LittelvGL's native font format if the font is uncompressed.
 * @param font pointer to font
 * @param unicode_letter a unicode letter which bitmap should be get
 * @return pointer to the bitmap or NULL if not found
 */
const uint8_t * TT_get_bitmap_fmt_txt(const lv_font_t * font, uint32_t unicode_letter)
{
    static uint8_t buffer[130*130];
    static stbtt__bitmap bitmap;
    bitmap.pixels = buffer;

    float scale = stbtt_ScaleForPixelHeight((gl_font_t*)font->dsc, font->size);
    int g1 = stbtt_FindGlyphIndex((gl_font_t*)font->dsc, (int)unicode_letter);
    int x1, y1, x2, y2;
    stbtt_GetGlyphBitmapBoxSubpixel((gl_font_t*)font->dsc, g1, scale, &x1, &y1, &x2, &y2);
    int w, h;
    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    stbtt_MakeGlyphBitmapSubpixel((gl_font_t*)font->dsc, &bitmap, w, h, w, scale, g1);

    return buffer; /*Or NULL if not found*/
}

const lv_font_t lv_font_tt=
{
    .get_glyph_dsc = TT_get_glyph_dsc_cb,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 36,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .size = 36,
    .dsc = &default_font           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};


const lv_font_t lv_font_tt_12 =
{
    .get_glyph_dsc = TT_get_glyph_dsc_cb,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 14,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .size = 14,
    .dsc = &default_font           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};

const lv_font_t lv_font_tt_16 =
{
    .get_glyph_dsc = TT_get_glyph_dsc_cb,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = TT_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 16,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .size = 16,
    .dsc = &default_font           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};

const lv_font_t ubuntu_16 =
    {
        .get_glyph_dsc = TT_get_glyph_dsc_cb,    /*Function pointer to get glyph's data*/
        .get_glyph_bitmap = TT_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
        .line_height = 52,          /*The maximum line height required by the font*/
        .base_line = 3,             /*Baseline measured from the bottom of the line*/
        .subpx = LV_FONT_SUBPX_NONE,
        .underline_position = -1,
        .underline_thickness = 1,
        .size = 52,
        .dsc = &default_font           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};

const lv_font_t ubuntu_60 =
    {
        .get_glyph_dsc = TT_get_glyph_dsc_cb,    /*Function pointer to get glyph's data*/
        .get_glyph_bitmap = TT_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
        .line_height = 100,          /*The maximum line height required by the font*/
        .base_line = 3,             /*Baseline measured from the bottom of the line*/
        .subpx = LV_FONT_SUBPX_NONE,
        .underline_position = -1,
        .underline_thickness = 1,
        .size = 100,
        .dsc = &default_font           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};
