/**
 * @file guiSame.h
 * @brief Regravar o MESMO texto ou a MESMA cor nao pede desenho.
 *
 * POR QUE EXISTE (bancada 2, 11/11/2026). O LVGL nao compara: lv_label_set_text
 * com o texto que o rotulo ja tem solta e aloca o texto, invalida a area e
 * marca o leiaute como sujo; lv_obj_set_style_* com o valor que o estilo local
 * ja tem invalida duas vezes. As telas que tem tarefa periodica reescrevem
 * tudo a cada disparo, mude ou nao: medido no simulador em 11/11, a tela
 * inicial PARADA fazia 23 pedidos de desenho a cada 500 ms, a monitoracao 33
 * por leitura com os mesmos valores, e a barra 3 a cada 100 ms sem alarme. No
 * kit, isso e a tela inicial parada gerando 12,8 quadros por segundo (B12).
 *
 * O QUE FAZ. Quem inclui este arquivo passa a chamar, pelos MESMOS nomes do
 * LVGL, versoes que conferem antes: se o rotulo ja tem aquele texto, ou se o
 * estilo LOCAL do objeto ja tem aquele valor, nao fazem nada. A tela fica
 * identica; so some o trabalho repetido.
 *
 * POR QUE PELOS MESMOS NOMES, com macro. A regra tem de valer para toda
 * escrita das telas com tarefa periodica, inclusive a que alguem acrescentar
 * depois; trocar o nome em centenas de linhas mudaria as ancoras dos controles
 * negativos (tools/controles/) sem mudar o que o codigo faz. O preco e que,
 * NESTES ARQUIVOS, lv_label_set_text nao e a funcao do LVGL: quem depurar "por
 * que nao invalidou" encontra a resposta aqui.
 *
 * O QUE NAO FAZ, de proposito:
 *   - compara com o estilo LOCAL, e nao com o valor herdado do tema: se a cor
 *     pedida so coincide com a do tema, ela e gravada assim mesmo, para o
 *     objeto nao mudar de cor quando o tema mudar;
 *   - rotulo com reticencias (LV_LABEL_LONG_DOT) guarda o texto ja cortado, a
 *     comparacao da diferente e o texto e regravado, como antes;
 *   - texto NULL (o "refaca" do LVGL) passa direto.
 *
 * INCLUIR POR ULTIMO, depois dos cabecalhos do LVGL e do projeto: as macros so
 * podem valer para o codigo da tela, nao para os prototipos.
 *
 * Conferido pela bateria ("bancada 2: ... nao pede desenho", que conta as
 * invalidacoes que chegam ao display) e por tools/controles/bancada-2.py.
 */
#ifndef GUI_SAME_H
#define GUI_SAME_H

#include "lvgl.h"
#include <stdarg.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline void guiLabelSetText(lv_obj_t * obj, const char * txt)
{
    if(txt != NULL) {
        const char * atual = lv_label_get_text(obj);
        if(atual != NULL && atual != txt && strcmp(atual, txt) == 0) return;
    }
    lv_label_set_text(obj, txt);
}

/* Formata com o MESMO formatador do lv_label_set_text_fmt (lv_vsnprintf), para
 * o texto comparado ser o que o LVGL escreveria. O que nao couber no buffer
 * vai para o LVGL formatar, sem comparar. */
static inline void guiLabelSetTextFmt(lv_obj_t * obj, const char * fmt, ...) LV_FORMAT_ATTRIBUTE(2, 3);
static inline void guiLabelSetTextFmt(lv_obj_t * obj, const char * fmt, ...)
{
    char buf[192];
    va_list ap;
    va_start(ap, fmt);
    const int n = lv_vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if(n >= 0 && n < (int)sizeof(buf)) {
        guiLabelSetText(obj, buf);
        return;
    }
    va_start(ap, fmt);
    lv_label_set_text_vfmt(obj, fmt, ap);
    va_end(ap);
}

/** O estilo LOCAL do objeto ja tem esta cor nesta propriedade? */
static inline bool guiLocalColorIs(lv_obj_t * obj, lv_style_prop_t prop, lv_color_t c,
                                   lv_style_selector_t sel)
{
    lv_style_value_t v;
    return lv_obj_get_local_style_prop(obj, prop, &v, sel) == LV_STYLE_RES_FOUND &&
           lv_color_eq(v.color, c);
}

/** O estilo LOCAL do objeto ja tem este numero nesta propriedade? */
static inline bool guiLocalNumIs(lv_obj_t * obj, lv_style_prop_t prop, int32_t n,
                                 lv_style_selector_t sel)
{
    lv_style_value_t v;
    return lv_obj_get_local_style_prop(obj, prop, &v, sel) == LV_STYLE_RES_FOUND && v.num == n;
}

static inline void guiSetTextColor(lv_obj_t * obj, lv_color_t c, lv_style_selector_t sel)
{
    if(!guiLocalColorIs(obj, LV_STYLE_TEXT_COLOR, c, sel)) lv_obj_set_style_text_color(obj, c, sel);
}

static inline void guiSetBgColor(lv_obj_t * obj, lv_color_t c, lv_style_selector_t sel)
{
    if(!guiLocalColorIs(obj, LV_STYLE_BG_COLOR, c, sel)) lv_obj_set_style_bg_color(obj, c, sel);
}

static inline void guiSetBorderColor(lv_obj_t * obj, lv_color_t c, lv_style_selector_t sel)
{
    if(!guiLocalColorIs(obj, LV_STYLE_BORDER_COLOR, c, sel)) lv_obj_set_style_border_color(obj, c, sel);
}

static inline void guiSetArcColor(lv_obj_t * obj, lv_color_t c, lv_style_selector_t sel)
{
    if(!guiLocalColorIs(obj, LV_STYLE_ARC_COLOR, c, sel)) lv_obj_set_style_arc_color(obj, c, sel);
}

static inline void guiSetLineColor(lv_obj_t * obj, lv_color_t c, lv_style_selector_t sel)
{
    if(!guiLocalColorIs(obj, LV_STYLE_LINE_COLOR, c, sel)) lv_obj_set_style_line_color(obj, c, sel);
}

static inline void guiSetOpa(lv_obj_t * obj, lv_opa_t o, lv_style_selector_t sel)
{
    if(!guiLocalNumIs(obj, LV_STYLE_OPA, (int32_t)o, sel)) lv_obj_set_style_opa(obj, o, sel);
}

#ifdef __cplusplus
}
#endif

/* Daqui para baixo, neste arquivo de tela, os nomes do LVGL sao os de cima. */
#define lv_label_set_text(obj, txt)                guiLabelSetText((obj), (txt))
#define lv_label_set_text_fmt(obj, ...)            guiLabelSetTextFmt((obj), __VA_ARGS__)
#define lv_obj_set_style_text_color(obj, c, sel)   guiSetTextColor((obj), (c), (sel))
#define lv_obj_set_style_bg_color(obj, c, sel)     guiSetBgColor((obj), (c), (sel))
#define lv_obj_set_style_border_color(obj, c, sel) guiSetBorderColor((obj), (c), (sel))
#define lv_obj_set_style_arc_color(obj, c, sel)    guiSetArcColor((obj), (c), (sel))
#define lv_obj_set_style_line_color(obj, c, sel)   guiSetLineColor((obj), (c), (sel))
#define lv_obj_set_style_opa(obj, o, sel)          guiSetOpa((obj), (o), (sel))

#endif /* GUI_SAME_H */
