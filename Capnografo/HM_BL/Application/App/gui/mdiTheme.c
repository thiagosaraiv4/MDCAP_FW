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
/* AS TINTAS SOBRE PREENCHIMENTO (ON_*). Os contrastes citados daqui para baixo
 * sao os do PAINEL — cor expandida de RGB565 de volta a 8 bits, que e o que se
 * ve e o que a bateria confere. Os da tabela crua erram em ate 0,31.
 *
 * Tinta sobre o acento. Preto puro, e nao o BG_APP: sobre o teal claro do
 * ardosia ele da 7,27 contra 6,79, e os dois sao escuros — nenhum motivo para
 * abrir mao da margem maior. */
#define ARDOSIA_ON_ACCENT   0x000000
#define ARDOSIA_ON_OK       0x000000   /* 6,13 sobre o verde #289c58 */
/* Branco sobre o vermelho, e nao preto: o escuro de antes dava 3,97 e REPROVA
 * no tema que vai para a placa. Era o "Apagar exame". 4,94 e a melhor marca que este
 * vermelho aceita — quem quiser folga tem de mexer no ALARM, que e cor
 * normativa e nao se mexe sem decisao de projeto. */
#define ARDOSIA_ON_ALARM    0xf8fcf8   /* 4,94 */

/* A CURVA DE RQ (21/09/2026). Os numeros de cada tema, com a cor como o painel
 * mostra (RGB565 expandido), sao de tools/cor-de-curva.py: contraste minimo
 * sobre fundo, superficie e painel; Delta-E 2000 ate a curva de EE (ACCENT_2),
 * vizinha no mesmo grafico, em visao normal e simulada (Machado 2009) em
 * protanopia, deuteranopia e tritanopia; e ate o VO2 e o OK.
 *
 * Ardosia: lavanda. Contraste 9,58; EE 34,7 / 21,5 / 26,4 / 48,8; VO2 19,7;
 * OK 40,8. Clara porque o EE e um azul medio: em daltonismo o violeta vira
 * azul, e o que separa as duas passa a ser a claridade. */
#define ARDOSIA_CURVE_RQ    0xd8b4f8

/* OS PREENCHIMENTOS ESCUROS, com tinta BRANCA (22/09/2026). Pedido do William,
 * que desenhou o cartao de REE e a faixa ambar assim. Branco sobre o ACCENT
 * (#18a898) e o WARN (#d09810) daria 2,89 e 2,47; nem o desenho passa de 4,5
 * (#018b7c da 4,27, #9b7719 da 4,22). Estes sao, na grade do painel, os mais
 * proximos do desenho com branco acima de 4,5: Delta-E 2,9 e 3,1 dele,
 * branco a 4,71 nos dois, 3,49 contra o fundo mais claro deste tema.
 *
 * O PRECO, medido: ambar escuro tem a claridade do vermelho de alarme, e em
 * deuteranopia os dois viram a mesma cor. O WARN_DEEP fica a Delta-E 2,3 do
 * ALARM simulado (o WARN claro ficava a 15,8), e o botao "Apagar exame" mora
 * logo abaixo da faixa. Com claridade de ambar nao ha saida: separar exige
 * marrom (Delta-E 10 pede #785c18, a 10,5 do desenho, e a faixa cai para 2,68
 * contra o fundo do dialogo). O tema claro vive com isso desde 15/09 (5,5). O
 * que separa os dois ali e texto, icone e forma, e nao cor. */
#define ARDOSIA_ACCENT_DEEP 0x108070
#define ARDOSIA_WARN_DEEP   0x906c10
#define ARDOSIA_ON_DEEP     0xf8fcf8

/* A CURVA DE EE (22/09/2026), "que nem a do William" (#b3393b). Busca na grade
 * do painel, cor como o painel mostra: o vermelho mais proximo do desenho que
 * da >= 4,5:1 sobre os tres fundos (a legenda e texto), separa do RQ do mesmo
 * grafico (Delta-E 35,1 normal, 30,3 no pior daltonismo) e fica a >= 10 do
 * ALARM em visao normal (10,9; 9,3 em deuteranopia).
 *
 * Ardosia: coral-tijolo. Contraste 4,56; 13,5 do desenho. O tijolo do desenho
 * da 2,8:1 sobre este fundo e nao passaria nem como grafico. */
#define ARDOSIA_CURVE_EE    0xd85c58

/* THEME_CLARO — a variante 1c do estudo do Claude Design, para sala de exame
 * com janela: num painel de 450 cd/m2, preto sobre branco reflete o teto.
 *
 * Nove dos doze valores sao do desenho. TRES sao MEUS, e estao marcados: o
 * desenho nao trazia alarme nem ambar (nenhum dos cinco artboards de tema tem
 * estado de alarme), e a rampa de tinta dele nao fechava o piso de contraste.
 * Todos medidos contra os TRES fundos deste tema; ver a bateria. */
#define CLARO_BG_APP        0xd8dce0
#define CLARO_BG_SURFACE    0xe8ecf0
#define CLARO_BG_PANEL      0xf0f4f8
#define CLARO_BORDER        0xa8b8c0
#define CLARO_TEXT          0x182028
/* MEU. O desenho punha 0x486068 aqui, com 4,84 sobre o fundo. Como o terciario
 * tem de ser MAIS CLARO que o secundario e mesmo assim ficar acima de 4,5, a
 * banda entre os dois seria de 4,50 a 4,84 -- dois niveis de tinta que ninguem
 * distingue. A rampa inteira desceu uma casa: o secundario escureceu e o valor
 * do desenho virou o terciario. Matiz preservado. */
#define CLARO_TEXT_SEC      0x304048   /* 7,80 sobre o fundo do app */
#define CLARO_TEXT_TER      0x486068   /* 4,84 -- era o secundario do desenho */
#define CLARO_ACCENT        0x107868
#define CLARO_ACCENT_2      0x285870
/* MEU. Ausente no desenho; mantido igual ao ardosia, que e o que a IEC
 * 60601-1-8 quer -- vermelho de alarme nao muda com o tema. 3,74 sobre o fundo
 * do app, 4,67 sobre o painel. */
#define CLARO_ALARM         0xd02c28
/* MEU, e este NAO pode ser igual ao ardosia: 0xd09810 sobre fundo claro da
 * 1,86, que reprova ate como elemento grafico. Ambar escurecido, mesmo matiz
 * quente, 4,07 sobre o fundo do app. */
#define CLARO_WARN          0x985810
#define CLARO_OK            0x187840
/* MEU, como os tres marcados acima: o desenho nao previa cartao preenchido de
 * acento. Quase branco, porque o acento do claro e um teal ESCURO (#107868).
 * Medido: 5,29. O BG_APP, que e o que serve no ardosia, daria 3,98 — reprova
 * o piso de texto corrido. */
#define CLARO_ON_ACCENT     0xf8fcf8
#define CLARO_ON_OK         0xf8fcf8   /* 5,45 sobre o verde #187840 */
#define CLARO_ON_ALARM      0xf8fcf8   /* 4,94; o ALARM e o mesmo do ardosia */
/* Curva de RQ no claro: violeta saturado. Contraste 4,71 — o piso de TEXTO,
 * porque a legenda "RQ" e escrita nesta cor; EE 20,0 / 18,5 / 17,7 / 22,4;
 * VO2 25,2; OK 26,4. A busca sem piso de claridade devolvia indigo quase preto
 * (L* 6), que separa mais no numero e se le como texto preto na tela. */
#define CLARO_CURVE_RQ      0x7810f8
/* Preenchimentos escuros: aqui o ACCENT e o WARN JA sao escuros e ja levavam
 * quase branco (5,29 e 5,45). Repetem os dois — nada muda no claro. */
#define CLARO_ACCENT_DEEP   0x107868
#define CLARO_WARN_DEEP     0x985810
#define CLARO_ON_DEEP       0xf8fcf8
/* Curva de EE no claro: praticamente o tijolo do desenho (Delta-E 3,1).
 * Contraste 4,85; RQ 37,1 / 39,7; ALARM 10,2. */
#define CLARO_CURVE_EE      0xa83038

/* THEME_CONTRASTE — a variante 1d, para olho presbita.
 *
 * Dez dos doze sao do desenho. Duas observacoes que vem do proprio desenho e
 * nao sao engano: BG_SURFACE e BG_PANEL sao IGUAIS (os paineis se destacam do
 * preto puro do fundo, nao entre si), e TEXT_SEC e TEXT_TER tambem sao iguais
 * -- o desenho fundiu os dois niveis. Fica como ele desenhou. */
#define CONTRASTE_BG_APP        0x000000
#define CONTRASTE_BG_SURFACE    0x101418
#define CONTRASTE_BG_PANEL      0x101418
#define CONTRASTE_BORDER        0x486068
#define CONTRASTE_TEXT          0xf8f8f8
#define CONTRASTE_TEXT_SEC      0xa0b4b8
#define CONTRASTE_TEXT_TER      0xa0b4b8
#define CONTRASTE_ACCENT        0x20c0a8
#define CONTRASTE_ACCENT_2      0x58a8d8
/* MEU. Ausente no desenho. O 0xd02c28 do ardosia da 3,59 sobre o painel deste
 * tema -- fraco justamente num tema cuja razao de existir e legibilidade.
 * Clareado, ainda inequivocamente vermelho: 5,67 e 5,00. */
#define CONTRASTE_ALARM         0xe85048
/* MEU. Ausente no desenho; o ambar do ardosia passa folgado aqui (8,18/7,21). */
#define CONTRASTE_WARN          0xd09810
#define CONTRASTE_OK            0x289c58
/* Preto, coerente com o fundo do tema. Medido: 9,47. */
#define CONTRASTE_ON_ACCENT     0x000000
#define CONTRASTE_ON_OK         0x000000   /* 6,13 */
#define CONTRASTE_ON_ALARM      0x000000   /* 5,95; aqui o ALARM e mais claro */
/* Curva de RQ no alto contraste: lilas bem claro. Contraste 14,31; EE 32,6 /
 * 15,6 / 20,7 / 44,9; VO2 16,6; OK 38,0.
 *
 * E O TEMA QUE LIMITA. O EE daqui e um azul CLARO (#58a8d8): qualquer violeta
 * com contraste de texto sobre o preto fica na mesma claridade dele, e em
 * protanopia os dois se aproximam. O melhor violeta medio (#8860f0) dava 13,5
 * em deuteranopia; este lilas, mais claro que o EE, da 15,6 no pior caso.
 * Passar disso exige escurecer o ACCENT_2 deste tema — decisao que nao cabe a
 * uma troca de cor de curva. */
#define CONTRASTE_CURVE_RQ      0xe8d8f8
/* Preenchimentos escuros: NAO escurecem aqui. O tema existe para legibilidade,
 * e o par que ja estava (preto sobre o acento e o ambar claros, 9,47 e 8,49)
 * vale o dobro do branco sobre qualquer escuro. Repetem o ACCENT e o WARN. */
#define CONTRASTE_ACCENT_DEEP   0x20c0a8
#define CONTRASTE_WARN_DEEP     0xd09810
#define CONTRASTE_ON_DEEP       0x000000
/* Curva de EE no alto contraste: salmao. O vermelho mais perto do desenho so
 * dava 4,53:1, e aqui as outras curvas passam de 9 — num tema de legibilidade,
 * contraste vale mais que fidelidade. Pedido 7:1: da 7,03. RQ 30,3 / 30,1;
 * ALARM 10,2. Fica a 22 do desenho. */
#define CONTRASTE_CURVE_EE      0xf07878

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

/* Uma linha: varre todos os papeis com o prefixo deste tema.
 *
 * O ## em THEME_LINHA_##n faz o prefixo virar o nome de um macro por tema; a
 * expansao seguinte aplica THEME_TOKENS sobre ele. Tema declarado em
 * THEME_LIST sem todos os valores nao chega a linkar: para na pre-compilacao. */
#define THEME_LINHA_ARDOSIA(papel)    THEME_CELULA(ARDOSIA, papel)
#define THEME_LINHA_CLARO(papel)      THEME_CELULA(CLARO, papel)
#define THEME_LINHA_CONTRASTE(papel)  THEME_CELULA(CONTRASTE, papel)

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

/* O escolhido. Separado do ativo porque o seletor de ajustes nao pode repintar
 * a tela pela metade; ver themeSet() e themeSetPending() no cabecalho. */
static themeId_t s_pendente = THEME_ARDOSIA;

lv_color_t themeCol(themeColorId_t id)
{
    /* Papel fora da faixa devolve o TEXTO principal, e nao preto: preto sobre
     * preto some, e um papel novo esquecido viraria widget invisivel — o
     * defeito mais caro de achar. Em cor legivel ele aparece errado, que e o
     * que se quer. Comparacao sem sinal, entao id negativo tambem cai aqui. */
    /* E o tema ativo tambem e conferido (A-10, 14/10/2026). themeSet() ja so
     * aceita tema valido, mas com o _sbrk sem limite (REV-34) um .bss
     * corrompido leria fora de s_temas: em flash, cor lixo e sem falha. */
    const themeId_t t = ((unsigned)s_ativo < (unsigned)THEME_COUNT) ? s_ativo : THEME_ARDOSIA;
    if((unsigned)id >= (unsigned)T_COUNT) return s_temas[t][T_TEXT];
    return s_temas[t][id];
}

themeId_t themeActive(void)
{
    return s_ativo;
}

bool themeSet(themeId_t t)
{
    if((unsigned)t >= (unsigned)THEME_COUNT) return false;
    s_ativo   = t;
    /* O pendente acompanha: quem chama isto e o arranque, e depois dele os dois
     * TEM de coincidir, senao o seletor abriria mostrando outra coisa. */
    s_pendente = t;
    return true;
}

themeId_t themePending(void)
{
    return s_pendente;
}

bool themeSetPending(themeId_t t)
{
    if((unsigned)t >= (unsigned)THEME_COUNT) return false;
    s_pendente = t;   /* de proposito NAO mexe em s_ativo */
    return true;
}

/* ---- o tema embutido da LVGL, amarrado ao nosso ------------------------- */

static lv_style_t s_estiloBotao;    /**< tinta dos botoes; ver themeInstallLvgl */
static lv_theme_t * s_temaFilho;    /**< criado uma vez, reaproveitado depois  */

/**
 * Roda para CADA objeto criado, depois do tema base.
 *
 * So mexe em botao, e so na cor do texto. lv_obj_add_style poe o estilo na
 * camada do TEMA, abaixo do estilo local -- entao rotulo que define a propria
 * cor (o "Iniciar gravacao" sobre o acento, por exemplo) continua ganhando.
 */
static void aplicaMdi(lv_theme_t * th, lv_obj_t * obj)
{
    LV_UNUSED(th);
    if(lv_obj_check_type(obj, &lv_button_class)) {
        lv_obj_add_style(obj, &s_estiloBotao, 0);
    }
}

void themeInstallLvgl(lv_display_t * disp)
{
    if(disp == NULL) disp = lv_display_get_default();
    if(disp == NULL) return;

    /* O modo escuro passa a vir do TEMA ATIVO, e nao mais do lv_conf.h. As
     * cores primaria e secundaria saem dos tokens, no lugar do azul e do
     * vermelho de fabrica da LVGL.
     *
     * A SECUNDARIA NAO E O VERMELHO DE ALARME (A-07, 14/10/2026). A LVGL a usa
     * no contorno de foco de widget em edicao por teclado ou encoder; com
     * T_ALARM, editar um campo o cercava do vermelho que no aparelho so
     * significa alarme. Era assim desde o padrao da LVGL. */
    lv_theme_t * base = lv_theme_default_init(disp,
                                              themeCol(T_ACCENT),
                                              themeCol(T_ACCENT_2),
                                              themeActive() != THEME_CLARO,
                                              LV_FONT_DEFAULT);
    if(base == NULL) return;

    /* Iniciado UMA vez (A-09, 14/10/2026). lv_style_init() zera a estrutura:
     * numa segunda chamada desta funcao ele vazaria as propriedades e deixaria
     * os botoes ja criados com cache velho. Hoje ha uma chamada so, no
     * main_app(); a guarda e para a troca de tema em tempo de execucao. */
    static bool s_estiloPronto = false;
    if(!s_estiloPronto) {
        lv_style_init(&s_estiloBotao);
        s_estiloPronto = true;
    }
    lv_style_set_text_color(&s_estiloBotao, themeCol(T_TEXT));
    lv_obj_report_style_change(&s_estiloBotao);

    /* Criado UMA vez. Chamar de novo (troca de tema em tempo de execucao, que
     * hoje nao existe) reaproveita o mesmo objeto em vez de vazar um por
     * chamada -- o tema e alocado no heap do LVGL. */
    if(s_temaFilho == NULL) s_temaFilho = lv_theme_create();
    if(s_temaFilho == NULL) return;

    lv_theme_copy(s_temaFilho, base);
    lv_theme_set_parent(s_temaFilho, base);
    lv_theme_set_apply_cb(s_temaFilho, aplicaMdi);
    lv_display_set_theme(disp, s_temaFilho);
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
