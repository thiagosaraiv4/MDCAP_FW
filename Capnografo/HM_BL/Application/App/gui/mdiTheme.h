/**
 * @file mdiTheme.h
 * @brief Tokens visuais das telas do calorimetro.
 *
 * Derivados do design system MDI Metabolix. Os valores foram escolhidos para
 * cair EXATOS na grade do RGB565 (R e B multiplos de 8, G multiplo de 4), entao
 * o que se ve no simulador e o que o painel de 16 bits mostra, sem desvio de
 * quantizacao. O preto do sistema (#0a0d0f) quantiza para #080c08 e perde o tom
 * frio de ardosia; por isso #080c10 no lugar.
 *
 * REGRA DE COR: vermelho e ambar sao exclusivos de alarme e fora-de-faixa.
 * Nunca uma cor por parametro — se um valor e sempre vermelho, vermelho deixa
 * de significar alguma coisa quando importa. Vale em QUALQUER tema.
 */

#ifndef APPLICATION_APP_GUI_MDITHEME_H_
#define APPLICATION_APP_GUI_MDITHEME_H_

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * A LISTA DOS PAPEIS DE COR — a unica fonte.
 *
 * Eram doze ate 15/09/2026, quando o desenho 1b da tela inicial pintou um
 * cartao COM a cor de acento e precisou de uma tinta que se lesse sobre ela.
 * Nao da para reusar papel existente: no ardosia o acento e claro e pede tinta
 * escura; no claro ele e escuro e pede tinta clara. O BG_APP, que parecia
 * servir nos dois por ser sempre o oposto do acento, foi MEDIDO e da 3,98 no
 * tema claro — abaixo dos 4,5 de texto corrido.
 *
 * ON_WARN chegou em 21/09/2026, pela faixa ambar do dialogo de apagar exame
 * (desenho do William), e SAIU em 22/09/2026: o William pediu tinta BRANCA na
 * faixa e no cartao de REE, como no desenho dele. Branco sobre o ACCENT e o
 * WARN do ardosia da 2,89 e 2,47 — reprova ate texto grande. O que deixa o
 * branco legivel no desenho e o PREENCHIMENTO mais escuro, e dai os tres
 * ultimos papeis: ACCENT_DEEP e WARN_DEEP (preenchimentos escuros, perto dos
 * do desenho) e ON_DEEP (a tinta sobre os dois). Os valores estao em
 * mdiTheme.c.
 *
 * ON_ACCENT, ON_OK, ON_ALARM e ON_DEEP sao "tinta sobre
 * PREENCHIMENTO", e nao sobre fundo. Sao o que o A-04 pediu, e fecharam os 10
 * sitios em que COL_BG_APP servia de tinta sobre cor solida — o pior deles, o
 * "Apagar exame" em branco sobre vermelho, dava 3,72 no claro e 3,97 ate no
 * ardosia, que e o tema que vai para a placa.
 *
 * O enum abaixo e a tabela de mdiTheme.c saem DAQUI, das mesmas doze linhas.
 * Nao ha como um crescer sem o outro, e e por isso que a lista existe: a
 * versao anterior mantinha enum e tabela em paralelo, e uma auditoria mostrou
 * que somar um papel sem somar a linha compilava em silencio e dava PRETO na
 * tela — {0,0,0} de inicializacao implicita. Agora falta de linha e erro de
 * compilacao.
 *
 * A ordem e a dos tokens historicos. Mexer nela e inofensivo: a tabela usa
 * inicializador designado gerado desta mesma lista, entao enum e tabela andam
 * juntos por construcao.
 */
#define THEME_TOKENS(X) \
    X(BG_APP)           \
    X(BG_SURFACE)       \
    X(BG_PANEL)         \
    X(BORDER)           \
    X(TEXT)             \
    X(TEXT_SEC)         \
    X(TEXT_TER)         \
    X(ACCENT)           \
    X(ACCENT_2)         \
    X(ALARM)            \
    X(WARN)             \
    X(OK)               \
    X(ON_ACCENT)        \
    X(ON_OK)            \
    X(ON_ALARM)         \
    X(CURVE_RQ)         \
    X(ACCENT_DEEP)      \
    X(WARN_DEEP)        \
    X(ON_DEEP)          \
    X(CURVE_EE)

/** Os vinte papeis. Gerado de THEME_TOKENS — nao escreva a mao. */
typedef enum {
#define THEME_X_ENUM(n) T_##n,
    THEME_TOKENS(THEME_X_ENUM)
#undef THEME_X_ENUM
    T_COUNT
} themeColorId_t;

/**
 * A LISTA DOS TEMAS — a outra unica fonte.
 *
 * Cada linha da o sufixo do tema e o nome tecnico. O enum themeId_t, a tabela
 * de cores e o vetor de nomes saem todos daqui.
 *
 * PARA SOMAR UM TEMA sao dois passos, e esquecer qualquer um dos dois NAO
 * compila:
 *   1. uma linha aqui,      X(CLARO, "claro")
 *   2. um #define de valor por papel em mdiTheme.c, com o prefixo do tema:
 *      CLARO_BG_APP, CLARO_BG_SURFACE, ... CLARO_ON_ACCENT.
 *
 * Faltando um valor, o gerador da tabela referencia um macro inexistente e o
 * compilador para. Faltando a linha 1, o tema nao existe para ninguem.
 */
#define THEME_LIST(X) \
    X(ARDOSIA,   "ardosia")   \
    X(CLARO,     "claro")     \
    X(CONTRASTE, "contraste")

/** Os temas. Gerado de THEME_LIST — nao escreva a mao. */
typedef enum {
#define THEME_X_ID(n, s) THEME_##n,
    THEME_LIST(THEME_X_ID)
#undef THEME_X_ID
    THEME_COUNT
} themeId_t;

/** A cor deste papel no tema ativo. Papel fora da faixa devolve o texto. */
lv_color_t   themeCol(themeColorId_t id);

/** Qual tema esta ativo. */
themeId_t    themeActive(void);

/**
 * Troca o tema ativo.
 *
 * ⚠ NAO REPINTA A TELA INTEIRA, E O QUE ELE REPINTA E O PROBLEMA.
 *
 * A cor de cada widget e resolvida quando o widget e CONSTRUIDO, e as telas sao
 * construidas no arranque. Mas 87 dos 436 sitios de chamada rodam DEPOIS disso
 * — em callbacks LV_EVENT_DRAW_*, em tarefas periodicas (alarmTask a cada
 * 100 ms, calorimeterTask a cada 500 ms) e em 7 das 12 load*Screen(), que
 * passam por caminho de refresh. Medido no assembly em 09/09/2026.
 *
 * Consequencia: trocar o tema com telas montadas deixa a tela COM DOIS TEMAS AO
 * MESMO TEMPO, e o primeiro pedaco a virar aparece em ate 100 ms. Num aparelho
 * medico isso atinge a semantica de cor de alarme da IEC 60601-1-8.
 *
 * Entao, ate existir reconstrucao de telas, este setter so deve ser chamado
 * ANTES de main_app() montar a interface. Reconstruir ao vivo exigiria
 * reatribuir 353 ponteiros de widget guardados em static/global por 20 modulos:
 * qualquer um esquecido vira ponteiro solto, e ponteiro solto no LVGL e
 * HardFault, nao tela feia. Ver a secao de temas no ESTADO_DO_PROJETO.md.
 *
 * @return false se o id nao existe; nesse caso o tema ativo NAO muda.
 */
bool         themeSet(themeId_t t);

/**
 * Faz o TEMA EMBUTIDO DA LVGL seguir o tema ativo.
 *
 * Tem de ser chamada no arranque, DEPOIS de resolver o tema ativo e ANTES de
 * qualquer widget existir -- o tema so vale para o que for construido depois.
 *
 * Resolve duas coisas que a paleta sozinha nao resolve:
 *
 *  1. o modo claro/escuro do lv_theme_default, que ate 10/09/2026 vinha de
 *     LV_THEME_DEFAULT_DARK, um valor de COMPILACAO. Widget que define fonte
 *     mas nao cor herda a tinta dele; no tema claro isso dava branco sobre
 *     branco em 33 das 35 telas;
 *  2. a cor de texto dos BOTOES. O tema de fabrica pinta o botao com a cor
 *     primaria e escolhe a tinta para ela; o nosso codigo sobrepoe o FUNDO do
 *     botao com COL_BG_PANEL e nao sobrepoe a tinta, entao a premissa do tema
 *     quebra. Sao 27 rotulos em 10 arquivos, e consertar um a um seria remendo.
 *     Aqui um tema-filho com apply_cb resolve num lugar so, do jeito que a
 *     propria LVGL documenta (examples/styles/lv_example_style_15.c).
 *
 * Rotulo que JA define a propria cor continua ganhando: o estilo do tema fica
 * abaixo do estilo local na precedencia do LVGL.
 */
void         themeInstallLvgl(lv_display_t * disp);

/**
 * O tema ESCOLHIDO, que pode nao ser o que esta na tela.
 *
 * Existe porque trocar o tema com telas montadas deixa a tela com dois temas ao
 * mesmo tempo (ver themeSet). O seletor de ajustes grava AQUI; o valor vai a
 * disco pelo settingsStore e vira o tema ativo no proximo arranque.
 *
 * No arranque os dois sao iguais: themeSet() move ambos.
 */
themeId_t    themePending(void);

/**
 * Escolhe o tema do PROXIMO arranque, sem tocar no que esta na tela.
 *
 * E este que o seletor de ajustes chama. Nao repinta nada, nem parcialmente —
 * que e exatamente a diferenca para themeSet().
 *
 * @return false se o id nao existe; nesse caso a escolha NAO muda.
 */
bool         themeSetPending(themeId_t t);

/**
 * Nome tecnico do tema, para registro.
 *
 * NUNCA devolve NULL, nem para id fora da faixa: quem consome isto costuma ser
 * o motor de fontes do LVGL, e ponteiro nulo ali e HardFault no MCU. Fora da
 * faixa devolve "desconhecido".
 */
const char * themeName(themeId_t t);

/*
 * OS DOZE TOKENS. Continuam com o mesmo nome de antes, de proposito: os 484
 * usos espalhados pelas telas nao souberam da mudanca.
 *
 * Viraram chamada de funcao, e nao constante. Isso e seguro porque todos os
 * usos sao ARGUMENTO de funcao, avaliados em tempo de execucao — nenhum esta em
 * inicializador estatico de escopo de arquivo (o unico agregado, o segColor[3]
 * do calorimeter.c, e local, e agregado local aceita expressao nao-constante
 * desde o C99).
 *
 * CUSTO, medido e nao suposto: 436 sitios de chamada no binario, dos quais 87
 * rodam depois da construcao das telas. Tres deles estao dentro de callbacks
 * LV_EVENT_DRAW_* (calorimeter.c:1893 e :1937, calResults.c:123), o que da ate
 * ~250 chamadas/s com dois graficos na tela. themeCol custa ~25 instrucoes
 * contra ~11 de lv_color_hex — o triplo por chamada. No pior caso isso fica
 * abaixo de 0,01% da CPU a 160 MHz, entao nao ha problema de desempenho; mas a
 * afirmacao "nenhuma em laco de desenho", que este comentario ja trouxe, era
 * FALSA e foi derrubada por auditoria.
 */
#define COL_BG_APP        themeCol(T_BG_APP)
#define COL_BG_SURFACE    themeCol(T_BG_SURFACE)
#define COL_BG_PANEL      themeCol(T_BG_PANEL)
#define COL_BORDER        themeCol(T_BORDER)
#define COL_TEXT          themeCol(T_TEXT)
#define COL_TEXT_SEC      themeCol(T_TEXT_SEC)
#define COL_TEXT_TER      themeCol(T_TEXT_TER)
#define COL_ACCENT        themeCol(T_ACCENT)
#define COL_ACCENT_2      themeCol(T_ACCENT_2)
#define COL_ALARM         themeCol(T_ALARM)
#define COL_WARN          themeCol(T_WARN)
#define COL_OK            themeCol(T_OK)
/* AS TRES TINTAS SOBRE PREENCHIMENTO.
 *
 * Vao sobre cor solida (ACCENT, OK, ALARM), e NAO sobre fundo: num fundo de
 * painel elas somem. A regra pratica e simples — se voce acabou de escrever
 * bg_color(X), a tinta e COL_ON_X, nunca COL_BG_APP.
 *
 * Por que nao uma so: o par tinta/preenchimento muda de sentido entre temas.
 * Sobre o acento a tinta e preta no ardosia e quase branca no claro; sobre o
 * alarme e quase branca nos dois e preta no contraste. */
#define COL_ON_ACCENT     themeCol(T_ON_ACCENT)
#define COL_ON_OK         themeCol(T_ON_OK)
#define COL_ON_ALARM      themeCol(T_ON_ALARM)

/** A cor da CURVA DE RQ — so dela, e por isso o nome e o da grandeza.
 *
 *  Ate 21/09/2026 o RQ era desenhado no ACCENT, o mesmo verde-azulado da curva
 *  de VO2 no grafico de cima, e vizinho do verde de "normal" (OK): Delta-E 0,0
 *  do VO2 e 2,6 do OK no tema claro. Uma cor, dois significados — pedido do
 *  Thiago para trocar.
 *
 *  Violeta nos tres temas (matiz 266 a 273 graus): fora do vermelho/magenta do
 *  alarme e do ambar do aviso, que a IEC 60601-1-8 reserva, e fora do verde e
 *  do azul das outras curvas. E a cor que o desenho do William ja dava ao RQ.
 *  Os valores e os numeros de cada tema estao em mdiTheme.c, e a escolha e
 *  refeita por tools/cor-de-curva.py.
 *
 *  NAO reusar para outra grandeza: o nome existe justamente para que "roxo"
 *  continue querendo dizer RQ em toda tela. */
#define COL_CURVE_RQ      themeCol(T_CURVE_RQ)

/** Os PREENCHIMENTOS ESCUROS que levam tinta branca (22/09/2026).
 *
 *  Pedido do William: branco no cartao de REE e na faixa ambar do apagar
 *  exame, como no desenho. Sobre o ACCENT e o WARN do ardosia o branco da 2,89
 *  e 2,47; estes dois sao as cores do desenho escurecidas ate o branco passar
 *  de 4,5 (4,71 nos dois).
 *
 *  So para o que o desenho pinta assim: o cartao e a pilula de REE e a faixa
 *  de irreversibilidade. Botao de acento continua COL_ACCENT com
 *  COL_ON_ACCENT. A tinta sobre os dois e COL_ON_DEEP, nunca COL_ON_ACCENT —
 *  no ardosia uma e branca e a outra preta.
 *
 *  No alto contraste os dois repetem o ACCENT e o WARN do tema, com tinta
 *  preta (9,47 e 8,49): tema de legibilidade nao troca contraste por estilo. */
#define COL_ACCENT_DEEP   themeCol(T_ACCENT_DEEP)
#define COL_WARN_DEEP     themeCol(T_WARN_DEEP)
#define COL_ON_DEEP       themeCol(T_ON_DEEP)

/** A cor da CURVA DE EE (gasto energetico) — so dela, como a do RQ.
 *
 *  Ate 22/09/2026 o EE era desenhado no ACCENT_2, o MESMO azul do VCO2 no
 *  grafico de cima: duas grandezas, uma cor. Pedido de 22/09: "mudar para nao
 *  ficar parecido com os de cima, deixa que nem o do William" — e no desenho
 *  dele o EE e vermelho-tijolo (#b3393b).
 *
 *  ⚠ E VERMELHO, e isso contraria a regra que valeu para o RQ em 21/09 (nada
 *  de vermelho/magenta, que e a cor do alarme). Foi pedido explicito, e o que
 *  se fez para nao virar o alarme foi medido: Delta-E >= 10 do ALARM em visao
 *  normal nos tres temas, contraste de texto (a legenda "EE" e escrita nesta
 *  cor) e separacao do RQ, que divide o grafico, inclusive em daltonismo. Os
 *  numeros estao em mdiTheme.c; a bateria trava os pisos. */
#define COL_CURVE_EE      themeCol(T_CURVE_EE)

/** A StatusBar ocupa os 40px do topo; sobram 440 para as telas. */
#define SCR_Y0        40
#define SCR_H         440

/** Altura minima de alvo tocavel. 44px na tela de 7" = 8,4mm; os calorimetros
 *  de referencia usam ~9mm nas barras de comando. Abaixo disso fica ruim de
 *  acertar com luva. */
#define TOUCH_MIN     44

/** Quantos pixels o dedo pode escorregar antes de o LVGL classificar o toque
 *  como ROLAGEM. Passando disso, o clique nao e mais entregue: o lv_indev manda
 *  SCROLL_THROW_BEGIN no lugar de LV_EVENT_CLICKED (lv_indev.c:1526), e nao ha
 *  volta — o clique some ainda que o dedo retorne ao ponto de partida.
 *
 *  O padrao da LVGL e 10 px. Nos dois paineis 800x480 deste projeto isso da
 *  pouco espaco: 1,79 mm no 7" da Advantech da apresentacao (pitch 179 um) e
 *  1,36 mm no 5" RK050HR18 do DK2. E a mesma ordem do "touch slop" de um
 *  celular, so que celular se opera com o dedo nu e este aparelho com luva.
 *
 *  20 px = 3,6 mm no 7" e 2,7 mm no 5". Continua menos da metade de TOUCH_MIN,
 *  entao um deslize deliberado para rolar segue respondendo de imediato.
 *
 *  Aplicado em main_app() (app.cpp), a TODOS os indev de ponteiro. NAO no
 *  arranque de cada plataforma: o simulador e o firmware criam o indev em
 *  arquivos diferentes, e um dos dois esqueceria. */
#define TOUCH_SCROLL_LIMIT  20

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_MDITHEME_H_ */
