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
 * de significar alguma coisa quando importa.
 */

#ifndef APPLICATION_APP_GUI_MDITHEME_H_
#define APPLICATION_APP_GUI_MDITHEME_H_

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * OS DOZE PAPEIS DE COR. Cada tema da um valor a cada um destes.
 *
 * A ordem e a do bloco de tokens que estava aqui antes, e a mesma da tabela em
 * mdiTheme.c. Mexer na ordem sem mexer na tabela troca as cores de lugar em
 * silencio, entao o teste de arranque confere os doze valores um a um.
 */
typedef enum {
    T_BG_APP = 0,
    T_BG_SURFACE,
    T_BG_PANEL,
    T_BORDER,
    T_TEXT,
    T_TEXT_SEC,
    T_TEXT_TER,
    T_ACCENT,
    T_ACCENT_2,
    T_ALARM,
    T_WARN,
    T_OK,
    T_COUNT
} themeColorId_t;

/**
 * Os temas disponiveis.
 *
 * Hoje ha um so, e ele e EXATAMENTE a paleta que o aparelho sempre teve. Somar
 * um tema e preencher doze valores em mdiTheme.c e nada mais: as 487 chamadas
 * de cor espalhadas pelas telas nao mudam, porque os macros COL_* guardaram o
 * nome e passaram a resolver na tabela.
 */
typedef enum {
    THEME_ARDOSIA = 0,   /**< ardosia fria — o de sempre */
    THEME_COUNT
} themeId_t;

/** A cor deste papel no tema ativo. */
lv_color_t   themeCol(themeColorId_t id);

/** Qual tema esta ativo. */
themeId_t    themeActive(void);

/**
 * Troca o tema ativo.
 *
 * NAO REPINTA NADA. As telas sao construidas UMA vez (o load*Screen() apenas
 * chama guiShowPage), entao a cor de cada widget foi resolvida no arranque e o
 * que estiver na tela continua como esta. O tema novo vale a partir da proxima
 * construcao — ou seja, do proximo arranque.
 *
 * Repintar ao vivo exigiria reconstruir as telas, e sao 353 ponteiros de widget
 * guardados em static/global espalhados por 20 modulos: qualquer um nao
 * reatribuido vira ponteiro solto, e ponteiro solto no LVGL e HardFault, nao
 * tela feia. Ver a secao de temas no ESTADO_DO_PROJETO.md.
 *
 * @return false se o id nao existe; nesse caso o tema ativo NAO muda.
 */
bool         themeSet(themeId_t t);

/** Nome tecnico do tema, para registro. Nunca NULL. */
const char * themeName(themeId_t t);

/*
 * OS DOZE TOKENS. Continuam com o mesmo nome de antes, de proposito: as 487
 * chamadas espalhadas pelas telas nao souberam da mudanca.
 *
 * Viraram chamada de funcao, e nao constante. Isso e seguro aqui porque todos
 * os 487 usos sao ARGUMENTO de funcao, avaliados em tempo de execucao. Conferi
 * que nenhum esta em inicializador estatico de escopo de arquivo — o unico
 * agregado, o segColor[3] do calorimeter.c, e local, e agregado local aceita
 * expressao nao-constante desde o C99.
 *
 * Custo: as telas sao construidas uma vez, no arranque, entao sao 487 chamadas
 * UMA vez na vida do aparelho. Nada disso roda em laco de desenho.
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
