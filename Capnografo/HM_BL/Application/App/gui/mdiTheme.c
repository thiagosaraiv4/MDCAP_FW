/**
 * @file mdiTheme.c
 * @brief Os valores de cor de cada tema, e o acessor que as telas usam.
 *
 * POR QUE EXISTE. Ate 09/09/2026 os doze tokens eram macros que expandiam para
 * lv_color_hex(0x...) direto. As telas usam cor em 484 lugares, em 20 arquivos.
 * Somar um tema exigiria cacar os 484. Agora o macro guarda o NOME e resolve na
 * tabela abaixo.
 *
 * COMO SOMAR UM TEMA — dois passos, e esquecer qualquer um NAO COMPILA:
 *   1. uma linha em THEME_LIST (mdiTheme.h);
 *   2. os doze #define de valor aqui embaixo, com o prefixo do tema.
 *
 * A primeira versao deste arquivo escrevia a tabela a mao, e uma auditoria
 * mostrou o buraco: somar um papel ao enum sem somar a celula compilava em
 * silencio e a celula faltante virava {0,0,0} — PRETO na tela, com a bateria
 * verde. A geracao por X-macro fecha isso: falta de valor vira referencia a
 * macro inexistente, e o compilador para.
 *
 * QUANDO ISTO E LIDO. As telas sao construidas no arranque, mas 87 dos 436
 * sitios de chamada rodam DEPOIS — inclusive tres dentro de callbacks
 * LV_EVENT_DRAW_*. Ver themeCol() e o comentario dos tokens em mdiTheme.h.
 *
 * A REGRA DE COR NAO E NEGOCIAVEL POR TEMA. Vermelho e ambar sao exclusivos de
 * alarme e de valor fora de faixa, em qualquer tema.
 *
 * A GRADE DO RGB565 VALE PARA TODO TEMA. O painel tem 5 bits de R, 6 de G e 5
 * de B, e a conversao TRUNCA (lv_color_to_u16 faz (r & 0xF8), (g & 0xFC),
 * (b & 0xF8) — nao arredonda). Valor com bit baixo diferente de zero vira outra
 * cor no vidro. A bateria tem um caso que varre todos os temas exigindo isso.
 */

#include "mdiTheme.h"

/* ------------------------------------------------------------------------ */
/* OS VALORES, um #define por papel, prefixado pelo tema.                    */
/* ------------------------------------------------------------------------ */

/* THEME_ARDOSIA — a paleta que o aparelho sempre teve.
 *
 * Estes doze valores sao IDENTICOS aos que estavam nos macros antes de a
 * tabela existir. A bateria trava os doze contra literais escritos a mao, que
 * e o unico jeito de uma troca passar despercebida. */
#define ARDOSIA_BG_APP      0x080c10
#define ARDOSIA_BG_SURFACE  0x101418
#define ARDOSIA_BG_PANEL    0x182028
#define ARDOSIA_BORDER      0x283438
#define ARDOSIA_TEXT        0xf0f4f8
#define ARDOSIA_TEXT_SEC    0xa0b4b8
#define ARDOSIA_TEXT_TER    0x789098
#define ARDOSIA_ACCENT      0x18a898
#define ARDOSIA_ACCENT_2    0x387ca8
#define ARDOSIA_ALARM       0xd02c28
#define ARDOSIA_WARN        0xd09810
#define ARDOSIA_OK          0x289c58

/* ------------------------------------------------------------------------ */
/* A GERACAO. Nada aqui embaixo se escreve a mao.                            */
/* ------------------------------------------------------------------------ */

/** 0xRRGGBB -> lv_color_t. LV_COLOR_MAKE recebe (r,g,b) e monta {b,g,r}. */
#define THEME_HEX(v)  LV_COLOR_MAKE((uint8_t)(((v) >> 16) & 0xFF), \
                                    (uint8_t)(((v) >>  8) & 0xFF), \
                                    (uint8_t)( (v)        & 0xFF))

/* Uma celula: [T_OK] = THEME_HEX(ARDOSIA_OK). O nome do valor e montado com o
 * prefixo do tema, entao valor que falta vira identificador inexistente. */
#define THEME_CELULA(tema, papel)  [T_##papel] = THEME_HEX(tema##_##papel),

/* Uma linha: varre os doze papeis com o prefixo deste tema.
 *
 * O ## em THEME_LINHA_##n faz o prefixo virar o nome de um macro por tema; a
 * expansao seguinte aplica THEME_TOKENS sobre ele. Tema declarado em
 * THEME_LIST sem os doze valores nao chega a linkar: para na pre-compilacao. */
#define THEME_LINHA_ARDOSIA(papel)  THEME_CELULA(ARDOSIA, papel)

#define THEME_X_LINHA(n, s)  [THEME_##n] = { THEME_TOKENS(THEME_LINHA_##n) },

static const lv_color_t s_temas[THEME_COUNT][T_COUNT] = {
    THEME_LIST(THEME_X_LINHA)
};

#undef THEME_X_LINHA

/* A matriz tem de estar CHEIA. Um papel ou tema faltando ja para a compilacao
 * acima, mas este assert e a rede contra alguem voltar a escrever a tabela a
 * mao — e custa zero em tempo de execucao. */
_Static_assert(sizeof(s_temas) == (size_t)THEME_COUNT * T_COUNT * sizeof(lv_color_t),
               "s_temas incompleta: faltou papel ou tema na geracao");

static const char * const s_nomes[THEME_COUNT] = {
#define THEME_X_NOME(n, s)  [THEME_##n] = s,
    THEME_LIST(THEME_X_NOME)
#undef THEME_X_NOME
};

/* ------------------------------------------------------------------------ */

static themeId_t s_ativo = THEME_ARDOSIA;

lv_color_t themeCol(themeColorId_t id)
{
    /* Papel fora da faixa devolve o TEXTO principal, e nao preto: preto sobre
     * preto some, e um papel novo esquecido viraria widget invisivel — o
     * defeito mais caro de achar. Em cor legivel ele aparece errado, que e o
     * que se quer. Comparacao sem sinal, entao id negativo tambem cai aqui. */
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
    if((unsigned)t >= (unsigned)THEME_COUNT) return "desconhecido";

    /* Cinto E suspensorio. Com s_nomes gerado da MESMA lista do enum, linha
     * faltante nao e possivel — mas o contrato escrito no cabecalho e "nunca
     * NULL", e quem consome isto costuma ser o motor de fontes do LVGL, onde
     * ponteiro nulo e HardFault no MCU. O custo de garantir e uma comparacao. */
    return s_nomes[t] ? s_nomes[t] : "desconhecido";
}
