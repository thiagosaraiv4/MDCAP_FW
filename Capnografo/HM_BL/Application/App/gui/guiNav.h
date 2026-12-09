/**
 * @file guiNav.h
 * @brief Navegacao entre paginas, com transicao.
 *
 * Ate aqui cada tela so removia o proprio flag HIDDEN e esconder a anterior
 * era responsabilidade de quem navegava — o que significa que ninguem fazia,
 * e as telas se empilhavam. Este modulo centraliza a troca num lugar so.
 *
 * A transicao e curta e sem gracinha (180 ms, ease-out), como o design system
 * pede: movimento aqui serve para o operador perceber que a tela mudou, nao
 * para enfeitar. Em equipamento de beira de leito, animacao decorativa atrasa
 * leitura.
 *
 * No STM32U5 o NeoChrom acelera esse fade; no simulador ele roda em software,
 * que e mais caro mas continua imperceptivel a 60 fps.
 */

#ifndef APPLICATION_APP_GUI_GUINAV_H_
#define APPLICATION_APP_GUI_GUINAV_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/** Duracao da transicao. O design system especifica 150-200 ms. */
#define GUI_NAV_MS 180

/**
 * @brief Mostra uma pagina, escondendo as demais, com fade de entrada.
 *
 * A StatusBar nao entra na troca: e chrome permanente e pisca-la a cada
 * navegacao faria a tela inteira parecer instavel.
 *
 * @param page pagina a exibir; NULL apenas esconde todas.
 */
void guiShowPage(lv_obj_t * page);

/**
 * @brief Registra um objeto da BARRA DE STATUS que pertence a UMA pagina.
 *
 * A barra e o unico chrome que guiShowPage nunca esconde — e por isso que um
 * botao colocado nela continuaria visivel, e CLICAVEL, em todas as outras
 * telas. Foi o que a monitoracao passou a precisar em 17/09/2026, quando os
 * botoes de sair e de info sairam do rodape para a barra: sem este registro, o
 * "Abortar" da monitoracao ficaria acessivel de dentro da tela de ajustes.
 *
 * Com onlyOnPage = true o objeto so aparece quando `page` estiver na frente;
 * com false ele so DESAPARECE quando ela estiver — que e como a identificacao
 * do paciente sai da barra na tela que ja a mostra inteira.
 *
 * Passando do teto o registro e ignorado, e o objeto fica com a visibilidade
 * que tinha: perder um botao e melhor que escrever fora do vetor.
 *
 * @param page       pagina dona do objeto.
 * @param obj        objeto na StatusBar.
 * @param onlyOnPage true = so nesta pagina; false = em todas menos nesta.
 */
void guiRegisterChrome(lv_obj_t * page, lv_obj_t * obj, bool onlyOnPage);

/* ---------------------------------------------------------------------------
 * Pilha de retorno
 *
 * Os botoes "Voltar" eram fixos: examList e calSettings chamavam
 * loadCalorimeterScreen() porque, quando foram escritos, a monitoracao era a
 * unica origem possivel. Com a tela inicial existindo, voltar de "Exames" caia
 * na monitoracao mesmo tendo se entrado pela tela inicial.
 *
 * Guarda-se o *loader* e nao o objeto da pagina: reabrir a lista de exames tem
 * de reler o disco, e reabrir a tela inicial tem de reavaliar o estado do
 * exame. Mostrar o objeto cru devolveria a tela com o conteudo velho.
 *
 * Profundidade 6 para um aparelho que aninha no maximo 3 niveis (inicial →
 * ajustes → gerais). Estourando, a entrada mais antiga cai — perder o caminho
 * de volta mais remoto e melhor que travar a navegacao.
 * ------------------------------------------------------------------------- */

typedef void (*guiLoader_t)(void);

/** Declara que esta tela entrou em cena, empilhando a anterior. */
/** Duracao do deslize de teclado e painel.
 *
 *  180 ms: abaixo de ~120 o movimento nao chega a ser lido como movimento, e
 *  acima de ~250 quem ja sabe o que vai digitar espera pela tela. A rolagem do
 *  cadastro usa o MESMO numero, para o campo e o teclado chegarem juntos. */
#define GUI_SLIDE_MS 180

/** Faz o widget subir `dist` px de baixo, exibindo-o. */
void guiSlideIn(lv_obj_t * obj, int32_t dist);

/** Desce o widget `dist` px e o esconde ao terminar. */
void guiSlideOut(lv_obj_t * obj, int32_t dist);

/**
 * Cancela um deslize de saida em curso, sem mexer no HIDDEN.
 *
 * Para quando o widget recebe um novo motivo de existir no meio do fecho — o
 * caso real e o teclado do cadastro, que sumia ao trocar de campo. Ver o
 * comentario no guiNav.c.
 */
void guiSlideAbortOut(lv_obj_t * obj);

void guiEnter(guiLoader_t self);

/** Como guiEnter, mas zera a pilha: esta tela e a raiz da navegacao. */
void guiEnterRoot(guiLoader_t self);

/** Reabre a tela anterior. Sem nada empilhado, nao faz nada. */
void guiBack(void);

/** Ha para onde voltar? Util para esconder o botao em vez de deixa-lo morto. */
bool guiCanGoBack(void);

/** A pagina que o ultimo guiShowPage pos na frente; NULL antes do primeiro. */
lv_obj_t * guiCurrentPage(void);

/**
 * @brief Escreve em `dst` o texto `head` + `tail` que cabe em `width` px.
 *
 * Se nao couber, encurta o HEAD num limite de caractere UTF-8, sem espaco antes
 * das reticencias, e poe "..." antes do tail, que sai sempre inteiro. O tail e
 * o que diz o estado ("  -  gravando") ou a data; o nome e o que pode ser
 * cortado. Se nem "..." + tail couber na largura, sai "..." + tail assim
 * mesmo. O tail so sai inteiro se `cap` comportar strlen(tail) + 4.
 *
 * Existe porque o LV_LABEL_LONG_DOT com altura automatica QUEBRA a linha em vez
 * de cortar, e mesmo com altura fixa ele cortaria o FIM, que e o tail. Achado
 * no kit em 08/12/2026 com um nome de 49 caracteres: a barra de status e o
 * cabecalho do resultado quebravam em duas linhas e a segunda sumia cortada.
 *
 * @param dst   destino; sai sempre terminado se cap > 0.
 * @param cap   tamanho de dst.
 * @param head  a parte que pode ser encurtada (o nome); NULL vale "".
 * @param tail  a parte que fica inteira; NULL vale "".
 * @param font  fonte do rotulo em que o texto vai.
 * @param width largura disponivel, em px.
 */
void guiFitTail(char * dst, size_t cap, const char * head, const char * tail,
                const lv_font_t * font, int32_t width);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_GUINAV_H_ */
