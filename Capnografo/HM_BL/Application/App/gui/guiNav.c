/**
 * @file guiNav.c
 * @brief Navegacao entre paginas, com transicao.
 */

#include "app.h"
#include "guiNav.h"
#include <string.h>

static void fadeExec(void * obj, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)v, 0);
}

/* ------------------------- deslize de painel/teclado ----------------------
 *
 * O teclado ocupa metade da tela e ate 18/08/2026 aparecia de uma vez. Num
 * aparelho de toque isso e ambiguo: metade da tela troca de conteudo sem dizer
 * de onde aquilo veio, e o operador perde a referencia do campo que estava
 * editando. Deslizando de baixo, o movimento diz a origem e diz que e algo
 * sobreposto, nao uma tela nova.
 *
 * Anima translate_y e nao a posicao: o teclado esta alinhado ao rodape, e mexer
 * em y brigaria com o alinhamento a cada reflow.
 *
 * Entra por ease_out — rapido no comeco, freando no fim. O contrario parece que
 * a tela travou antes de completar.
 */
static void slideExec(void * obj, int32_t v)
{
    lv_obj_set_style_translate_y((lv_obj_t *)obj, v, 0);
}

static void slideOutDone(lv_anim_t * a)
{
    lv_obj_t * o = (lv_obj_t *)a->var;
    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    /* Devolve o deslocamento ao normal: escondido com translate levantado, o
     * proximo remove_flag mostraria o widget fora do lugar por um quadro, e o
     * teste geometrico o encontraria deslocado. */
    lv_obj_set_style_translate_y(o, 0, 0);
}

/**
 * Cancela um deslize de SAIDA em curso, deixando o widget onde estava.
 *
 * Existe por causa de um defeito achado em uso real, em 29/08/2026: pular de um
 * campo para outro no cadastro fazia o TECLADO SUMIR no meio da digitacao.
 *
 * A sequencia era esta, e nenhuma das duas partes estava errada sozinha:
 *
 *   1. DEFOCUSED no campo antigo  -> guiSlideOut comeca a animacao. O HIDDEN
 *      ainda NAO foi posto: quem o poe e o slideOutDone, no fim do deslize.
 *   2. FOCUSED no campo novo      -> o teste `has_flag(HIDDEN)` da FALSO,
 *      entao o guiSlideIn nao e chamado.
 *   3. a animacao termina         -> slideOutDone poe HIDDEN e o teclado some,
 *      com o campo novo em foco e o operador digitando.
 *
 * Era por isso que apertar "check" antes de trocar de campo contornava: o
 * READY fechava o teclado ate o fim, e ai o HIDDEN ja estava posto quando o
 * proximo campo pedia o teclado de volta.
 *
 * Nao anima de volta, e de proposito: o dedo ja esta no campo novo, e devolver
 * o teclado em 200 ms faria o operador esperar por um movimento que nao diz
 * nada — ele nunca chegou a sair.
 *
 * NAO mexe no HIDDEN. Cancelar a animacao impede o slideOutDone de rodar, que
 * e justamente o que se quer.
 */
void guiSlideAbortOut(lv_obj_t * obj)
{
    lv_anim_delete(obj, slideExec);
    lv_obj_set_style_translate_y(obj, 0, 0);
}

void guiSlideIn(lv_obj_t * obj, int32_t dist)
{
    /* Cancela um deslize em curso antes de comecar outro: trocar de campo com
     * o teclado ainda subindo empilharia duas animacoes sobre o mesmo estilo,
     * e a ultima a terminar decidiria a posicao final. */
    lv_anim_delete(obj, slideExec);

    lv_obj_set_style_translate_y(obj, dist, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, slideExec);
    lv_anim_set_values(&a, dist, 0);
    lv_anim_set_duration(&a, GUI_SLIDE_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

void guiSlideOut(lv_obj_t * obj, int32_t dist)
{
    /* Ja escondido: nada a fazer. Sem esta guarda, fechar duas vezes deixaria
     * um deslize rodando sobre um widget invisivel, e o completed_cb o
     * esconderia mais tarde por cima de uma eventual reabertura. */
    if(lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return;

    lv_anim_delete(obj, slideExec);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, slideExec);
    lv_anim_set_values(&a, 0, dist);
    lv_anim_set_duration(&a, GUI_SLIDE_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, slideOutDone);
    lv_anim_start(&a);
}

/* --------------------------------- pilha --------------------------------- */

#define GUI_NAV_DEPTH 6

static guiLoader_t s_stack[GUI_NAV_DEPTH];
static int         s_depth;
static guiLoader_t s_current;
static bool        s_inBack;

void guiEnter(guiLoader_t self)
{
    /* Voltando: nao empilha, senao "voltar" viraria ida e o par de telas
     * ficaria trocando entre si para sempre. */
    if(s_inBack) { s_current = self; return; }

    /* Reentrar na mesma tela nao e navegacao. Sem esta guarda, um botao que
     * recarrega a propria tela empilharia uma copia dela a cada toque. */
    if(s_current != NULL && s_current != self) {
        if(s_depth == GUI_NAV_DEPTH) {
            for(int i = 1; i < GUI_NAV_DEPTH; i++) s_stack[i - 1] = s_stack[i];
            s_depth--;
        }
        s_stack[s_depth++] = s_current;
    }
    s_current = self;
}

void guiEnterRoot(guiLoader_t self)
{
    s_depth   = 0;
    s_current = self;
}

bool guiCanGoBack(void)
{
    return s_depth > 0;
}

void guiBack(void)
{
    if(s_depth == 0) return;

    guiLoader_t f = s_stack[--s_depth];
    s_inBack = true;
    f();
    s_inBack = false;
}

/* ----------------------------- chrome por pagina --------------------------
 *
 * Oito entradas: hoje sao quatro (os dois botoes da monitoracao, o modo, e a
 * identificacao do paciente que sai da barra). O teto existe para nao alocar;
 * estourando, o registro e ignorado em vez de escrever fora do vetor. */
#define GUI_CHROME_MAX 8

typedef struct
{
    lv_obj_t * page;
    lv_obj_t * obj;
    bool       onlyOnPage;
} guiChrome_t;

static guiChrome_t s_chrome[GUI_CHROME_MAX];
static uint8_t     s_chromeN;

void guiRegisterChrome(lv_obj_t * page, lv_obj_t * obj, bool onlyOnPage)
{
    if(page == NULL || obj == NULL) return;
    if(s_chromeN >= GUI_CHROME_MAX) return;

    s_chrome[s_chromeN].page       = page;
    s_chrome[s_chromeN].obj        = obj;
    s_chrome[s_chromeN].onlyOnPage = onlyOnPage;
    s_chromeN++;
}

/* Roda ANTES do retorno de page == NULL: apagar a tela toda tem de apagar
 * tambem o que a barra carrega por conta de uma pagina. */
static void applyChrome(lv_obj_t * page)
{
    for(uint8_t i = 0; i < s_chromeN; i++) {
        bool aqui  = (s_chrome[i].page == page);
        bool most  = s_chrome[i].onlyOnPage ? aqui : !aqui;

        if(most) lv_obj_remove_flag(s_chrome[i].obj, LV_OBJ_FLAG_HIDDEN);
        else     lv_obj_add_flag(s_chrome[i].obj, LV_OBJ_FLAG_HIDDEN);
    }
}

static lv_obj_t * s_page;

lv_obj_t * guiCurrentPage(void) { return s_page; }

static int32_t textWidth(const char * s, const lv_font_t * font)
{
    lv_point_t tam;
    lv_text_get_size(&tam, s, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return tam.x;
}

void guiFitTail(char * dst, size_t cap, const char * head, const char * tail,
                const lv_font_t * font, int32_t width)
{
    if(dst == NULL || cap == 0u) return;
    if(head == NULL) head = "";
    if(tail == NULL) tail = "";

    const size_t nHead = strlen(head);
    const size_t nTail = strlen(tail);

    /* Inteiro, se couber no buffer E na largura. Se nao coubesse no buffer, o
     * snprintf cortaria o TAIL calado e a medida aprovaria o texto errado. */
    if(nHead + nTail + 1u <= cap) {
        lv_snprintf(dst, cap, "%s%s", head, tail);
        if(textWidth(dst, font) <= width) return;
    }

    size_t n = nHead;
    while(n > 0u) {
        do { n--; } while(n > 0u && ((uint8_t)head[n] & 0xC0u) == 0x80u);
        size_t m = n;
        while(m > 0u && head[m - 1u] == ' ') m--;     /* sem espaco antes do "..." */
        if(m + 3u + nTail + 1u > cap) continue;
        memcpy(dst, head, m);
        lv_snprintf(dst + m, cap - m, "...%s", tail);
        if(textWidth(dst, font) <= width) return;
    }
    lv_snprintf(dst, cap, "...%s", tail);
}

void guiShowPage(lv_obj_t * page)
{
    s_page = page;

    lv_obj_t * scr = lv_screen_active();
    uint32_t n = lv_obj_get_child_count(scr);

    for(uint32_t i = 0; i < n; i++) {
        lv_obj_t * ch = lv_obj_get_child(scr, i);

        /* A StatusBar fica: e chrome permanente, e pisca-la a cada navegacao
         * faria a tela inteira parecer instavel. */
        if(ch == StatusBar) continue;

        if(ch == page) continue;

        lv_obj_add_flag(ch, LV_OBJ_FLAG_HIDDEN);
        /* Devolve a opacidade cheia ao esconder: se a pagina saiu no meio de um
         * fade, ela ficaria meio transparente na proxima vez que aparecesse. */
        lv_obj_set_style_opa(ch, LV_OPA_COVER, 0);
    }

    applyChrome(page);

    if(page == NULL) return;

    lv_anim_delete(page, fadeExec);

    lv_obj_set_style_opa(page, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, page);
    lv_anim_set_exec_cb(&a, fadeExec);
    lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_duration(&a, GUI_NAV_MS);
    /* ease-out: entra rapido e assenta. O design system proibe bounce e spring
     * explicitamente — em tela clinica, elastico e ruido. */
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}
