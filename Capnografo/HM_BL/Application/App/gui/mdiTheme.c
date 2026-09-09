/**
 * @file mdiTheme.c
 * @brief A tabela de cores dos temas, e o acessor que as telas usam.
 *
 * POR QUE EXISTE. Ate 09/09/2026 os doze tokens eram macros que expandiam para
 * lv_color_hex(0x...) direto. Somar um tema exigiria caçar as 487 chamadas de
 * cor espalhadas por 20 arquivos de tela. Agora o macro guarda o NOME e resolve
 * na tabela abaixo: somar um tema e preencher doze valores aqui, e mais nada.
 *
 * QUANDO ISTO E LIDO. As telas sao construidas UMA vez, no arranque — o
 * load*Screen() so chama guiShowPage() sobre uma pagina que ja existe. Entao as
 * 487 chamadas acontecem uma vez na vida do aparelho, e nenhuma em laco de
 * desenho. Trocar o tema depois disso nao repinta nada; ver themeSet().
 *
 * A REGRA DE COR NAO E NEGOCIAVEL POR TEMA. Vermelho e ambar sao exclusivos de
 * alarme e de valor fora de faixa, em qualquer tema. Um tema que use T_ALARM
 * como cor decorativa quebra o significado da cor justamente na hora em que ela
 * importa.
 *
 * A GRADE DO RGB565 VALE PARA TODO TEMA. O painel tem 5 bits de R, 6 de G e 5
 * de B: valor com bit baixo diferente de zero e truncado, e o que aparece nao e
 * o que foi escolhido. Por isso R e B multiplos de 8 e G multiplo de 4 — a
 * mesma condicao que o cabecalho deste modulo sempre registrou.
 */

#include "mdiTheme.h"

/**
 * A tabela. Uma linha por tema, na ordem do themeColorId_t.
 *
 * Se esta ordem e a do enum sairem de sincronia, as cores trocam de lugar em
 * SILENCIO — nao ha erro de compilacao possivel, porque sao todos lv_color_t.
 * E por isso que a bateria confere os doze valores um a um contra os literais
 * historicos: e o unico jeito de um deslocamento aparecer.
 */
static const lv_color_t s_temas[THEME_COUNT][T_COUNT] = {

    /* ---- THEME_ARDOSIA: a paleta que o aparelho sempre teve ----
     *
     * Estes doze valores sao IDENTICOS aos que estavam nos macros antes desta
     * mudanca. Nenhum pixel muda por causa dela — e a bateria prova isso
     * comparando as 35 telas capturadas antes e depois.
     *
     * O preto nao e o #0a0d0f do design system da MDI: aquele quantiza para
     * #080c08 no painel e perde o tom frio de ardosia. Dai o #080c10. */
    [THEME_ARDOSIA] = {
        [T_BG_APP]     = LV_COLOR_MAKE(0x08, 0x0c, 0x10),
        [T_BG_SURFACE] = LV_COLOR_MAKE(0x10, 0x14, 0x18),
        [T_BG_PANEL]   = LV_COLOR_MAKE(0x18, 0x20, 0x28),
        [T_BORDER]     = LV_COLOR_MAKE(0x28, 0x34, 0x38),
        [T_TEXT]       = LV_COLOR_MAKE(0xf0, 0xf4, 0xf8),
        [T_TEXT_SEC]   = LV_COLOR_MAKE(0xa0, 0xb4, 0xb8),
        [T_TEXT_TER]   = LV_COLOR_MAKE(0x78, 0x90, 0x98),
        [T_ACCENT]     = LV_COLOR_MAKE(0x18, 0xa8, 0x98),
        [T_ACCENT_2]   = LV_COLOR_MAKE(0x38, 0x7c, 0xa8),
        [T_ALARM]      = LV_COLOR_MAKE(0xd0, 0x2c, 0x28),
        [T_WARN]       = LV_COLOR_MAKE(0xd0, 0x98, 0x10),
        [T_OK]         = LV_COLOR_MAKE(0x28, 0x9c, 0x58),
    },
};

static const char * const s_nomes[THEME_COUNT] = {
    [THEME_ARDOSIA] = "ardosia",
};

static themeId_t s_ativo = THEME_ARDOSIA;

lv_color_t themeCol(themeColorId_t id)
{
    /* Papel fora da faixa devolve o texto principal, e nao preto: preto sobre
     * preto some, e um token novo esquecido na tabela viraria widget invisivel
     * — o defeito mais caro de achar. Em cor legivel ele aparece errado, que e
     * o que se quer. */
    if((unsigned)id >= (unsigned)T_COUNT) return s_temas[s_ativo][T_TEXT];
    return s_temas[s_ativo][id];
}

themeId_t themeActive(void)
{
    return s_ativo;
}

bool themeSet(themeId_t t)
{
    if((unsigned)t >= (unsigned)THEME_COUNT) return false;
    s_ativo = t;
    return true;
}

const char * themeName(themeId_t t)
{
    if((unsigned)t >= (unsigned)THEME_COUNT) return "?";
    return s_nomes[t];
}
