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

/* CACHE DE METRICA (bancada de 10/11/2026). O LVGL pede a metrica de cada
 * letra para medir o texto no layout e de novo para desenhar, e cada pedido
 * procurava o glifo na tabela da fonte e calculava a caixa. Com o bitmap ja em
 * cache, era o que sobrava na montagem de uma tela. Guarda o indice do glifo,
 * a caixa e o avanco de cada (tamanho, letra); o kerning continua calculado a
 * cada par. Tabela cheia: esvazia e recomeca. */
#define TT_MET_SLOTS 1024u                  /* potencia de 2 */

typedef struct {
    uint32_t key;       /* (tamanho << 24) | letra; 0 = vazio */
    int32_t  g;         /* indice do glifo; 0 = a fonte nao tem */
    int32_t  advw;
    int16_t  x1, y1, x2, y2;
} tt_met_t;

static tt_met_t ttMet[TT_MET_SLOTS];
static uint32_t ttMetUsed;

static const tt_met_t * ttMetGet(const tt_font_dsc_t * d, uint32_t letter, float scale)
{
    const uint32_t key = ((uint32_t)d->size << 24) | (letter & 0x00FFFFFFu);
    uint32_t i = (key * 2654435761u) >> 22;
    tt_met_t * s = NULL;
    for(uint32_t n = 0; n < TT_MET_SLOTS; n++) {
        s = &ttMet[(i + n) & (TT_MET_SLOTS - 1u)];
        if(s->key == key) return s;
        if(s->key == 0u) break;
    }
    if(ttMetUsed >= (TT_MET_SLOTS * 3u) / 4u) {
        lv_memzero(ttMet, sizeof(ttMet));
        ttMetUsed = 0;
        s = &ttMet[i & (TT_MET_SLOTS - 1u)];
    }
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0, advw = 0, lsb = 0;
    int g = stbtt_FindGlyphIndex(d->font, (int)letter);
    if(g != 0) {
        stbtt_GetGlyphBitmapBoxSubpixel(d->font, g, scale, &x1, &y1, &x2, &y2);
        stbtt_GetGlyphHMetrics(d->font, g, &advw, &lsb);
    }
    s->key  = key;
    s->g    = g;
    s->advw = advw;
    s->x1 = (int16_t)x1; s->y1 = (int16_t)y1; s->x2 = (int16_t)x2; s->y2 = (int16_t)y2;
    ttMetUsed++;
    return s;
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
    const tt_met_t * met = ttMetGet(tt_dsc, unicode_letter, scale);
    int g1 = met->g;

    /* Indice 0 e o .notdef do TrueType — o retangulo vazio. Antes seguiamos em
     * frente e o desenhavamos, e essa e a origem do tofu nos widgets do LVGL:
     * teclado, dropdown e afins usam constantes LV_SYMBOL_*, cujos codepoints
     * nao existem no nosso icon font.
     *
     * Devolvendo false, o LVGL passa a consultar font->fallback (a Montserrat,
     * que tem esses simbolos) em vez de aceitar o .notdef. O fallback SO e
     * consultado quando este callback falha. */
    if(g1 == 0) return false;

    /* Copia ANTES de pedir a letra seguinte: o pedido pode esvaziar a tabela. */
    const int x1 = met->x1, y1 = met->y1, x2 = met->x2, y2 = met->y2;
    const int advw = met->advw;
    int g2 = 0;
    if(unicode_letter_next != 0) {
        g2 = ttMetGet(tt_dsc, unicode_letter_next, scale)->g;
    }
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

/* CACHE DE GLIFO (bancada de 10/11/2026).
 *
 * Medido no kit: redesenhar a tela inicial inteira levava 200 ms, e 76 % disso
 * era o stb_truetype rasterizando a mesma letra de novo, a cerca de 0,5 ms por
 * letra, com GPU ou sem ela. O rasterizado de cada (tamanho, letra) e sempre
 * igual, entao guarda-se o A8 pronto, ja no stride do LVGL, e o redesenho vira
 * uma copia.
 *
 * Fica em .bss, e nao no pool do LVGL, que tem folga curta. Sem remocao por
 * item: quando a arena ou a tabela enchem, esvazia tudo e recomeca. A interface
 * usa poucas centenas de pares, e o caso de encher e raro. Glifo maior que
 * TT_CACHE_MAX_GLYPH (os corpos de 52 e 100) nao entra. */
#define TT_CACHE_ARENA      (96u * 1024u)
#define TT_CACHE_SLOTS      1024u           /* potencia de 2 */
#define TT_CACHE_MAX_GLYPH  4096u

typedef struct {
    uint32_t key;       /* (tamanho << 24) | letra; 0 = vazio */
    uint32_t off;
    uint16_t w, h;
} tt_cache_slot_t;

static tt_cache_slot_t ttSlots[TT_CACHE_SLOTS];
static uint8_t  ttArena[TT_CACHE_ARENA];
static uint32_t ttArenaUsed;
static uint32_t ttSlotsUsed;
uint32_t g_ttCacheHits, g_ttCacheMisses, g_ttCacheFlushes;

static tt_cache_slot_t * ttCacheFind(uint32_t key)
{
    uint32_t i = (key * 2654435761u) >> 22;     /* 10 bits */
    for(uint32_t n = 0; n < TT_CACHE_SLOTS; n++) {
        tt_cache_slot_t * s = &ttSlots[(i + n) & (TT_CACHE_SLOTS - 1u)];
        if(s->key == key || s->key == 0u) return s;
    }
    return NULL;
}

static void ttCachePut(uint32_t key, const uint8_t * data, uint32_t len, int w, int h)
{
    if(len > TT_CACHE_MAX_GLYPH) return;
    if(ttArenaUsed + len > TT_CACHE_ARENA || ttSlotsUsed >= (TT_CACHE_SLOTS * 3u) / 4u) {
        lv_memzero(ttSlots, sizeof(ttSlots));
        ttArenaUsed = 0;
        ttSlotsUsed = 0;
        g_ttCacheFlushes++;
    }
    tt_cache_slot_t * s = ttCacheFind(key);
    if(s == NULL || s->key != 0u) return;
    lv_memcpy(&ttArena[ttArenaUsed], data, len);
    s->key = key;
    s->off = ttArenaUsed;
    s->w   = (uint16_t)w;
    s->h   = (uint16_t)h;
    ttArenaUsed += len;
    ttSlotsUsed++;
}

/** Esvazia os dois caches. A bateria usa para obter a letra rasterizada de
 *  novo, que e a referencia contra a qual a copia do cache e conferida. */
void ttFontCacheReset(void)
{
    lv_memzero(ttSlots, sizeof(ttSlots));
    lv_memzero(ttMet, sizeof(ttMet));
    ttArenaUsed = 0;
    ttSlotsUsed = 0;
    ttMetUsed   = 0;
}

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

    /* A caixa vem da mesma tabela que respondeu ao get_glyph_dsc: e com ela
     * que o LVGL dimensionou o draw_buf. */
    float scale = stbtt_ScaleForPixelHeight(tt_dsc->font, tt_dsc->size);
    const tt_met_t * met = ttMetGet(tt_dsc, unicode_letter, scale);
    int g1 = met->g;

    int w = met->x2 - met->x1 + 1;
    int h = met->y2 - met->y1 + 1;
    if(w <= 0 || h <= 0 || draw_buf == NULL || draw_buf->data == NULL) return NULL;
    /* Caixa diferente da pedida: desenhar seria escrever fora do buffer. */
    if(w != (int)g_dsc->box_w || h != (int)g_dsc->box_h) return NULL;

    /* Letra ja rasterizada neste tamanho: so copia. A chave 0 e a de vazio, e
     * nenhuma letra desenhavel a produz (o tamanho nunca e 0). */
    const uint32_t key = ((uint32_t)tt_dsc->size << 24) | (unicode_letter & 0x00FFFFFFu);
    {
        const tt_cache_slot_t * hit = ttCacheFind(key);
        if(hit != NULL && hit->key == key && hit->w == w && hit->h == h) {
            const uint32_t st = lv_draw_buf_width_to_stride(hit->w, LV_COLOR_FORMAT_A8);
            lv_memcpy(draw_buf->data, &ttArena[hit->off], st * (uint32_t)hit->h);
            g_ttCacheHits++;
            g_perf.font_us = perf_stop_us(t_start);
            g_perf.font_us_sum += g_perf.font_us;
            return draw_buf;
        }
    }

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
    ttCachePut(key, draw_buf->data, stride * (uint32_t)h, w, h);
    g_ttCacheMisses++;

    g_perf.font_us = perf_stop_us(t_start);
    /* A soma e a contagem dizem quanto do quadro e rasterizacao (o roteiro da
     * bancada): o font_us sozinho e so a ultima letra. Com o cache, glyphs
     * conta so as RASTERIZADAS, e font_us_sum soma tambem as copias. */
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
 * Custo: ate 10/11/2026 nao havia cache de glifo, e cada letra era rasterizada
 * de novo a cada redesenho. O LV_CACHE_DEF_SIZE nao ajuda nisso: so alimenta o
 * decodificador de imagens. A nota antiga daqui, "medido em 03/08/2026: custo
 * pequeno, nao compensou", nao valia para o U5: no kit, 77 % do quadro era
 * rasterizacao. Os caches de bitmap e de metrica estao mais acima. */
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
